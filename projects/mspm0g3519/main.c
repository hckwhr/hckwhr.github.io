#include "bsp/bsp_system.h"



int main(void)
{
     SYSCFG_DL_init();
     __enable_irq();
     SEGGER_RTT_Init();
     usart_init();
//     jy901s_app_init_default();
     my_bno080_init();
	   gray_init();
		 Motor_Start();
	   encoder_config();
		 PID_Init();
     oled_app_init();
		 Step_Motor_Init();
	   scheduler_init();
	   my_printf(UART_0_INST, "MAIN init success\r\n");
	   rtt_printf("RTT MAIN Init Success!\r\n");

			while (1) {
					scheduler_run();

			}
}
