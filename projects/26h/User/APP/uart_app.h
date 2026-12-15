#ifndef __UART_APP_H__
#define __UART_APP_H__

#include "MyDefine.h"

void Uart_Init(void);
void Uart_Task(MultiTimer *timer, void *userData);
/* ⚠ 原有的 Uart_proc() 是 Uart_Task 的逐字复制品且全工程无调用，已删除。
 *   需要手动轮询时直接调 Uart_Task(NULL, NULL)。*/

#endif // __UART_APP_H__
