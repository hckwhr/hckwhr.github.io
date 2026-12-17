// Author: 红尘客
/**
 * usart_app.h —— UART0 控制台驱动（DMA 循环收 + RingBuffer + RX 超时中断）
 * 招牌：DMA 硬件循环缓冲 + 游标追赶，不在中断里反复启停 DMA。
 * UART_Regs 经 bsp/bsp_system.h 间接引入；rt_size_t 由 driver/ringbuffer.h 提供。
 */
#ifndef __USART_APP_H__
#define __USART_APP_H__

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

#include "bsp/bsp_system.h"       /* UART_Regs / DL_UART_* 等厂商类型（间接） */
#include "driver/ringbuffer.h"    /* rt_size_t（自包含，避免 include 顺序问题） */

/* 发送 */
void      uart_send_char(UART_Regs *uart, char ch);
void      uart_send_string(UART_Regs *uart, const char *str, int length);
int       my_printf(UART_Regs *uart, const char *format, ...);  /* 无硬件 FPU，慎用 %f */

/* 接收 / 生命周期 */
void      usart_init(void);
void      usart_nvic_config(void);
void      uart_task(void);                                  /* 调度器任务：取 RingBuffer 并回显 */
rt_size_t usart_read(uint8_t *buffer, uint16_t length);     /* 业务层取纯净数据 */

#endif /* __USART_APP_H__ */
