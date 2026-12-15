#include "key_app.h"

extern UART_HandleTypeDef huart1;

extern uint8_t led_rgb[5];
extern bool pid_running; 

uint8_t runing_flat = 0;
uint16_t runing_time = 0;

uint8_t test = 0;
extern uint8_t first_flat;

extern unsigned char system_mode;

extern uint8_t stop_flat;
extern float g_last_yaw;
extern int g_revolution_count;
extern bool g_is_yaw_initialized;
void key_task(void)
{
	static uint8_t key_old = 0;
	
	uint8_t key_val = key_read();
	uint8_t key_down = key_val & (key_val ^ key_old);
//	uint8_t key_up = ~key_val & (key_val ^ key_old);
	key_old = key_val;
	
//	if(runing_flat)
//	{
//		static uint16_t num = 0;
//		static uint8_t temp = 0;
//		if(++temp >= 10)
//		{
//			temp = 0;
//			num += 5;
//		}
//		
//		pid_set_target(&pid_speed_left, num);
//    pid_set_target(&pid_speed_right, num);
//	}
//	
//	if(runing_flat)
//	{
//		if(++runing_time >= 200)
//		{
//			runing_flat = 0;
//			runing_time = 0;
//			num = 0;
//			motor_set_l(0);
//			motor_set_r(0);
//			pid_running = 0;
//		}
//	}
//	
//	if(uwTick%1000 <= 10)
//		my_printf(&huart1, "%d\r\n", uwTick);
	
	switch(key_down)
	{
		case 1://Key1 - 启动第一问 A->B
			yaw_reset();          // 当前朝向(车头指向B)记为 0°
			pid_control_reset();  // 角度环、清PID、目标0°、stop_flat=0
			mission_start(1);     // system_mode=1, point_count=0, 清检测器
			pid_running = 1;      // 开跑
		break;
		case 2://Key2 - 启动第二问 A->B->C->D->A
			yaw_reset();          // 当前朝向(车头指向B)记为 0°
			pid_control_reset();  // 角度环、清PID、目标0°、stop_flat=0
			mission_start(2);     // system_mode=2, point_count=0, 清检测器
			pid_running = 1;      // 开跑
		break;
		case 3://Key3 -
			yaw_reset();          // 起点A、车头指向B记为0°；A→C由angle_flat置-42.5°
			pid_control_reset();  // 角度环、清PID、目标0°、stop_flat=0
			mission_start(3);     // system_mode=3, point_count=0, 清检测器
			pid_running = 1;      // 开跑
			
		  (void)0; // 原模式切换已移除：KEY3 现启动 Q3（mission_start(3)）
		
//			first_flat = 0;
//			g_last_yaw = 0.0f;
//			g_revolution_count = 0;
//			g_is_yaw_initialized = false;
//			pid_reset(&pid_line);
//			pid_reset(&pid_angle);
//			bno080_task();
			
		break;
		case 4://Key4 - 启动第四问：Q3同路径跑4圈停车（计数逻辑同Q3，速度同Q3）
			yaw_reset();          // 起点A、车头指向B记为0°；A→C由angle_flat置-45°
			pid_control_reset();  // 角度环、清PID、目标0°、stop_flat=0
			mission_start(4);     // system_mode=4, point_count=1, 清检测器
			pid_running = 1;      // 开跑
		break;
		case 10://User Key - 急停（关闭PID闭环 + 电机刹车）
			pid_running = 0;
			motor_break();
		break;
	}
}
