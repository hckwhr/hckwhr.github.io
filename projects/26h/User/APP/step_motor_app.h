#ifndef __APP_MOTOR_H_
#define __APP_MOTOR_H_

#include "MyDefine.h"

#define MOTOR_X_ADDR        0x01          // X轴电机地址
#define MOTOR_Y_ADDR        0x01          // Y轴电机地址
#define MOTOR_X_UART        huart2        // X轴电机串口 xia
#define MOTOR_Y_UART        huart4        // Y轴电机串口 shang
#define MOTOR_MAX_SPEED     15            // 电机最大转速(RPM)
#define MOTOR_ACCEL         0             // 电机加速度(0表示直接启动)
#define MOTOR_SYNC_FLAG     false         // 电机同步标志
#define MOTOR_MAX_ANGLE     50            // 电机最大角度限制(±50°)

void Step_Motor_Init(void);
void Step_Motor_Set_Pwm(int32_t x_distance, int32_t y_distance);
void Step_Motor_Set_Speed(float x_rpm, float y_rpm);
void Step_Motor_Stop(void);

#endif 

