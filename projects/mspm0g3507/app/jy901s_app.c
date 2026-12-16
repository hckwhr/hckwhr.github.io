#include "app/jy901s_app.h"

#include "app/usart_app.h"
#include "driver/ringbuffer.h"

float Yaw = 0.0f;
uint8_t Yaw_Update = 0U;

#define JY901S_APP_PRINT_PERIOD_MS          100U
#define JY901S_APP_RX_RB_SIZE               256U
#define JY901S_APP_DMA_RX_SIZE              256U

#ifndef JY901S_APP_RELATIVE_ANGLE_ENABLE
#define JY901S_APP_RELATIVE_ANGLE_ENABLE    1U
#endif

extern volatile uint32_t uwTick;

static UART_Regs *jy901s_sensor_uart = NULL;
static UART_Regs *jy901s_debug_uart = NULL;
static jy901s_angle_t jy901s_latest_angle;
static uint8_t jy901s_latest_angle_ready = 0;
static uint8_t jy901s_angle_pending = 0;
static uint32_t jy901s_last_print_ms = 0;
static struct rt_ringbuffer jy901s_rx_rb;
static uint8_t jy901s_rx_pool[JY901S_APP_RX_RB_SIZE];
static uint8_t jy901s_dma_rx_buf[JY901S_APP_DMA_RX_SIZE];
static uint16_t jy901s_last_dma_read_pos = 0;
static volatile uint8_t jy901s_rx_timeout_pending = 0;
static uint8_t jy901s_dma_rx_ready = 0;
static uint8_t jy901s_relative_zero_ready = 0;
static jy901s_angle_t jy901s_relative_zero_angle;

/**
 * @brief 向 JY901S 串口发送 1 个命令字节。
 *
 * 协议驱动在写寄存器命令时会回调这个函数。该函数会等待 TX FIFO 空位，
 * 所以只能在任务上下文调用，不要在中断服务函数里调用。
 */
static void jy901s_app_write_byte(uint8_t byte)
{
    if (jy901s_sensor_uart == NULL) {
        return;
    }

    uart_send_char(jy901s_sensor_uart, (char) byte);
}

/**
 * @brief 获取用于打印 Roll/Pitch/Yaw 的调试串口。
 */
static UART_Regs *jy901s_app_get_debug_uart(void)
{
    if (jy901s_debug_uart != NULL) {
        return jy901s_debug_uart;
    }

    return JY901S_APP_DEFAULT_DEBUG_UART;
}

/**
 * @brief Convert yaw from [-180, 180] degrees to [0, 360) degrees.
 */
float jy901s_app_yaw_to_360(float yaw)
{
    if (yaw < 0.0f) {
        yaw += 360.0f;
    }
    else if (yaw >= 360.0f) {
        yaw -= 360.0f;
    }

    return yaw;
}

/**
 * @brief 将浮点角度转换成放大 100 倍的有符号整数，避免依赖 printf 的 %f。
 */
static int32_t jy901s_angle_to_i100(float angle)
{
    if (angle >= 0.0f) {
        return (int32_t) (angle * 100.0f + 0.5f);
    }

    return (int32_t) (angle * 100.0f - 0.5f);
}

/**
 * @brief 返回 32 位有符号整数的绝对值，用于打印两位小数。
 */
static int32_t jy901s_abs_i32(int32_t value)
{
    if (value < 0) {
        return -value;
    }

    return value;
}

/**
 * @brief 计算带 ±180 度跨界处理的角度差。
 */
static float jy901s_app_angle_diff(float angle, float zero)
{
    float diff = angle - zero;

    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    else if (diff <= -180.0f) {
        diff += 360.0f;
    }

    return diff;
}

/**
 * @brief 上电后用第一帧有效角度作为软件相对零点。
 *
 * 这个函数不向 JY901S 发送任何命令，只在 MCU 内部做相对角度换算。
 * 这样不会改变模块内部状态，也不会因为上电发送参考角命令影响数据流。
 */
static void jy901s_app_apply_relative_angle(jy901s_angle_t *angle)
{
#if (JY901S_APP_RELATIVE_ANGLE_ENABLE != 0U)
    jy901s_angle_t current;

    if (angle == NULL) {
        return;
    }

    current = *angle;

    if (jy901s_relative_zero_ready == 0U) {
        jy901s_relative_zero_angle = current;
        jy901s_relative_zero_ready = 1U;

        angle->roll = 0.0f;
        angle->pitch = 0.0f;
        angle->yaw = 0.0f;
        return;
    }

    angle->roll = jy901s_app_angle_diff(current.roll, jy901s_relative_zero_angle.roll);
    angle->pitch = jy901s_app_angle_diff(current.pitch, jy901s_relative_zero_angle.pitch);
    angle->yaw = jy901s_app_angle_diff(current.yaw, jy901s_relative_zero_angle.yaw);
#else
    (void) angle;
#endif
}

/**
 * @brief 通过调试串口打印转换到 0~360 度范围的最新 Yaw 角度。
 */
static void jy901s_app_print_yaw(const jy901s_angle_t *angle)
{
    int32_t yaw_i100;

    if (angle == NULL) {
        return;
    }

    yaw_i100 = jy901s_angle_to_i100(Yaw);

//    if ((yaw_i100 < 0) && (yaw_i100 > -100)) {
//        my_printf(jy901s_app_get_debug_uart(),
//                  "{Yaw}-0.%02d\r\n",
//                  (int) jy901s_abs_i32(yaw_i100));
//    }
//    else {
//        my_printf(jy901s_app_get_debug_uart(),
//                  "{Yaw}%d.%02d\r\n",
//                  (int) (yaw_i100 / 100),
//                  (int) jy901s_abs_i32(yaw_i100 % 100));
//    }
}

/**
 * @brief 配置并启动 UART2 RX 的 DMA_CH1 接收通道。
 */
static void jy901s_app_dma_rx_init(void)
{
#if defined(UART_JY901S_INST) && defined(DMA_CH1_CHAN_ID)
    DL_DMA_disableChannel(DMA, DMA_CH1_CHAN_ID);

    DL_DMA_setSrcAddr(DMA, DMA_CH1_CHAN_ID, (uint32_t) &UART_JY901S_INST->RXDATA);
    DL_DMA_setDestAddr(DMA, DMA_CH1_CHAN_ID, (uint32_t) jy901s_dma_rx_buf);
    DL_DMA_setTransferSize(DMA, DMA_CH1_CHAN_ID, JY901S_APP_DMA_RX_SIZE);

    DL_DMA_setSrcIncrement(DMA, DMA_CH1_CHAN_ID, DL_DMA_ADDR_UNCHANGED);
    DL_DMA_setDestIncrement(DMA, DMA_CH1_CHAN_ID, DL_DMA_ADDR_INCREMENT);

    DL_DMA_enableChannel(DMA, DMA_CH1_CHAN_ID);
    jy901s_dma_rx_ready = 1U;
#else
    jy901s_dma_rx_ready = 0U;
#endif
}

/**
 * @brief 将 DMA 缓冲区中的一段连续数据写入 JY901S 业务 RingBuffer。
 */
static void jy901s_app_dma_rx_put(uint16_t start_pos, uint16_t length)
{
    if (length == 0U) {
        return;
    }

    rt_ringbuffer_put_force(&jy901s_rx_rb, &jy901s_dma_rx_buf[start_pos], length);
}

/**
 * @brief 轮询 DMA_CH1，将 UART2 新收到的数据搬运到 RingBuffer。
 */
static void jy901s_app_dma_rx_poll(void)
{
#if defined(DMA_CH1_CHAN_ID)
    uint16_t remain;
    uint16_t curr_write_pos;

    if (jy901s_dma_rx_ready == 0U) {
        return;
    }

    remain = DL_DMA_getTransferSize(DMA, DMA_CH1_CHAN_ID);
    if (remain > JY901S_APP_DMA_RX_SIZE) {
        return;
    }

    curr_write_pos = (uint16_t) (JY901S_APP_DMA_RX_SIZE - remain);
    if (curr_write_pos == jy901s_last_dma_read_pos) {
        return;
    }

    if (curr_write_pos > jy901s_last_dma_read_pos) {
        jy901s_app_dma_rx_put(jy901s_last_dma_read_pos,
                              (uint16_t) (curr_write_pos - jy901s_last_dma_read_pos));
    }
    else {
        jy901s_app_dma_rx_put(jy901s_last_dma_read_pos,
                              (uint16_t) (JY901S_APP_DMA_RX_SIZE - jy901s_last_dma_read_pos));

        if (curr_write_pos > 0U) {
            jy901s_app_dma_rx_put(0U, curr_write_pos);
        }
    }

    jy901s_last_dma_read_pos = curr_write_pos;
#endif
}

/**
 * @brief 初始化 JY901S 接收缓冲区、DMA 接收路径和 UART2 中断。
 */
static void jy901s_app_uart_rx_init(void)
{
    rt_ringbuffer_init(&jy901s_rx_rb, jy901s_rx_pool, JY901S_APP_RX_RB_SIZE);

    jy901s_last_dma_read_pos = 0U;
    jy901s_rx_timeout_pending = 0U;
    jy901s_app_dma_rx_init();

#ifdef UART_JY901S_INST_INT_IRQN
    NVIC_ClearPendingIRQ(UART_JY901S_INST_INT_IRQN);
    NVIC_EnableIRQ(UART_JY901S_INST_INT_IRQN);
#endif
}

/**
 * @brief 取出 UART2 DMA 接收数据，并送入 JY901S 协议解析器。
 */
static void jy901s_app_poll_uart_rx(void)
{
    uint8_t byte;

    if (jy901s_rx_timeout_pending != 0U) {
        jy901s_rx_timeout_pending = 0U;
    }

    jy901s_app_dma_rx_poll();

    while (rt_ringbuffer_getchar(&jy901s_rx_rb, &byte) != 0U) {
        jy901s_input_byte(byte);
    }
}

/**
 * @brief 使用指定串口初始化 JY901S 应用层。
 */
void jy901s_app_init(UART_Regs *sensor_uart, UART_Regs *debug_uart)
{
    jy901s_sensor_uart = sensor_uart;
    jy901s_debug_uart = debug_uart;
    jy901s_latest_angle_ready = 0;
    jy901s_angle_pending = 0;
    jy901s_last_print_ms = 0;
    jy901s_relative_zero_ready = 0U;
    Yaw = 0.0f;
    Yaw_Update = 0U;

    jy901s_app_uart_rx_init();
    jy901s_init(jy901s_app_write_byte);
}

/**
 * @brief 使用默认串口初始化 JY901S 应用层。
 */
void jy901s_app_init_default(void)
{
    jy901s_app_init(JY901S_APP_DEFAULT_SENSOR_UART,
                    JY901S_APP_DEFAULT_DEBUG_UART);
}

/**
 * @brief JY901S 应用层周期任务。
 */
void jy901s_app_task(void)
{
    jy901s_angle_t angle;
    uint32_t now_time;

    jy901s_app_poll_uart_rx();

    if (jy901s_get_angle(&angle) != 0U) {
        jy901s_app_apply_relative_angle(&angle);
        jy901s_latest_angle = angle;
        Yaw = jy901s_app_yaw_to_360(angle.yaw);
        Yaw_Update = 1U;
        jy901s_latest_angle_ready = 1;
        jy901s_angle_pending = 1;
    }

    now_time = uwTick;
    if (jy901s_angle_pending == 0U) {
        return;
    }

    if ((now_time - jy901s_last_print_ms) < JY901S_APP_PRINT_PERIOD_MS) {
        return;
    }

    jy901s_last_print_ms = now_time;
    jy901s_angle_pending = 0;
    jy901s_app_print_yaw(&jy901s_latest_angle);
}

/**
 * @brief 手动向 JY901S 解析器输入 1 个接收字节。
 */
void jy901s_app_input_byte(uint8_t byte)
{
    jy901s_input_byte(byte);
}

/**
 * @brief 手动向 JY901S 解析器输入一段接收缓冲区。
 */
void jy901s_app_input_buffer(const uint8_t *buffer, uint16_t length)
{
    jy901s_input_buffer(buffer, length);
}

/**
 * @brief 读取最新解码出的 JY901S 姿态角。
 */
uint8_t jy901s_app_get_angle(jy901s_angle_t *angle)
{
    uint8_t ok;

    ok = jy901s_get_angle(angle);
    if (ok != 0U) {
        jy901s_app_apply_relative_angle(angle);
    }

    return ok;
}

/**
 * @brief Read the latest yaw in the range [0, 360) degrees.
 */
uint8_t jy901s_app_get_yaw_360(float *yaw)
{
    if ((yaw == NULL) || (jy901s_latest_angle_ready == 0U)) {
        return 0U;
    }

    *yaw = jy901s_app_yaw_to_360(jy901s_latest_angle.yaw);
    return 1U;
}

/**
 * @brief 尽力配置 JY901S 的角度输出模式。
 */
bool jy901s_app_config_angle_best_effort(void)
{
    bool ok = true;

    ok = jy901s_set_algorithm_9_axis() && ok;
    ok = jy901s_set_output_angle_only() && ok;
    ok = jy901s_set_report_rate(JY901S_RRATE_50HZ) && ok;
    ok = jy901s_save() && ok;

    return ok;
}

/**
 * @brief 启动 JY901S 磁场校准模式。
 */
bool jy901s_app_start_mag_calibration(void)
{
    return jy901s_start_mag_calibration();
}

/**
 * @brief 停止磁场校准，并将校准结果保存到 JY901S 内部存储。
 */
bool jy901s_app_stop_mag_calibration_and_save(void)
{
    return jy901s_stop_mag_calibration_and_save();
}

/**
 * @brief 发送 JY901S 模块内部参考角命令。
 *
 * 默认上电相对位置已经在 MCU 软件里完成；这个函数只保留给需要主动改模块内部参考时调用。
 */
bool jy901s_app_set_reference_angle(void)
{
    return jy901s_set_reference_angle();
}

/**
 * @brief 发送 JY901S 模块内部 Z 角清零命令。
 */
bool jy901s_app_z_angle_zero(void)
{
    return jy901s_z_angle_zero();
}

#ifdef UART_JY901S_INST_IRQHandler
/**
 * @brief JY901S UART2 接收超时中断服务函数。
 */
void UART_JY901S_INST_IRQHandler(void)
{
    switch (DL_UART_Main_getPendingInterrupt(UART_JY901S_INST)) {
    case DL_UART_MAIN_IIDX_RX_TIMEOUT_ERROR:
        jy901s_rx_timeout_pending = 1U;
        break;

    default:
        break;
    }
}
#endif