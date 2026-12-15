#ifndef __GRAY_APP_H
#define __GRAY_APP_H

#include "MyDefine.h"

void Gray_Init(void);
void Gray_Task(MultiTimer *timer, void *userData);

extern unsigned char Digtal;
extern float g_line_position_error; // —≠º£ŒÛ≤Ó÷µ

#endif

