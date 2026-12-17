// Author: 红尘客
#include "led_app.h"

/* 调度器任务：模板 500ms 调一次 → 转接板 LED1(PB1) 心跳闪烁，证明框架跑通。
 * togglePins 翻转，与极性无关；转接板低有效，初始 SET(灭)，首次翻转即点亮。
 * 需要点亮其它灯：LED_ON(LED2_PORT, LED2_PIN) 等（低有效已封装）。 */
void led_task(void)
{
    LED_TOGGLE(LED1_PORT, LED1_PIN);
}
