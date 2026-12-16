#ifndef __KEY_APP_H__
#define __KEY_APP_H__

#include "ti_msp_dl_config.h"
#include "bsp/bsp_system.h"
#define KEY2_PORT   GPIOB
#define KEY2_PIN    DL_GPIO_PIN_24

#define KEY3_PORT   GPIOA
#define KEY3_PIN    DL_GPIO_PIN_27

#define KEY4_PORT   GPIOA
#define KEY4_PIN    DL_GPIO_PIN_26


extern uint8_t key_val;
extern uint8_t key_old;
extern uint8_t key_down;
extern uint8_t key_up;

void key_task(void);
uint8_t key_read(void);

#endif