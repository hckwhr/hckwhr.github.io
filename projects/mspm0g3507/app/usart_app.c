#include "usart_app.h"
#include "SEGGER_RTT.h"
#include <stdio.h>
#include <stdarg.h>
/* ========================================================================== */
/* 宏定义与配置                                 */
/* ========================================================================== */
#define UART_BUFFER_SIZE    512     // printf 临时缓冲区大小
#define UART_RX_RB_SIZE     256     // 业务层 RingBuffer 大小
#define UART_DMA_RX_SIZE    256     // DMA 硬件循环缓冲区大小

/* ========================================================================== */
/* 全局变量声明                                 */
/* ========================================================================== */
struct rt_ringbuffer uart_rx_rb;
uint8_t uart_rx_pool[UART_RX_RB_SIZE];

/* 循环模式下，只需要一个固定的硬件接收缓冲区 */
static uint8_t uart_dma_rx_buf[UART_DMA_RX_SIZE];
/* 记录上一次中断提取数据到的位置（读游标） */
static uint16_t last_dma_read_pos = 0;

static void usart_dma_rx_poll(void);

/* ========================================================================== */
/* 串口发送数据                                 */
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


// 少用  my_printf 
// 没有硬件FPU  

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


#define RTT_BUFFER_SIZE    512

int rtt_printf(const char *format, ...)
{
    char buffer[RTT_BUFFER_SIZE];
    va_list arg;
    int len;

    if (format == NULL) {
        return 0;
    }

    va_start(arg, format);
    len = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);

    if (len > 0) {
        int send_len = len;
        if (send_len >= RTT_BUFFER_SIZE) {
            send_len = RTT_BUFFER_SIZE - 1;
        }
        SEGGER_RTT_Write(0, buffer, send_len);
    }

    return len;
}

/* ========================================================================== */
/* 串口接收数据 (DMA 循环模式)                        */
/* ========================================================================== */

/**
 * @brief 初始化并启动 DMA 循环接收通道
 * @note  必须在 SysConfig 中将该通道的 Transfer Mode 配置为 "Repeated Single"
 */
static void usart_dma_rx_init(void)
{
    /* 配置前先关闭通道 */
    DL_DMA_disableChannel(DMA, DMA_CH0_CHAN_ID);

    /* 配置源地址（串口数据寄存器）与目的地址（内存缓冲区） */
    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t) &UART_0_INST->RXDATA);
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t) uart_dma_rx_buf);
    DL_DMA_setTransferSize(DMA, DMA_CH0_CHAN_ID, UART_DMA_RX_SIZE);

    /* 寄存器地址固定，内存数组地址递增 */
    DL_DMA_setSrcIncrement(DMA, DMA_CH0_CHAN_ID, DL_DMA_ADDR_UNCHANGED);
    DL_DMA_setDestIncrement(DMA, DMA_CH0_CHAN_ID, DL_DMA_ADDR_INCREMENT);

    /* 开启 DMA 通道，等待外设触发 */
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);
}

void usart_init(void)
{
    /* 1. 初始化业务层的 RingBuffer */
    rt_ringbuffer_init(&uart_rx_rb, uart_rx_pool, UART_RX_RB_SIZE);

    /* 2. 启动 DMA 循环接收，此后无需在中断中反复启停 */
    last_dma_read_pos = 0;
    usart_dma_rx_init();

    /* 3. 配置并使能串口中断 */
    usart_nvic_config();
}

rt_size_t usart_read(uint8_t *buffer, uint16_t length)
{
    if (buffer == NULL || length == 0) {
        return 0;
    }
    /* 外部线程或大循环直接从 RingBuffer 中拿取解包后的纯净数据数据 */
    return rt_ringbuffer_get(&uart_rx_rb, buffer, length);
}

void usart_nvic_config(void)
{
    #ifdef UART_0_INST_INT_IRQN
    // NVIC_ClearPendingIRQ(UART_0_INST_INT_IRQN);
        NVIC_EnableIRQ(UART_0_INST_INT_IRQN);
    #endif
}

uint8_t test_buf[64];

void uart_task(void)
{
    usart_dma_rx_poll();
//    my_printf(UART_0_INST, "hello\r\n");      // UART0 -> Zigbee
//    rtt_printf("hello\r\n");
    rt_size_t len = usart_read(test_buf, sizeof(test_buf));
    if (len > 0) {
        /* 使用 %.*s 指定精确长度输出，防止 test_buf 没以 '\0' 结尾导致打印越界 */
      // my_printf(UART_0_INST, "%.*s\r\n", (int)len, test_buf);
        my_printf(UART_0_INST, "hello\r\n");
    }
}




/* ========================================================================== */
/*                             UART 中断服务函数                              */
/* ========================================================================== */

static void usart_dma_rx_poll(void)
{
    uint16_t remain;
    uint16_t curr_write_pos;

    /* 1. 获取 DMA 计数器当前剩余未传输的字节数 */
    remain = DL_DMA_getTransferSize(DMA, DMA_CH0_CHAN_ID);

    /* 2. 计算当前 DMA 写入指针（写游标）所在的数组下标 */
    curr_write_pos = UART_DMA_RX_SIZE - remain;

    /* 3. 游标对比，如果写游标不等于读游标，说明有新数据流入 */
    if (curr_write_pos != last_dma_read_pos) {

        if (curr_write_pos > last_dma_read_pos) {
            /* 情况 A：写指针未越过缓冲区尾部，数据连续 */
            uint16_t len = curr_write_pos - last_dma_read_pos;
            rt_ringbuffer_put(&uart_rx_rb, &uart_dma_rx_buf[last_dma_read_pos], len);
        }
        else {
            /* 情况 B：写指针已越过尾部绕回到头部，数据断开为两段 */
            uint16_t len1 = UART_DMA_RX_SIZE - last_dma_read_pos;
            rt_ringbuffer_put(&uart_rx_rb, &uart_dma_rx_buf[last_dma_read_pos], len1);

            if (curr_write_pos > 0) {
                rt_ringbuffer_put(&uart_rx_rb, &uart_dma_rx_buf[0], curr_write_pos);
            }
        }

        /* 4. 读游标追赶上写游标，为下一次提取做准备 */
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
