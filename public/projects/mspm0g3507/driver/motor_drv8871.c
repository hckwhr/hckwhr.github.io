#include "motor_drv8871.h"

/*
 * DRV8871DDA 电机驱动实现
 *
 * 两路 PWM 定时器类型不同，必须使用对应 API:
 *   左轮 TIMA1/M2  -> DL_TimerA_setCaptureCompareValue()
 *   右轮 TIMG7/M1  -> DL_TimerG_setCaptureCompareValue()
 */

/* 编码器计数缓冲 */
int32_t Data_MotorEncoder[2] = {0, 0};

/* 左电机对象 */
MOTOR_Def_t Motor_Left = {
    .Motor_Dirc         = DIRC_STOP,
    .reverse            = 1,
    .Motor_Encoder_Addr = &Data_MotorEncoder[0],
};

/* 右电机对象 */
MOTOR_Def_t Motor_Right = {
    .Motor_Dirc         = DIRC_STOP,
    .reverse            = 0,
    .Motor_Encoder_Addr = &Data_MotorEncoder[1],
};

/* 设置双路 CC 值，引脚/通道映射见 motor_drv8871.h */
static void DRV8871_SetCC(MOTOR_Def_t *Motor, uint32_t in1_val, uint32_t in2_val)
{
    if (Motor == &Motor_Left) {
        MOTOR_LEFT_SET_CC(MOTOR_LEFT_IN1_CC_IDX,  in1_val);
        MOTOR_LEFT_SET_CC(MOTOR_LEFT_IN2_CC_IDX,  in2_val);
    } else {
        MOTOR_RIGHT_SET_CC(MOTOR_RIGHT_IN1_CC_IDX, in1_val);
        MOTOR_RIGHT_SET_CC(MOTOR_RIGHT_IN2_CC_IDX, in2_val);
    }
}

void Motor_Start(void)
{
    MOTOR_LEFT_START();
    MOTOR_RIGHT_START();
    Motor_Stop();
}

/* ----------------------------------------------------------------
 * 设置占空比 (-100.0 ~ +100.0)
 *
 * DRV8871 快衰减控制:
 *   正转: IN1=PWM duty, IN2=0
 *   反转: IN1=0,        IN2=PWM duty
 *   停止: IN1=0,        IN2=0  (滑行/高阻)
 * ---------------------------------------------------------------- */
bool Motor_SetDuty(MOTOR_Def_t *Motor, float value)
{
    if (Motor == NULL) return false;

    if (value >  100.0f) value =  100.0f;
    if (value < -100.0f) value = -100.0f;
    if (Motor->reverse)  value = -value;

    if (value == 0.0f) {
        Motor->Motor_Dirc = DIRC_STOP;
        DRV8871_SetCC(Motor, 0, 0);   /* 滑行: IN1=Lo IN2=Lo */
        return true;
    }

    /* 从定时器读取实际 Period，避免硬编码 */
    GPTIMER_Regs *timx = (Motor == &Motor_Left)
                         ? (GPTIMER_Regs *)MOTOR_PWM_LEFT_INST
                         : (GPTIMER_Regs *)MOTOR_PWM_RIGHT_INST;
    uint32_t period = DL_Timer_getLoadValue(timx);
    uint32_t duty   = (uint32_t)((fabs(value) / 100.0f) * (float)period + 0.5f);
    if (duty > period) duty = period;

    if (value > 0.0f) {
        Motor->Motor_Dirc = DIRC_FOWARD;
        DRV8871_SetCC(Motor, duty, 0);     /* 正转: IN1=PWM IN2=0 */
    } else {
        Motor->Motor_Dirc = DIRC_BACKWARD;
        DRV8871_SetCC(Motor, 0, duty);     /* 反转: IN1=0 IN2=PWM */
    }

    return true;
}

/* ----------------------------------------------------------------
 * 读取编码器速度 
 * ---------------------------------------------------------------- */
bool Motor_GetSpeed(MOTOR_Def_t *Motor, uint16_t time)
{
    if (Motor == NULL) return false;

    float interval_time  = time / 1000.0f;
    float encoder_value  = (float)(*Motor->Motor_Encoder_Addr);
    *Motor->Motor_Encoder_Addr = 0;

    float speed = encoder_value / interval_time;
    if (Motor->Motor_Dirc == DIRC_BACKWARD) speed = -speed;

    return true;
}

/* ----------------------------------------------------------------
 * 双路停止 (滑行)
 * ---------------------------------------------------------------- */
void Motor_Stop(void)
{
    Motor_SetDuty(&Motor_Left,  0.0f);
    Motor_SetDuty(&Motor_Right, 0.0f);
}

/* ----------------------------------------------------------------
 * 同时设置左右速度
 * ---------------------------------------------------------------- */
void Motor_SetSpeed(float left_speed, float right_speed)
{
    Motor_SetDuty(&Motor_Left,  left_speed);
    Motor_SetDuty(&Motor_Right, right_speed);
}


