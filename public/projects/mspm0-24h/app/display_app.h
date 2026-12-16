// Author: 郝晨凯
/**
 * display_app.h —— OLED 显示 + 唯一传感采样器
 * 只有本任务 read_clear 编码器速度（避免与别的任务双消费导致速度减半）。
 */
#ifndef __DISPLAY_APP_H
#define __DISPLAY_APP_H

#include "bsp/bsp_system.h"

void display_init(void);   /* OLED_Init + 静态标签（须在 __enable_irq 之后调用）*/
void display_task(void);   /* 200ms：读鱼眼12路+轮速+航向 → OLED + 串口（循迹运行时自动跳过，保护控制环）*/

#endif /* __DISPLAY_APP_H */
