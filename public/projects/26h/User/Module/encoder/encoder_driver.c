// Author: 红尘客
/**
 * encoder_driver.c —— STM32F407 硬件编码器（TIM3/TIM4，TI12 4 倍频）实现
 * 详见 encoder_driver.h 头注释。
 */
#include "encoder_driver.h"

void Encoder_Driver_Init(Encoder_t *enc, TIM_HandleTypeDef *htim, uint8_t reverse)
{
    if ((enc == NULL) || (htim == NULL)) { return; }

    enc->htim    = htim;
    enc->reverse = reverse;

    /* 启动编码器模式（CH1+CH2 双相都要开，TI12 才是 4 倍频） */
    HAL_TIM_Encoder_Start(enc->htim, TIM_CHANNEL_ALL);

    __HAL_TIM_SET_COUNTER(enc->htim, 0);

    enc->count          = 0;
    enc->total_count    = 0;
    enc->speed_cm_s     = 0.0f;
    enc->speed_raw_cm_s = 0.0f;
    enc->last_tick      = HAL_GetTick();
}

void Encoder_Driver_Update(Encoder_t *enc)
{
    if (enc == NULL) { return; }

    /* --- 1. 读增量计数并立即清零 ---
     * 强制转 int16_t：CNT 是 16 位无符号，反向时从 0 回绕到 65535，
     * 按有符号解释正好得到负增量（如 -1）。这是编码器"读-清零"法的标准写法。*/
    int16_t raw = (int16_t)__HAL_TIM_GET_COUNTER(enc->htim);
    __HAL_TIM_SET_COUNTER(enc->htim, 0);

    enc->count = (enc->reverse == 0U) ? raw : (int16_t)(-raw);
    enc->total_count += enc->count;

    /* --- 2. dt 用**固定值**，不再用 HAL_GetTick() 实测 ---
     * 本函数现在由 TIM2 中断以**硬件精度**的 5ms 调用（ctrl_tick.c），dt 是已知常量。
     * 从前在协作式调度器里周期不确定，才需要实测 dt；如今实测反而有害：
     * HAL_GetTick() 只有 1ms 分辨率，`now - last_tick` 会在 4/5/6 之间量化跳变，
     * 而速度 ∝ 1/dt —— dt 抖 ±1ms 就让速度读数抖 ±20%，再乘速度环 Kp=7.5，
     * 输出会凭空跳几十个百分点。用常量后这一路噪声直接归零。
     * ⚠ 因此 ENC_SAMPLING_TIME_S 必须与 ctrl_tick.h 的 CTRL_TICK_DIV 保持一致。*/
    enc->last_tick = HAL_GetTick();          /* 仅保留给诊断/上层参考，不参与测速 */

    /* --- 3. 速度 = 增量计数 / 每圈计数 × 周长 / dt --- */
    enc->speed_raw_cm_s = (float)enc->count / ENCODER_PPR
                        * WHEEL_CIRCUMFERENCE_CM / ENC_SAMPLING_TIME_S;

    /* --- 4. 一阶低通，供 PID 与显示共用 --- */
    enc->speed_cm_s = ENC_SPEED_EMA_ALPHA * enc->speed_raw_cm_s
                    + (1.0f - ENC_SPEED_EMA_ALPHA) * enc->speed_cm_s;
}

void Encoder_Driver_Reset(Encoder_t *enc)
{
    if (enc == NULL) { return; }

    __HAL_TIM_SET_COUNTER(enc->htim, 0);
    enc->count          = 0;
    enc->total_count    = 0;
    enc->speed_cm_s     = 0.0f;
    enc->speed_raw_cm_s = 0.0f;
    enc->last_tick      = HAL_GetTick();
}
