#include "led_app.h"

uint8_t ucLed[4] = {1,1,1,1};

void led_disp(uint8_t *ucLed)
{
    uint8_t temp = 0x00;
    static uint8_t temp_old = 0xff;

    for (int i = 0; i < 4; i++)
    {
        if (ucLed[i]) temp |= (1 << i);
    }

    if (temp != temp_old)
    {
        PIN_WRITE(LED1_PORT, LED1_PIN, temp & 0x01);
        PIN_WRITE(LED2_PORT, LED2_PIN, temp & 0x02);
        PIN_WRITE(LED3_PORT, LED3_PIN, temp & 0x04);
        PIN_WRITE(LED4_PORT, LED4_PIN, temp & 0x08);
        temp_old = temp;
    }
}

void led_task(void)
{

    led_disp(ucLed);
}