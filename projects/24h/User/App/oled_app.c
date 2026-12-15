#include "oled_app.h"
#include "oled.h"

//extern I2C_HandleTypeDef hi2c2;

/**
 * @brief	ʹ������printf�ķ�ʽ��ʾ�ַ�������ʾ6x8��С��ASCII�ַ�
 * @param x  Character position on the X-axis  range��0 - 127
 * @param y  Character position on the Y-axis  range��0 - 3
 * ���磺oled_printf(0, 0, "Data = %d", dat);
 **/
int oled_printf(uint8_t x, uint8_t y, const char *format, ...)
{
  char buffer[512]; // ��ʱ�洢��ʽ������ַ���
  va_list arg;      // �����ɱ����
  int len;          // �����ַ�������

  va_start(arg, format);
  // ��ȫ�ظ�ʽ���ַ����� buffer
  len = vsnprintf(buffer, sizeof(buffer), format, arg);
  va_end(arg);

  OLED_ShowStr(x, y, buffer, 8);
  return len;
}


void my_oled_init(void)
{
	OLED_Init();
}	

void oled_task(void)
{
	float yaw = get_yaw();
	/* 第0行：赛题模式 + 已过点数（状态机调试用），尾部空格清残影 */
	oled_printf(0, 0, "M%d P%d          ", get_system_mode(), get_point_count());
	/* 第1行：8路灰度位图（黑线=1，bit0→bit7）+ 在线状态 OK/NC */
	oled_printf(0, 1, "G%d%d%d%d%d%d%d%d %s   ",
	            (Digtal>>0)&0x01, (Digtal>>1)&0x01, (Digtal>>2)&0x01, (Digtal>>3)&0x01,
	            (Digtal>>4)&0x01, (Digtal>>5)&0x01, (Digtal>>6)&0x01, (Digtal>>7)&0x01,
	            get_gray_online() ? "OK" : "NC");
	/* 第2行：连续偏航角(度)，已去环绕 */
	oled_printf(0, 2, "yaw%.1f       ", yaw);
	/* 第3行：左右编码器线速度(cm/s) */
	oled_printf(0, 3, "L%.1f R%.1f    ", left_encoder.speed_cm_s, right_encoder.speed_cm_s);
}

