#include "app/motor_app.h"
#include "app/gray_app.h"    /* g_line_position_error */

/* ================================================================
 * PID 控制器实例
 * ================================================================ */
PID_T pid_speed_left;    /* 左轮速度环（增量式） */
PID_T pid_speed_right;   /* 右轮速度环（增量式） */
PID_T pid_line;          /* 巡线位置环（位置式） */

/* 当前目标速度 cm/s */
float g_target_speed = 0.0f;

/* 速度 PID 输出（内部用，PWM%） */
static float s_out_left  = 0.0f;
static float s_out_right = 0.0f;

/* 巡线 PID 修正量（内部用，PWM%） */
static float s_line_out  = 0.0f;

/* ----------------------------------------------------------------
 * 初始化
 * ---------------------------------------------------------------- */
void motor_app_init(void)
{
    /* 启动 PWM 定时器 */
    Motor_Start();

    /* 初始化编码器 */
    encoder_config();

    /* 左轮速度 PID（增量式） */
    pid_init(&pid_speed_left,
             SPEED_KP, SPEED_KI, SPEED_KD,
             0.0f, SPEED_OUT_MAX);

    /* 右轮速度 PID（增量式） */
    pid_init(&pid_speed_right,
             SPEED_KP, SPEED_KI, SPEED_KD,
             0.0f, SPEED_OUT_MAX);

    /* 巡线 PID（位置式） */
    pid_init(&pid_line,
             LINE_KP, LINE_KI, LINE_KD,
             0.0f, LINE_OUT_MAX);

    /* 默认目标速度 0，停止 */
    g_target_speed = 0.0f;
}

/* ----------------------------------------------------------------
 * 速度环任务（10ms 周期，放入调度器）
 *
 * 流程:
 *   1. encoder_task() 更新 encoder_left/right.speed_cm_s
 *   2. 将目标速度（由巡线修正后）送入两路速度 PID
 *   3. 输出限幅后写 Motor_SetSpeed
 * ---------------------------------------------------------------- */
void motor_speed_task(void)
{
    /* 1. 更新编码器速度 */
    encoder_task();

    /* 2. 速度 PID 计算（增量式） */
    float set_left  = g_target_speed - s_line_out;  /* 巡线差速: 左减 */
    float set_right = g_target_speed + s_line_out;  /* 巡线差速: 右加 */

    pid_set_target(&pid_speed_left,  set_left);
    pid_set_target(&pid_speed_right, set_right);

    s_out_left  += pid_calculate_incremental(&pid_speed_left,  encoder_left.speed_cm_s);
    s_out_right += pid_calculate_incremental(&pid_speed_right, encoder_right.speed_cm_s);

    /* 3. 输出限幅 */
    s_out_left  = pid_constrain(s_out_left,  SPEED_OUT_MIN, SPEED_OUT_MAX);
    s_out_right = pid_constrain(s_out_right, SPEED_OUT_MIN, SPEED_OUT_MAX);

    /* 4. 驱动电机 */
    Motor_SetSpeed(s_out_left, s_out_right);

    /* 调试输出（需要时取消注释） */
    // my_printf(UART_0_INST,
    //     "L:%.1f/%.1f R:%.1f/%.1f\r\n",
    //     set_left, encoder_left.speed_cm_s,
    //     set_right, encoder_right.speed_cm_s);
}

/* ----------------------------------------------------------------
 * 巡线任务（20ms 周期，放入调度器）
 *
 * 读取 gray_app 的 g_line_position_error（范围 -4 ~ +4）
 * 通过位置式 PID 转换为差速修正量，交给 motor_speed_task 使用
 * ---------------------------------------------------------------- */
void motor_line_task(void)
{
    if (g_target_speed == 0.0f) {
        s_line_out = 0.0f;
        pid_reset(&pid_line);
        return;
    }

    s_line_out = pid_calculate_positional(&pid_line, g_line_position_error);
    s_line_out = pid_constrain(s_line_out, LINE_OUT_MIN, LINE_OUT_MAX);

    /* 调试输出（需要时取消注释） */
    // my_printf(UART_0_INST, "err:%.2f line_out:%.1f\r\n",
    //           g_line_position_error, s_line_out);
}

/* ----------------------------------------------------------------
 * 设置双轮目标速度
 * ---------------------------------------------------------------- */
void motor_set_target(float speed)
{
    g_target_speed = speed;

    /* 速度改变时重置积分，防止积分饱和 */
    pid_reset(&pid_speed_left);
    pid_reset(&pid_speed_right);
    s_out_left  = 0.0f;
    s_out_right = 0.0f;
}

/* ----------------------------------------------------------------
 * 紧急停止
 * ---------------------------------------------------------------- */
void motor_emergency_stop(void)
{
    g_target_speed = 0.0f;
    s_line_out     = 0.0f;
    s_out_left     = 0.0f;
    s_out_right    = 0.0f;
    Motor_Stop();
    pid_reset(&pid_speed_left);
    pid_reset(&pid_speed_right);
    pid_reset(&pid_line);
}
