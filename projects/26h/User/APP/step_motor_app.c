#include "step_motor_app.h"

Emm_Motor_t x_motor,y_motor;

void Step_Motor_Init(void)
{
	Emm_Create(&x_motor,&huart2,0x01,1000);
	Emm_Create(&y_motor,&huart4,0x01,1000);
	Emm_SetEnableControl(&x_motor,true,false);
	Emm_SetEnableControl(&y_motor,true,false);
	Step_Motor_Stop();
}
/**
 * @brief ����XY�����ٶ�
 * @param x_rpm X��Ŀ���ٶȣ���λRPM (revolutions per minute)��
 *              ֧�ָ�ֵ��ʾ����
 *              �ٶȾ���Ϊ0.1RPM��С��0.05 RPM�ľ���ֵ��������Ϊ0��
 * @param y_rpm Y��Ŀ���ٶȣ���λRPM (revolutions per minute)��
 *              ֧�ָ�ֵ��ʾ����
 *              �ٶȾ���Ϊ0.1RPM��С��0.05 RPM�ľ���ֵ��������Ϊ0��
 */
void Step_Motor_Set_Speed(float x_rpm, float y_rpm)
{
    uint8_t x_dir, y_dir;
    uint16_t x_speed_scaled, y_speed_scaled; // �ٶ�ֵ����λΪ 0.1 RPM
    float abs_x_rpm, abs_y_rpm;

    /* 1. ��������RPM��Χ��ȷ�������������������ٶ� */
    // �������RPMֵǯλ�� [-MOTOR_MAX_SPEED, MOTOR_MAX_SPEED] ֮��
    if (x_rpm > MOTOR_MAX_SPEED)
    {
        x_rpm = MOTOR_MAX_SPEED;
    }
    else if (x_rpm < -MOTOR_MAX_SPEED)
    {
        x_rpm = -MOTOR_MAX_SPEED;
    }

    if (y_rpm > MOTOR_MAX_SPEED)
    {
        y_rpm = MOTOR_MAX_SPEED;
    }
    else if (y_rpm < -MOTOR_MAX_SPEED)
    {
        y_rpm = -MOTOR_MAX_SPEED;
    }

    /* 2. ����X�᷽��ͻ�ȡ�����ٶ� */
    if (x_rpm >= 0.0f)
    {
        x_dir = 0; /* CW���� (��ת) */
        abs_x_rpm = x_rpm;
    }
    else
    {
        x_dir = 1; /* CCW���� (��ת) */
        abs_x_rpm = -x_rpm; /* ȡ����ֵ */
    }

    /* 3. ����Y�᷽��ͻ�ȡ�����ٶ� */
    if (y_rpm >= 0.0f)
    {
        y_dir = 0; /* CW���� (��ת) */
        abs_y_rpm = y_rpm;
    }
    else
    {
        y_dir = 1; /* CCW���� (��ת) */
        abs_y_rpm = -y_rpm; /* ȡ����ֵ */
    }

    /* 4. ����ʵ�ʷ��͸�������������ٶ�ֵ (��λΪ 0.1 RPM) */
    // ��RPMֵ����10���õ���0.1RPMΪ��λ������ֵ��
    // ����0.5f��Ϊ�˽����������롣
    // ���������� 0.04 RPM (0.4 scaled) + 0.5f = 0.9f -> 0 (uint16_t)
    // 0.05 RPM (0.5 scaled) + 0.5f = 1.0f -> 1 (uint16_t)
    x_speed_scaled = (uint16_t)(abs_x_rpm * 10 + 0.5f);
    y_speed_scaled = (uint16_t)(abs_y_rpm * 10 + 0.5f);
    
    // �ٴμ�������� scaled speed �Ƿ񳬳� uint16_t �����ֵ��
    // ������������ǯλ�� (MOTOR_MAX_SPEED * RPM_TO_SCALED_FACTOR) ���ᳬ�� uint16_t��
    // ����Ϊ³���Լ�飬�������Ӵ��С�
//    uint16_t max_scaled_speed = (uint16_t)(MOTOR_MAX_SPEED * 10 + 0.5f);
//    if (x_speed_scaled > max_scaled_speed) {
//        x_speed_scaled = max_scaled_speed;
//    }
//    if (y_speed_scaled > max_scaled_speed) {
//        y_speed_scaled = max_scaled_speed;
//    }


//    /* ���ӵ��Դ�ӡȷ�ϼ��� */
//    my_printf(&huart1, "X: input_rpm=%.1f, dir=%d, abs_rpm=%.1f, scaled_speed=%u; Y: input_rpm=%.1f, dir=%d, abs_rpm=%.1f, scaled_speed=%u\r\n",
//              x_rpm, x_dir, abs_x_rpm, x_speed_scaled,
//              y_rpm, y_dir, abs_y_rpm, y_speed_scaled);
    
    /* ����X���� */
    Emm_VelocityControl(&x_motor,x_dir,x_speed_scaled,MOTOR_ACCEL,MOTOR_SYNC_FLAG);

    /* ����Y���� */
    Emm_VelocityControl(&y_motor,y_dir,y_speed_scaled,MOTOR_ACCEL,MOTOR_SYNC_FLAG);
}

/**
 * @brief ����XY�����ƶ�һ�ξ��루ʹ��λ��ģʽ��
 * @param x_distance X���ƶ����루������������ֵΪCW���򣬸�ֵΪCCW����
 * @param y_distance Y���ƶ����루������������ֵΪCW���򣬸�ֵΪCCW����
 */
void Step_Motor_Set_Pwm(int32_t x_distance, int32_t y_distance)
{
    uint8_t x_dir, y_dir;
    uint32_t x_clk, y_clk;
    uint16_t speed = MOTOR_MAX_SPEED;  /* ʹ������ٶȣ��������Ҫ���� */
    uint8_t acc = MOTOR_ACCEL;        /* ʹ��Ԥ������ٶ� */

    /* ����X�᷽��������� */
    if (x_distance >= 0)
    {
        x_dir = 0; /* CW���� */
        x_clk = (uint32_t)x_distance;
    }
    else
    {
        x_dir = 1; /* CCW���� */
        x_clk = (uint32_t)(-x_distance); /* ȡ����ֵ */
    }

    /* ����Y�᷽��������� */
    if (y_distance >= 0)
    {
        y_dir = 0; /* CW���� */
        y_clk = (uint32_t)y_distance;
    }
    else
    {
        y_dir = 1; /* CCW���� */
        y_clk = (uint32_t)(-y_distance); /* ȡ����ֵ */
    }

    /* 控制 X 轴电机运动（相对位置模式） */
    Emm_PositionControl(&x_motor, x_dir, speed, acc, x_clk, false, MOTOR_SYNC_FLAG);

    /* 控制 Y 轴电机运动（相对位置模式）
     * ⚠ 原代码这一行传的是 `&x_motor` —— 复制粘贴笔误。后果：X 轴连收两条位置命令
     *   （第二条用 Y 的步数把第一条覆盖），而 **Y 轴永远不动**。已改为 &y_motor。
     * ⚠ 但 y_motor 绑在 huart4 上，而 UART4 现在归**鱼眼循迹**（见 task.c 里
     *   Step_Motor_Init 已停用的说明）。所以此函数当前**不可用**：真要用双轴步进，
     *   先把鱼眼挪到别的口、或把 Y 轴改绑其它串口。*/
    Emm_PositionControl(&y_motor, y_dir, speed, acc, y_clk, false, MOTOR_SYNC_FLAG);
}
void Step_Motor_Stop(void)
{
	Emm_StopNow(&x_motor,false);
	Emm_StopNow(&y_motor,false);
}
