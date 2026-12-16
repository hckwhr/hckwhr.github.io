// Author: 郝晨凯
#include "usart_app.h"
#include <stdio.h>
#include <stdarg.h>

/* ========================================================================== */
/*                              宏定义与配置                                   */
/* ========================================================================== */
#define UART_BUFFER_SIZE    512     /* my_printf 临时缓冲区大小       */
#define UART_RX_RB_SIZE     256     /* 业务层 RingBuffer 大小         */
#define UART_DMA_RX_SIZE    256     /* DMA 硬件循环缓冲区大小         */

/* ========================================================================== */
/*                              全局变量（文件作用域）                          */
/* ========================================================================== */
static struct rt_ringbuffer uart_rx_rb;
static uint8_t uart_rx_pool[UART_RX_RB_SIZE];

/* 循环模式下，只需一个固定的硬件接收缓冲区 */
static uint8_t  uart_dma_rx_buf[UART_DMA_RX_SIZE];
/* 记录上一次中断提取数据到的位置（读游标） */
static uint16_t last_dma_read_pos = 0;

static void usart_dma_rx_poll(void);

/* ========================================================================== */
/*                              串口发送                                       */
/* ========================================================================== */
void uart_send_char(UART_Regs *uart, char ch)
{
    if (uart == NULL) {
        return;
    }
    while (DL_UART_Main_isTXFIFOFull(uart) == true) {
        /* 等待发送 FIFO 有空位 */
    }
    DL_UART_Main_transmitData(uart, (uint8_t) ch);
}

void uart_send_string(UART_Regs *uart, const char *str, int length)
{
    if (uart == NULL || str == NULL || length <= 0) {
        return;
    }
    while (length--) {
        uart_send_char(uart, *str++);
    }
}

/* 无硬件 FPU，%f 会拖慢；调试打印慎用浮点 */
int my_printf(UART_Regs *uart, const char *format, ...)
{
    char buffer[UART_BUFFER_SIZE];
    va_list arg;
    int len;

    if (uart == NULL || format == NULL) {
        return 0;
    }

    va_start(arg, format);
    len = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);

    if (len > 0) {
        int send_len = len;
        if (send_len >= UART_BUFFER_SIZE) {
            send_len = UART_BUFFER_SIZE - 1;
        }
        uart_send_string(uart, buffer, send_len);
    }
    return len;
}

/* ========================================================================== */
/*                       串口接收（DMA 循环模式）                              */
/* ========================================================================== */
/**
 * @brief 初始化并启动 DMA 循环接收通道
 * @note  SysConfig 中该通道 Transfer Mode 必须为 "Repeated Single"（本模板已配）
 */
static void usart_dma_rx_init(void)
{
    DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);

    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t) &UART_0_INST->RXDATA);
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t) uart_dma_rx_buf);
    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, UART_DMA_RX_SIZE);

    DL_DMA_setSrcIncrement(DMA, DMA_CH0_CHAN_ID, DL_DMA_ADDR_UNCHANGED);
    DL_DMA_setDestIncrement(DMA, DMA_CH0_CHAN_ID, DL_DMA_ADDR_INCREMENT);

    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);
}

void usart_init(void)
{
    /* 1. 业务层 RingBuffer */
    rt_ringbuffer_init(&uart_rx_rb, uart_rx_pool, UART_RX_RB_SIZE);

    /* 2. 启动 DMA 循环接收（此后无需在中断里启停 DMA） */
    last_dma_read_pos = 0;
    usart_dma_rx_init();

    /* 3. 使能串口中断（RX 超时） */
    usart_nvic_config();
}

rt_size_t usart_read(uint8_t *buffer, uint16_t length)
{
    if (buffer == NULL || length == 0) {
        return 0;
    }
    return rt_ringbuffer_get(&uart_rx_rb, buffer, length);
}

void usart_nvic_config(void)
{
#ifdef UART_0_INST_INT_IRQN
    NVIC_EnableIRQ(UART_0_INST_INT_IRQN);
#endif
}

/* 调度器任务：只从 RingBuffer 消费（usart_read），演示回显，替换为你的协议解析。
 * ★并发安全（SPSC）：usart_dma_rx_poll（生产者）只在 RX_TIMEOUT 中断里调；本任务（消费者）
 *   只 usart_read。单生产单消费 → rt_ringbuffer 无锁安全。**切勿在此再调 poll**，否则
 *   ISR 与主循环并发改 last_dma_read_pos + rt_ringbuffer_put → 竞态丢包。 */
void uart_task(void)
{
    static uint8_t rx_buf[64];

    rt_size_t len = usart_read(rx_buf, sizeof(rx_buf));
    if (len > 0) {
        /* %.*s 指定精确长度，防止未以 '\0' 结尾越界 */
        my_printf(UART_0_INST, "%.*s\r\n", (int) len, rx_buf);
    }
}

/* ========================================================================== */
/*                        DMA 游标追赶 + 中断服务                              */
/* ========================================================================== */
/* 游标追赶：对比 DMA 写游标 vs 读游标，把新字节搬进 RingBuffer。
 * ★唯一生产者：仅由 RX_TIMEOUT 中断(UART_0_INST_IRQHandler)调用，别在任务里调(见 uart_task 注释)。 */
static void usart_dma_rx_poll(void)
{
    uint16_t remain;
    uint16_t curr_write_pos;

    /* 1. DMA 剩余未传输字节数 */
    remain = DL_DMA_getTransferSize(DMA, DMA_CH0_CHAN_ID);

    /* 2. 当前写游标下标 */
    curr_write_pos = UART_DMA_RX_SIZE - remain;

    /* 3. 写游标 != 读游标 → 有新数据 */
    if (curr_write_pos != last_dma_read_pos) {
        if (curr_write_pos > last_dma_read_pos) {
            /* A：数据连续 */
            uint16_t len = curr_write_pos - last_dma_read_pos;
            rt_ringbuffer_put(&uart_rx_rb, &uart_dma_rx_buf[last_dma_read_pos], len);
        } else {
            /* B：写游标绕回，分两段 */
            uint16_t len1 = UART_DMA_RX_SIZE - last_dma_read_pos;
            rt_ringbuffer_put(&uart_rx_rb, &uart_dma_rx_buf[last_dma_read_pos], len1);
            if (curr_write_pos > 0) {
                rt_ringbuffer_put(&uart_rx_rb, &uart_dma_rx_buf[0], curr_write_pos);
            }
        }
        /* 4. 读游标追上写游标 */
        last_dma_read_pos = curr_write_pos;
    }
}

void UART_0_INST_IRQHandler(void)
{
    switch (DL_UART_Main_getPendingInterrupt(UART_0_INST)) {
    case DL_UART_MAIN_IIDX_RX_TIMEOUT_ERROR:
        usart_dma_rx_poll();
        break;
    default:
        break;
    }
}
