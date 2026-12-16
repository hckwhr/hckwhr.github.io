// Author: 郝晨凯
/**
 * led_app.h —— 米醋 M0 转接板 4×LED（08_M0转接板.md §四：低电平点亮）
 *   LED1=PB1 / LED2=PA23 / LED3=PB14 / LED4=PA7
 *   低有效：clearPins=亮，setPins=灭，togglePins=翻转。
 * 引脚宏在此硬定义（与 empty.syscfg 物理引脚一致，改一处必同步另一处）；
 * 厂商类型(GPIOA/GPIOB/DL_GPIO_*) 经 bsp/bsp_system.h 间接引入，app 头不直接 include 厂商 HAL。
 * 注：换回天猛星裸板时，改用板载唯一用户 LED = PB22（GPIOB，高电平点亮）。
 */
#ifndef __LED_APP_H__
#define __LED_APP_H__

#include "bsp/bsp_system.h"

#define LED1_PORT   GPIOB
#define LED1_PIN    DL_GPIO_PIN_1     /* PB1  */
#define LED2_PORT   GPIOA
#define LED2_PIN    DL_GPIO_PIN_23    /* PA23 */
#define LED3_PORT   GPIOB
#define LED3_PIN    DL_GPIO_PIN_14    /* PB14 */
#define LED4_PORT   GPIOA
#define LED4_PIN    DL_GPIO_PIN_7     /* PA7  */

/* 低有效操作宏（亮=拉低，灭=拉高） */
#define LED_ON(port, pin)      DL_GPIO_clearPins((port), (pin))
#define LED_OFF(port, pin)     DL_GPIO_setPins((port), (pin))
#define LED_TOGGLE(port, pin)  DL_GPIO_togglePins((port), (pin))

void led_task(void);   /* 调度器任务：翻转 LED1 → 心跳，证明框架跑通 */

#endif /* __LED_APP_H__ */
