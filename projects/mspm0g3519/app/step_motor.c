#include "step_motor.h"

#include "Emm_V5.h"

/**
 * @brief 将角度限制在允许的机械范围内。
 */
static float Step_Motor_Limit_Angle(float angle)
{
    /* 超限角度钳位到正负MOTOR_MAX_ANGLE。 */
    if (angle > MOTOR_MAX_ANGLE) {
        return MOTOR_MAX_ANGLE;
    }
    if (angle < -MOTOR_MAX_ANGLE) {
        return -MOTOR_MAX_ANGLE;
    }

    return angle;
}

/**
 * @brief 将角度绝对值换算为驱动器位置模式所需脉冲数。
 */
static uint32_t Step_Motor_Angle_To_Pulse(float angle)
{
    const float pulses_per_degree = (float) MOTOR_PULSES_PER_REV / 360.0f;

    /* 方向由调用函数处理，此处只计算脉冲幅值。 */
    if (angle < 0.0f) {
        angle = -angle;
    }

    return (uint32_t) (angle * pulses_per_degree + 0.5f);
}

/**
 * @brief 使能X轴和Y轴，并确保初始化后保持停止。
 */
void Step_Motor_Init(void)
{
    /* 两个独立串口分别发送使能命令。 */
    Emm_V5_En_Control(MOTOR_X_UART, MOTOR_X_ADDR, true, MOTOR_SYNC_FLAG);
    Emm_V5_En_Control(MOTOR_Y_UART, MOTOR_Y_ADDR, true, MOTOR_SYNC_FLAG);

    /* 清除驱动器上电前可能保留的运动状态。 */
    Step_Motor_Stop();
}

/**
 * @brief 使用正负百分比控制双轴速度和方向。
 */
void Step_Motor_Set_Speed(int8_t x_percent, int8_t y_percent)
{
    uint8_t x_dir;
    uint8_t y_dir;
    uint16_t x_speed;
    uint16_t y_speed;

    /* 输入百分比限制在有效范围。 */
    if (x_percent > 100) {
        x_percent = 100;
    } else if (x_percent < -100) {
        x_percent = -100;
    }

    if (y_percent > 100) {
        y_percent = 100;
    } else if (y_percent < -100) {
        y_percent = -100;
    }

    /* 百分比符号转换为协议方向，数值保留为速度幅值。 */
    if (x_percent >= 0) {
        x_dir = 0U;
    } else {
        x_dir = 1U;
        x_percent = (int8_t) -x_percent;
    }

    if (y_percent >= 0) {
        y_dir = 0U;
    } else {
        y_dir = 1U;
        y_percent = (int8_t) -y_percent;
    }

    /* 百分比按照MOTOR_MAX_SPEED换算为速度命令值。 */
    x_speed = (uint16_t) (((uint32_t) x_percent * MOTOR_MAX_SPEED) / 100U);
    y_speed = (uint16_t) (((uint32_t) y_percent * MOTOR_MAX_SPEED) / 100U);

    /* 两个独立串口分别发送速度模式命令。 */
    Emm_V5_Vel_Control(MOTOR_X_UART, MOTOR_X_ADDR, x_dir, x_speed,
                       MOTOR_ACCEL, MOTOR_SYNC_FLAG);
    Emm_V5_Vel_Control(MOTOR_Y_UART, MOTOR_Y_ADDR, y_dir, y_speed,
                       MOTOR_ACCEL, MOTOR_SYNC_FLAG);
}

/**
 * @brief 使用带符号角度控制双轴相对或绝对位置。
 */
void Step_Motor_Set_Position(float x_angle, float y_angle, bool absolute)
{
    uint8_t x_dir;
    uint8_t y_dir;
    uint32_t x_pulse;
    uint32_t y_pulse;

    /* 角度先限幅，避免命令超出设定机械范围。 */
    x_angle = Step_Motor_Limit_Angle(x_angle);
    y_angle = Step_Motor_Limit_Angle(y_angle);

    /* 角度符号转换为方向，角度绝对值转换为脉冲数。 */
    x_dir = (x_angle < 0.0f) ? 1U : 0U;
    y_dir = (y_angle < 0.0f) ? 1U : 0U;
    x_pulse = Step_Motor_Angle_To_Pulse(x_angle);
    y_pulse = Step_Motor_Angle_To_Pulse(y_angle);

    /* 两个独立串口分别发送位置模式命令。 */
    Emm_V5_Pos_Control(MOTOR_X_UART, MOTOR_X_ADDR, x_dir,
                       MOTOR_POSITION_SPEED, MOTOR_ACCEL, x_pulse,
                       absolute, MOTOR_SYNC_FLAG);
    Emm_V5_Pos_Control(MOTOR_Y_UART, MOTOR_Y_ADDR, y_dir,
                       MOTOR_POSITION_SPEED, MOTOR_ACCEL, y_pulse,
                       absolute, MOTOR_SYNC_FLAG);
}

/**
 * @brief 清除双轴当前位置角度、位置误差和脉冲计数。
 */
void Step_Motor_Clear_Position(void)
{
    /* 清零命令不会触发电机运动。 */
    Emm_V5_Reset_CurPos_To_Zero(MOTOR_X_UART, MOTOR_X_ADDR);
    Emm_V5_Reset_CurPos_To_Zero(MOTOR_Y_UART, MOTOR_Y_ADDR);
}

/**
 * @brief 将双轴当前机械位置设置为单圈回零原点。
 */
void Step_Motor_Set_Origin(bool save)
{
    /* save为true时写入驱动器非易失存储。 */
    Emm_V5_Origin_Set_O(MOTOR_X_UART, MOTOR_X_ADDR, save);
    Emm_V5_Origin_Set_O(MOTOR_Y_UART, MOTOR_Y_ADDR, save);
}

/**
 * @brief 触发双轴执行指定的原点回零模式。
 */
void Step_Motor_Home(StepMotor_HomeMode_t mode)
{
    /* 非法模式不发送协议帧。 */
    if (mode > STEP_MOTOR_HOME_ENDSTOP) {
        return;
    }

    /* 两个独立串口按相同模式分别触发回零。 */
    Emm_V5_Origin_Trigger_Return(MOTOR_X_UART, MOTOR_X_ADDR,
                                 (uint8_t) mode, MOTOR_SYNC_FLAG);
    Emm_V5_Origin_Trigger_Return(MOTOR_Y_UART, MOTOR_Y_ADDR,
                                 (uint8_t) mode, MOTOR_SYNC_FLAG);
}

/**
 * @brief 强制中断双轴正在执行的回零动作。
 */
void Step_Motor_Interrupt_Home(void)
{
    /* 中断命令仅在回零过程中有效。 */
    Emm_V5_Origin_Interrupt(MOTOR_X_UART, MOTOR_X_ADDR);
    Emm_V5_Origin_Interrupt(MOTOR_Y_UART, MOTOR_Y_ADDR);
}

/**
 * @brief 设置双轴通讯速度命令采用1RPM或0.1RPM单位。
 */
void Step_Motor_Set_Speed_Scale(bool save, bool enable)
{
    /* save为true时写入驱动器非易失存储。 */
    Emm_V5_Modify_Speed_Scale(MOTOR_X_UART, MOTOR_X_ADDR, save, enable);
    Emm_V5_Modify_Speed_Scale(MOTOR_Y_UART, MOTOR_Y_ADDR, save, enable);
}

/**
 * @brief 立即停止双轴当前运动。
 */
void Step_Motor_Stop(void)
{
    /* 独立串口不使用多机同步标志。 */
    Emm_V5_Stop_Now(MOTOR_X_UART, MOTOR_X_ADDR, MOTOR_SYNC_FLAG);
    Emm_V5_Stop_Now(MOTOR_Y_UART, MOTOR_Y_ADDR, MOTOR_SYNC_FLAG);
}

