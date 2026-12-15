#include "led_app.h"

uint8_t led_rgb[5] = {0,1,1,1,1};//ǰ3������rgb. ����������led1,led2,        led3��4��sd�����ýӿڣ�������

void led_init()
{
//	led_disp(0);
	buzzer_init();   // 声光提示的「声」：初始化蜂鸣器脚(PE6)
}

void led_task(void)
{
//	static uint16_t temp = 0;
//	temp = ++temp%100;
//	
//	if(temp >= 50) 
//		led_rgb[0] = led_rgb[1] = led_rgb[2] = 1;
//	else
//		led_rgb[0] = led_rgb[1] = led_rgb[2] = 0;
 	led_disp(led_rgb);
	buzzer_set(led_rgb[0]);   // 「声」跟随「光」：过点/停车时 led_rgb[0]=1(500ms自灭)→蜂鸣
}
