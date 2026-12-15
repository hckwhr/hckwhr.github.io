#include "uart_driver.h"
extern void huart5_general_handler(uint8_t *data, uint16_t len);
extern void huart2_emm_handler(uint8_t *data, uint16_t len);

/**
 * 走 DMA+IDLE+ringbuffer 框架的 UART 实例表。
 *
 * ★UART4 已从本表移除 —— 它专供**鱼眼循迹**，走独立的 RX 中断逐字节喂帧状态机
 *   （见 fisheye.c / stm32f4xx_it.c 的 UART4_IRQHandler），两套机制不能共存于同一个口。
 *   留在表里的危害见 uart_driver.h 里 MAX_UARTS 的说明（未初始化的 ring_buffer
 *   一旦被 put 就是 NULL 指针写入 → HardFault）。
 */
UartInstance_t g_uart_instances[MAX_UARTS] = {
    {
        .huart = &huart5,
        .hdma_rx = &hdma_uart5_rx,
        .uart_id = 5,                                   /* UART5 = Zigbee 双车链路 */
        .process_data_handler = huart5_general_handler,
    },
    {
        .huart = &huart2,
        .hdma_rx = &hdma_usart2_rx,
        .uart_id = 2,                                   /* USART2 = 步进电机 STEP2(X轴) */
        .process_data_handler = huart2_emm_handler,
    }
};
/**
 * @brief ����UART������Ҷ�Ӧ��UartInstance_tʵ��
 * @param huart UART���
 * @return ��Ӧ��UartInstance_tָ�룬���δ�ҵ��򷵻�NULL
 */
static UartInstance_t* get_uart_instance(UART_HandleTypeDef *huart) {
    for (int i = 0; i < MAX_UARTS; i++) {
        /* MAX_UARTS 大于实际实例数，末项为 NULL —— 必须先判空再解引用 */
        if (g_uart_instances[i].huart == NULL) { continue; }
        // �Ƚ�����ʵ����ַ��ȷ�����ĸ�UART
        if (g_uart_instances[i].huart->Instance == huart->Instance) {
            return &g_uart_instances[i];
        }
    }
    return NULL; // δ�ҵ�ƥ���UARTʵ��
}
/**
 * @brief ����printf��UART��ӡ����
 * @param huart Ŀ��UART���
 * @param format ��ʽ�ַ���
 * @param ... ���
 * @return ��ӡ���ַ���
 */
int Uart_Printf(UART_HandleTypeDef *huart, const char *format, ...)
{
    char temp_buffer[512]; // ȷ���������㹻���Ա������
    va_list args;
    va_start(args, format);
    int len = vsnprintf(temp_buffer, sizeof(temp_buffer), format, args);
    va_end(args);

    if (len > 0) {
        /* ⚠ 原注释写"超时设为 HAL_MAX_DELAY (0xff)"是错的：HAL_MAX_DELAY 是
         * 0xFFFFFFFF，0xff 就是 **255ms**。串口一旦异常（对端不取、线断），
         * 调用方会被卡住 255ms。改 20ms，与 my_printf 一致：
         * 正常发 128 字节 @115200 也只要 11ms，余量足够，出问题也能快速脱身。*/
        HAL_UART_Transmit(huart, (uint8_t *)temp_buffer, (uint16_t)len, 20);
    }
    return len;
}
/**
 * @brief 默认调试串口格式化打印
 *
 * ⚠ 原实现是 `Uart_Printf(&huart5, format);` —— **可变参数没有转发**，
 *   任何带 %d/%s/%f 的打印都会取到栈上的垃圾值。这是模板的既有 BUG，此处修正：
 *   用 va_list + vsnprintf 正确展开后再发。
 *
 * ============ 输出口 = UART5（控制板蓝牙口 H7）============
 * 2026-07-30 从 USART1(DAP-LINK) 改到这里。原因：板载 DAP-LINK 那条路
 * 实测收不到任何数据 —— 软件侧已逐项排除（USART1 已初始化、PA9/PA10 配 AF7、
 * TIM1 用的是 GPIOE 不抢这两脚、my_printf 实现正确、OLED 在刷说明调度器和
 * BarC_Task 都在跑），所以问题在物理层：多半是板载 GD32 刷的 DAP-LINK 固件
 * **只实现了 CMSIS-DAP(HID)、没实现 USB CDC**，虚拟串口压根不存在
 * （烧录调试正常但没有 COM 口，是这类固件的典型表现）。
 *
 *   接线（★座子标号是**模块视角**，同名对接，别按"TX接RX"交叉）：
 *       模块 RXD ──→ H7 的 BT_RXD 脚 = PC12 (UART5_TX)   ← printf 从这里出去
 *       模块 TXD ──→ H7 的 BT_TXD 脚 = PD2  (UART5_RX)
 *       模块 VCC/GND ↔ H7 的 VCC/GND
 *   波特率 115200（模块串口侧也必须是 115200，DL 系列出厂常见默认 9600）
 *
 * ⚠ UART5 的 PC12/PD2 与 **SDIO 复用同一组引脚** → 用蓝牙口就不能用 TF 卡。
 *   本工程未启用 TF（见 task.c 的停用清单），无冲突。
 * ⚠ 同一个 huart5 上还挂着 DMA+IDLE 接收（Zigbee 双车链路，见上面的实例表）。
 *   发送走阻塞 HAL_UART_Transmit 只看 gState、接收走 RxState，两者独立，可共存。
 *
 * 要换回 DAP-LINK：把 DEBUG_UART 改成 &huart1 即可（USART1 的初始化一直保留着）。
 */
#define DEBUG_UART   (&huart5)

int my_printf(const char *format, ...)
{
    char    buf[256];
    va_list args;
    int     len;

    va_start(args, format);
    len = vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);

    if (len <= 0) { return 0; }
    if (len > (int)(sizeof(buf) - 1)) { len = (int)(sizeof(buf) - 1); }  /* 截断保护 */

    /* ⚠ 阻塞发送：@115200 每字节约 87µs，一行 25 字节 ≈ 2.2ms。
     *   在 5ms 控制周期里打印要克制 —— VOFA+ 波形已限到 20ms 一行。
     * 超时原为 0xFF(=255ms)：串口一旦异常会把控制环卡死那么久。
     * 改 20ms：正常 128 字节也只要 11ms，余量足够，出问题也能快速脱身。*/
    HAL_UART_Transmit(DEBUG_UART, (uint8_t *)buf, (uint16_t)len, 20);
    return len;
}
/**
 * @brief HAL��UART���տ����¼��ص�����
 *        �˺�����HAL�������������Ҫ���û���������д�Դ����ж�
 * @param huart �����¼���UART���
 * @param Size ���յ������ݴ�С
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    // ����huart���Ҷ�Ӧ��UARTʵ��
    UartInstance_t *inst = get_uart_instance(huart);

    if (inst != NULL)
    {
        HAL_UART_DMAStop(inst->huart); //ֹͣDMA����

        // ��DMA���ջ����������ݷ���ring buffer
        rt_ringbuffer_put(&inst->ring_buffer, inst->rx_dma_buffer, Size);

        // ���DMA���ջ�������Ϊ�´ν�����׼��
        memset(inst->rx_dma_buffer, 0, BUFFER_SIZE);

        // ��������DMA���գ��ȴ������߻�ﵽBUFFER_SIZE
        HAL_UARTEx_ReceiveToIdle_DMA(inst->huart, inst->rx_dma_buffer, BUFFER_SIZE);

        // ����DMA�봫���ж� (��ԭʼ���뱣��һ��)
        __HAL_DMA_DISABLE_IT(inst->hdma_rx, DMA_IT_HT);
    }
}


