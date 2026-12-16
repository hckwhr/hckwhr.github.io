#ifndef __ENCODER_DRIVER_H
#define __ENCODER_DRIVER_H

#include "bsp/bsp_system.h"

/*
 * 外部中断模拟正交编码器驱动
 *
 * 硬件引脚 (SysConfig 配置为 GPIO INPUT + RISE 外部中断，
 * encoder_config() 加入 FALL 极性，实现双边沿 4× 解码):
 *   左轮 A相  M2A_IN : PB9
 *   左轮 B相  M2B_IN : PB8
 *   右轮 A相  M1A_IN : PB10
 *   右轮 B相  M1B_IN : PB11
 *
 *
 *   GPIO 模块 Name = ENCODER，Port = PORTB
 *   4个引脚命名: left_a(PB9)  left_b(PB8)  right_a(PB10)  right_b(PB11)
 *
 *
 *   ENCODER_PORT       -> GPIO_ENCODER_PORT        (GPIOB)
 *   ENCODER_INT_IIDX   -> GPIO_ENCODER_INT_IIDX
 *   ENCODER_left_a_PIN -> PB9  (M2A)
 *   ENCODER_left_b_PIN -> PB8  (M2B)
 *   ENCODER_right_a_PIN-> PB10 (M1A)
 *   ENCODER_right_b_PIN-> PB11 (M1B)
*/

/* ---- 宏映射 ---- */
#define ENCODER_PORT         (GPIOB)
#define ENCODER_INT_IIDX     (DL_INTERRUPT_GROUP1_IIDX_GPIOB)
#define ENCODER_left_a_PIN   (DL_GPIO_PIN_9)
#define ENCODER_left_b_PIN   (DL_GPIO_PIN_8)
#define ENCODER_right_a_PIN  (DL_GPIO_PIN_10)
#define ENCODER_right_b_PIN  (DL_GPIO_PIN_11)

/* ---- 机械参数 (按实际电机修改) ---- */
#define ENCODER_PRR   (13 * 28 * 4)  /* 每圈脉冲 = 编码器线数 × 减速比 × 倍频(4) */
#define PI            3.14159265f
#define WHEEL_D       6.5f           /* 车轮直径 cm */
#define WHEEL_C       (PI * WHEEL_D) /* 车轮周长 cm */
#define SAMPLE_TIME_S 0.01f          /* 采样周期 s，与调度器任务周期一致 (10ms) */

/* 编码器结构体 (与 ti_template 完全一致) */
typedef struct {
    uint8_t  id;           /* 编码器ID: 0=左轮 1=右轮 */
    uint8_t  reverse;      /* 方向反转: 0=正常 1=反转 */
    int16_t  count;        /* 当前采样周期计数值 */
    int32_t  total_count;  /* 累计总脉冲 */
    float    speed_cm_s;   /* 速度 cm/s */
} encoder;

extern encoder encoder_left;
extern encoder encoder_right;

/** 编码器任务，放入调度器 10ms 周期任务 */
void encoder_task(void);

/** 单个编码器数据更新，周期性调用 */
void encoder_update(encoder *enc);

/** 编码器初始化配置，在 main 中 Motor_Start() 之后调用 */
void encoder_config(void);

#endif /* __ENCODER_DRIVER_H */


