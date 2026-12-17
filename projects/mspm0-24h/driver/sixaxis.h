// Author: 红尘客
/**
 * sixaxis.h —— 米醋六轴融合模块(内置 MSPM0G3507) I2C 主机侧驱动
 *
 * 接在原 BNO080 同孔位：I2C1 SDA=PA16 / SCL=PA17（复用 I2C_BNO_INST，100kHz）。
 * 设备地址 0x48（7-bit）。数据/命令协议来自厂家《6轴数据手册(iic通信)》+ GyroPID/board.c 缩放：
 *
 *   读: 写 1 字节 TYPE → 读 8 字节(4×int16,小端)。
 *     TYPE 0xAA=角速度(/32768*2000 °/s)  0xBB=角度 Roll/Pitch/Yaw(/32768*180 °)
 *          0xCC=加速度  0xDD=四元数
 *   写命令: [reg, dataL, dataH]（I2C 无 0x55AA 前缀,那是串口帧）
 *     解锁 0x13←8E5F  偏航归零 0x0A←0400  零偏校准 0x0A←0100(静止6秒!)  保存 0x00←0000
 *
 * 缩放/字节序与传输无关,与厂家串口版 board.c 完全一致。
 */
#ifndef __SIXAXIS_H
#define __SIXAXIS_H

#include "bsp/bsp_system.h"

uint8_t sixaxis_read_angle(float *roll, float *pitch, float *yaw);   /* 0=OK, 度（阻塞,含 DL_Delay,供 init 探测）*/
uint8_t sixaxis_read_gyro (float *wx,  float *wy,   float *wz);      /* 0=OK, °/s */

/* 非阻塞流水线（去 DL_Delay,不阻塞主控）：每拍 fetch 上拍请求的数据 + request 下一拍 */
uint8_t sixaxis_request_angle(void);                                /* 发 TYPE=0xBB(不等数据) */
uint8_t sixaxis_fetch_angle(float *roll, float *pitch, float *yaw); /* 读上次请求好的角度(需先 request,隔≥1ms) */
void    sixaxis_yaw_zero(void);      /* 硬件偏航归零(解锁→归零→保存),约0.3s */
void    sixaxis_calib_bias(void);    /* 零偏校准:解锁→校准(静止6秒!)→保存,约6.2s */

#endif /* __SIXAXIS_H */
