#ifndef __PID_APP_H__
#define __PID_APP_H__

#include "mydefine.h"
#include "pid.h"

// PID�����ṹ��
typedef struct
{
    float kp;          // ����ϵ��
    float ki;          // ����ϵ��
    float kd;          // ΢��ϵ��
    float out_min;     // �����Сֵ
    float out_max;     // ������ֵ
} PidParams_t;

void PID_Init(void);
void PID_Task(void);
void pid_control_reset(void); // 复位为角度环、清PID、目标0°、stop_flat=0
void pid_pivot_to(float target_deg); // 到点先停车原地转正到目标航向再前进(大转角防冲出)

extern bool pid_running; // PID ����ʹ�ܿ���
extern unsigned char pid_control_mode;

extern int basic_speed;

extern PID_T pid_speed_left;  // �����ٶȻ�
extern PID_T pid_speed_right; // �����ٶȻ�

extern PID_T pid_line;        // ѭ����

extern PID_T pid_angle;       // �ǶȻ�

#endif
