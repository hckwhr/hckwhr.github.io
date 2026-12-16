#include "app/bno080_app.h"
#include "app/usart_app.h"

BNO080_Euler bno080_euler;

void my_bno080_init(void)
{
    BNO080_Init(BNO080_DEFAULT_ADDRESS, 20U);
}

void bno080_task(void)
{
    if (BNO080_Poll(&bno080_euler)) {
        my_printf(UART_0_INST,
                  "Roll:%.2f Pitch:%.2f Yaw:%.2f\r\n",
                  bno080_euler.roll,
                  bno080_euler.pitch,
                  bno080_euler.yaw);
    }
}
