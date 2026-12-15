#include "gray_app.h"
#include "software_iic.h" // 直接使用软件I2C

extern UART_HandleTypeDef huart1;

unsigned char Digtal; 

float gray_weights[8] = {-4.0f, -3.0f, -2.0f, -1.0f, 1.0f, 2.0f, 3.0f, 4.0f}; 

float g_line_position_error;

/* 灰度模块在线状态：由读成功/失败实时判定，供 OLED 显示 OK/NC */
static unsigned char gray_online = 0;   // 1=通信正常, 0=离线
static unsigned char gray_fail_cnt = 0; // 连续读失败计数
#define GRAY_FAIL_LIMIT 5               // 连续失败达此数判离线（去抖）

void Gray_Init(void)
{
    // 测试软件I2C连接
    if(Ping() == 0) {
        gray_online = 1;
        my_printf(&huart1, "Gray Sensor Connected Successfully!\r\n");
    } else {
        gray_online = 0;
        my_printf(&huart1, "Gray Sensor Connection Failed!\r\n");
    }
}

/* 跨模块只读：灰度在线状态（供 OLED 展示，避免 extern） */
unsigned char get_gray_online(void)
{
    return gray_online;
}

void Gray_Task(void)
{
//		HAL_NVIC_DisableIRQ(TIM2_IRQn);
		uint8_t temp = 0;
		temp = IIC_Get_Digtal();
		if(temp == 0xAA)
		{
			if(gray_fail_cnt < 255) gray_fail_cnt++;
			if(gray_fail_cnt >= GRAY_FAIL_LIMIT) gray_online = 0;
			return;
		}
		gray_fail_cnt = 0;
		gray_online = 1;
    Digtal=~temp;
	
//		HAL_NVIC_EnableIRQ(TIM2_IRQn); 
		
//    my_printf(&huart1, "Digtal %d-%d-%d-%d-%d-%d-%d-%d\r\n",(Digtal>>0)&0x01,(Digtal>>1)&0x01,(Digtal>>2)&0x01,(Digtal>>3)&0x01,(Digtal>>4)&0x01,(Digtal>>5)&0x01,(Digtal>>6)&0x01,(Digtal>>7)&0x01);
    float weighted_sum = 0;
    uint8_t black_line_count = 0;

    for(uint8_t i = 0; i < 8; i++)
    {
      if((Digtal>>i) & 0x01)
      {
        weighted_sum += gray_weights[i];
        black_line_count++;
      }
    }
    
    if(black_line_count > 0)
      g_line_position_error = weighted_sum / (float)black_line_count;
}
