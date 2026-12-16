// Author: 郝晨凯
/**
 * gyro_app.h —— 六轴模块集成层（替换原 BNO080）
 *   gyro_init()  开机探测 0x48 是否在线
 *   gyro_task()  调度器周期读角度 → 存 yaw/roll/pitch
 *   get_yaw()    相对起始航向、★连续累加(可超±180,累计圈,对齐参考 BNO080),供显示/PID
 * 对外接口名与旧 BNO 版尽量对齐(get_yaw/get_roll/get_pitch/yaw_reset),方便 display_app 无痛切换。
 */
#ifndef __GYRO_APP_H
#define __GYRO_APP_H

#include "bsp/bsp_system.h"

void    gyro_init(void);        /* 探测 0x48 + 打印首帧(须在 __enable_irq 之后:用 DL_Delay/I2C) */
void    gyro_task(void);        /* 调度器任务:读角度 → 更新 yaw/roll/pitch */
float   get_yaw(void);          /* 相对起始航向角(度),★连续累加(可超±180,累计圈) */
float   get_roll(void);         /* 横滚(度,绝对) */
float   get_pitch(void);        /* 俯仰(度,绝对) */
uint8_t gyro_is_ready(void);    /* 1=最近一次读成功(0x48 在线) */
void    yaw_reset(void);        /* 软件把当前朝向记为 0° */

#endif /* __GYRO_APP_H */
