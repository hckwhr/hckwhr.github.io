// Author: 红尘客
/**
 * motor_app.h —— 编码电机应用层（DRV8871 ×2，米醋二号控制板）
 *
 * ============================ 硬件 ============================
 * 控制板原理图 V3「编码电机」块 + 第 2 页 ENCODER_MOTOR 区，逐行核对：
 *
 *   A 组（DRV8871 U36）  AIN2 = PE9 (TIM1_CH1)   AIN1 = PE11 (TIM1_CH2)
 *        输出 AOUT1/AOUT2 与编码器 M1A/M1B 同走 **8pin 接插件 U39**
 *   B 组（DRV8871 U37）  BIN2 = PE13(TIM1_CH3)   BIN1 = PE14 (TIM1_CH4)
 *        输出 BOUT1/BOUT2 与编码器 M2A/M2B 同走 **8pin 接插件 U38**
 *
 * ★★ 左右配对铁律：同一台电机的**动力线与编码线走同一个接插件**，故配对唯一确定：
 *       **左轮 = A组 PWM(CH1/CH2) + TIM3 编码器(PB4/PB5)**   → U39
 *       **右轮 = B组 PWM(CH3/CH4) + TIM4 编码器(PD12/PD13)** → U38
 *    ⚠ 模板原 motor_app.c 是反的（左给了 CH4/CH3），会把速度环反馈接到**另一个轮**上，
 *      闭环必然发散。本文件已改正。
 *
 * 电源 +12V；DRV8871 限流电阻 R50/R51 = 30kΩ → I_LIM ≈ 0.44A 峰值。
 *
 * ============================ 驱动特性 ============================
 * 采用 XiFeng 的 DRV8871 驱动（移植自 24_h_ok_bno08x），相比朴素双 PWM 的优势：
 *   · **快/慢衰减双模式**，默认 MOTOR_DECAY_FAST（快衰减，响应快、适合频繁启停）
 *   · 快衰减下 PWM 与转速本是**反比**，驱动内部自动做 `实际PWM = 999 - 设定PWM` 反转修正，
 *     用户设多少就是多少，无需自己换算
 *   · **最小 PWM 阈值**克服静摩擦（快衰减 5% / 慢衰减 60%），低速不会"通电不转"
 *   · **状态驱动的 PWM/GPIO 动态切换**：快衰减需要某一相输出恒高，驱动会把该引脚
 *     临时切成 GPIO 推挽输出，且只在状态变化时切，避免每拍重配 GPIO
 *
 * ⚠ 因此 **TIM1 四个通道都必须是 PWM 模式**（模板原 CH3 是 TIM_OCMODE_TIMING，已改）。
 *
 * ============================ 命令空间 ============================
 * 速度为**浮点百分比 -100.0 ~ +100.0**（内部 1000 级精度，正数前进）。
 * ⚠ 与 MSPM0 源工程的 0~999 命令空间不同 → 速度环 PID 增益要按 **÷10** 量级换算后再整定。
 */
#ifndef __MOTOR_APP_H__
#define __MOTOR_APP_H__

#include "MyDefine.h"

/* ===================== 方向标定 —— ⚠ 上车必测 =====================
 * 判据：**车轮离地**，给 +20% → 两轮都应朝**前进**方向转。
 * 某轮转反 → 把对应 REVERSE 值 0/1 对调，重新编译。
 * （初值取自同平台工程 24_h_ok_bno08x 实测：左=1 右=0，GMR 电机 +PWM 原本后退）
 */
#define MOTOR_L_REVERSE   1
#define MOTOR_R_REVERSE   0

/** 命令空间上限（浮点百分比） */
#define MOTOR_CMD_LIMIT   100.0f

void  Motor_Init(void);                     /* 创建左右电机实体并置停 */
void  Motor_SetL(float speed);              /* 左轮 -100.0 ~ +100.0 */
void  Motor_SetR(float speed);              /* 右轮 -100.0 ~ +100.0 */
void  Motor_SetBoth(float left, float right);
void  Motor_StopAll(void);                  /* 两轮制动（AIN1=AIN2=0） */

/** 切换衰减模式：MOTOR_DECAY_FAST(默认) / MOTOR_DECAY_SLOW */
void  Motor_SetDecayBoth(MotorDecayMode_t mode);

float Motor_GetSpeedCmdL(void);             /* 回读当前下发的命令值（诊断用） */
float Motor_GetSpeedCmdR(void);

#endif /* __MOTOR_APP_H__ */
