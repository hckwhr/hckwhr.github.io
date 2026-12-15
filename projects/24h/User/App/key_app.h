#ifndef __KEY_APP_H_
#define __KEY_APP_H_

#include "mydefine.h"
#include "key_driver.h"
#include "motor_app.h"

void key_task(void);
void drv8871_test_suite(void);
void test_drv8871_optimization(void);
void test_gpio_mode_switching(void);
void test_fast_decay_pwm_fix(void);

#endif
