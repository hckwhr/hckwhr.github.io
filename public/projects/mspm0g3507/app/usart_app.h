#ifndef __USART_APP_H__
#define __USART_APP_H__

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

#include "ti_msp_dl_config.h"
#include "driver/ringbuffer.h"



void uart_send_char(UART_Regs *uart, char ch);
void uart_send_string(UART_Regs *uart, const char *str, int length);
int my_printf(UART_Regs *uart, const char *format, ...);

void usart_init(void);
void usart_nvic_config(void);
void uart_task(void);
rt_size_t usart_read(uint8_t *buffer, uint16_t length);
int rtt_printf(const char *format, ...);
#endif
