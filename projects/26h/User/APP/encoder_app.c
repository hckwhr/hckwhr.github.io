// Author: 郝晨凯
/**
 * encoder_app.c —— 编码器应用层实现
 * 跨模块状态一律走 getter，不 extern 变量（嵌入式 C 规范）。
 */
#include "encoder_app.h"

static Encoder_t s_enc_l;    /* 左轮：TIM3 */
static Encoder_t s_enc_r;    /* 右轮：TIM4 */

void Encoder_Init(void)
{
    Encoder_Driver_Init(&s_enc_l, &htim3, ENC_L_REVERSE);
    Encoder_Driver_Init(&s_enc_r, &htim4, ENC_R_REVERSE);

    my_printf("[ENC] TIM3(L:PB4/PB5) TIM4(R:PD12/PD13) 4x  PPR=%d  wheel=%d.%dcm\r\n",
              (int)ENCODER_PPR,
              (int)WHEEL_DIAMETER_CM,
              (int)((WHEEL_DIAMETER_CM - (int)WHEEL_DIAMETER_CM) * 10));
}

void Encoder_Task(void)
{
    Encoder_Driver_Update(&s_enc_l);
    Encoder_Driver_Update(&s_enc_r);
}

void Encoder_ResetAll(void)
{
    Encoder_Driver_Reset(&s_enc_l);
    Encoder_Driver_Reset(&s_enc_r);
}

float   Encoder_GetSpeedL(void)     { return s_enc_l.speed_cm_s;     }
float   Encoder_GetSpeedR(void)     { return s_enc_r.speed_cm_s;     }
float   Encoder_GetSpeedRawL(void)  { return s_enc_l.speed_raw_cm_s; }
float   Encoder_GetSpeedRawR(void)  { return s_enc_r.speed_raw_cm_s; }
int32_t Encoder_GetTotalL(void)     { return s_enc_l.total_count;    }
int32_t Encoder_GetTotalR(void)     { return s_enc_r.total_count;    }

float Encoder_GetDistanceCmL(void)
{
    return (float)s_enc_l.total_count / ENCODER_PPR * WHEEL_CIRCUMFERENCE_CM;
}

float Encoder_GetDistanceCmR(void)
{
    return (float)s_enc_r.total_count / ENCODER_PPR * WHEEL_CIRCUMFERENCE_CM;
}
