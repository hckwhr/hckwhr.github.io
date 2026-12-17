// Author: 红尘客（移植自 24_h_ok_bno08x SSD1306 驱动；仅换 I2C 原语 + 延时，逻辑照旧）
#include "oled.h"
/* 字库为厂商风格 2D 数组扁平初始化，抑制其 -Wmissing-braces 提示（无害） */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-braces"
#include "oledfont.h"
#pragma clang diagnostic pop

/* SSD1306 128x32 初始化控制字（厂商 datasheet 序列，逐字沿用原驱动） */
static const uint8_t initcmd1[] = {
    0xAE,       /* display off */
    0xD5, 0x80, /* clock divide / osc freq */
    0xA8, 0x1F, /* multiplex ratio */
    0xD3, 0x00, /* display offset */
    0x40,       /* start line */
    0x8D, 0x14, /* charge pump */
    0xA1,       /* segment remap */
    0xC8,       /* com scan direction */
    0xDA, 0x00, /* com pins config */
    0x81, 0x80, /* contrast */
    0xD9, 0x1F, /* pre-charge */
    0xDB, 0x40, /* vcom deselect */
    0xA4,       /* entire display on/off */
    0xAF,       /* display on */
};

/* 写命令/数据：向 0x3C 发 2 字节 [控制字, 载荷]（0x00=命令 / 0x40=数据） */
void OLED_Write_cmd(uint8_t cmd)
{
    uint8_t b[2] = { 0x00, cmd };
    i2c_write(OLED_I2C_INST, OLED_ADDR7, b, 2);
}
void OLED_Write_data(uint8_t dat)
{
    uint8_t b[2] = { 0x40, dat };
    i2c_write(OLED_I2C_INST, OLED_ADDR7, b, 2);
}

/* 设置显存坐标：x 0..127，y 页 0..3 */
void OLED_Set_Position(uint8_t x, uint8_t y)
{
    OLED_Write_cmd(0xB0 + y);
    OLED_Write_cmd(((x & 0xF0) >> 4) | 0x10);
    OLED_Write_cmd((x & 0x0F) | 0x00);
}

/* 显示一个 ASCII 字符，fontsize=16(8x16) 或 8(6x8) */
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t ch, uint8_t fontsize)
{
    uint8_t c = ch - ' ';
    uint8_t i;

    if (x > 127) { x = 0; y++; }

    if (fontsize == 16) {
        OLED_Set_Position(x, y);
        for (i = 0; i < 8; i++) OLED_Write_data(F8X16[c * 16 + i]);
        OLED_Set_Position(x, y + 1);
        for (i = 0; i < 8; i++) OLED_Write_data(F8X16[c * 16 + i + 8]);
    } else {
        OLED_Set_Position(x, y);
        for (i = 0; i < 6; i++) OLED_Write_data(F6X8[c][i]);
    }
}

/* 显示 ASCII 字符串 */
void OLED_ShowStr(uint8_t x, uint8_t y, char *ch, uint8_t fontsize)
{
    uint8_t j = 0;
    while (ch[j] != '\0') {
        OLED_ShowChar(x, y, (uint8_t)ch[j], fontsize);
        x += 8;
        if (x > 120) { x = 0; y += 2; }
        j++;
    }
}

static uint32_t OLED_Pow(uint8_t a, uint8_t n)
{
    uint32_t result = 1;
    while (n--) result *= a;
    return result;
}

/* 显示无符号整数，length 位，前导 0 显示为空格 */
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t length, uint8_t fontsize)
{
    uint8_t t, temp, enshow = 0;
    for (t = 0; t < length; t++) {
        temp = (num / OLED_Pow(10, length - t - 1)) % 10;
        if (enshow == 0 && t < (length - 1)) {
            if (temp == 0) { OLED_ShowChar(x + (fontsize / 2) * t, y, ' ', fontsize); continue; }
            else enshow = 1;
        }
        OLED_ShowChar(x + (fontsize / 2) * t, y, temp + '0', fontsize);
    }
}

/* 显示浮点数，accuracy 位小数 */
void OLED_ShowFloat(uint8_t x, uint8_t y, float num, uint8_t accuracy, uint8_t fontsize)
{
    uint8_t i = 0, j = 0, t = 0, temp = 0;
    uint16_t numel = 0;
    uint32_t integer = 0;
    float decimals = 0;

    if (num < 0) { OLED_ShowChar(x, y, '-', fontsize); num = 0 - num; i++; }
    integer = (uint32_t)num;
    decimals = num - integer;

    if (integer) {
        numel = integer;
        while (numel) { numel /= 10; j++; }
        i += (j - 1);
        for (temp = 0; temp < j; temp++) {
            OLED_ShowChar(x + 8 * (i - temp), y, integer % 10 + '0', fontsize);
            integer /= 10;
        }
    } else {
        OLED_ShowChar(x + 8 * i, y, '0', fontsize);
    }
    i++;
    if (accuracy) {
        OLED_ShowChar(x + 8 * i, y, '.', fontsize);
        i++;
        for (t = 0; t < accuracy; t++) {
            decimals *= 10;
            temp = (uint8_t)decimals;
            OLED_ShowChar(x + 8 * (i + t), y, temp + '0', fontsize);
            decimals -= temp;
        }
    }
}

/* 清屏（全 0） */
void OLED_Clear(void)
{
    uint8_t i, n;
    for (i = 0; i < 4; i++) {
        OLED_Write_cmd(0xB0 + i);
        OLED_Write_cmd(0x00);
        OLED_Write_cmd(0x10);
        for (n = 0; n < 128; n++) OLED_Write_data(0x00);
    }
}

void OLED_Display_On(void)  { OLED_Write_cmd(0x8D); OLED_Write_cmd(0x14); OLED_Write_cmd(0xAF); }
void OLED_Display_Off(void) { OLED_Write_cmd(0x8D); OLED_Write_cmd(0x10); OLED_Write_cmd(0xAF); }

/* 初始化：等上电稳定 → 逐条发控制字 → 清屏 */
void OLED_Init(void)
{
    uint8_t i;
    DL_Delay(100);
    for (i = 0; i < sizeof(initcmd1); i++) OLED_Write_cmd(initcmd1[i]);
    OLED_Clear();
    OLED_Set_Position(0, 0);
}
