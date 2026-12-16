#ifndef __STEP_MOTOR_H
#define __STEP_MOTOR_H

#include <stdbool.h>
#include <stdint.h>

#include "ti_msp_dl_config.h"

/* 电机UART映射：优先使用SysConfig生成的实例。 */
/*
 * SysConfig实例命名为UART_MOTOR_X和UART_MOTOR_Y后，
 * 自动使用生成的UART_MOTOR_X_INST和UART_MOTOR_Y_INST。
 * 回退值仅用于配置完成前的编译检查，禁止直接用于上板运行。
 */
#ifdef UART_MOTOR_X_INST
#define MOTOR_X_UART        UART_MOTOR_X_INST
#else
#define MOTOR_X_UART        UART1
#endif

#ifdef UART_MOTOR_Y_INST
#define MOTOR_Y_UART        UART_MOTOR_Y_INST
#else
#define MOTOR_Y_UART        UART3
#endif

/* 电机地址与运动参数。 */
#define MOTOR_X_ADDR        (0x02U)
#define MOTOR_Y_ADDR        (0x01U)
#define MOTOR_MAX_SPEED     (1000U)  /* 速度模式100%对应的命令速度 */
#define MOTOR_POSITION_SPEED (500U)  /* 位置模式运行速度，单位RPM */
#define MOTOR_ACCEL         (0U)     /* 0表示直接启动，不使用曲线加减速 */
#define MOTOR_SYNC_FLAG     (false)  /* 独立串口不启用多机同步 */
#define MOTOR_MAX_ANGLE     (50.0f)  /* 位置命令角度限制 */
#define MOTOR_PULSES_PER_REV (3200U) /* 必须与驱动器细分设置一致 */

/* EMM V5.0支持的原点回零模式。 */
typedef enum
{
    STEP_MOTOR_HOME_NEAREST = 0U,   /* 单圈就近回零 */
    STEP_MOTOR_HOME_DIRECTION = 1U, /* 单圈方向回零 */
    STEP_MOTOR_HOME_SENSORLESS = 2U,/* 多圈无限位碰撞回零 */
    STEP_MOTOR_HOME_ENDSTOP = 3U    /* 多圈限位开关回零 */
} StepMotor_HomeMode_t;

/* 双轴步进电机应用接口。 */
/** @brief 使能两个电机并发送立即停止命令。 */
void Step_Motor_Init(void);

/**
 * @brief 按百分比设置两个电机的速度模式。
 * @param x_percent X轴速度百分比，范围-100到100。
 * @param y_percent Y轴速度百分比，范围-100到100。
 */
void Step_Motor_Set_Speed(int8_t x_percent, int8_t y_percent);

/**
 * @brief 按角度设置两个电机的位置模式。
 * @param x_angle X轴目标角度，自动限制到正负MOTOR_MAX_ANGLE。
 * @param y_angle Y轴目标角度，自动限制到正负MOTOR_MAX_ANGLE。
 * @param absolute false为相对位置，true为绝对位置。
 */
void Step_Motor_Set_Position(float x_angle, float y_angle, bool absolute);

/** @brief 清除两个电机的当前位置角度、位置误差和脉冲计数。 */
void Step_Motor_Clear_Position(void);

/**
 * @brief 将两个电机当前机械位置设置为单圈回零原点。
 * @param save false仅本次上电有效，true保存到驱动器。
 */
void Step_Motor_Set_Origin(bool save);

/**
 * @brief 触发两个电机执行指定回零模式。
 * @param mode 回零模式，见StepMotor_HomeMode_t。
 */
void Step_Motor_Home(StepMotor_HomeMode_t mode);

/** @brief 强制中断两个电机正在执行的回零动作。 */
void Step_Motor_Interrupt_Home(void);

/**
 * @brief 设置通讯速度命令是否采用0.1RPM单位。
 * @param save false仅本次上电有效，true保存到驱动器。
 * @param enable false为1RPM单位，true为0.1RPM单位。
 */
void Step_Motor_Set_Speed_Scale(bool save, bool enable);

/** @brief 立即停止两个电机。 */
void Step_Motor_Stop(void);

#endif

