// Author: 郝晨凯
/**
 * i2c_bsp.h —— MSPM0 I2C 主机阻塞读写（供 OLED / BNO08x 等 I2C 外设复用）
 * 7-bit 地址（不移位）；带超时，设备不在也不会死等；支持 >8 字节（TX 循环填 FIFO）。
 */
#ifndef __I2C_BSP_H
#define __I2C_BSP_H

#include "bsp/bsp_system.h"

uint8_t i2c_write(I2C_Regs *inst, uint8_t addr7, const uint8_t *buf, uint16_t len); /* 0=OK */
uint8_t i2c_read (I2C_Regs *inst, uint8_t addr7, uint8_t *buf, uint16_t len);       /* 0=OK */

#endif /* __I2C_BSP_H */
