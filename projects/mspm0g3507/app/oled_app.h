#ifndef OLED_APP_H
#define OLED_APP_H

#include "bsp_system.h"
void oled_app_init(void);
void oled_task(void);
void oled_service_task(void);
int oled_printf(uint8_t x, uint8_t page, const char *format, ...);

#endif
