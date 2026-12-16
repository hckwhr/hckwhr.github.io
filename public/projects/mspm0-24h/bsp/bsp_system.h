// Author: 郝晨凯
/**
 * bsp_system.h —— 一站式总头文件（米醋框架招牌）
 * 所有 .c 只需 #include "bsp/bsp_system.h" 即可拿到全部依赖。
 * 新增 app/driver 模块时，把它的 .h 加到下面对应分区即可。
 *
 * 注意：本头与 driver/scheduler.h、app 下各 _app.h 互相 #include，
 *       全部靠各自的 include guard 防重入（米醋课程同款结构，可正常编译）。
 */
#ifndef __BSP_SYSTEM_H
#define __BSP_SYSTEM_H

/* ---- C 标准库 ---- */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---- SysConfig / DriverLib 生成 ---- */
#include "ti_msp_dl_config.h"

/* ---- app 层（业务任务） ---- */
#include "app/led_app.h"
#include "app/usart_app.h"
#include "app/display_app.h"    /* OLED 显示 + 唯一传感采样器 */
#include "app/gyro_app.h"       /* 六轴模块集成层（yaw 读取，替换原 BNO080）*/
#include "app/keytest_app.h"    /* 按键电机验证（默认不注册，手测电机时启用）*/
#include "app/mission_app.h"    /* H题任务状态机（角度环直线 + 鱼眼循弧 + 三键菜单 + 声光）*/

/* ---- driver 层（框架底座 + 硬件抽象） ---- */
#include "driver/scheduler.h"
#include "driver/ringbuffer.h"
#include "driver/motor.h"       /* DRV8871 编码电机双 PWM（TIMG7/TIMA1）*/
#include "driver/encoder.h"     /* 双轮编码器外部中断计数（PORTB A相中断）*/
#include "driver/pid.h"         /* 通用位置式 PID（速度环/循迹环共用）*/
#include "driver/fisheye.h"     /* 鱼眼循迹模块 Path Fish（UART1: TX=PB6/RX=PA9, 115200）*/
#include "driver/i2c_bsp.h"     /* MSPM0 I2C 阻塞读写（OLED/BNO 复用）*/
#include "driver/oled.h"        /* SSD1306 128x32 OLED（I2C0）*/
#include "driver/sixaxis.h"     /* 六轴融合模块 I2C 驱动（0x48@I2C1，原 BNO 孔位）*/

/* 全局 1ms 心跳（driver/scheduler.c 定义，SysTick 递增） */
extern volatile uint32_t uwTick;

#endif /* __BSP_SYSTEM_H */
