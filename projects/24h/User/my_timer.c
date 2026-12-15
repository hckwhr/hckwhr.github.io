#include "my_timer.h"

extern int basic_speed;

unsigned char measure_timer5ms;
unsigned char key_timer10ms;

/* 过点检测：场地黑=两条半圆弧，直道/对角=白。到点两种方式都要检测：
   检测器1 出圈(黑→白，循迹沿弧冲出到全白)、检测器2 进圈(白→黑，从白驶入弧端点)。 */
unsigned char output_ff_flag;
unsigned int  intput_timer500ms;   // 连续黑计时(检测器1“出圈”用)
unsigned char intput_ff_flag;
unsigned int  output_timer500ms;   // 连续白计时(检测器2“进圈”用)
/* 启动守卫：起步车压在A端点弧上(黑)，驶离会误触发“出圈” → 先等连续白再开检测 */
unsigned char detect_enabled = 0;
unsigned int  start_white_ms = 0;

unsigned int led_timer500ms; // ÿ����һ���㣬LED ���� 500ms ��Ϩ��

unsigned char point_count = 0; // �����ĵ�λ��������Ȧ + 1����Ȧ + 1��

unsigned char system_mode = 1; // ϵͳ״̬��1 ~ 4 ��Ӧ 4 ����Ŀ��

unsigned char circle_count = 0; // �������Ȧ��������

unsigned int distance = 0; // ��¼С��ÿһ����ʻ�ľ���

float g_point_yaw = 0; // 记录每次过点时刻的连续偏航角（用于标定转向目标）

extern uint8_t led_rgb[5];

void timer_init(void)
{
  HAL_TIM_Base_Start_IT(&htim2);
}

// TIM2 �жϷ�������1ms �жϣ�
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if(htim->Instance == htim2.Instance)
	{
		if(++measure_timer5ms >= 5)
		{
			measure_timer5ms = 0;
			
			Encoder_Task();
			distance += left_encoder.speed_cm_s;
			Gray_Task();
			bno080_task();
			PID_Task();
		}
		
		/* ---- 过点检测 ----
		 * 启动守卫：车起步压在A端点弧上(黑)，驶离全白会误触发“出圈” → 先等连续白
		 * START_WHITE_MS 才开检测，跳过起步瞬变（Q3自转根因）。Q1/Q2首点≈1.5s后，安全。*/
		#define START_WHITE_MS 300u
		if(detect_enabled == 0)
		{
			if(Digtal == 0x00)
			{
				if(++start_white_ms >= START_WHITE_MS)
				{
					detect_enabled    = 1;   // 已确立白地，开始正式过点检测
					output_ff_flag    = 0; intput_ff_flag   = 0;
					intput_timer500ms = 0; output_timer500ms = 0;
				}
			}
			else start_white_ms = 0;
		}
		else
		{
			/* 检测器1：出圈(黑→白) —— 循迹沿弧冲出到全白时计一次(到B、到A) */
			if(Digtal != 0x00)
			{
				output_ff_flag = 1;
				if(++intput_timer500ms >= 500) intput_timer500ms = 500;
			}
			else if(output_ff_flag == 1 && intput_timer500ms == 500)
			{
				output_ff_flag = 0;
				intput_timer500ms = 0;
				point_count++;
				Car_State_Update();
			}
			/* 检测器2：进圈(白→黑) —— 从白直道/对角驶入黑弧端点时计一次(到C、到D) */
			if(Digtal == 0x00)
			{
				intput_ff_flag = 1;
				if(++output_timer500ms >= 500) output_timer500ms = 500;
			}
			else if(intput_ff_flag == 1 && output_timer500ms == 500)
			{
				intput_ff_flag = 0;
				output_timer500ms = 0;
				point_count++;
				Car_State_Update();
			}
		}
		
		
		/* LED ״̬��� */
	  if(led_rgb[0] == 1 && ++led_timer500ms >= 500)
	  {
	    led_rgb[0] = 0;
	    led_timer500ms = 0;
	  }
	}
}

extern uint8_t stop_flat;
//ÿ�ε�λ��������ʱ������ϵͳ״̬ͬ������С����״̬
void Car_State_Update(void)
{
  led_rgb[0] = 1;
  distance = 0;
  g_point_yaw = get_yaw(); // 记录到达本点时的航向，供串口标定
  
  switch(system_mode)
  {
    case 1: // ��һ�⣺ֱ����ʻ A -> B
      if(point_count == 1)
      {
//        pid_running = 0;
////        motor_break();
				point_count = 0;
				stop_flat = 1;
      }
      break;
    case 2: // �ڶ��⣺����һȦ A -> B -> C -> D
      if(point_count == 1)
        pid_control_mode = 1; // ʹ��ѭ��������
      else if(point_count == 2)
      {
        pid_control_mode = 0; // ʹ�ýǶȻ�����
				
//				pid_running = 0;
//        motor_break();
				
        pid_set_target(&pid_angle, -180); // C→D 直道目标：实测到C航向≈-180°(原179°差359°会转圈)
      }
      else if(point_count == 3)
        pid_control_mode = 1; // ʹ��ѭ��������
      else if(point_count == 4)
      {
//        pid_running = 0;
//        motor_break();
				stop_flat = 1; 
      }
      break;
    case 3: // �����⣺8 �ֻ���һȦ A -> C -> B -> D
      // 起步count=1: A→C 角度环(目标-45,由PID_Task angle_flat置位)
      if(point_count == 2)        // 到C(进圈,白→黑)：切循迹沿弧 C→B
      {
        pid_control_mode = 1;
      }
      else if(point_count == 3)   // 到B(出圈,黑→白)：停车原地转正到-147°再前进 B→D
      {
        pid_pivot_to(-149);
      }
      else if(point_count == 4)   // 到D(进圈,白→黑)：切循迹沿弧 D→A
      {
        pid_control_mode = 1;
      }
      else if(point_count == 5)   // 到A(出圈)：停车
      {
        stop_flat = 1;
      }
      break;
    case 4: // 第四问：Q3同路径同计数逻辑，跑满4圈再停(速度与Q3一致)
      // 每圈: 起步/到A后 count=1 → C(2)循迹 → B(3)转正-147 → D(4)循迹 → A(5)一圈完成
      if(point_count == 2)        // 到C(进圈,白→黑)：切循迹沿弧 C→B
      {
        pid_control_mode = 1;
      }
      else if(point_count == 3)   // 到B(出圈,黑→白)：停车原地转正到-147°再前进 B→D
      {
        pid_pivot_to(-149);
      }
      else if(point_count == 4)   // 到D(进圈,白→黑)：切循迹沿弧 D→A
      {
        pid_control_mode = 1;
      }
      else if(point_count == 5)   // 到A(出圈)：一圈完成
      {
        if(++circle_count >= 4)   // 已跑满4圈 → 停车
        {
          stop_flat = 1;
        }
        else                      // 未满4圈 → 进入下一圈 A→C
        {
          point_count    = 1;     // 重置本圈计数(下一点C→2)
          detect_enabled = 0;     // 重启启动守卫:驶离A弧连续白后再检测,防A处原地转正误触发
          start_white_ms = 0;
          pid_pivot_to(-39);    // 原地转正到 A→C 方向(走近路,自动处理多圈yaw累加)再走
        }
      }
      break;
  }
  
  /* ������ʷ��� */
  pid_reset(&pid_line);
  pid_reset(&pid_angle);
}

/* ---- 跨模块只读 getter（供 OLED 等展示层使用，避免 extern 耦合） ---- */
unsigned char get_system_mode(void)
{
  return system_mode;
}

unsigned char get_point_count(void)
{
  return point_count;
}

float get_point_yaw(void)
{
  return g_point_yaw;
}

/* 启动一段任务：设定题号，清过点计数/圈数与黑白过点检测器 */
void mission_start(unsigned char mode)
{
  system_mode = mode;
  point_count = ((mode == 3) || (mode == 4)) ? 1 : 0; // Q3/Q4计数从1起(起步A→C记为1)，其余从0起
  circle_count = 0;
  /* 清过点检测器 + 启动守卫，避免上一轮残留误触发。
     detect_enabled=0 → 起步驶离A端点弧的“出圈”瞬变不会被误计数。 */
  output_ff_flag    = 0;
  intput_ff_flag    = 0;
  intput_timer500ms = 0;
  output_timer500ms = 0;
  detect_enabled    = 0;
  start_white_ms    = 0;
}
