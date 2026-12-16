#ifndef __BNO080_APP_H__
#define __BNO080_APP_H__

#include "driver/bno08x_hal.h"

extern BNO080_Euler bno080_euler;

void my_bno080_init(void);
void bno080_task(void);

#endif
