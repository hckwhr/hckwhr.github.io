#include "pid_app.h"

extern encoder encoder_left;
extern encoder encoder_right;

int basic_speed = 40; // 基础速度

/*
 * 三环关系：
 * 速度环直接输出电机 PWM；角度环和循迹环只计算左右速度修正量。
 * 两个外环都会写入左右速度环目标，若同时调用，后执行的外环会覆盖前一个目标。
 */

/* PID 控制器实例 */
PID_T pid_speed_left;  // 左轮速度环
PID_T pid_speed_right; // 右轮速度环

PID_T pid_line;        // 循迹环

PID_T pid_angle;       // 角度环

/* PID 参数定义 */
PidParams_t pid_params_left = {
    .kp = 6.5f,
    .ki = 0.12f,
    .kd = 0.0f,
    .out_min = -999.0f,
    .out_max = 999.0f,
};

PidParams_t pid_params_right = {
    .kp = 6.5f,
    .ki = 0.15f,
    .kd = 0.0f,
    .out_min = -999.0f,
    .out_max = 999.0f,
};

PidParams_t pid_params_line = {
    .kp = 10.0f,
    .ki = 0.0f,
    .kd = 160.0f,
    .out_min = -999.0f,
    .out_max = 999.0f,
};

PidParams_t pid_params_angle = {
    .kp = 1.0f,
    .ki = 0.00001f,
    .kd = 4.0f,
    .out_min = -999.0f,
    .out_max = 999.0f,
};

/**
 * @brief 初始化左右速度环、循迹环和角度环。
 *
 * 速度环初始目标为 basic_speed，所以上电后在外环首次改写目标前会产生前进输出。
 * 循迹环和角度环目标均为 0，分别表示居中和保持上电航向。
 */
void PID_Init(void)
{
    /* 左右速度环：输入为编码器线速度，输出为电机 PWM 占空比。 */
    pid_init(&pid_speed_left,
             pid_params_left.kp, pid_params_left.ki, pid_params_left.kd,
             0.0f, pid_params_left.out_max);

    pid_init(&pid_speed_right,
             pid_params_right.kp, pid_params_right.ki, pid_params_right.kd,
             0.0f, pid_params_right.out_max);

    /* 循迹外环：输入为灰度偏差，输出为左右轮速度差。 */
    pid_init(&pid_line,
             pid_params_line.kp, pid_params_line.ki, pid_params_line.kd,
             0.0f, pid_params_line.out_max);

    /* 角度外环：输入为 Yaw，输出为左右轮速度差。 */
    pid_init(&pid_angle,
             pid_params_angle.kp, pid_params_angle.ki, pid_params_angle.kd,
             0.0f, pid_params_angle.out_max);

    /* 初始阶段保持基础前进速度；后续可能被外环重新设置。 */
    pid_set_target(&pid_speed_left, 0);
    pid_set_target(&pid_speed_right, 0);
    pid_set_target(&pid_line, 0);
    pid_set_target(&pid_angle, 0);
}

/**
 * @brief 根据灰度偏差计算循迹速度修正量。
 *
 * 左右目标速度围绕 basic_speed 对称变化，用于边前进边向黑线方向修正。
 * 当前 PID_Task 未调用本函数，Gray_Task 仅更新 g_line_position_error。
 */
void Line_PID_control(void) // 循迹环控制
{
    int line_pid_output = 0;

    /* 目标偏差为 0；偏差正负决定左右轮速度差方向。 */
    // 使用位置式 PID 利用循迹环计算输出
    line_pid_output = pid_calculate_positional(&pid_line, g_line_position_error);

    // 输出限幅
    line_pid_output = pid_constrain(
        line_pid_output, pid_params_line.out_min, pid_params_line.out_max);

    /* 在基础前进速度上叠加循迹修正，形成左右轮差速目标。 */
    pid_set_target(&pid_speed_left, basic_speed - line_pid_output);
    pid_set_target(&pid_speed_right, basic_speed + line_pid_output);
}

/**
 * @brief 根据新到达的 Yaw 数据计算角度速度修正量。
 *
 * 每个 50 Hz 角度帧只计算一次。当前目标速度以 0 为基础，适用于固定方向运动：
 * 角度误差接近 0 时，左右速度目标都会接近 0。
 */
void Angle_PID_control(void) // 角度环控制
{
    float angle_error;
    float angle_pid_output = 0.0f;

    /* 没有新角度帧时保留上次速度目标，避免 10 ms 调度重复积分同一帧数据。 */
    if (Yaw_Update == 0) return;
    Yaw_Update = 0;  /* 本帧已被消费，下一个 50 Hz 新帧到达前不再计算角度环。 */

    // 将 0~360 度角度误差转换到 -180~180 度，保证走最短方向
    angle_error = pid_angle.target - Yaw;
    if (angle_error > 180.0f) {
        angle_error -= 360.0f;
    }
    else if (angle_error < -180.0f) {
        angle_error += 360.0f;
    }

    /* 将等效当前角度送入通用 PID，使内部 target - current 恰好等于最短角差。 */
    angle_pid_output = pid_calculate_positional(&pid_angle, pid_angle.target - angle_error);

    // 输出限幅，单位为速度修正量 cm/s
    angle_pid_output = pid_constrain(angle_pid_output, pid_params_angle.out_min, pid_params_angle.out_max);

    /*
     * 零基础速度差速：适用于原地转向。
     * angle_pid_output 接近 0 时，两个速度目标都会变为 0，电机停止。
     * 直行航向保持应以 basic_speed 为基础速度，再叠加正负角度修正。
     */
    pid_set_target(&pid_speed_left, 0 - angle_pid_output);
    pid_set_target(&pid_speed_right, 0 + angle_pid_output);
}

/**
 * @brief 10 ms 周期 PID 总任务。
 *
 * 执行顺序为角度外环、左右速度内环、电机 PWM 输出。
 * 当前任务未调用 Line_PID_control，因此循迹环不会参与电机控制。
 */
void PID_Task(void)
{
    float output_left = 0.0f;
    float output_right = 0.0f;

    /* 新 Yaw 帧到达时，角度环先更新左右速度目标。 */
    Angle_PID_control();

    /* 编码器任务已在本周期先执行，speed_cm_s 为最新 10 ms 速度测量值。 */
    // 使用位置式 PID 计算左右轮速度环输出
    output_left = pid_calculate_positional(&pid_speed_left, encoder_left.speed_cm_s);
    output_right = pid_calculate_positional(&pid_speed_right, encoder_right.speed_cm_s);

    // 输出限幅
    output_left = pid_constrain(
        output_left, pid_params_left.out_min, pid_params_left.out_max);
    output_right = pid_constrain(
        output_right, pid_params_right.out_min, pid_params_right.out_max);

    /* Motor_SetDuty 内部还会将最终 PWM 占空比限制在 -100%~100%。 */
//    Motor_SetDuty(&Motor_Left, output_left);
//    Motor_SetDuty(&Motor_Right, output_right);

//    my_printf(UART_0_INST,
//              "{left}%.2f,%.2f,%d,%d\r\n",
//              encoder_left.speed_cm_s,
//              encoder_right.speed_cm_s,
//              40, 80);
}