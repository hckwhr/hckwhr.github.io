#ifndef __GRAY_APP_H
#define __GRAY_APP_H

#include "mydefine.h"

void Gray_Init(void);
void Gray_Task(void);
unsigned char get_gray_online(void); // 灰度模块在线状态 1=OK 0=NC

extern unsigned char Digtal;
extern float g_line_position_error; // ѭ�����ֵ

#endif
