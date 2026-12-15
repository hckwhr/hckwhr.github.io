#ifndef __MOTOR_APP_H_
#define __MOTOR_APP_H_

#include "mydefine.h"
#include "motor_driver.h"

void Motor_Init(void);
void motor_set_l(float speed);
void motor_set_r(float speed);
void motor_break(void);

#endif
