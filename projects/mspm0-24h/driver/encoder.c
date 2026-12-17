// Author: 红尘客
/**
 * encoder.c —— 双轮编码器外部中断计数实现
 * A 相上升沿 → 读 B 相电平：B 高 +1 / B 低 -1（1x 单相解码）。
 * 方向约定为默认；若"前进"得到负数，交换本文件 ++/-- 或对调 A/B 接线即可。
 */
#include "driver/encoder.h"

static volatile int32_t g_enc_left  = 0;
static volatile int32_t g_enc_right = 0;

void encoder_init(void)
{
    /* 使能 TXS0102 电平转换（OE 高有效；syscfg 已初始 SET，这里再确保为高） */
    DL_GPIO_setPins(ENC_EN_PORT, ENC_EN_LEFT_EN_PIN | ENC_EN_RIGHT_EN_PIN);

    /* 开 A 相 GPIO 中断（PORTB → GROUP1）——SysConfig 不自动开 NVIC */
    NVIC_EnableIRQ(ENC_A_INT_IRQN);

    encoder_clear();
}

int32_t encoder_get_left(void)  { return g_enc_left;  }
int32_t encoder_get_right(void) { return g_enc_right; }

/* 关编码器中断做临界区，避免读改写与 ISR 竞争（只挡本 IRQ，不影响 SysTick/UART）。 */
void encoder_clear(void)
{
    NVIC_DisableIRQ(ENC_A_INT_IRQN);
    g_enc_left  = 0;
    g_enc_right = 0;
    NVIC_EnableIRQ(ENC_A_INT_IRQN);
}

int32_t encoder_read_clear_left(void)
{
    int32_t v;
    NVIC_DisableIRQ(ENC_A_INT_IRQN);
    v = g_enc_left;
    g_enc_left = 0;
    NVIC_EnableIRQ(ENC_A_INT_IRQN);
    return v;
}

int32_t encoder_read_clear_right(void)
{
    int32_t v;
    NVIC_DisableIRQ(ENC_A_INT_IRQN);
    v = g_enc_right;
    g_enc_right = 0;
    NVIC_EnableIRQ(ENC_A_INT_IRQN);
    return v;
}

/* ===== 定速采样：每 ENC_SAMPLE_MS 读一次增量脉冲 → 换算 cm/s（唯一 read_clear 处）=====
 * speed_cm_s = 采样增量 / 每圈脉冲 × 车轮周长 / 采样时间。带符号(前进为正)。 */
static volatile float g_speed_l_cms = 0.0f;
static volatile float g_speed_r_cms = 0.0f;

void encoder_speed_update(void)
{
    /* 用真实 uwTick 差值做分母，而非假设固定 ENC_SAMPLE_S(10ms)。
     * 协作调度里若被长任务(串口打印/OLED 全刷)挤兑，本拍实际间隔会 >10ms；
     * 用真实 dt 换算，速度反馈就不会因此尖峰，对任何来源的抖动都免疫。 */
    static uint32_t s_last_tick = 0;
    uint32_t now = uwTick;                                   /* 1ms 心跳,无符号差自动处理回绕 */
    float dt = (s_last_tick == 0) ? ENC_SAMPLE_S
                                  : (float)(now - s_last_tick) / 1000.0f;  /* ms → s */
    s_last_tick = now;
    if (dt < 0.001f) dt = 0.001f;                            /* 防除零/异常小 dt */

    int32_t cl = encoder_read_clear_left();
    int32_t cr = encoder_read_clear_right();
    float raw_l = (float)cl / ENC_PULSES_PER_REV * ENC_WHEEL_CIRC_CM / dt;
    float raw_r = (float)cr / ENC_PULSES_PER_REV * ENC_WHEEL_CIRC_CM / dt;

    /* 一阶低通(EMA)：磨平 1× 外部中断解码的毛刺，避免增量式速度环 Kp 放大噪声成抽动。
     * 只此一处消费 read_clear，getter 返回滤波后值(显示/PID 共用)。*/
    g_speed_l_cms = SPEED_EMA_ALPHA * raw_l + (1.0f - SPEED_EMA_ALPHA) * g_speed_l_cms;
    g_speed_r_cms = SPEED_EMA_ALPHA * raw_r + (1.0f - SPEED_EMA_ALPHA) * g_speed_r_cms;
}

float encoder_get_speed_left_cms(void)  { return g_speed_l_cms; }
float encoder_get_speed_right_cms(void) { return g_speed_r_cms; }

/* GPIO 中断（PORTA/PORTB 共用 GROUP1）：本工程只用 PORTB 的 A 相上升沿。
 * ISR 纪律：只读引脚 + 计数 + 清标志，≤20 行，无 printf/delay/malloc。 */
void GROUP1_IRQHandler(void)
{
    uint32_t st = DL_GPIO_getEnabledInterruptStatus(
                      ENC_A_PORT, ENC_A_LEFT_A_PIN | ENC_A_RIGHT_A_PIN);

    if (st & ENC_A_LEFT_A_PIN) {           /* 左轮 A 上升沿 */
        if (DL_GPIO_readPins(ENC_B_PORT, ENC_B_LEFT_B_PIN)) g_enc_left++;
        else                                                g_enc_left--;
        DL_GPIO_clearInterruptStatus(ENC_A_PORT, ENC_A_LEFT_A_PIN);
    }
    if (st & ENC_A_RIGHT_A_PIN) {          /* 右轮 A 上升沿 */
        /* 右轮与左轮镜像安装，方向相反 → 此处 +/- 相对左轮对调，使"前进=+" */
        if (DL_GPIO_readPins(ENC_B_PORT, ENC_B_RIGHT_B_PIN)) g_enc_right--;
        else                                                 g_enc_right++;
        DL_GPIO_clearInterruptStatus(ENC_A_PORT, ENC_A_RIGHT_A_PIN);
    }
}

#if ENCODER_PRINT_TEST
/* 调度器任务：每 200ms 用 read_clear 取"近 200ms 脉冲增量" = 带符号轮速并打印。
 * 停 → 0；转得快 → 数大；前进为正、后退为负。这就是 PID 速度环的反馈量。
 * （若要里程/位置，改用 encoder_get_left/right，那是累计不清零的。）
 * int32_t 在本平台等于 int，用 %d（my_printf 慎用 %f，%d 安全）。 */
void encoder_task(void)
{
    int32_t spd_l = encoder_read_clear_left();   /* 近 200ms 脉冲数 = 速度 */
    int32_t spd_r = encoder_read_clear_right();
    my_printf(UART_0_INST, "SPD(/200ms)  L=%d  R=%d\r\n", (int)spd_l, (int)spd_r);
}
#endif
