#ifndef __GRAY_APP_H
#define __GRAY_APP_H



#include "bsp/bsp_system.h" 



void gray_init(void);
void Gray_Task(void);
void gray_calibrate(void);
extern float g_line_position_error;
extern uint8_t TrackN;
#endif
