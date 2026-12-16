#include "driver/jy901s_drive.h"

#include <stddef.h>

#define JY901S_ANGLE_SCALE               (180.0f / 32768.0f)

static jy901s_write_byte_func_t jy901s_write_byte = NULL;
static jy901s_data_t jy901s_data;
static uint8_t jy901s_rx_frame[JY901S_FRAME_LEN];
static uint8_t jy901s_rx_index = 0;

/**
 * @brief 从小端字节组合出有符号 16 位数据。
 *
 * WIT/JY901S 数据帧中的 16 位寄存器都是低字节在前、高字节在后。
 * 角度、角速度、加速度等原始量都是有符号数，所以这里返回 int16_t。
 */
static int16_t jy901s_make_int16(uint8_t low, uint8_t high)
{
    return (int16_t) ((uint16_t) low | ((uint16_t) high << 8));
}

/**
 * @brief 从小端字节组合出无符号 16 位数据。
 *
 * 该函数用于版本号、毫秒计数等不需要符号扩展的原始寄存器值。
 */
static uint16_t jy901s_make_uint16(uint8_t low, uint8_t high)
{
    return (uint16_t) low | ((uint16_t) high << 8);
}

/**
 * @brief 校验 11 字节 JY901S 数据帧的和校验。
 *
 * 校验值为第 0 到第 9 字节累加后的低 8 位，第 10 字节必须与该值相等，
 * 该帧才会被后续解码流程接受。
 */
static uint8_t jy901s_check_sum(const uint8_t *frame)
{
    uint8_t sum = 0;

    for (uint8_t i = 0; i < (JY901S_FRAME_LEN - 1U); i++) {
        sum = (uint8_t) (sum + frame[i]);
    }

    return (sum == frame[JY901S_FRAME_LEN - 1U]);
}

/**
 * @brief 从 JY901S 数据帧中解码三轴有符号原始量。
 *
 * 加速度、角速度、磁场帧都把 X/Y/Z 放在第 2 到第 7 字节，
 * 每个轴都是小端格式的 int16_t。
 */
static void jy901s_decode_axis(jy901s_axis_raw_t *axis, const uint8_t *frame)
{
    axis->x = jy901s_make_int16(frame[2], frame[3]);
    axis->y = jy901s_make_int16(frame[4], frame[5]);
    axis->z = jy901s_make_int16(frame[6], frame[7]);
}

/**
 * @brief 将一个校验通过的 JY901S 二进制帧解码到驱动缓存。
 *
 * 该函数只更新当前帧类型对应的数据字段，并置位对应 update_flags。
 * 角度帧使用 WIT 官方换算关系：角度 = raw * 180 / 32768。
 */
static void jy901s_decode_frame(const uint8_t *frame)
{
    int16_t raw_roll;
    int16_t raw_pitch;
    int16_t raw_yaw;

    switch (frame[1]) {
    case JY901S_FRAME_TIME:
        jy901s_data.time.year = frame[2];
        jy901s_data.time.month = frame[3];
        jy901s_data.time.day = frame[4];
        jy901s_data.time.hour = frame[5];
        jy901s_data.time.minute = frame[6];
        jy901s_data.time.second = frame[7];
        jy901s_data.time.ms = jy901s_make_uint16(frame[8], frame[9]);
        jy901s_data.update_flags |= JY901S_UPDATE_TIME;
        break;

    case JY901S_FRAME_ACC:
        jy901s_decode_axis(&jy901s_data.acc_raw, frame);
        jy901s_data.temperature_raw = jy901s_make_int16(frame[8], frame[9]);
        jy901s_data.update_flags |= JY901S_UPDATE_ACC;
        break;

    case JY901S_FRAME_GYRO:
        jy901s_decode_axis(&jy901s_data.gyro_raw, frame);
        jy901s_data.temperature_raw = jy901s_make_int16(frame[8], frame[9]);
        jy901s_data.update_flags |= JY901S_UPDATE_GYRO;
        break;

    case JY901S_FRAME_ANGLE:
        raw_roll = jy901s_make_int16(frame[2], frame[3]);
        raw_pitch = jy901s_make_int16(frame[4], frame[5]);
        raw_yaw = jy901s_make_int16(frame[6], frame[7]);

        jy901s_data.angle.roll = (float) raw_roll * JY901S_ANGLE_SCALE;
        jy901s_data.angle.pitch = (float) raw_pitch * JY901S_ANGLE_SCALE;
        jy901s_data.angle.yaw = (float) raw_yaw * JY901S_ANGLE_SCALE;
        jy901s_data.version = jy901s_make_uint16(frame[8], frame[9]);
        jy901s_data.update_flags |= JY901S_UPDATE_ANGLE;
        break;

    case JY901S_FRAME_MAG:
        jy901s_decode_axis(&jy901s_data.mag_raw, frame);
        jy901s_data.temperature_raw = jy901s_make_int16(frame[8], frame[9]);
        jy901s_data.update_flags |= JY901S_UPDATE_MAG;
        break;

    default:
        break;
    }
}

/**
 * @brief 通过已配置的写字节回调发送一段二进制命令。
 *
 * 寄存器命令按字节发送。未安装 UART 写回调、缓冲区为空或长度为 0 时返回 false。
 */
static bool jy901s_send_bytes(const uint8_t *buffer, uint8_t length)
{
    if (jy901s_write_byte == NULL || buffer == NULL || length == 0U) {
        return false;
    }

    for (uint8_t i = 0; i < length; i++) {
        jy901s_write_byte(buffer[i]);
    }

    return true;
}

/**
 * @brief 初始化 JY901S 协议解析器和命令写字节回调。
 *
 * 应用层传入实际的串口写字节函数，底层驱动因此不绑定具体 UART 外设。
 */
void jy901s_init(jy901s_write_byte_func_t write_byte)
{
    jy901s_write_byte = write_byte;
    jy901s_reset_parser();
}

/**
 * @brief 替换命令写字节回调，但不清空已解码数据。
 *
 * 当串口传输层需要重配置，但仍想保留最新传感器数据时可以调用该函数。
 */
void jy901s_set_write_byte_func(jy901s_write_byte_func_t write_byte)
{
    jy901s_write_byte = write_byte;
}

/**
 * @brief 重置 JY901S 帧解析状态和帧统计计数。
 *
 * 该函数会清除 update_flags、frame_ok、frame_error 和当前帧接收下标，
 * 但不会释放任何静态存储空间。
 */
void jy901s_reset_parser(void)
{
    jy901s_rx_index = 0;
    jy901s_data.update_flags = 0;
    jy901s_data.frame_ok = 0;
    jy901s_data.frame_error = 0;
}

/**
 * @brief 向 JY901S 帧解析器输入 1 个串口接收字节。
 *
 * 解析器会先寻找 0x55 帧头，然后收满 11 字节、校验和、解码支持的帧类型。
 * 如果校验失败，会增加错误计数，并尝试从下一个帧头重新同步。
 */
void jy901s_input_byte(uint8_t byte)
{
    if (jy901s_rx_index == 0U) {
        if (byte != JY901S_FRAME_HEAD) {
            return;
        }

        jy901s_rx_frame[jy901s_rx_index++] = byte;
        return;
    }

    if (jy901s_rx_index == 1U && byte == JY901S_FRAME_HEAD) {
        jy901s_rx_frame[0] = byte;
        return;
    }

    jy901s_rx_frame[jy901s_rx_index++] = byte;

    if (jy901s_rx_index < JY901S_FRAME_LEN) {
        return;
    }

    if (jy901s_check_sum(jy901s_rx_frame) != 0U) {
        jy901s_decode_frame(jy901s_rx_frame);
        jy901s_data.frame_ok++;
        jy901s_rx_index = 0;
    }
    else {
        jy901s_data.frame_error++;
        if (byte == JY901S_FRAME_HEAD) {
            jy901s_rx_frame[0] = byte;
            jy901s_rx_index = 1;
        }
        else {
            jy901s_rx_index = 0;
        }
    }
}

/**
 * @brief 向 JY901S 帧解析器输入一段接收缓冲区。
 *
 * 这是对 jy901s_input_byte() 的批量封装，适合 DMA、RingBuffer、Mock 或主机测试路径。
 */
void jy901s_input_buffer(const uint8_t *buffer, uint16_t length)
{
    if (buffer == NULL || length == 0U) {
        return;
    }

    for (uint16_t i = 0; i < length; i++) {
        jy901s_input_byte(buffer[i]);
    }
}

/**
 * @brief 读取并消费最新解码出的 Roll/Pitch/Yaw 姿态角。
 *
 * 只有存在新的角度帧时返回 1。成功读取后会清除角度更新标志，
 * 下一次返回 1 表示又收到了一帧新的角度数据。
 */
uint8_t jy901s_get_angle(jy901s_angle_t *angle)
{
    if (angle == NULL) {
        return 0;
    }

    if ((jy901s_data.update_flags & JY901S_UPDATE_ANGLE) == 0U) {
        return 0;
    }

    *angle = jy901s_data.angle;
    jy901s_data.update_flags &= (uint16_t) ~JY901S_UPDATE_ANGLE;

    return 1;
}

/**
 * @brief 获取完整解码数据缓存的只读指针。
 *
 * 调用者可以通过该指针查看原始三轴数据、帧统计和 update_flags，避免整体结构体拷贝。
 */
const jy901s_data_t *jy901s_get_data(void)
{
    return &jy901s_data;
}

/**
 * @brief 使用标准 FF AA 命令格式写入 1 个 JY901S 寄存器。
 *
 * 命令格式为 FF AA REG LOW HIGH，多字节值按小端顺序发送，符合 JY901S 串口寄存器协议。
 */
bool jy901s_write_reg(uint8_t reg, uint16_t value)
{
    uint8_t cmd[5];

    cmd[0] = 0xFFU;
    cmd[1] = 0xAAU;
    cmd[2] = reg;
    cmd[3] = (uint8_t) (value & 0x00FFU);
    cmd[4] = (uint8_t) ((value >> 8) & 0x00FFU);

    return jy901s_send_bytes(cmd, sizeof(cmd));
}

/**
 * @brief 请求 JY901S 通过串口返回一个或多个寄存器值。
 *
 * start_reg 表示起始寄存器地址，read_count 表示要读取的 16 位寄存器数量。
 */
bool jy901s_read_reg(uint8_t start_reg, uint8_t read_count)
{
    uint16_t value;

    value = (uint16_t) start_reg | ((uint16_t) read_count << 8);

    return jy901s_write_reg(JY901S_REG_READADDR, value);
}

/**
 * @brief 解锁 JY901S 受保护配置寄存器。
 *
 * 大部分配置、校准命令都需要先写 KEY 解锁，再写实际目标寄存器。
 */
bool jy901s_unlock(void)
{
    return jy901s_write_reg(JY901S_REG_KEY, JY901S_KEY_UNLOCK);
}

/**
 * @brief 保存当前 JY901S 配置到非易失存储。
 *
 * 该函数先解锁模块，然后写 SAVE 寄存器。
 */
bool jy901s_save(void)
{
    if (jy901s_unlock() == false) {
        return false;
    }

    return jy901s_write_reg(JY901S_REG_SAVE, JY901S_SAVE_PARAM);
}

/**
 * @brief 配置 JY901S 周期输出哪些数据帧。
 *
 * output_mask 由 JY901S_RSW_* 位掩码组成，例如 JY901S_RSW_ANGLE、
 * JY901S_RSW_GYRO、JY901S_RSW_MAG 等。
 */
bool jy901s_set_output_content(uint16_t output_mask)
{
    if (jy901s_unlock() == false) {
        return false;
    }

    return jy901s_write_reg(JY901S_REG_RSW, output_mask);
}

/**
 * @brief 配置 JY901S 只输出角度帧。
 *
 * 应用只需要 Roll/Pitch/Yaw 时使用该模式，可以降低串口带宽和解析负担。
 */
bool jy901s_set_output_angle_only(void)
{
    return jy901s_set_output_content(JY901S_RSW_ANGLE);
}

/**
 * @brief 设置 JY901S 周期输出速率。
 *
 * rate 应使用头文件中定义的 JY901S_RRATE_* 枚举值。
 */
bool jy901s_set_report_rate(uint8_t rate)
{
    if (jy901s_unlock() == false) {
        return false;
    }

    return jy901s_write_reg(JY901S_REG_RRATE, rate);
}

/**
 * @brief 选择 JY901S 9 轴姿态解算算法。
 *
 * 9 轴模式会使用磁力计参与偏航角/航向角解算。完成磁场校准后，
 * 如果需要绝对航向角，应优先使用该模式。
 */
bool jy901s_set_algorithm_9_axis(void)
{
    if (jy901s_unlock() == false) {
        return false;
    }

    return jy901s_write_reg(JY901S_REG_AXIS6, JY901S_ALGORITHM_9_AXIS);
}

/**
 * @brief 选择 JY901S 6 轴姿态解算算法。
 *
 * 6 轴模式不使用磁力计修正航向，适合磁干扰较强的场景，
 * 但偏航角相对绝对北向会逐渐漂移。
 */
bool jy901s_set_algorithm_6_axis(void)
{
    if (jy901s_unlock() == false) {
        return false;
    }

    return jy901s_write_reg(JY901S_REG_AXIS6, JY901S_ALGORITHM_6_AXIS);
}

/**
 * @brief 启动磁场校准模式。
 *
 * 发送命令后，需要让模块在不同航向和姿态下运动，使其学习当前环境的磁场范围和零偏。
 */
bool jy901s_start_mag_calibration(void)
{
    if (jy901s_unlock() == false) {
        return false;
    }

    return jy901s_write_reg(JY901S_REG_CALSW, JY901S_CALSW_MAG);
}

/**
 * @brief 停止当前校准模式。
 *
 * 该函数把 CALSW 写回正常模式，但不会自动保存参数；如果需要掉电保持，后续还要调用 jy901s_save()。
 */
bool jy901s_stop_calibration(void)
{
    if (jy901s_unlock() == false) {
        return false;
    }

    return jy901s_write_reg(JY901S_REG_CALSW, JY901S_CALSW_NORMAL);
}

/**
 * @brief 停止磁场校准并保存校准参数。
 *
 * 这是磁场校准动作完成后的常规收尾步骤。
 */
bool jy901s_stop_mag_calibration_and_save(void)
{
    if (jy901s_stop_calibration() == false) {
        return false;
    }

    return jy901s_save();
}

/**
 * @brief 将当前姿态设置为 JY901S 参考角度。
 *
 * 传感器已经固定安装，并处于期望参考姿态时调用该函数。
 */
bool jy901s_set_reference_angle(void)
{
    if (jy901s_unlock() == false) {
        return false;
    }

    return jy901s_write_reg(JY901S_REG_CALSW, JY901S_CALSW_REFERENCE_ANGLE);
}

/**
 * @brief 将当前 JY901S 偏航角/Z 角清零。
 *
 * 该命令只调整航向参考，不改变完整姿态参考。
 */
bool jy901s_z_angle_zero(void)
{
    if (jy901s_unlock() == false) {
        return false;
    }

    return jy901s_write_reg(JY901S_REG_CALSW, JY901S_CALSW_Z_ANGLE_ZERO);
}