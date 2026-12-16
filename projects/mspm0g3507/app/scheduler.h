#ifndef __SCHEDULER_H
#define __SCHEDULER_H

#include "bsp/bsp_system.h"

void scheduler_init(void);
void scheduler_run(void);
void DL_Delay(uint32_t delayMs);

#endif
