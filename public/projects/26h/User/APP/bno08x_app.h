// Author: 红尘客
/**
 * bno08x_app.h —— BNO085 九轴姿态传感器应用层
 *
 * ============================ 硬件 ============================
 * 插控制板「GYROSCOPE 槽 U29」（10pin），米醋二号 STM32F407 侧（原理图 V3 核对）：
 *   SCL  = G_SCL = **PB6**（I2C1_SCL）    SDA = G_SDA = **PB7**（I2C1_SDA）
 *   nRST = G_RST = **PD4**                INT = G_INT = **PD3**
 *   3V3 / GND 由槽位供给（⚠ 切勿接 5V，INT/RST 电平不匹配）
 * I2C1 上拉 R60/R61 = 4.7k → 3V3（板载，**不要再外加上拉**）。
 * I2C1 速率 **100kHz**（BNO085 在 100k 比 400k 稳，同平台实测）。
 *
 * ============================ I2C 地址 ============================
 * BNO085 由 ADR/DI 引脚决定：ADR=0(接地) → **0x4A**；ADR=1(接VCC) → **0x4B**。
 * `bno08x_hal.h` 里 `BNO080_DEFAULT_ADDRESS` 当前为 **0x4B**（同平台工程实测值）。
 * ⚠ 若上电打印 NO-ACK，先用 BNO_ScanAddr() 扫一遍，再改那个宏。
 * I2C1 上同时还有板载 ICM-20608(0x68) 与 AHT20(0x38)，地址均不冲突。
 *
 * ============================ 用法 ============================
 *   BNO_Init();                 // main/task_init 里调一次（内部含硬件复位 + 使能旋转向量）
 *   BNO_Task();                 // 调度器 10ms 周期调用
 *   float yaw = BNO_GetYaw();   // 相对上电起点的**连续**航向(度，可超 ±180、可累计圈数)
 *   BNO_YawReset();             // 把当前朝向记为 0°
 *
 * 说明：模块**内部已做九轴融合**，直接读四元数转欧拉角，**无需自己积分陀螺**。
 */
#ifndef __BNO08X_APP_H
#define __BNO08X_APP_H

#include "MyDefine.h"

/** 初始化：I2C 绑定 + 硬件复位(PD4) + 使能 Rotation Vector(100ms)。返回 0 = 成功 */
int8_t  BNO_Init(void);

/** 周期任务（建议 10ms）：有新数据则读四元数并转欧拉角 */
void    BNO_Task(void);

/**
 * @brief 相对上电起点的航向，**范围 [-180°, +180°)**
 * @note  这是默认 getter：人读、OLED 显示、常规判向都用它。
 *        车头朝起始方向 = 0°，右转为正 / 左转为负（实际极性以上车实测为准）。
 */
float   BNO_GetYaw(void);

/**
 * @brief 相对上电起点的**连续**航向（度）：已去环绕，可超 ±180、可累计圈数
 * @note  只有需要"转了几圈"或角度环要跨 ±180 接缝时才用；
 *        普通显示/判向请用 BNO_GetYaw()。
 *        连续化状态在 BNO_Task() 里按固定 10ms 更新，与本函数调用频率无关。
 */
float   BNO_GetYawContinuous(void);

/** 绝对横滚 / 俯仰（度） */
float   BNO_GetRoll(void);
float   BNO_GetPitch(void);

/** 把当前朝向记为 0°（重新捕获初始航向 + 清连续化状态） */
void    BNO_YawReset(void);

/** 1 = 最近 BNO_TIMEOUT_MS 内收到过新数据（在线判据） */
uint8_t BNO_IsReady(void);

/** 扫描 I2C1 上 0x08~0x77，把应答地址打到调试串口（定位 BNO 真实地址 0x4A/0x4B） */
void    BNO_ScanAddr(void);

#endif /* __BNO08X_APP_H */
