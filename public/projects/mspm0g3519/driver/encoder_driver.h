#ifndef __ENCODER_DRIVER_H
#define __ENCODER_DRIVER_H

#include "bsp/bsp_system.h"

/*
 * 硬件 QEI 编码器驱动
 *
 * 功能说明：
 *   本模块使用 MSPM0 的 QEI（Quadrature Encoder Interface，正交编码器接口）
 *   硬件计数功能读取左右轮编码器脉冲，并在固定采样周期内计算：
 *     1. 当前周期增量脉冲数 count；
 *     2. 上电后的累计脉冲数 total_count；
 *     3. 由脉冲数换算得到的轮速 speed_cm_s。
 *
 * 通道映射（以 ti_msp_dl_config.h 中 SysConfig 生成结果为准）：
 *   左轮：QEI_0 = TIMG9，PHA = PB7， PHB = PB9。
 *   右轮：QEI_1 = TIMG8，PHA = PB10，PHB = PB11。
 *
 * 使用约定：
 *   1. SysConfig 必须先完成 QEI 外设、GPIO 复用和计数模式配置。
 *   2. main 中应先调用 SYSCFG_DL_init()，再调用 encoder_config()。
 *   3. encoder_task() 默认按 10ms 周期放入调度器，采样周期必须与
 *      SAMPLE_TIME_S 保持一致，否则 speed_cm_s 的物理单位会失准。
 *   4. 本驱动只读取硬件计数器并计算速度，不修改 QEI 的底层配置。
 */

/* SysConfig 生成的 QEI 外设实例映射。 */
#define ENC_LEFT_INST    QEI_0_INST   /* 左轮 QEI 实例：TIMG9 */
#define ENC_RIGHT_INST   QEI_1_INST   /* 右轮 QEI 实例：TIMG8 */

/* 机械与采样参数。 */
#define ENCODER_PRR   (13 * 28 * 4)  /* 单轮转一圈对应的计数值：编码器线数 × 减速比 × QEI 4 倍频 */
#define PI            3.14159265f
#define WHEEL_D       6.5f           /* 车轮直径，单位 cm */
#define WHEEL_C       (PI * WHEEL_D) /* 车轮周长，单位 cm */
#define SAMPLE_TIME_S 0.01f          /* 编码器采样周期，单位 s；0.01s = 10ms */

typedef struct {
    uint8_t  id;           /* 编码器编号：0 = 左轮，1 = 右轮；同时作为 enc_prev[] 和 Data_MotorEncoder[] 的下标 */
    uint8_t  reverse;      /* 方向修正标志：0 = 保持硬件计数方向，1 = 软件取反；用于统一左右轮前进方向 */
    int16_t  count;        /* 当前采样周期内的增量计数；正负号表示轮子转动方向 */
    int32_t  total_count;  /* 从 encoder_config() 清零后累计的总计数；可用于路程估算或调试观察 */
    float    speed_cm_s;   /* 当前轮速，单位 cm/s；由 count、车轮周长和采样周期换算得到 */
} encoder;

extern encoder encoder_left;
extern encoder encoder_right;

/*
 * 编码器周期任务。
 *
 * 调用位置：
 *   放入 10ms 调度器任务中周期调用。
 *
 * 行为：
 *   依次更新左右轮编码器数据，并通过串口输出当前周期计数和速度，
 *   便于现场调试电机方向、编码器接线和速度闭环效果。
 */
void encoder_task(void);

/*
 * 更新单个编码器对象。
 *
 * 参数：
 *   enc：待更新的编码器对象，必须指向 encoder_left 或 encoder_right。
 *
 * 行为：
 *   读取对应 QEI 硬件计数器，与上一次采样值做差，得到当前 10ms 周期
 *   增量计数；随后完成方向修正、累计计数、速度换算，并把原始增量
 *   写入 Data_MotorEncoder[] 供电机控制层使用。
 */
void encoder_update(encoder *enc);

/*
 * 编码器模块初始化。
 *
 * 调用位置：
 *   必须在 SYSCFG_DL_init() 之后调用，确保 QEI 外设实例已经初始化。
 *
 * 行为：
 *   初始化左右轮 encoder 结构体，清零周期计数、累计计数和速度；
 *   同时记录当前硬件计数器值作为差分基准，避免第一次 update 时
 *   把上电后的历史计数误认为一个采样周期内的增量。
 */
void encoder_config(void);

#endif /* __ENCODER_DRIVER_H */