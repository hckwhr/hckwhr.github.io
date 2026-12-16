// Author: 郝晨凯
/**
 * bno08x_app.c —— BNO085 九轴姿态应用层实现
 *
 * 移植自同平台已跑通工程 24_h_ok_bno08x/User/App/bno08x_app.c，
 * 改动仅两处（不动控制逻辑）：
 *   1) my_printf 签名适配：源工程是 my_printf(&huart1, ...)，本模板是 my_printf(...)
 *   2) 跨模块状态由 extern 全局改为 getter（嵌入式 C 规范），并补在线判据 BNO_IsReady()
 */
#include "bno08x_app.h"
#include "bno08x_hal.h"

/** 超过此毫秒没有新数据 → 判离线 */
#define BNO_TIMEOUT_MS   500U

static float    s_roll  = 0.0f;
static float    s_pitch = 0.0f;
static float    s_yaw   = 0.0f;        /* ★相对起始航向，已折算到 [-180,180) */
static float    s_yaw_cont = 0.0f;     /* 相对起始航向的连续值（可超 ±180、累计圈数） */

static uint8_t  s_first_captured = 0;  /* 是否已捕获起始航向 */
static float    s_first_yaw      = 0.0f;
static uint32_t s_last_data_ms   = 0;

/* ---- 连续化(去环绕)状态 ---- */
static float   s_last_yaw        = 0.0f;
static int32_t s_revolution      = 0;
static uint8_t s_cont_inited     = 0;

/** 折算到 [-180, 180) */
static float wrap180(float deg)
{
    while (deg >= 180.0f) { deg -= 360.0f; }
    while (deg <  -180.0f) { deg += 360.0f; }
    return deg;
}

/**
 * @brief 把 [-180,180] 的 yaw 转成连续角（可 370°、-450°）
 * @note  阈值取 300°：一次采样间隔内真实转过 >300° 不现实，
 *        故超过它必是 ±180 边界跳变，据此累计圈数。
 */
static float yaw_to_continuous(float current_yaw)
{
    const float WRAP_THRESHOLD = 300.0f;

    if (!s_cont_inited) {
        s_last_yaw    = current_yaw;
        s_cont_inited = 1U;
        s_revolution  = 0;
    }

    float diff = current_yaw - s_last_yaw;

    if (diff > WRAP_THRESHOLD) {
        s_revolution--;                 /* 从 -180 跳到 +180：实际在往负方向转 */
    } else if (diff < -WRAP_THRESHOLD) {
        s_revolution++;                 /* 从 +180 跳到 -180：实际在往正方向转 */
    }

    s_last_yaw = current_yaw;
    return current_yaw + (float)s_revolution * 360.0f;
}

/**
 * 上电自检：扫一遍 I2C1，把在线的器件地址全打出来。
 *
 * ★"hardware reset FAIL"时靠它一眼分清三类原因，不用猜：
 *   · 扫到 0x4A 而不是 0x4B  → **模块地址跳线是 ADR=0**，改 BNO080_DEFAULT_ADDRESS
 *   · 一个都扫不到           → 接线/供电问题（3V3、GND、SDA/SCL 是否插牢）
 *   · 0x4B 在线但复位仍失败  → 地址对、线也通 → 问题在时序/驱动/RST 引脚
 * 预期能看到：0x38(AHT20 板载) 0x68(ICM-20608 板载) 0x4A 或 0x4B(BNO085 外接)
 * @note 不在线的地址会立即 NACK 返回，整轮扫描很快，只在初始化跑一次。
 */
static void bno_i2c1_scan(void)
{
    uint8_t found = 0;

    my_printf("[BNO] I2C1 scan:");
    for (uint8_t a = 0x08U; a < 0x78U; a++) {
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(a << 1), 1, 5) == HAL_OK) {
            my_printf(" 0x%02X", a);
            found++;
        }
    }
    if (found == 0U) {
        my_printf(" NONE! (check 3V3/GND/SDA/SCL wiring)");
    }
    my_printf("\r\n");
}

int8_t BNO_Init(void)
{
    my_printf("[BNO] init on I2C1(PB6/PB7) addr=0x%02X RST=PD4 INT=PD3 ...\r\n",
              BNO080_DEFAULT_ADDRESS);

    bno_i2c1_scan();

    /* 1. 绑定 I2C 句柄与地址 */
    BNO080_Init(&hi2c1, BNO080_DEFAULT_ADDRESS);

    /* 2. 硬件复位（拉低 PD4 → 释放 → 等 Product ID Response），失败则退软复位 */
    if (BNO080_HardwareReset() == 0) {
        my_printf("[BNO] hardware reset OK\r\n");
    } else {
        my_printf("[BNO] hardware reset FAIL -> try soft reset\r\n");
        softReset();
        HAL_Delay(100);
    }

    /* 3. 使能旋转向量（四元数），100ms 上报间隔 */
    enableRotationVector(100);
    HAL_Delay(200);                     /* 等配置生效 */

    my_printf("[BNO] rotation vector enabled (100ms)\r\n");
    return 0;
}

/** 判定掉线后，多久才重试一次（ms） */
#define BNO_RETRY_MS     500U

void BNO_Task(void)
{
    static uint32_t retry_ms = 0;

    /* ★★掉线节流 —— 这是"电机走一下停一下"的关键防线：
     * 正常时 BNO 每 100ms 上报一帧，10ms 轮询毫无压力（一次 I2C 几百 µs）。
     * 但 BNO 异常/掉线时，每次 dataAvailable() 都要走一趟**会失败**的 I2C 事务
     * （最多 BNO_I2C_TIMEOUT_MS），10ms 周期不停硬撞 → 持续挤占 5ms 控制环
     * → 速度环节拍被拖 → 电机走走停停。
     * 这里一旦超过 BNO_TIMEOUT_MS 没拿到数据，就降到 500ms 才试一次。
     * 上电阶段 s_last_data_ms=0 而 tick 还小，差值不超阈值 → 正常全速轮询，不影响启动。*/
    if ((HAL_GetTick() - s_last_data_ms) > (uint32_t)BNO_TIMEOUT_MS) {
        if ((int32_t)(HAL_GetTick() - retry_ms) < 0) { return; }
        retry_ms = HAL_GetTick() + BNO_RETRY_MS;
    }

    if (!dataAvailable()) { return; }

    float qi = getQuatI();
    float qj = getQuatJ();
    float qk = getQuatK();
    float qr = getQuatReal();

    float roll, pitch, yaw;
    QuaternionToEulerAngles(qi, qj, qk, qr, &roll, &pitch, &yaw);

    /* 首帧把当前朝向记为 0°，之后都是相对起点的角度 */
    if (!s_first_captured) {
        s_first_captured = 1U;
        s_first_yaw      = yaw;
    }

    s_roll  = roll;
    s_pitch = pitch;

    /* 相对起点的原始差值范围可达 ±360（两个 ±180 相减）→ 先折到 [-180,180) */
    float rel = wrap180(yaw - s_first_yaw);

    /* ★连续化在**这里**更新，不在 getter 里。
     * 原因：yaw_to_continuous 依赖"每帧都被调用一次"来跟踪 ±180 跳变；
     * 若放在 getter，调用频率由外部决定——没人调时会漏掉跳变，
     * 一帧内调多次又会重复推进状态。放进固定 10ms 的 Task 才是确定的。*/
    s_yaw_cont = yaw_to_continuous(rel);
    s_yaw      = rel;

    s_last_data_ms = HAL_GetTick();
}

/* ★默认 getter 返回 [-180,180)：人读、OLED 显示、常规判向都用这个 */
float BNO_GetYaw(void)           { return s_yaw;      }
/* 需要累计圈数 / 多圈转向时用连续值（例如角度环跨 ±180 接缝、转 N 圈计数） */
float BNO_GetYawContinuous(void) { return s_yaw_cont; }
float BNO_GetRoll(void)          { return s_roll;     }
float BNO_GetPitch(void)         { return s_pitch;    }

uint8_t BNO_IsReady(void)
{
    if (!s_first_captured) { return 0U; }
    return ((HAL_GetTick() - s_last_data_ms) < BNO_TIMEOUT_MS) ? 1U : 0U;
}

void BNO_YawReset(void)
{
    s_first_captured = 0U;      /* 下一帧重新捕获起始航向 */
    s_cont_inited    = 0U;      /* 连续化状态重来 */
    s_yaw            = 0.0f;
    s_yaw_cont       = 0.0f;
    s_last_yaw       = 0.0f;
    s_revolution     = 0;
}

void BNO_ScanAddr(void)
{
    uint8_t found = 0;

    my_printf("[BNO] scanning I2C1 ...\r\n");
    for (uint8_t a = 0x08; a < 0x78; a++) {
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(a << 1), 2, 5) == HAL_OK) {
            my_printf("[BNO]   found 0x%02X\r\n", a);
            found++;
        }
    }
    if (found == 0) {
        my_printf("[BNO]   none! check wiring / 3V3 power\r\n");
    } else {
        my_printf("[BNO] scan done, %d device(s). (BNO=0x4A/0x4B, ICM=0x68, AHT=0x38)\r\n", found);
    }
}
