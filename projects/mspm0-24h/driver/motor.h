// Author: 红尘客
/**
 * motor.h —— 编码电机驱动（DRV8871 双 PWM 单 H 桥）
 *
 * 硬件严格依据米醋二号《08_M0转接板.md §四》+《02_控制板.md》，勿改：
 *   左电机 = TIMG7：C0(PB15)=AIN2 / C1(PB16)=AIN1
 *   右电机 = TIMA1：C0(PB2) =BIN2 / C1(PB3) =BIN1
 *   DRV8871 真值表：IN1=PWM/IN2=0→正转; IN1=0/IN2=PWM→反转; 双0→滑行; 双1→刹车
 *
 * ★占空比抽象（采用逐飞 zf_driver_pwm 思路）：对外统一用**归一标度** MOTOR_DUTY_MAX(=10000=100.00%)，
 *   与定时器实际周期(empty.syscfg 的 PWM timerCount)**解耦**——motor.c 内部读定时器 LOAD 按比例
 *   换算成比较值，改 syscfg 的 PWM period 也不必动本驱动。符号表方向（正=前进）。
 *   生成宏(PWM_MOTOR_L_INST / GPIO_PWM_MOTOR_L_C0_IDX …) 经 bsp/bsp_system.h → ti_msp_dl_config.h
 *   间接引入，本头不直接 include 厂商 HAL。
 */
#ifndef __MOTOR_H
#define __MOTOR_H

#include "bsp/bsp_system.h"

/* 归一占空比满量程（逐飞 PWM_DUTY_MAX 同款约定）：10000 = 100.00%，分辨率 0.01%。
 * 与定时器周期无关——motor.c 内部按 LOAD 换算 + 干净 0%/100% 处理，故改 syscfg
 * 的 timerCount 不必动这里；上层命令空间也不再被硬件周期绑死。 */
#define MOTOR_DUTY_MAX   10000

void motor_init(void);                        /* 启动两路 PWM，初始置滑行(0)               */
void motor_left(int16_t duty);                /* 左轮 [-MOTOR_DUTY_MAX,+MOTOR_DUTY_MAX]，符号=方向 */
void motor_right(int16_t duty);               /* 右轮 同上                                 */
void motor_set(int16_t left, int16_t right);  /* 同时设左右轮                             */
void motor_brake(void);                       /* 双通道拉满 = 刹车（IN1=IN2=1）           */
void motor_coast(void);                       /* 双通道置 0 = 滑行（IN1=IN2=0）           */

#endif /* __MOTOR_H */
