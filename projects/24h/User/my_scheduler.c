#include "my_scheduler.h"

typedef struct{
	void(*task_fun)(void);
	uint32_t task_time;
	uint32_t last_time;
}task;

task all_task[]={
	{led_task,1,0},
//	{Gray_Task,5,0},
//	{Encoder_Task,5,0},  // ISR中已每5ms调用，scheduler不重复
//	{PID_Task,5,0},
//	{bno080_task,10,0},
	{uart_task,5,0},
	{key_task,10,0},
	{oled_task,100,0},
	{diag_task,200,0},   // UART5 诊断输出：yaw/灰度/编码器，每200ms
};

uint8_t task_num;

void all_task_init(void)
{
	task_num = sizeof(all_task)/sizeof(task);
	
	my_oled_init();
	uart_init();   
	my_bno080_init();
	  
	led_init();              
	PID_Init(); 
	Encoder_Init();
	Motor_Init();
//	jy901s_init();
	Gray_Init();
	timer_init();

	i2c2_scan_report();   // 上电扫 I2C2 总线，结果打到 UART5（诊断 OLED）
}

void all_task_run(void)
{
	for(uint8_t i=0;i<task_num;i++)
	{
		uint32_t now_time = HAL_GetTick();
		if(now_time >= all_task[i].last_time + all_task[i].task_time)
		{
			all_task[i].last_time = now_time;
			all_task[i].task_fun();
		}
	}	
}
