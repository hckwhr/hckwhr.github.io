#ifndef __MY_TIMER_H__
#define __MY_TIMER_H__

#include "mydefine.h"

void timer_init(void);
void Car_State_Update(void);
void time_run(void);

/* 跨模块只读访问（应用层禁 extern，走 getter） */
unsigned char get_system_mode(void);
unsigned char get_point_count(void);
float get_point_yaw(void); // 最近一次过点时刻的航向（标定转向目标用）

/* 启动一段任务：设定题号mode、清过点计数与检测器 */
void mission_start(unsigned char mode);

extern unsigned char point_count;
extern unsigned char system_mode;

extern unsigned int distance;

#endif
