#ifndef __UART_DRIVER_H__
#define __UART_DRIVER_H__

#include "MyDefine.h"

#define BUFFER_SIZE 254

/**
 * 走 DMA+IDLE+ringbuffer 这套框架的 UART 实例个数。
 *
 * ★从 4 改成 2，两个原因：
 *  1) 原值 4 而实际只定义了 3 个实例 → 末项 huart 是 NULL。遍历时靠"静态变量清零
 *     使 data_len 恒为 0"才侥幸没崩，属于隐患而非设计。
 *  2) 原第 3 项是 UART4，但 UART4 已**专供鱼眼循迹**（走独立 RX 中断，见 fisheye.c）。
 *     它留在表里很危险：Uart_Init 会跳过它 → 它的 ring_buffer 从未 rt_ringbuffer_init
 *     → buffer_ptr 为 NULL。此时只要 HAL_UARTEx_RxEventCallback 因任何改动被触发，
 *     就会 rt_ringbuffer_put 到 NULL 指针 → **HardFault**。
 *     （当前不触发，仅因 huart4 的 RxState 停在 READY，纯属侥幸。）
 * 现在表里只剩真正走这套框架的：UART5(Zigbee) 与 USART2(步进X)。
 */
#define MAX_UARTS 2



typedef struct
{
    UART_HandleTypeDef *huart;              // UART句柄
    DMA_HandleTypeDef *hdma_rx;             // DMA接收句柄
    uint8_t rx_dma_buffer[BUFFER_SIZE];     // DMA接收缓冲区
    uint8_t ring_buffer_data[BUFFER_SIZE];  // ring buffer实际存储数据用的缓冲区
    struct rt_ringbuffer ring_buffer;       // ring buffer句柄
    uint8_t processing_buffer[BUFFER_SIZE]; // 从ring buffer取出数据进行处理的临时缓冲区
    uint8_t uart_id;                        // UART的标识符，如1表示USART1

    void (*process_data_handler)(uint8_t *data, uint16_t len); // 数据处理函数
} UartInstance_t;

extern UartInstance_t g_uart_instances[MAX_UARTS];

int Uart_Printf(UART_HandleTypeDef *huart, const char *format, ...);
int my_printf(const char *format, ...);
/* ⚠ 原本这里还声明了 `HAL_UARTEx_RxeventCallback`（Rx**e**vent，小写 e）——
 *   与实际定义的 HAL_UARTEx_RxEventCallback 拼写不符，是个谁也没实现、谁也没调用
 *   的僵尸声明。已删除，避免误导。真正的回调是 HAL 的 __weak 覆盖，无需在此声明。*/

#endif /* __UART_DRIVER_H__ */
