// Author: 红尘客
/**
 * step_ctrl.c —— Emm_V5 步进闭环控制层实现
 * 设计理由（为什么不直接用 Emm_driver）见 step_ctrl.h 头部。
 */
#include "step_ctrl.h"
#include "Emm_driver.h"
#include <math.h>
#include <string.h>

/* ===================== 协议常量（X42S 手册 V1.0.5）===================== */
#define EMM_FUNC_POS        0xFDu   /* 标准位置模式，13 字节 */
#define EMM_FUNC_FASTCFG    0xF1u   /* 快速位置模式：设参数（一次性，8 字节） */
#define EMM_FUNC_FASTPOS    0xFCu   /* 快速位置模式：只给位置（每拍，7 字节） */
#define EMM_FUNC_VEL        0xF6u   /* 速度模式（本层不用，留作参考） */
#define EMM_FUNC_STOP       0xFEu   /* 立即停止 */
#define EMM_FUNC_CALIB      0x06u   /* 触发编码器校准 */
#define EMM_CHECK_BYTE      0x6Bu   /* 默认校验方式就是固定 0x6B */

/* 运动模式（三态，不是布尔）：00=相对上次目标 01=**绝对** 02=相对当前实时位置 */
#define EMM_MOTION_ABS      0x01u
/* 同步标志：**00=立即执行** 01=先缓存等 0xFF66 触发。不是"是否多机同步" */
#define EMM_SYNC_NOW        0x00u

#define EMM_POS_FRAME_LEN     13u
#define EMM_FASTPOS_LEN        7u
#define EMM_FASTCFG_LEN        8u

/* ===================== 状态 ===================== */
static UART_HandleTypeDef *s_huart = NULL;
static Emm_Motor_t s_emm;                 /* 只给阻塞路径（初始化/使能/清零）用 */

/* 发送槽：**单槽覆盖**，不是队列。
 * 绝对位置模式下，没发出去的旧目标已经过期，保留它反而是错的 ——
 * 覆盖成最新值正是想要的行为。这也让"发送节流"自然成立。*/
static uint8_t          s_tx[EMM_POS_FRAME_LEN];
static volatile uint8_t s_tx_len   = 0;
static volatile uint8_t s_pending  = 0;
static volatile uint32_t s_drop_n  = 0;   /* 被覆盖丢弃的帧数 */

static volatile uint8_t  s_lim_on  = 1;   /* 1 = 启用脉冲限幅（闭环）；0 = 放开（标定） */
static volatile uint32_t s_clip_n  = 0;   /* 触发脉冲限幅的次数 */
static volatile int32_t s_cmd_steps = 0;
static volatile float   s_cmd_deg   = 0.0f;
static float            s_last_sent_deg = 0.0f;
static uint8_t          s_div_cnt   = 0;
static uint8_t          s_inited    = 0;

/* ===================== 内部：非阻塞发送 ===================== */

/**
 * 把槽里的帧推出去。串口忙就直接返回，**不等待**。
 * 因为 13B @115200 = 1.13ms < 5ms 控制周期，正常情况下一拍必然已发完。
 */
static void tx_kick(void)
{
    if (!s_pending || s_huart == NULL) { return; }
    /* gState 不是 READY 说明上一帧还在发 —— 不阻塞等待，留到下拍 */
    if (s_huart->gState != HAL_UART_STATE_READY) { return; }

    s_pending = 0;
    (void)HAL_UART_Transmit_IT(s_huart, s_tx, s_tx_len);
}

/**
 * ★发送完成中断 —— 没有它，两帧连发的第二帧会永久卡在槽里。
 *
 * tx_kick() 原本只在 tx_post() 里被调用一次。闭环稳态下这没问题：
 * 每 20ms 有新指令进来，顺手就把上一帧踢出去了。
 * 但"失能 + 回 HOME"这种**同一时刻连发两帧**的场景会死：
 *     Step_SetSpeedRpm(0)  → 串口开始发(0.7ms)
 *     Step_SetRawSteps(h)  → tx_kick 看到 gState!=READY 直接 return
 *                          → 此后再没人调 tx_post → 位置帧永远发不出去
 * 表现就是"按了复位摆杆不动"，而且串口日志一切正常，极难查。
 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == s_huart) { tx_kick(); }
}

/** 写发送槽（ISR 安全）。若槽里还有没发出去的帧，直接覆盖并计数 */
static void tx_post(const uint8_t *buf, uint8_t len)
{
    if (len > sizeof(s_tx)) { return; }
    if (s_pending) { s_drop_n++; }        /* 上一帧还没发就被覆盖 */
    memcpy(s_tx, buf, len);
    s_tx_len  = len;
    s_pending = 1;
    tx_kick();
}

#if STEP_USE_FAST_POS
/**
 * 快速位置模式：一次性设定速度/加速度/运动模式/同步标志（手册 §5.3.13）
 * 地址 + 0xF1 + 速度(2B) + 加速度(1B) + 运动模式(1B) + 同步标志(1B) + 0x6B
 * 之后每拍只需发 0xFC 的 7 字节，省 6 字节通讯时间。
 */
static void send_fast_config(void)
{
    uint8_t f[EMM_FASTCFG_LEN];
    f[0] = STEP_ADDR;
    f[1] = EMM_FUNC_FASTCFG;
    f[2] = (uint8_t)(STEP_VEL_RPM >> 8);
    f[3] = (uint8_t)(STEP_VEL_RPM & 0xFFu);
    f[4] = STEP_ACC;
    f[5] = EMM_MOTION_ABS;
    f[6] = EMM_SYNC_NOW;
    f[7] = EMM_CHECK_BYTE;
    tx_post(f, EMM_FASTCFG_LEN);
}
#endif

/**
 * 下发绝对位置。两种协议二选一，由 STEP_USE_FAST_POS 决定。
 *
 * ★入口处做**脉冲硬限幅** —— 这是最后一道机械保护，故意放在这里而不是
 *   上层的角度限幅里：角度限幅依赖 STEP_GEAR_RATIO，而传动比目前只是推算值；
 *   脉冲限幅是实测行程直接给的，不依赖任何换算，传动比填错也拦得住。
 */
static void send_abs_position(int32_t steps)
{
    /* 限幅可关：标定阶段要探索到 -50~600 的完整机械行程，
     * 而闭环限幅只有 ±240 —— 开着它就点不到极限了。
     * 标定期由 step_calib 自己的软限位兜底（职责分开，不互相打架）。*/
    if (s_lim_on) {
        if (steps >  STEP_PULSE_LIM) { steps =  STEP_PULSE_LIM; s_clip_n++; }
        if (steps < -STEP_PULSE_LIM) { steps = -STEP_PULSE_LIM; s_clip_n++; }
    }
    s_cmd_steps = steps;        /* ★记限幅**之后**的值，否则 OLED/日志显示的是没真正下发的数 */

#if STEP_USE_FAST_POS
    /* ---- 快速位置模式：7 字节，脉冲数是**有符号 int32_t** ----
     * 有符号是关键好处：负位置直接填负数，**不需要 dir 字节**，
     * 绝对模式下 dir 语义的歧义问题直接不存在了。*/
    uint8_t f[EMM_FASTPOS_LEN];
    int32_t v = steps;

  #if STEP_DIR_INVERT
    v = -v;
  #endif

    f[0] = STEP_ADDR;
    f[1] = EMM_FUNC_FASTPOS;
    f[2] = (uint8_t)((uint32_t)v >> 24);   /* 大端，与 0xFD 的脉冲数字节序一致 */
    f[3] = (uint8_t)((uint32_t)v >> 16);
    f[4] = (uint8_t)((uint32_t)v >> 8);
    f[5] = (uint8_t)((uint32_t)v & 0xFFu);
    f[6] = EMM_CHECK_BYTE;
    tx_post(f, EMM_FASTPOS_LEN);

#else
    /* ---- 标准位置模式：13 字节 ----
     * 地址 + 0xFD + dir + vel(2B) + acc + clk(4B,**无符号**) + 运动模式 + 同步 + 0x6B
     * 脉冲数无符号，负位置只能靠 dir 表达。
     * ⚠ 绝对模式下 dir 到底是"目标位置的符号"还是"转动方向"，手册没写清 ——
     *   用 Step_SetRawSteps(+800)/(-800) 上板验证一次即可定死。*/
    uint8_t  dir;
    uint32_t clk;
    uint8_t  f[EMM_POS_FRAME_LEN];

    if (steps >= 0) { dir = 0u; clk = (uint32_t)steps; }
    else            { dir = 1u; clk = (uint32_t)(-steps); }

  #if STEP_DIR_INVERT
    dir = (uint8_t)(dir ? 0u : 1u);
  #endif

    f[0]  = STEP_ADDR;
    f[1]  = EMM_FUNC_POS;
    f[2]  = dir;
    f[3]  = (uint8_t)(STEP_VEL_RPM >> 8);
    f[4]  = (uint8_t)(STEP_VEL_RPM & 0xFFu);
    f[5]  = STEP_ACC;
    f[6]  = (uint8_t)(clk >> 24);
    f[7]  = (uint8_t)(clk >> 16);
    f[8]  = (uint8_t)(clk >> 8);
    f[9]  = (uint8_t)(clk & 0xFFu);
    f[10] = EMM_MOTION_ABS;         /* 绝对位置 —— 无累积误差的关键 */
    f[11] = EMM_SYNC_NOW;           /* 立即执行（不是"不同步"） */
    f[12] = EMM_CHECK_BYTE;

    tx_post(f, EMM_POS_FRAME_LEN);
#endif
}

/* ===================== 角度换算 ===================== */

/**
 * 摆杆角度(度) → 电机绝对脉冲数
 *
 * 当前按**等效传动比**处理：电机角 = 摆杆角 × GEAR_RATIO。
 * ⚠ 若实物是曲柄+连杆，严格解是 β = arcsin(L1·sinθ / r_arm)。
 *   但 |θ| ≤ 8° 时 sinθ ≈ θ，线性近似误差 < 1%，**先用线性的**；
 *   等实测发现两端不对称再换精确式。
 */
static int32_t deg_to_steps(float deg)
{
    return (int32_t)((deg / 360.0f) * STEP_GEAR_RATIO * STEP_PPR);
}

/* ===================== 对外接口 ===================== */

void Step_Init(UART_HandleTypeDef *huart)
{
    s_huart   = huart;
    s_pending = 0;
    s_tx_len  = 0;
    s_drop_n  = 0;
    s_cmd_steps = 0;
    s_cmd_deg   = 0.0f;
    s_last_sent_deg = 0.0f;
    s_div_cnt = 0;

    /* 初始化走**阻塞路径**（Emm_driver）：这些命令只在主循环发一次，
     * 阻塞无所谓，而且能借用它已经写好的协议封装 */
    Emm_Create(&s_emm, huart, STEP_ADDR, 1000u);
    Emm_SetEnableControl(&s_emm, true, false);
    Emm_ResetCurrentPositionToZero(&s_emm);

    s_inited = 1;

#if STEP_USE_FAST_POS
    /* 快速位置模式：速度/加速度/运动模式只设这一次，之后每拍只发 4 字节位置 */
    send_fast_config();
#endif

    my_printf("[STEP] Emm_V5 addr=0x%02X vel=%uRPM acc=%u(no-ramp) ppr=%d gear=%d.%02d\r\n",
              (unsigned)STEP_ADDR, (unsigned)STEP_VEL_RPM, (unsigned)STEP_ACC,
              (int)STEP_PPR,
              (int)STEP_GEAR_RATIO,
              (int)((STEP_GEAR_RATIO - (int)STEP_GEAR_RATIO) * 100.0f));
    my_printf("[STEP] send every %ums (5ms x %u), deadband %dm-deg, dir_invert=%d\r\n",
              (unsigned)(5u * STEP_SEND_DIV), (unsigned)STEP_SEND_DIV,
              (int)(STEP_DEADBAND_DEG * 1000.0f), (int)STEP_DIR_INVERT);
    /* ⚠ printf 字符串字面量只能 ASCII —— 中文会被 ARMCC 判为
     *   "invalid multibyte character sequence"。注释里随便写，字符串里不行。*/
    my_printf("[STEP] >> beam must be HORIZONTAL at power-on: zero taken here\r\n");
}

void Step_SetAngleDeg(float deg)
{
    int32_t steps;

    if (!s_inited) { return; }

    /* 分频：控制律 5ms 跑，指令 20ms 发一次（与视觉 49fps 同步） */
    if (++s_div_cnt < STEP_SEND_DIV) {
        s_cmd_deg = deg;               /* 仍记录，供 OLED/日志显示 */
        return;
    }
    s_div_cnt = 0;

    /* 死区：角度几乎没变就不发，省带宽。
     * 注意死区不能太大 —— 它会变成控制量的量化台阶，直接体现为摆杆抖动 */
    if (fabsf(deg - s_last_sent_deg) < STEP_DEADBAND_DEG) {
        s_cmd_deg = deg;
        return;
    }

    steps = deg_to_steps(deg);
    s_cmd_deg   = deg;
    s_last_sent_deg = deg;

    send_abs_position(steps);        /* s_cmd_steps 在里面按限幅后的值更新 */
}

void Step_SetRawSteps(int32_t steps)
{
    if (!s_inited) { return; }
    s_cmd_deg   = (float)steps * 360.0f / (STEP_PPR * STEP_GEAR_RATIO);
    s_last_sent_deg = s_cmd_deg;
    s_div_cnt = 0;
    send_abs_position(steps);
}

float Step_SetSpeedRpm(float rpm)
{
    /* 手册 §5.3.x 速度模式，示例 `01 F6 01 05 DC 0A 00 6B` = **8 字节**：
     * 地址 + 0xF6 + 方向(1) + 速度(2,RPM) + 加速度(1) + 同步标志(1) + 0x6B */
    uint8_t  f[8];
    uint8_t  dir;
    uint32_t v;
    int      neg;

    if (!s_inited) { return 0.0f; }

    neg = (rpm < 0.0f);
    if (neg) { rpm = -rpm; }
    dir = neg ? 1u : 0u;
#if STEP_DIR_INVERT
    dir = (uint8_t)(dir ? 0u : 1u);
#endif

    /* 范围 0~3000 RPM。★默认最小输入是 **1 RPM** ——
     * 手册的 S_Vel_IS 开关可到 0.1RPM，但开了之后所有速度值都要 ×10，
     * 对本应用分辨率过剩且容易搞混，不开。故 <0.5RPM 的指令四舍五入成 0（停）。*/
    v = (uint32_t)(rpm + 0.5f);
    if (v > 3000u) { v = 3000u; }

    f[0] = STEP_ADDR;
    f[1] = EMM_FUNC_VEL;
    f[2] = dir;
    f[3] = (uint8_t)(v >> 8);
    f[4] = (uint8_t)(v & 0xFFu);
    f[5] = STEP_ACC;              /* 0 = 不做加减速规划，闭环要的就是这个 */
    f[6] = EMM_SYNC_NOW;          /* 00 = 立即执行（不是"不同步"，见文件头注释） */
    f[7] = EMM_CHECK_BYTE;
    tx_post(f, 8u);

    /* ★返回**量化后**的带符号转速，供调用方积分角度用（理由见 .h）。
     * 注意符号用的是 neg（业务方向），不是 dir —— dir 可能被 STEP_DIR_INVERT
     * 翻过，那是"电机怎么转"的硬件细节；调用方要的是"业务上正还是负"。*/
    return neg ? -(float)v : (float)v;
}

void Step_SetLimitEnable(uint8_t on)
{
    s_lim_on = on ? 1u : 0u;
    my_printf("[STEP] pulse limit %s (+-%d)\r\n",
              s_lim_on ? "ON" : "OFF (calib mode)", (int)STEP_PULSE_LIM);
}

void Step_Enable(uint8_t on)
{
    if (!s_inited) { return; }
    if (!on) {
        send_abs_position(0);          /* 先回零位再断使能，避免摆杆突然失去支撑 */
    }
    Emm_SetEnableControl(&s_emm, on ? true : false, false);
}

void Step_ZeroHere(void)
{
    if (!s_inited) { return; }
    Emm_ResetCurrentPositionToZero(&s_emm);
    s_cmd_steps = 0;
    s_cmd_deg   = 0.0f;
    s_last_sent_deg = 0.0f;
}

void Step_CalibEncoder(void)
{
    /* 地址 + 0x06 + 0x45 + 0x6B（手册 §5.2.1）。
     * 走**阻塞**路径：这是一次性的上板标定动作，只在主循环调，
     * 而且电机会正反各转一圈、耗时数秒，本来就不该出现在闭环里。*/
    uint8_t f[4];
    if (s_huart == NULL) { return; }
    f[0] = STEP_ADDR;
    f[1] = EMM_FUNC_CALIB;
    f[2] = 0x45u;
    f[3] = EMM_CHECK_BYTE;
    (void)HAL_UART_Transmit(s_huart, f, 4u, 1000u);
    my_printf("[STEP] encoder calibration triggered, motor will spin ~2 rev\r\n");
    my_printf("[STEP] >> MUST be done with the beam linkage DETACHED\r\n");
}

void Step_StopNow(void)
{
    /* 说明书原文：地址 + 0xFE + 0x98 + 多机同步标志 + 校验字节
     * 示例 01 FE 98 00 6B —— 是 **5 字节**，snF 不能省 */
    uint8_t f[5];
    if (!s_inited) { return; }
    f[0] = STEP_ADDR;
    f[1] = EMM_FUNC_STOP;
    f[2] = 0x98u;
    f[3] = 0x00u;                   /* snF = 不启用多机同步 */
    f[4] = EMM_CHECK_BYTE;
    tx_post(f, 5u);
}

float    Step_GetAngleDeg(void)  { return s_cmd_deg; }
int32_t  Step_GetCmdSteps(void)  { return s_cmd_steps; }
uint8_t  Step_IsTxBusy(void)     { return (uint8_t)(s_pending ? 1u : 0u); }
uint32_t Step_GetDropCount(void) { return s_drop_n; }
uint32_t Step_GetClipCount(void) { return s_clip_n; }
