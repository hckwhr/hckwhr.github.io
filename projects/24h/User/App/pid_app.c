#include "pid_app.h"
#include "pid_tune.h"

#define V_L_MAX 120
#define V_R_MAX 120

extern UART_HandleTypeDef huart1;

extern Encoder left_encoder;
extern Encoder right_encoder;

int basic_speed = 80; // �����ٶ�

/* PID ������ʵ�� */
PID_T pid_speed_left;  // �����ٶȻ�
PID_T pid_speed_right; // �����ٶȻ�

PID_T pid_line;        // ѭ����

PID_T pid_angle;       // �ǶȻ�

/* PID �������� */
//PidParams_t pid_params_left = {
//    .kp = 6.8f,     // ��ǿ�ı������ƣ��ӿ������ٶ�
//    .ki = 0.175f,     // ��߻����ٶȣ��ӿ쿿��Ŀ��
//    .kd = 0.5f,     // �ʵ�΢������ĩ�ڹ���
//    .out_min = -V_L_MAX,
//    .out_max = V_L_MAX,
//};

//PidParams_t pid_params_right = {
//    .kp = 7.0f,     // ��ǿ�ı������ƣ��ӿ������ٶ�
//    .ki = 0.2f,     // ��߻����ٶȣ��ӿ쿿��Ŀ��
//    .kd = 0.4f,     // �ʵ�΢������ĩ�ڹ���
//    .out_min = -V_R_MAX,
//    .out_max = V_R_MAX,
//};
PidParams_t pid_params_left = {
    .kp = 7.5f,     // ����һ�������Ӧ�����������ٶ�
    .ki = 0.22f,    // ������֣����ٸ�Ŀ������̬���
    .kd = 0.7f,     // ��ǿ΢�֣������и��ٶ��µ�С����
		.out_min = -V_L_MAX,
    .out_max = V_L_MAX,
	
};
PidParams_t pid_params_right = {
    .kp = 6.5f,     // ��΢�������������͸��ٶ�����С����
    .ki = 0.18f,    // �����ֱ������������һ����
    .kd = 0.6f,     // �Լ�ǿ΢�֣�������������΢����
	  .out_min = -V_R_MAX,
    .out_max = V_R_MAX,
};


PidParams_t pid_params_line = {
    .kp = 8.25f,
    .ki = 0.0f,
    .kd = 0.0f,
    .out_min = -80.0f,
    .out_max = 80.0f,
};


PidParams_t pid_params_angle = {
    .kp = 1.0f,        
    .ki = 0.000f,      
    .kd = 0.00f,      
    .out_min = -999.0f,
    .out_max = 999.0f,
};

void PID_Init(void)
{
  pid_init(&pid_speed_left,
           pid_params_left.kp, pid_params_left.ki, pid_params_left.kd,
           0.0f, pid_params_left.out_max);
  
  pid_init(&pid_speed_right,
           pid_params_right.kp, pid_params_right.ki, pid_params_right.kd,
           0.0f, pid_params_right.out_max);
  

  pid_init(&pid_line,
           pid_params_line.kp, pid_params_line.ki, pid_params_line.kd,
           0.0f, pid_params_line.out_max);
//  
  pid_init(&pid_angle,
           pid_params_angle.kp, pid_params_angle.ki, pid_params_angle.kd,
           0.0f, pid_params_angle.out_max);
  
  
  pid_set_target(&pid_speed_left, basic_speed);
  pid_set_target(&pid_speed_right, basic_speed);
  pid_set_target(&pid_line, 0);
  pid_set_target(&pid_angle, 0);
}

bool pid_running = false; // PID ����ʹ�ܿ���

unsigned char pid_control_mode = 0; // 0-�ǶȻ����ƣ�1-ѭ��������

void Line_PID_control(void) // ѭ��������
{
  int line_pid_output = 0;
  
  // ʹ��λ��ʽ PID ��������ѭ�����������
  line_pid_output = pid_calculate_positional(&pid_line, g_line_position_error);
  
  // ����޷�
  line_pid_output = pid_constrain(line_pid_output, pid_params_line.out_min, pid_params_line.out_max);
  
  // ����ֵ�������ٶȻ���Ŀ������
	pid_set_target(&pid_speed_left, basic_speed - line_pid_output);
	pid_set_target(&pid_speed_right, basic_speed + line_pid_output);
//	pid_set_target(&pid_speed_left, basic_speed);
//  pid_set_target(&pid_speed_right, basic_speed);
}

void Angle_PID_control(void) // �ǶȻ�����
{
  int angle_pid_output = 0;
  
	float Yaw = get_yaw();
	
  // ʹ��λ��ʽ PID �������ýǶȻ��������
  angle_pid_output = pid_calculate_positional(&pid_angle, Yaw);
  
  // ����޷�
  angle_pid_output = pid_constrain(angle_pid_output, pid_params_angle.out_min, pid_params_angle.out_max);
  
  // ����ֵ�������ٶȻ���Ŀ������
  pid_set_target(&pid_speed_left, basic_speed - angle_pid_output);
  pid_set_target(&pid_speed_right, basic_speed + angle_pid_output);
}

uint8_t stop_flat = 0;
uint8_t angle_flat = 0;

/* 到点原地转正子状态：到达大转角点后先停车(前进速度0)纯差速旋转到目标航向，
   转正后再恢复前进，避免边走边拐冲出场地（B→D用）。 */
uint8_t pivot_flat = 0;
static uint16_t pivot_done_cnt = 0;
#define PIVOT_DONE_DEG  5.0f   // 航向容差(°)：|target-yaw|≤此值算转正到位
#define PIVOT_DONE_CNT  10     // 连续满足周期数(×5ms=50ms)防抖

void PID_Task(void)
{
  if(pid_running == false) { tune_sample(0.0f, 0.0f); return; }

    float output_left = 0, output_right = 0;

		if(angle_flat == 0 && ((system_mode == 3)||(system_mode == 4)))
		{
			pid_set_target(&pid_angle, -39.0f); // Q3/Q4起始A→C对角航向(实测≈-40°,可微调)
			angle_flat = 1;
		}

		if(pivot_flat == 1) // 到点先停车原地转正：转到目标航向再前进
		{
			basic_speed = 0;        // 前进速度0 → 纯原地差速旋转
			Angle_PID_control();
			float err = pid_angle.target - get_yaw();
			if(err < 0) err = -err;
			if(err <= PIVOT_DONE_DEG)
			{
				if(++pivot_done_cnt >= PIVOT_DONE_CNT) { pivot_flat = 0; pivot_done_cnt = 0; }
			}
			else pivot_done_cnt = 0;
		}
    else if(pid_control_mode == 0) // �ǶȻ�����
    {
//      if(distance > 20000) // ����ָ������ʱ����
//        basic_speed = 75;
//      else
//        basic_speed = 130;
				basic_speed = 70;
      
      Angle_PID_control();
    }
    else // ѭ��������
    {
      basic_speed = 60;
      Line_PID_control();
    }
	
//		static uint16_t num = 0;
//		static uint8_t temp = 0;
//		if(++temp >= 50)
//		{
//			temp = 0;
//			num += 20;
//		}
//		
//		pid_set_target(&pid_speed_left, num);
//    pid_set_target(&pid_speed_right, num);

//		Line_PID_control();
	
		if(stop_flat == 1)
		{
			 pid_set_target(&pid_speed_left, 0);
			 pid_set_target(&pid_speed_right, 0);
		}
		
    // ʹ��λ��ʽ PID ���������ٶȻ��������
    output_left = pid_calculate_positional(&pid_speed_left, left_encoder.speed_cm_s);
    output_right = pid_calculate_positional(&pid_speed_right, right_encoder.speed_cm_s);
  
    // ����޷�
    output_left = pid_constrain(output_left, pid_params_left.out_min, pid_params_left.out_max);
    output_right = pid_constrain(output_right, pid_params_right.out_min, pid_params_right.out_max);
    
    // ���õ���ٶ�
		float duty_l = output_left  / V_L_MAX * 100.0f;
		float duty_r = output_right / V_R_MAX * 100.0f;
		
		motor_set_l(duty_l);
    motor_set_r(duty_r);
    tune_sample(duty_l, duty_r);
		
//		my_printf(&huart1, "%f,%f\r\n", pid_line.target, g_line_position_error);
//		my_printf(&huart1, "%f,%f,%f\r\n", pid_speed_left.target,right_encoder.speed_cm_s, left_encoder.speed_cm_s);
//		my_printf(&huart1, "%f,%f\r\n", pid_speed_right.target, right_encoder.speed_cm_s);
}

/* 启动一段任务前的控制层复位：角度环走直线、清PID历史、目标航向0°、解除停车 */
void pid_control_reset(void)
{
  pid_control_mode = 0;            // 0=角度环(直线)
  pid_reset(&pid_angle);
  pid_reset(&pid_line);
  pid_set_target(&pid_angle, 0);   // 目标航向 0°
  stop_flat = 0;
  angle_flat = 0;                  // 供 mode3/4 的角度目标重新置位
  pivot_flat = 0;                  // 清原地转正子状态
  pivot_done_cnt = 0;
}

/* 到点后：先停车原地转到目标航向，转正后再恢复前进（大转角防冲出，B→D用）。
   连续偏航是累加不回绕的：走完 A→C→弧C→B 后，yaw 已累加到远离几何值。
   故把目标归一到当前航向 ±180° 内 → 始终走近路转到 B→D 的几何朝向，避免绕远圈转不到位。 */
void pid_pivot_to(float target_deg)
{
  float y = get_yaw();
  while(target_deg - y >  180.0f) target_deg -= 360.0f;
  while(target_deg - y < -180.0f) target_deg += 360.0f;
  pid_set_target(&pid_angle, target_deg);
  pid_control_mode = 0;            // 角度环
  pivot_flat = 1;                  // 进入原地转正
  pivot_done_cnt = 0;
}


