#include "uart_app.h"
extern Emm_Motor_t x_motor,y_motor;
void Uart_Init(void)
{
    for (int i = 0; i < MAX_UARTS; i++)
    {
        UartInstance_t *inst = &g_uart_instances[i];

        /* ⚠ MAX_UARTS(4) 大于实际定义的实例数(3)，末项 huart 为 NULL。
         * 原代码直接拿它去调 HAL —— 没崩只是侥幸（NULL+偏移落在 Flash 上，
         * 读到的值恰好不等于 READY 而提前返回）。这里显式跳过。*/
        if (inst->huart == NULL) { continue; }

        /* ★UART4 留给**鱼眼循迹**：走独立的 RX 中断逐字节喂帧状态机（见 fisheye.c），
         * 不走这套 DMA+IDLE+ringbuffer 框架，两者不能同时开在一个 UART 上。*/
        if (inst->huart->Instance == UART4) { continue; }

        // ��ʼ��ring buffer���������ݴ洢��ָ��ṹ���ڲ���ring_buffer_data
        rt_ringbuffer_init(&inst->ring_buffer, inst->ring_buffer_data, BUFFER_SIZE);

        // ����UART DMA���գ������ж�ģʽ
        HAL_UARTEx_ReceiveToIdle_DMA(inst->huart, inst->rx_dma_buffer, BUFFER_SIZE);

        // ����DMA�봫���ж� (��ԭʼ���뱣��һ��)
        __HAL_DMA_DISABLE_IT(inst->hdma_rx, DMA_IT_HT);
    }
}
/**
 * @brief UART1����ͨ�ô������� (���磬����ӡ���յ�������)
 * @param inst: ��ǰ��UARTʵ��
 * @param data: ��ring bufferȡ��������
 * @param len: ���ݳ���
 */
void huart5_general_handler(uint8_t *data, uint16_t len)
{
    if (len == 0)
        return;

    /* ⚠ 原来这里有一句 `data[len] = '\0';`，注释称"processing_buffer 已预留 +1"——
     *   **不属实**：processing_buffer 就是 BUFFER_SIZE(254) 字节，没有余量。
     *   而 bytes_to_process 最大取到 BUFFER_SIZE，此时 data[254] 就是**越界写**，
     *   会踩到结构体的下一个成员 uart_id。而且 Zigbee 是二进制帧，加字符串结束符
     *   本来就毫无意义（那是给"当字符串打印"的旧用法留的）。已删除。
     *
     * ★UART5 = Zigbee 双车链路：把 DMA+IDLE 收上来的字节喂进帧状态机。
     * ⚠ 这里原本还会"把收到的内容原样回显回去"—— 双车跑同一份代码时，
     *   两台会互相无限回显，几秒就把链路和串口打满。已移除。*/
    for (uint16_t i = 0; i < len; i++) {
        Zigbee_FeedByte(data[i]);
    }
}

/**
 * USART2 = 步进电机 STEP2(X轴) 的回包处理。
 *
 * ⚠ 原实现把结果打到 `Uart_Printf(&huart5, ...)` —— 而 **UART5 现在是 Zigbee 无线链路**！
 *   USART2 上只要来一点噪声，就会往无线链路灌一串中文，直接污染对方的帧流
 *   （表现为对端 E 计数暴涨）。改用 my_printf 走 USART1 调试口（DAP-LINK）。
 *
 * ⚠ 另：原本还有一个 huart4_emm_handler（Y轴步进走 UART4）。UART4 已归鱼眼循迹，
 *   该函数既不会被调用、又同样往 huart5 打印，已一并删除。
 */
void huart2_emm_handler(uint8_t *data, uint16_t len)
{
    if (len == 0) { return; }

    if (Emm_ProcessBuffer(&x_motor, data, len) != 0) {
        my_printf("[EMM] X axis parse FAIL\r\n");
    } else {
        my_printf("[EMM] X axis parse OK\r\n");
    }
}
/**
 * @brief UART���ݴ���������
 *        �˺���Ӧ�����Ե��ã��Լ�鲢��������UART�Ľ�������
 * @param timer MultiTimer��� (���ʹ�ö�����ʱ�����)
 * @param userData �û��Զ�������
 */
void Uart_Task(MultiTimer *timer, void *userData)
{
    (void)timer; (void)userData;

    for (int i = 0; i < MAX_UARTS; i++)
    {
        UartInstance_t *inst = &g_uart_instances[i];

        /* 与 Uart_Init / get_uart_instance 保持同样的防御：表里若出现空槽就跳过。
         * （MAX_UARTS 已收紧到实际实例数，此处是防止将来又加大而漏改。）*/
        if (inst->huart == NULL) { continue; }

        uint16_t data_len = rt_ringbuffer_data_len(&inst->ring_buffer);

        if (data_len > 0)
        {
            uint16_t bytes_to_process = (data_len < BUFFER_SIZE) ? data_len : BUFFER_SIZE;
            rt_ringbuffer_get(&inst->ring_buffer, inst->processing_buffer, bytes_to_process);
            if (inst->process_data_handler)
            {
                inst->process_data_handler(inst->processing_buffer, bytes_to_process);
            }
            memset(inst->processing_buffer, 0, bytes_to_process);
        }
    }
}

/* ⚠ 这里原本还有一个 `Uart_proc(void)` —— 与 Uart_Task 逐字相同的复制品，
 *   全工程无任何调用点（只在 uart_app.h 里挂了个声明）。已删除，避免两份逻辑
 *   日后各改一半而分叉。需要在主循环手动轮询时直接调 Uart_Task(NULL, NULL)。*/



