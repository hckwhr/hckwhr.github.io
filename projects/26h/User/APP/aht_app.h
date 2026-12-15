#ifndef __AHT_APP_H
#define __AHT_APP_H

#include "MyDefine.h"

HAL_StatusTypeDef bsp_aht20_init(void);
void aht20_task(MultiTimer *timer, void *userData);


#endif

