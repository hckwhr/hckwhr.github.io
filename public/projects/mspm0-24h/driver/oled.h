// Author: 红尘客（移植自 24_h_ok_bno08x 的 SSD1306 驱动，I2C 改 MSPM0 DL_I2C）
/**
 * oled.h —— 0.91" OLED (SSD1306, 128x32) I2C0 驱动
 *   I2C0(SDA=PA0/SCL=PA1)，7-bit 地址 0x3C。控制字：0x00=命令 / 0x40=数据。
 *   坐标：x 0..127；y 为页 0..3（每页 8 像素）。fontsize：8(6x8) 或 16(8x16)。
 */
#ifndef __OLED_H
#define __OLED_H

#include "bsp/bsp_system.h"

#define OLED_I2C_INST   I2C_OLED_INST   /* SysConfig 生成，I2C0 */
#define OLED_ADDR7      0x3C            /* 7-bit（=写地址 0x78） */
#define OLED_WIDTH      128
#define OLED_HEIGHT     32

void OLED_Init(void);
void OLED_Clear(void);
void OLED_Display_On(void);
void OLED_Display_Off(void);
void OLED_Set_Position(uint8_t x, uint8_t y);
void OLED_Write_cmd(uint8_t cmd);
void OLED_Write_data(uint8_t dat);
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t ch, uint8_t fontsize);
void OLED_ShowStr(uint8_t x, uint8_t y, char *ch, uint8_t fontsize);
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t length, uint8_t fontsize);
void OLED_ShowFloat(uint8_t x, uint8_t y, float num, uint8_t accuracy, uint8_t fontsize);

#endif /* __OLED_H */
