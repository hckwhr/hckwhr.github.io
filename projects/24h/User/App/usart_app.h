#ifndef __USART_APP_H__
#define __USART_APP_H__

#include "mydefine.h"
/*�����*/
#include "ringbuffer.h"

int my_printf(UART_HandleTypeDef *huart, const char *format, ...);
void uart_task(void);
void uart_init(void);
void i2c2_scan_report(void); // 上电扫I2C2，结果打到UART5
void diag_task(void);        // 周期打印三路验证数据到UART5

#endif


