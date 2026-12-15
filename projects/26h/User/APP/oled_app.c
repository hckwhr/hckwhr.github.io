#include "oled_app.h"

void Oled_Init(void)
{
  OLED_Init();
  OLED_Clear();
}

void Oled_Task(MultiTimer *timer, void *userData)
{
   Oled_Printf(0,0,"time:%lu",(uwTick/1000));
}
//void oled_proc(void)
//{
//	Oled_Printf(0,0,"time:%lu",(uwTick/1000));
//}




