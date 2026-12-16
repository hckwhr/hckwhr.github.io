#ifndef __BSP_SYSTEM_H
#define __BSP_SYSTEM_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ti_msp_dl_config.h"

#include "app/led_app.h"
#include "app/key_app.h"
#include "app/usart_app.h"
#include "app/jy901s_app.h"
#include "app/bno080_app.h"
#include "app/oled_app.h"
#include "app/adc_app.h"
#include "app/dac_timer.h"
#include "app/gray_app.h"
#include "app/pid_app.h"
#include "app/scheduler.h"
#include "app/step_motor.h"

#include "driver/No_Mcu_Gray.h"
#include "driver/encoder_driver.h"
#include "driver/motor_drv8871.h"
#include "driver/ringbuffer.h"
#include "driver/pid.h"
#include "driver/oled.h"
#include "driver/oled_bmp.h"
#include "bno08x_hal.h"
#include "Emm_V5.h"
#include "iic_driver.h"
#include "SEGGER_RTT.h"
 
extern volatile uint32_t uwTick;

#endif
