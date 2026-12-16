#ifndef MOTOR_DRV8871_H
#define MOTOR_DRV8871_H

#include "bsp/bsp_system.h"
/*
 * DRV8871DDA 双路 H 桥电机驱动
 *
 * 与 ti_template/TB6612 关键差异:
 *   TB6612 : 方向靠独立 GPIO(IN1/IN2) + 单路 PWM 控速
 *   DRV8871: IN1/IN2 直接接 PWM，方向由哪路 PWM 有信号决定
 *            因此不需要单独的方向 GPIO，两路均为 PWM 通道
 *
 * 硬件接线:
 *   左轮  BIN1 -> PB3   TIMA1_C1  (CC1 通道，M2)
 *   左轮  BIN2 -> PB2   TIMA1_C0  (CC0 通道，M2)
 *   右轮  AIN1 -> PB16  TIMG7_C1  (CC1 通道，M1)
 *   右轮  AIN2 -> PB15  TIMG7_C0  (CC0 通道，M1)
 *
 * DRV8871 快衰减(Fast Decay)控制逻辑:
 *   正转  IN1=PWM  IN2=0          → C1=duty  C0=0
 *   反转  IN1=0    IN2=PWM        → C1=0     C0=duty
 *   刹车  IN1=Hi   IN2=Hi         → C1=PERIOD C0=PERIOD
 *   滑行  IN1=Lo   IN2=Lo         → C1=0     C0=0
 *
 * SysConfig 中 PWM 实例命名:
 *   左轮 PWM -> Name: MOTOR_PWM_LEFT   -> 生成宏 MOTOR_PWM_LEFT_INST
 *   右轮 PWM -> Name: MOTOR_PWM_RIGHT  -> 生成宏 MOTOR_PWM_RIGHT_INST
 */

/* ----------------------------------------------------------------
 * PWM 定时器引脚 / 通道宏 — 修改硬件接线时只需改这里
 *
 * 左轮 TIMA1  (TimerA 类型，M2/B 通道)
 *   BIN1  PB3   TIMA1_C1
 *   BIN2  PB2   TIMA1_C0
 * 右轮 TIMG7  (TimerG 类型，M1/A 通道)
 *   AIN1  PB16  TIMG7_C1
 *   AIN2  PB15  TIMG7_C0
 * ---------------------------------------------------------------- */

/* 左轮 CC 通道索引 */
#define MOTOR_LEFT_IN1_CC_IDX   DL_TIMER_CC_1_INDEX   /* BIN1 -> C1 */
#define MOTOR_LEFT_IN2_CC_IDX   DL_TIMER_CC_0_INDEX   /* BIN2 -> C0 */

/* 右轮 CC 通道索引 */
#define MOTOR_RIGHT_IN1_CC_IDX  DL_TIMER_CC_1_INDEX   /* AIN1 -> C1 */
#define MOTOR_RIGHT_IN2_CC_IDX  DL_TIMER_CC_0_INDEX   /* AIN2 -> C0 */

/* 定时器启停封装 — 切换定时器类型时只改这两行 */
#define MOTOR_LEFT_START()   DL_TimerA_startCounter(MOTOR_PWM_LEFT_INST)
#define MOTOR_RIGHT_START()  DL_TimerG_startCounter(MOTOR_PWM_RIGHT_INST)

/* CC 值写入封装 — 左轮 TimerA / 右轮 TimerG */
#define MOTOR_LEFT_SET_CC(ch, val)  \
    DL_TimerA_setCaptureCompareValue(MOTOR_PWM_LEFT_INST,  (val), (ch))
#define MOTOR_RIGHT_SET_CC(ch, val) \
    DL_TimerG_setCaptureCompareValue(MOTOR_PWM_RIGHT_INST, (val), (ch))

/* PWM 周期值，与 SysConfig -> PWM -> Period Count 保持一致 */
#define MOTOR_PWM_PERIOD    (1000U)

/* 方向枚举 (与 ti_template 完全一致) */
typedef enum {
    DIRC_STOP     = 0,
    DIRC_FOWARD   = 1,
    DIRC_BACKWARD = 2
} Motor_DIRC_Def_t;

/*
 * 电机控制结构体
 * 说明: DRV8871 不需要 Motor_IN1_PIN / Motor_IN2_PIN (GPIO方向引脚)
 *       也不需要 Motor_PWM_TIMX / Motor_PWM_CH 字段
 *       因为左右轮使用不同类型定时器(TIMG vs TIMA)，
 *       通过 if(Motor == &Motor_Left) 分支直接调用对应 API
 */
typedef struct {
    Motor_DIRC_Def_t  Motor_Dirc;           /* 当前方向 */
    uint8_t           reverse;              /* 方向反转: 0=正常 1=反转 */
    int32_t          *Motor_Encoder_Addr;   /* 编码器计数地址 */
} MOTOR_Def_t;

/* 全局电机对象 */
extern MOTOR_Def_t Motor_Left;
extern MOTOR_Def_t Motor_Right;

/* 编码器原始计数缓冲 (由 encoder_update 写入) */
extern int32_t Data_MotorEncoder[2];



/** 启动 PWM 定时器，初始化为停止状态 */
void Motor_Start(void);

/**
 * 设置电机占空比
 * @param Motor  &Motor_Left 或 &Motor_Right
 * @param value  -100.0 ~ +100.0，正值=正转，负值=反转，0=滑行停止
 * @return true 成功
 */
bool Motor_SetDuty(MOTOR_Def_t *Motor, float value);

/**
 * 读取编码器速度（读后清零 Encoder_Addr）
 * @param Motor  目标电机
 * @param time   采样时间 ms
 */
bool Motor_GetSpeed(MOTOR_Def_t *Motor, uint16_t time);

/** 双路滑行停止 */
void Motor_Stop(void);

/**
 * 同时设置左右速度 (最常用接口)
 * @param left_speed   -100.0 ~ +100.0
 * @param right_speed  -100.0 ~ +100.0
 */
void Motor_SetSpeed(float left_speed, float right_speed);

#endif /* MOTOR_DRV8871_H */


