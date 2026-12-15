#include "key_app.h"
#include "step_calib.h"

extern PID_T pid_speed_left;  // 左轮速度环 PID 控制器
extern PID_T pid_speed_right; // 右轮速度环 PID 控制器

extern bool pid_running;

void Key_Init()
{
    Ebtn_Init();
}

void Key_Task(MultiTimer *timer, void *userData)
{
    ebtn_process(HAL_GetTick());
}
void my_handle_key_event(struct ebtn_btn *btn, ebtn_evt_t evt) {
//    uint16_t key_id = btn->key_id;                 // 获取触发事件的按键 ID
    uint16_t click_cnt = ebtn_click_get_count(btn); // 获取连击次数 (仅在 ONCLICK 事件时有意义)
    switch (evt) {
        case EBTN_EVT_ONPRESS: // 按下事件 (消抖成功后触发一次)
            break;
        case EBTN_EVT_ONRELEASE: // 释放事件 (消抖成功后触发一次)
            break;
        case EBTN_EVT_ONCLICK: // 单击/连击事件 (在释放后，或达到最大连击数，或超时后触发)
        /* 步进行程标定：KEY1=zero KEY2=+ KEY3=- KEY4=step size
         * 放在最前面，下面的 LED toggle 保留作为按键响应反馈 */
        StepCalib_OnClick(btn->key_id, click_cnt);
        if(btn->key_id == USER_BUTTON_0)
				{
				switch (click_cnt) 
				{
				  case 1: 
					  HAL_GPIO_TogglePin(LED1_GPIO_Port,LED1_Pin);
					break;
				}
				break;
				}
				else if(btn->key_id == USER_BUTTON_1)
				{
				switch (click_cnt) 
				{
				  case 1: 
					   HAL_GPIO_TogglePin(LED2_GPIO_Port,LED2_Pin);
					break;
				}
				}
				else if(btn->key_id == USER_BUTTON_2)
				{
				switch (click_cnt) 
				{
				  case 1: 
					   HAL_GPIO_TogglePin(LED3_GPIO_Port,LED3_Pin);
					break;
				}
				}
				else if(btn->key_id == USER_BUTTON_3)
				{
				switch (click_cnt) 
				{
				  case 1: 
					   HAL_GPIO_TogglePin(LED4_GPIO_Port,LED4_Pin);
					break;
				}
				}
        case EBTN_EVT_KEEPALIVE: // 保持活动/长按事件 (按下持续时间超过阈值后，按周期触发)
            break;
        default: // 未知事件 (理论上不应发生)
            break;
    }
}

