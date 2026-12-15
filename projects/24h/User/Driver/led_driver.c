#include "led_driver.h"

/* ===== 蜂鸣器（声光提示的「声」）=====
 * 米醋二号无板载蜂鸣器 → 外接【有源】蜂鸣器模块到空闲脚 PE6（主控板 U7 排针引出）。
 * 接线：模块 信号(I/O)→PE6，VCC→3V3(或5V)，GND→GND。
 * 默认高电平=响；若模块为低电平触发，把 BUZZER_ON_LEVEL 改成 GPIO_PIN_RESET。
 * 若换别的脚，只改这两个宏即可。 */
#define BUZZER_PORT       GPIOE
#define BUZZER_PIN        GPIO_PIN_6
#define BUZZER_ON_LEVEL   GPIO_PIN_SET      // 实测:idle拉高却一直响→此模块高电平出声。故 高=响,低=静音(idle)

void buzzer_set(uint8_t on)
{
  HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN,
                    on ? BUZZER_ON_LEVEL
                       : (BUZZER_ON_LEVEL == GPIO_PIN_SET ? GPIO_PIN_RESET : GPIO_PIN_SET));
}

void buzzer_init(void)
{
  GPIO_InitTypeDef gi = {0};
  __HAL_RCC_GPIOE_CLK_ENABLE();
  gi.Pin   = BUZZER_PIN;
  gi.Mode  = GPIO_MODE_OUTPUT_PP;
  gi.Pull  = GPIO_NOPULL;
  gi.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(BUZZER_PORT, &gi);
  buzzer_set(0);   // 上电静音
}

void led_disp(uint8_t* led_buf)
{
	uint8_t temp = 0x00;
	static uint8_t temp_old = 0x00;
	temp = (led_buf[0]<<0)|(led_buf[1]<<1)|(led_buf[2]<<2)|(led_buf[3]<<3)|(led_buf[4]<<4);
	
	if(temp != temp_old)
	{
		HAL_GPIO_WritePin(LED1_R_GPIO_Port, LED1_R_Pin, (temp&(1<<0))?GPIO_PIN_RESET:GPIO_PIN_SET);
		HAL_GPIO_WritePin(LED1_G_GPIO_Port, LED1_G_Pin, (temp&(1<<1))?GPIO_PIN_RESET:GPIO_PIN_SET);
		HAL_GPIO_WritePin(LED1_B_GPIO_Port, LED1_B_Pin, (temp&(1<<2))?GPIO_PIN_RESET:GPIO_PIN_SET);
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, (temp&(1<<3))?GPIO_PIN_RESET:GPIO_PIN_SET);
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, (temp&(1<<4))?GPIO_PIN_RESET:GPIO_PIN_SET);
		temp_old = temp;
	}
}
