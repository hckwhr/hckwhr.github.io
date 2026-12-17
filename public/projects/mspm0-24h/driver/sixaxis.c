// Author: 红尘客
/**
 * sixaxis.c —— 米醋六轴融合模块 I2C 读取实现（复用 driver/i2c_bsp 的硬件 I2C）
 * 读法(厂家手册): 写 TYPE 字节(带 STOP) → 短延时 → 读 8 字节。两笔独立事务,与厂家
 *   软件 I2C 的「写reg→STOP→START→读」等价(board.c/I2C.c I2C_ReadReg 同款)。
 */
#include "driver/sixaxis.h"

#define SIXAXIS_ADDR   0x48u   /* 7-bit I2C 地址（i2c_bsp 内部左移,勿自己移位）*/
#define TYPE_GYRO      0xAAu   /* 角速度 */
#define TYPE_ANGLE     0xBBu   /* 角度 Roll/Pitch/Yaw */

/* 读一个 TYPE → v[4] 四个 int16(小端)。返回 0=OK, 1=I2C 失败 */
static uint8_t sixaxis_read_type(uint8_t type, short v[4])
{
    uint8_t buf[8];
    if (i2c_write(I2C_BNO_INST, SIXAXIS_ADDR, &type, 1)) return 1;   /* 写 TYPE */
    DL_Delay(1);                                                      /* 等模块把该 TYPE 数据准备好 */
    if (i2c_read(I2C_BNO_INST, SIXAXIS_ADDR, buf, 8))    return 1;   /* 读 4×int16 */
    for (uint8_t i = 0; i < 4; i++)
        v[i] = (short)(((uint16_t)buf[2 * i + 1] << 8) | buf[2 * i]);/* 小端:低字节在前 */
    return 0;
}

uint8_t sixaxis_read_angle(float *roll, float *pitch, float *yaw)
{
    short v[4];
    if (sixaxis_read_type(TYPE_ANGLE, v)) return 1;
    if (roll)  *roll  = (float)v[0] / 32768.0f * 180.0f;   /* Roll  */
    if (pitch) *pitch = (float)v[1] / 32768.0f * 180.0f;   /* Pitch */
    if (yaw)   *yaw   = (float)v[2] / 32768.0f * 180.0f;   /* Yaw   */
    return 0;
}

uint8_t sixaxis_read_gyro(float *wx, float *wy, float *wz)
{
    short v[4];
    if (sixaxis_read_type(TYPE_GYRO, v)) return 1;
    if (wx) *wx = (float)v[0] / 32768.0f * 2000.0f;        /* °/s */
    if (wy) *wy = (float)v[1] / 32768.0f * 2000.0f;
    if (wz) *wz = (float)v[2] / 32768.0f * 2000.0f;
    return 0;
}

/* ---- 非阻塞流水线读角度（去掉 sixaxis_read_type 里的 DL_Delay,不再阻塞主控）----
 * 模块"选中的 TYPE 会保持",所以持续:每拍 fetch 上拍请求好的数据 + request 下一拍,
 * 写→读之间的等待就用调度周期天然填上。首用须先 request 一次,隔≥1ms(下一拍)再 fetch。*/
uint8_t sixaxis_request_angle(void)
{
    uint8_t type = TYPE_ANGLE;
    return i2c_write(I2C_BNO_INST, SIXAXIS_ADDR, &type, 1);   /* 只写 TYPE,不等数据 */
}
uint8_t sixaxis_fetch_angle(float *roll, float *pitch, float *yaw)
{
    uint8_t buf[8];
    short   v[4];
    if (i2c_read(I2C_BNO_INST, SIXAXIS_ADDR, buf, 8)) return 1;   /* 读上次请求好的 8 字节 */
    for (uint8_t i = 0; i < 4; i++)
        v[i] = (short)(((uint16_t)buf[2 * i + 1] << 8) | buf[2 * i]);
    if (roll)  *roll  = (float)v[0] / 32768.0f * 180.0f;
    if (pitch) *pitch = (float)v[1] / 32768.0f * 180.0f;
    if (yaw)   *yaw   = (float)v[2] / 32768.0f * 180.0f;
    return 0;
}

/* 命令写: [reg, dataL, dataH] → 0x48（I2C 无 0x55AA 前缀）*/
static void sixaxis_write_cmd(uint8_t reg, uint8_t dl, uint8_t dh)
{
    uint8_t b[3] = { reg, dl, dh };
    i2c_write(I2C_BNO_INST, SIXAXIS_ADDR, b, 3);
}

void sixaxis_yaw_zero(void)
{
    sixaxis_write_cmd(0x13, 0x8E, 0x5F); DL_Delay(100);   /* 解锁 */
    sixaxis_write_cmd(0x0A, 0x04, 0x00); DL_Delay(100);   /* Z轴(偏航)角度归零 */
    sixaxis_write_cmd(0x00, 0x00, 0x00); DL_Delay(100);   /* 保存 */
}

void sixaxis_calib_bias(void)
{
    sixaxis_write_cmd(0x13, 0x8E, 0x5F); DL_Delay(100);   /* 解锁 */
    sixaxis_write_cmd(0x0A, 0x01, 0x00); DL_Delay(6000);  /* 零偏校准:期间务必静止! */
    sixaxis_write_cmd(0x00, 0x00, 0x00); DL_Delay(100);   /* 保存 */
}
