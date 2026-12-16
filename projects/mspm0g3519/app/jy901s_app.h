#ifndef __JY901S_APP_H__
#define __JY901S_APP_H__

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include "driver/jy901s_drive.h"
#include "ti_msp_dl_config.h"

#ifndef JY901S_APP_DEFAULT_SENSOR_UART
#ifdef UART_JY901S_INST
#define JY901S_APP_DEFAULT_SENSOR_UART   UART_JY901S_INST
#else
#define JY901S_APP_DEFAULT_SENSOR_UART   NULL
#endif
#endif

#ifndef JY901S_APP_DEFAULT_DEBUG_UART
#define JY901S_APP_DEFAULT_DEBUG_UART    UART_0_INST
#endif

extern float Yaw;
extern uint8_t Yaw_Update;

void jy901s_app_init(UART_Regs *sensor_uart, UART_Regs *debug_uart);
void jy901s_app_init_default(void);
void jy901s_app_task(void);
void jy901s_app_input_byte(uint8_t byte);
void jy901s_app_input_buffer(const uint8_t *buffer, uint16_t length);
uint8_t jy901s_app_get_angle(jy901s_angle_t *angle);
float jy901s_app_yaw_to_360(float yaw);
uint8_t jy901s_app_get_yaw_360(float *yaw);

bool jy901s_app_config_angle_best_effort(void);
bool jy901s_app_start_mag_calibration(void);
bool jy901s_app_stop_mag_calibration_and_save(void);
bool jy901s_app_set_reference_angle(void);
bool jy901s_app_z_angle_zero(void);

#endif

