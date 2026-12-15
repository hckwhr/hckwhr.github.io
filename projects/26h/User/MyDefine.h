#ifndef __MYDEFINE_H
#define __MYDEFINE_H

#include "stdlib.h"
#include "stdio.h"
#include "string.h"
#include "stdarg.h"
#include <stdint.h>
#include <stdbool.h>

#include "main.h"
#include "gpio.h"
#include "usart.h"
#include "i2c.h"
#include "tim.h"

#include "ringbuffer.h"
#include "MultiTimer.h"
#include "pid.h"
#include "ebtn.h"

#include "gd25qxx.h"
#include "motor_driver.h"
#include "motor_app.h"
#include "uart_driver.h"
#include "key_driver.h"
#include "hardware_iic.h"
#include "gray_app.h"
#include "key_app.h"
#include "uart_app.h"
#include "task.h"

#include "oled.h"
#include "oled_driver.h"
#include "oled_app.h"
#include "Emm_driver.h"
#include "step_motor_app.h"
#include "driver_aht20.h"
#include "aht_app.h"

/* ===================== 移植新增模块（须排在 tim.h/i2c.h 之后） ===================== */
#include "encoder_driver.h"   /* TIM3/TIM4 硬件 4× 编码器 */
#include "encoder_app.h"      /* 左右轮实例 + 5ms 采样 */
#include "fisheye.h"          /* 鱼眼循迹 Path Fish（I2C 0x48，PC4/PC5 软 I2C） */
#include "bno08x_app.h"       /* BNO085 九轴（I2C1，0x4B，RST=PD4/INT=PD3） */
#include "control_app.h"      /* 速度环 + 循线环 串级控制 */
#include "ctrl_tick.h"        /* 控制环硬节拍：TIM2 1ms 中断 → 每 5ms 跑控制律 */
#include "zigbee.h"           /* 双车无线链路（CC2530 透传，UART5=控制板蓝牙口 H9） */
#include "comm_app.h"         /* 双车协同应用层（心跳/在线检测/丢包统计） */
#include "ballcam_app.h"    /* ★MaixCAM2 钢珠位置接收（USART6/CAM口，10B协议）*/
#include "bar_app.h"        /* ★摆杆球杆闭环（Emm_V5 步进走 UART4/STEP1口）*/
#include "bar_cascade.h"    /* cascade speed control */
#include "mission_app.h"   /* mission state machine: KEY1 reset / KEY2 select / KEY3 start / KEY4 stop */
#include "step_calib.h"       /* 步进行程标定：按键点动 + OLED 显示脉冲数 */
#include "display_app.h"      /* OLED 单页：Yaw(±180) + 12 路循迹 / 链路测试 */

/* ===================== 任务周期（ms） ===================== */
#define UART_TASK_TIME 10
#define OLED_TASK_TIME 100
#define KEY_TASK_TIME 15
#define GRAY_TASK_TIME 20
#define MOTOR_TASK_TIME 30
#define AHT20_TASK_TIME 200

/* ★控制链的**真实周期**不在这里 —— 它由 TIM2 硬件中断给（ctrl_tick.h 的
 *   CTRL_TICK_DIV = 5ms）。协作式 MultiTimer 保证不了节拍：主循环里的
 *   OLED(13ms)/printf/BNO-I2C 会把控制环推到 5~20ms 抖，位置式 PID 的
 *   Ki/Kd 隐含 dt=5ms，dt 一抖输出就跳变 → 车轮发卡。详见 ctrl_tick.h。
 *
 * 下面两个只管**主循环**里的轻量部分：
 *   ENCODER_TASK_TIME —— 已废弃（采样在 TIM2 ISR 里做），保留仅为兼容旧引用
 *   CONTROL_TASK_TIME —— Control_Task 只剩按键/日志/停车兜底，20ms 足够 */
#define ENCODER_TASK_TIME  5
#define CONTROL_TASK_TIME  20
#define FISHEYE_TASK_TIME  100  /* 鱼眼数据由 UART4 中断实时收，本任务只做诊断打印 */
#define BNO_TASK_TIME      20   /* BNO085 只 100ms 上报一次，10ms 轮询是 10 倍过采样，白占控制节拍 */
#define DISP_TASK_TIME     20   /* 20ms 扫 KEY3 切页；内部 8 分频（160ms）才刷屏 */
#define COMM_TASK_TIME     COMM_HEARTBEAT_MS   /* 双车心跳（200ms） */

#endif // __mydefine_h__
