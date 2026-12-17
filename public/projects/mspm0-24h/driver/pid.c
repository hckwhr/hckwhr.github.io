// Author: 红尘客
/**
 * pid.c —— 通用 PID 实现（见 pid.h）
 * 公式逐字移植自 STM32《2026 八字小车》已实测模块，行为完全一致，仅整理注释。
 */
#include "driver/pid.h"

static void pid_out_limit(PID_T *p)
{
    if (p->out >  p->limit) p->out =  p->limit;
    else if (p->out < -p->limit) p->out = -p->limit;
}

void pid_init(PID_T *p, float kp, float ki, float kd, float target, float limit)
{
    p->kp = kp; p->ki = ki; p->kd = kd;
    p->target = target;
    p->limit  = limit;
    p->i_sep  = 0.0f;        /* 默认关闭积分分离(行为与原来一致); 需要时用 pid_set_isep 打开 */
    pid_reset(p);
}

void pid_set_target(PID_T *p, float target) { p->target = target; }
void pid_set_params(PID_T *p, float kp, float ki, float kd) { p->kp = kp; p->ki = ki; p->kd = kd; }
void pid_set_limit (PID_T *p, float limit)  { p->limit = limit; }
void pid_set_isep  (PID_T *p, float thresh) { p->i_sep = thresh; }

void pid_reset(PID_T *p)
{
    p->integral    = 0.0f;
    p->last_error  = 0.0f;
    p->last2_error = 0.0f;
    p->out   = 0.0f;
    p->p_out = 0.0f;
    p->i_out = 0.0f;
    p->d_out = 0.0f;
}

/* 位置式：out = Kp·e + Ki·∑e + Kd·(e − e') */
float pid_calculate_positional(PID_T *p, float current)
{
    p->current  = current;
    p->error    = p->target - p->current;

    /* 积分分离：|误差|>i_sep 时冻结积分(不累加、不输出),只留 PD；进阈值带内才积分。i_sep=0 关闭。*/
    if (p->i_sep <= 0.0f || (p->error <= p->i_sep && p->error >= -p->i_sep)) {
        p->integral += p->error;
        p->i_out = p->ki * p->integral;
    } else {
        p->i_out = 0.0f;
    }

    p->p_out = p->kp * p->error;
    p->d_out = p->kd * (p->error - p->last_error);
    p->out   = p->p_out + p->i_out + p->d_out;

    p->last_error = p->error;
    pid_out_limit(p);
    return p->out;
}

/* 增量式：out += Kp·(e−e') + Ki·e + Kd·(e − 2e' + e'') */
float pid_calculate_incremental(PID_T *p, float current)
{
    p->current = current;
    p->error   = p->target - p->current;

    p->p_out = p->kp * (p->error - p->last_error);
    /* 积分分离：|误差|>i_sep 时本拍不加积分项(避免启动大误差窜/积分饱和)；进阈值带才加。i_sep=0 关闭。*/
    if (p->i_sep > 0.0f && (p->error > p->i_sep || p->error < -p->i_sep))
        p->i_out = 0.0f;
    else
        p->i_out = p->ki * p->error;
    p->d_out = p->kd * (p->error - 2.0f * p->last_error + p->last2_error);
    p->out  += p->p_out + p->i_out + p->d_out;

    p->last2_error = p->last_error;
    p->last_error  = p->error;
    pid_out_limit(p);
    return p->out;
}

float pid_constrain(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}
