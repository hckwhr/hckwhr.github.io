#ifndef OLED_H
#define OLED_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OLED_I2C_ADDRESS              (0x3CU)
#define OLED_WIDTH                    (128U)
#define OLED_HEIGHT                   (32U)
#define OLED_PAGE_COUNT               (OLED_HEIGHT / 8U)

#define OLED_FONT_SIZE_8              (8U)
#define OLED_FONT_SIZE_16             (16U)

#define OLED_ERROR_INIT_FAILED        (1UL << 29)
#define OLED_ERROR_TRANSFER_FAILED    (1UL << 30)
#define OLED_ERROR_TIMEOUT            (1UL << 31)

bool OLED_Init(void);
void OLED_Write_cmd(uint8_t command);
void OLED_Write_data(uint8_t data);
void OLED_ShowPic(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1,
    const uint8_t *bitmap);
void OLED_ShowHanzi(uint8_t x, uint8_t page, uint8_t index);
void OLED_ShowHzbig(uint8_t x, uint8_t page, uint8_t index);
void OLED_ShowFloat(uint8_t x, uint8_t page, float number,
    uint8_t accuracy, uint8_t fontSize);
void OLED_ShowNum(uint8_t x, uint8_t page, uint32_t number,
    uint8_t length, uint8_t fontSize);
void OLED_ShowStr(
    uint8_t x, uint8_t page, const char *text, uint8_t fontSize);
void OLED_ShowChar(
    uint8_t x, uint8_t page, uint8_t character, uint8_t fontSize);
void OLED_Allfill(void);
void OLED_Set_Position(uint8_t x, uint8_t page);
void OLED_Clear(void);
void OLED_Display_On(void);
void OLED_Display_Off(void);
bool OLED_IsOnline(void);
uint32_t OLED_GetLastError(void);
uint32_t OLED_GetErrorCount(void);

#ifdef __cplusplus
}
#endif

#endif
