#ifndef CAR_PID_TUNE_H
#define CAR_PID_TUNE_H
#include "main.h"

void tune_rx_init(void);
void tune_rx_idle(uint16_t size);
void tune_poll(void);
void tune_sample(float left_pwm, float right_pwm);
#endif
