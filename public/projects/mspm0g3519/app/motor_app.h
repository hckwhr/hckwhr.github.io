#ifndef __MOTOR_APP_H
#define __MOTOR_APP_H

#include "bsp/bsp_system.h"
#include "driver/motor_drv8871.h"
#include "driver/encoder_driver.h"

/* ================================================================
 * 速度 PID 参数（增量式，单位: cm/s -> PWM%）
 * 初始值仅供参考，需根据实际电机整定
 * ================================================================ */
#define SPEED_KP        1.05f
#define SPEED_KI        0.10f
#define SPEED_KD        0.90f
#define SPEED_OUT_MAX   100.0f   /* PWM 输出上限 % */
#define SPEED_OUT_MIN  -100.0f   /* PWM 输出下限 % */

/* ================================================================
 * 巡线 PID 参数（位置式，输入: gray_app 偏差[-4,+4]）
 * ================================================================ */
#define LINE_KP         4.0f
#define LINE_KI         0.01f
#define LINE_KD         10.0f
#define LINE_OUT_MAX    50.0f    /* 差速修正最大幅度 % */
#define LINE_OUT_MIN   -50.0f

/* 基础前进速度 (cm/s) */
#define BASIC_SPEED     20.0f

/* ================================================================
 * 全局变量（供外部读取调试）
 * ================================================================ */
extern PID_T pid_speed_left;
extern PID_T pid_speed_right;
extern PID_T pid_line;

extern float g_target_speed;     /* 当前设定基础速度 cm/s */

/* ================================================================
 * API
 * ================================================================ */

/** 初始化电机、编码器、三路 PID，在 main 中调用 */
void motor_app_init(void);

/**
 * 编码器 + 速度 PID 任务，放入调度器 10ms 任务
 * 读编码器 -> 计算 PID -> 写 Motor_SetSpeed
 */
void motor_speed_task(void);

/**
 * 巡线控制任务，放入调度器 20ms 任务
 * 读 g_line_position_error -> 差速 PID -> 更新目标速度
 */
void motor_line_task(void);

/** 设置双轮目标速度 cm/s（正=前进，负=后退） */
void motor_set_target(float speed);

/** 紧急停止（滑行） */
void motor_emergency_stop(void);

#endif /* __MOTOR_APP_H */
