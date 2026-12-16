#include "key_app.h"

uint8_t key_val = 0;
uint8_t key_old = 0;
uint8_t key_down = 0;
uint8_t key_up = 0;

extern uint8_t ucLed[4];
uint8_t key_read(void)
{
    uint8_t temp = 0;

   // if (DL_GPIO_readPins(KEY1_PORT, KEY1_PIN) == 0) temp = 1;  // 没有按键1 NRST
    if (DL_GPIO_readPins(KEY2_PORT, KEY2_PIN) == 0) temp = 2;
    if (DL_GPIO_readPins(KEY3_PORT, KEY3_PIN) == 0) temp = 3;
    if (DL_GPIO_readPins(KEY4_PORT, KEY4_PIN) == 0) temp = 4;

    return temp;
}


void key_task(void)
{
    key_val = key_read();
    key_down = key_val & (key_old ^ key_val);
    key_up   = ~key_val & (key_old ^ key_val);
    key_old  = key_val;

    if(key_down == 2)
    {
			ucLed[0] ^= 1;
			ucLed[1] ^= 1;
			ucLed[2] ^= 1;
			ucLed[3] ^= 1;
        my_printf(UART_0_INST,"key2\r\n");
    }
    else if(key_down == 3)
    {
        my_printf(UART_0_INST,"key3\r\n");
    }
    else if(key_down == 4)
    {
        my_printf(UART_0_INST,"key3\r\n");
    }
}
