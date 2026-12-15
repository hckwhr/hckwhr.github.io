// Author: 郝晨凯
/**
 * encoder_app.h —— 编码器应用层（左右轮实例 + 5ms 采样任务 + 只读 getter）
 *
 * 左轮 = TIM3（PB4=M1A / PB5=M1B，接插件 U39，配 A 组 PWM）
 * 右轮 = TIM4（PD12=M2B / PD13=M2A，接插件 U38，配 B 组 PWM）
 */
#ifndef __ENCODER_APP_H
#define __ENCODER_APP_H

#include "MyDefine.h"

/* ===================== 方向标定 —— ⚠ 上车必测 =====================
 * 判据：**手推小车前进**，两轮 speed 都应为**正**。
 * 某轮为负 → 把对应的 REVERSE 值 0/1 对调，重新编译。
 * （初值取自同平台工程 24_h_ok_bno08x：左=1 右=1）
 */
#define ENC_L_REVERSE   1
#define ENC_R_REVERSE   1

void  Encoder_Init(void);          /* 初始化左右编码器（启动 TIM3/TIM4 编码器模式） */
void  Encoder_Task(void);          /* 5ms 周期任务：采样并算 cm/s（唯一的读-清零处） */
void  Encoder_ResetAll(void);      /* 清零两轮里程与速度 */

float Encoder_GetSpeedL(void);     /* 左轮速度 cm/s（EMA 滤波后，前进为正） */
float Encoder_GetSpeedR(void);     /* 右轮速度 cm/s */
float Encoder_GetSpeedRawL(void);  /* 左轮速度 cm/s（未滤波，调参用） */
float Encoder_GetSpeedRawR(void);  /* 右轮速度 cm/s（未滤波） */
int32_t Encoder_GetTotalL(void);   /* 左轮累计计数（里程） */
int32_t Encoder_GetTotalR(void);   /* 右轮累计计数 */
float Encoder_GetDistanceCmL(void);/* 左轮累计行程 cm */
float Encoder_GetDistanceCmR(void);/* 右轮累计行程 cm */

#endif /* __ENCODER_APP_H */
