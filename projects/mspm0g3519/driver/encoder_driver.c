#include "encoder_driver.h"

/* 左轮编码器运行状态。
 *
 * 由 encoder_config() 初始化，由 encoder_update() 周期更新。
 * 电机速度闭环通过 encoder_left.speed_cm_s 读取左轮当前线速度。
 */
encoder encoder_left;

/* 右轮编码器运行状态。
 *
 * 右轮安装方向或 A/B 相接线可能与左轮相反，因此初始化时 reverse 置 1，
 * 通过软件取反把“车辆前进”统一成左右轮相同的速度符号。
 */
encoder encoder_right;

/* 上一次采样时读取到的 QEI 硬件计数值。
 *
 * 下标约定：
 *   enc_prev[0] -> 左轮 QEI_0；
 *   enc_prev[1] -> 右轮 QEI_1。
 *
 * QEI 计数器本身持续累加/递减，本驱动通过“当前值 - 上次值”得到一个
 * 采样周期内的增量。该数组只在本文件内部使用，避免外部模块直接改动
 * 差分基准。
 */
static uint16_t enc_prev[2];

/* ----------------------------------------------------------------
 * 编码器初始化
 *
 * 调用时机：
 *   在 main 中完成 SYSCFG_DL_init() 之后调用。此时 SysConfig 生成的
 *   QEI 外设、GPIO 复用和计数器配置已经生效，可以安全读取计数器。
 *
 * 初始化内容：
 *   1. 设置左右轮 id。id 既用于选择 QEI 实例，也用于访问 enc_prev[]
 *      和 Data_MotorEncoder[]，因此必须保持 0=左轮、1=右轮。
 *   2. 设置方向修正 reverse。由于左右轮编码器安装方向或 A/B 相接线
 *      可能相反，右轮在这里做软件取反，使小车前进时左右轮速度符号一致。
 *   3. 清零周期计数、累计计数和速度，确保控制层从确定状态开始工作。
 *   4. 读取当前硬件计数值作为第一次差分的基准，防止第一次更新时
 *      出现异常大计数。
 * ---------------------------------------------------------------- */
void encoder_config(void)
{
    encoder_left.id          = 0;
    encoder_left.reverse     = 0;
    encoder_left.count       = 0;
    encoder_left.total_count = 0;
    encoder_left.speed_cm_s  = 0.0f;

    encoder_right.id          = 1;
    encoder_right.reverse     = 1;
    encoder_right.count       = 0;
    encoder_right.total_count = 0;
    encoder_right.speed_cm_s  = 0.0f;

    enc_prev[0] = (uint16_t)DL_Timer_getTimerCount(ENC_LEFT_INST);
    enc_prev[1] = (uint16_t)DL_Timer_getTimerCount(ENC_RIGHT_INST);
}

/* ----------------------------------------------------------------
 * 更新单路编码器数据
 *
 * 调用周期：
 *   默认由 encoder_task() 在 10ms 调度任务中调用一次。若调度周期改变，
 *   必须同步修改 SAMPLE_TIME_S，否则 speed_cm_s 的换算结果会错误。
 *
 * 计数差分：
 *   QEI 硬件计数器是 16 位计数。当前值 cur 与上一次采样值 enc_prev[]
 *   相减后强制转换为 int16_t，可以利用二进制补码自然处理回绕：
 *     - 计数器从 0xFFFF 加到 0x0000 时，差值仍会得到正的小增量；
 *     - 计数器从 0x0000 减到 0xFFFF 时，差值仍会得到负的小增量。
 *   该方法要求单个采样周期内的真实脉冲变化量不要超过 int16_t 范围，
 *   即绝对值应小于 32768。
 *
 * 方向修正：
 *   enc->reverse 为 0 时直接使用硬件差分值；为 1 时对差分值取反。
 *   这样上层速度 PID 不需要关心左右轮安装方向，只需要读取统一后的
 *   count 和 speed_cm_s。
 *
 * 速度换算：
 *   count / ENCODER_PRR      = 当前周期车轮转过的圈数；
 *   再乘 WHEEL_C            = 当前周期行驶距离，单位 cm；
 *   再除 SAMPLE_TIME_S      = 线速度，单位 cm/s。
 *
 * 输出数据：
 *   enc->count、enc->total_count、enc->speed_cm_s 更新给本模块和电机应用层使用；
 *   Data_MotorEncoder[enc->id] 保存当前周期增量，供电机驱动/控制结构体读取。
 * ---------------------------------------------------------------- */
void encoder_update(encoder *enc)
{
    GPTIMER_Regs *inst = (enc->id == 0) ? ENC_LEFT_INST : ENC_RIGHT_INST;

    uint16_t cur  = (uint16_t)DL_Timer_getTimerCount(inst);
    int16_t delta = (int16_t)(cur - enc_prev[enc->id]);
    enc_prev[enc->id] = cur;

    enc->count = enc->reverse ? -delta : delta;
    enc->total_count += enc->count;
    enc->speed_cm_s = (float)enc->count / ENCODER_PRR * WHEEL_C / SAMPLE_TIME_S;
    Data_MotorEncoder[enc->id] = enc->count;
}

/* ----------------------------------------------------------------
 * 编码器调度任务入口
 *
 * 调用位置：
 *   放入 scheduler 的 10ms 周期任务中。
 *
 * 执行流程：
 *   1. 更新左轮编码器，得到左轮 10ms 内的增量计数和速度；
 *   2. 更新右轮编码器，得到右轮 10ms 内的增量计数和速度；
 *   3. 通过 UART 打印左右轮当前数据，便于调试：
 *        count   ：当前周期脉冲增量；
 *        speed   ：由脉冲换算得到的轮速，单位 cm/s。
 *
 * 注意：
 *   串口打印会增加本任务耗时。若后续速度闭环对 10ms 周期抖动敏感，
 *   可在调试完成后关闭 my_printf()，只保留 encoder_update()。
 * ---------------------------------------------------------------- */
void encoder_task(void)
{
    encoder_update(&encoder_left);
    encoder_update(&encoder_right);
//    my_printf(UART_0_INST, "count:%d speed:%.2f | R_count:%d R_speed:%.2f\r\n",
//              encoder_left.count, encoder_left.speed_cm_s,
//              encoder_right.count, encoder_right.speed_cm_s);
}