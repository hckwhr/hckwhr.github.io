// Author: 郝晨凯
/**
 * encoder.h —— 双轮增量编码器（GPIO 外部中断计数，08_M0转接板.md §四）
 *
 * G3507 全片只有 TIMG8 一个硬件 QEI，无法两轮对称硬件解码，故两轮统一走
 * GPIO 外部中断计数（对称，TICAR1 竞赛车同款）：
 *   左：A=PB11(上升沿中断) / B=PB10(输入)     右：A=PB9(上升沿中断) / B=PB8(输入)   均 PORTB
 *   A 相上升沿中断 → 读 B 相电平判方向（1x 单相解码）；ISR=GROUP1_IRQHandler(encoder.c)。
 *   使能：PA30(左)/PA29(右) 输出高 → 开 TXS0102 电平转换(OE 高有效)。
 * 生成宏(ENC_A_* / ENC_B_* / ENC_EN_* / ENC_A_INT_IRQN) 经 bsp/bsp_system.h 间接引入。
 */
#ifndef __ENCODER_H
#define __ENCODER_H

#include "bsp/bsp_system.h"

/* 独立打印开关：0=关（速度改由 display_task 统一采样打印，避免 read_clear 双消费）。 */
#define ENCODER_PRINT_TEST   0

void    encoder_init(void);               /* 开 TXS0102 使能 + A 相 GPIO 中断 NVIC，清零 */
int32_t encoder_get_left(void);           /* 读左轮累计计数（不清零） */
int32_t encoder_get_right(void);          /* 读右轮累计计数（不清零） */
void    encoder_clear(void);              /* 清零两轮计数 */
int32_t encoder_read_clear_left(void);    /* 读并清零（测速：脉冲/采样周期） */
int32_t encoder_read_clear_right(void);

/* ===== 编码器物理参数 —— ⚠必须与你实际电机匹配,否则 cm/s 全错、V_BASE 目标失去意义 =====
 * 当前按 GMR 500 线 + 减速比 28:1 + 外部中断 1x → 每圈 14000 计数;轮径 6.5cm(实测)。
 * ⚠ 若你的电机不是这套:例如常见 11 线霍尔×30:1(MG513)——硬件 QEI 4x 时 PPR≈1320,
 *   本工程的外部中断 1x 时≈330,与 14000 差一个量级!上车前务必据实改下面 4 个数。
 * 本工程用外部中断 1x 解码(只数 A 相上升沿)故倍频=1;若改硬件 QEI 4x 则填 4。 */
#define ENC_BASE_PPR        500        /* 编码器每转脉冲(线)数 —— 据实际电机改 */
#define ENC_GEAR_RATIO      28         /* 减速比 —— 据实际电机改 */
#define ENC_DECODE_MULT     1          /* 解码倍频：外部中断 1x（若改硬件 QEI 则填 4）*/
#define ENC_WHEEL_DIA_CM    6.5f       /* 车轮直径 cm（实测值）*/
#define ENC_SAMPLE_MS       5          /* 测速采样周期 ms（须与调度器里 encoder_speed_update 周期一致；5ms 对齐八字小车速度环）*/

/* 速度反馈一阶低通(EMA)系数 0~1：new = α·raw + (1-α)·old。越小越平滑但滞后越大。
 * 本车 1× 外部中断解码比八字小车 4× 硬件 QEI 噪 → 加此滤波，避免增量式 Kp=7 放大反馈毛刺成抽动。
 * 0.4 ≈ 平滑 ~2-3 拍(~15ms)，兼顾去噪与响应；还抽就降到 0.25，太肉就升到 0.6。*/
#define SPEED_EMA_ALPHA     0.2f

#define ENC_PULSES_PER_REV  ((float)(ENC_BASE_PPR * ENC_GEAR_RATIO * ENC_DECODE_MULT)) /* 每轮一圈计数 =14000 */
#define ENC_WHEEL_CIRC_CM   (ENC_WHEEL_DIA_CM * 3.14159265f)                            /* 周长 cm */
#define ENC_SAMPLE_S        (ENC_SAMPLE_MS / 1000.0f)

void  encoder_speed_update(void);           /* 调度器任务：每 ENC_SAMPLE_MS 采样算 cm/s（唯一 read_clear 处）*/
float encoder_get_speed_left_cms(void);     /* 左轮速度 cm/s（带符号，前进为正）*/
float encoder_get_speed_right_cms(void);    /* 右轮速度 cm/s */

#if ENCODER_PRINT_TEST
void    encoder_task(void);               /* 调度器任务：200ms 打印一次两轮速度 */
#endif

#endif /* __ENCODER_H */
