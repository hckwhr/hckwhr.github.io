#ifndef __LED_APP_H__
#define __LED_APP_H__

#include "ti_msp_dl_config.h"
#include "bsp/bsp_system.h"
// 使用三目运算符，纯表达式，零分支语句。STATE非0置高，为0拉低
#define PIN_WRITE(PORT, PIN, STATE)  ((STATE) ? DL_GPIO_setPins(PORT, PIN) : DL_GPIO_clearPins(PORT, PIN))

#define LED1_PORT   GPIOB
#define LED1_PIN    DL_GPIO_PIN_1

#define LED2_PORT   GPIOA
#define LED2_PIN    DL_GPIO_PIN_23

#define LED3_PORT   GPIOB
#define LED3_PIN    DL_GPIO_PIN_14

#define LED4_PORT   GPIOA
#define LED4_PIN    DL_GPIO_PIN_7



void led_disp(uint8_t *ucLed);
void led_task(void);

#endif