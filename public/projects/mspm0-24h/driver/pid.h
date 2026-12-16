// Author: 郝晨凯
/**
 * pid.h —— 通用 PID（位置式 + 增量式），移植自本人 STM32《2026 八字小车》已实测模块
 *
 *   · 目标值存于结构体(pid_set_target)，计算函数只传当前测量值 current。
 *   · 两种形式共结构体：
 *       pid_calculate_positional  —— 位置式（P-响应 / I-准确 / D-稳定），本工程用于"循线补偿"
 *       pid_calculate_incremental —— 增量式（P-稳定 / I-响应 / D-准确），本工程用于"速度环"
 *   · out 为已限幅执行量；p_out/i_out/d_out 保留各分量，便于上位机观察/调参。
 *   · 纯 float(无 FPU 也可，编译器软浮点)；无 malloc，结构体由调用方静态持有。
 *
 *   ⚠ 增量式 Ki/Kd 与采样周期挂钩：本工程控制环固定 5ms(见 scheduler.c，对齐八字小车
 *     PID_TASK_TIME=5ms)，故直接沿用其实测增益 7.0/0.5/0.2 无需换算。
 */
#ifndef __PID_H
#define __PID_H

typedef struct {
    float kp, ki, kd;        /* 比例/积分/微分 */
    float target;            /* 目标值 */
    float current;           /* 当前测量值 */
    float out;               /* 执行量(已限幅) */
    float limit;             /* out 限幅(绝对值) */

    float error;             /* 当前误差 */
    float last_error;        /* 上次误差 */
    float last2_error;       /* 上上次误差(增量式 D 用) */
    float last_out;          /* 预留 */
    float integral;          /* 积分累加(位置式用) */
    float i_sep;             /* 积分分离阈值：|误差|>它则不积分；0=关闭(一直积分) */
    float p_out, i_out, d_out;  /* 三分量 */
} PID_T;

void  pid_init(PID_T *p, float kp, float ki, float kd, float target, float limit);
void  pid_set_target(PID_T *p, float target);
void  pid_set_params(PID_T *p, float kp, float ki, float kd);
void  pid_set_limit (PID_T *p, float limit);
void  pid_set_isep  (PID_T *p, float thresh);              /* 积分分离阈值(误差绝对值,>它则不积分); 0=关 */
void  pid_reset(PID_T *p);
float pid_calculate_positional (PID_T *p, float current);  /* 位置式：循线/角度补偿 */
float pid_calculate_incremental(PID_T *p, float current);  /* 增量式：速度环 */
float pid_constrain(float v, float lo, float hi);          /* 通用限幅 */

#endif /* __PID_H */
