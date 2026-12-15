#ifndef __LED_DRIVER_H_
#define __LED_DRIVER_H_

#include "mydefine.h"

void led_disp(uint8_t* led_buf);

/* 蜂鸣器（声光提示的「声」）：外接有源蜂鸣器到空闲脚 PE6 */
void buzzer_init(void);       // 初始化蜂鸣器脚
void buzzer_set(uint8_t on);  // on!=0 响，on==0 静音

#endif
