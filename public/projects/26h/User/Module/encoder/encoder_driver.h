// Author: 红尘客
/**
 * encoder_driver.h —— 双轮增量编码器（**STM32F407 硬件编码器模式，4 倍频**）
 *
 * ============================ 硬件 ============================
 * 米醋二号控制板「编码电机」接口，控制板原理图 V3 逐行核对：
 *   左轮：M1A = **PB4**(TIM3_CH1) / M1B = **PB5**(TIM3_CH2)  → **TIM3** 编码器模式
 *   右轮：M2B = **PD12**(TIM4_CH1) / M2A = **PD13**(TIM4_CH2) → **TIM4** 编码器模式
 * 两个定时器都由 CubeMX 配成 `TIM_ENCODERMODE_TI12`（A/B 双相都计边沿 = **4 倍频**），
 * ARR = 65535、PSC = 0。
 *
 * ★ 接插件配对（决定"哪个 PWM 配哪个编码器"，原理图第 2 页 ENCODER_MOTOR 区实证）：
 *     U39 = AOUT1/AOUT2(DRV8871 U36 输出) + M1A/M1B(编码器)  → **A 组电机 ↔ TIM3**
 *     U38 = BOUT1/BOUT2(DRV8871 U37 输出) + M2A/M2B(编码器)  → **B 组电机 ↔ TIM4**
 *   同一台电机的动力线与编码线走同一个 8pin 接插件，故配对唯一确定。
 *   本工程约定：**左轮 = A组PWM(TIM1_CH1/CH2) + TIM3 编码器**
 *               **右轮 = B组PWM(TIM1_CH3/CH4) + TIM4 编码器**
 *   ⚠ 配错 = 速度环反馈接到另一个轮上，闭环必然发散。
 *
 * ⚠ PB4 是 F407 的 NJTRST：必须 `SYS → Debug = Serial Wire`（模板 ioc 已配）才能作 TIM3_CH1。
 *
 * ============================ 与 MSPM0 源工程的差异 ============================
 * 源工程（MSPM0G3507）全片只有一个硬件 QEI，两轮对称做不了，故用 GPIO 外部中断 **1×** 计数；
 * 本工程 F407 有 TIM3/TIM4 两个完整编码器接口 → **4× 硬件正交解码**：
 *   · 分辨率 ×4，且 CPU 零中断负担
 *   · 噪声远低于 1× 外部中断 → EMA 滤波系数可放宽（源工程 0.2 → 本工程 0.5）
 *   · 每圈计数从 14000 变 56000 → **速度环增益必须重新整定**，不能照抄源工程
 */
#ifndef __ENCODER_DRIVER_H
#define __ENCODER_DRIVER_H

#include "MyDefine.h"

/* ===================== 机械参数 —— ⚠ 上车必须核实 ===================== */

/** 编码器线数（GMR 每转脉冲） */
#define ENC_BASE_PPR        500
/** 减速比 */
#define ENC_GEAR_RATIO      28
/** 解码倍频：硬件编码器 TI12 模式 = **4** */
#define ENC_DECODE_MULT     4
/** 每圈总计数 = 500 × 28 × 4 = 56000 */
#define ENCODER_PPR         ((float)(ENC_BASE_PPR * ENC_GEAR_RATIO * ENC_DECODE_MULT))

/**
 * 车轮直径（cm）。
 * ⚠ MSPM0 源工程写 6.5cm、24_h_ok_bno08x 工程写 8.5cm（MG513XL 配 85mm 轮）——**两者不一致**。
 *   本工程取 8.5（同平台 STM32 实测工程），**上车前请用卡尺实测校正**。
 */
#define WHEEL_DIAMETER_CM   8.5f

#ifndef ENC_PI
#define ENC_PI              3.14159265f
#endif
#define WHEEL_CIRCUMFERENCE_CM  (WHEEL_DIAMETER_CM * ENC_PI)

/**
 * 采样周期（秒）——**直接用作测速的除数**，不再实测（见 encoder_driver.c 说明）。
 * ⚠ 必须与 ctrl_tick.h 的 CTRL_TICK_DIV 一致：TIM2 每 1ms 中断、5 分频 → 5ms。
 *   改了那边这里必须同步改，否则速度读数会整体缩放，PID 增益全部失准。
 */
#define ENC_SAMPLING_TIME_S 0.005f

/**
 * 速度一阶低通(EMA)系数 0~1：new = α·raw + (1-α)·old。越小越平滑但滞后越大。
 * 硬件 4× 正交解码本身噪声低 → 0.5 足够（源工程 1× 外部中断才需要 0.2 重滤波）。
 * 反馈毛刺大就调小，响应太肉就调大（1.0 = 关闭滤波）。
 */
#define ENC_SPEED_EMA_ALPHA 0.5f

/* ===================== 数据结构 ===================== */
typedef struct
{
    TIM_HandleTypeDef *htim;        /* 绑定的编码器定时器（htim3 / htim4） */
    uint8_t  reverse;               /* 计数方向取反：0=不反，1=取反（安装镜像/接线对调时用） */
    int16_t  count;                 /* 本采样周期内的增量计数（带符号） */
    int32_t  total_count;           /* 累计计数（里程用，不清零） */
    float    speed_cm_s;            /* 速度 cm/s（已 EMA 滤波，前进为正） */
    float    speed_raw_cm_s;        /* 速度 cm/s（未滤波，调参/诊断用） */
    uint32_t last_tick;             /* 上次更新时刻（真实 dt 用） */
} Encoder_t;

/* ===================== 接口 ===================== */

/** 初始化并启动编码器（HAL_TIM_Encoder_Start + 清零） */
void Encoder_Driver_Init(Encoder_t *enc, TIM_HandleTypeDef *htim, uint8_t reverse);

/**
 * @brief 周期更新（每 5ms 调一次）：读计数 → 清零 → 累加里程 → 算 cm/s
 * @note  用 **真实 uwTick 差值**做分母，而不是假设固定 5ms。
 *        协作式调度里本拍若被长任务（串口打印/OLED 全刷）挤兑，实际间隔会 >5ms，
 *        用真实 dt 换算速度反馈就不会因此产生尖峰。
 */
void Encoder_Driver_Update(Encoder_t *enc);

/** 清零累计里程与增量 */
void Encoder_Driver_Reset(Encoder_t *enc);

#endif /* __ENCODER_DRIVER_H */
