#ifndef __OLED_APP_H_
#define __OLED_APP_H_

#include "mydefine.h"

void my_oled_init(void);
void oled_task(void);
int oled_printf(uint8_t x, uint8_t y, const char *format, ...);

#endif
