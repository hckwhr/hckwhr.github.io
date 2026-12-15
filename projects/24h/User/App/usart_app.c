#include "usart_app.h"
#include "jy901s_driver.h"
#include "oled.h"   // OLED_ProbeAddr 用于 I2C2 扫描

extern UART_HandleTypeDef huart1;
extern DMA_HandleTypeDef hdma_usart1_rx;

extern UART_HandleTypeDef huart5;

#include "pid_tune.inc"

uint8_t uart_rx_dma_buffer[128] = {0};
uint8_t uart_dma_buffer[128] = {0};
struct rt_ringbuffer uart_ringbuffer;
uint8_t ringbuffer_pool[128];

int my_printf(UART_HandleTypeDef *huart, const char *format, ...)
{
	char buffer[512];
	va_list arg;
	int len;
	// ��ʼ���ɱ�����б�
	va_start(arg, format);
	len = vsnprintf(buffer, sizeof(buffer), format, arg);
	va_end(arg);
	HAL_UART_Transmit(huart, (uint8_t *)buffer, (uint16_t)len, 0xFF);
	return len;
}

void uart_init(void)
{
    tune_rx_init();
	/* ���ڻ��λ�������ʼ���������첽������������ */
  rt_ringbuffer_init(&uart_ringbuffer, ringbuffer_pool, sizeof(ringbuffer_pool));
	/*��������DMA�����ж�*/
	HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uart_rx_dma_buffer, sizeof(uart_rx_dma_buffer));
	__HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);
}
	
/**
 * @brief UART DMA������ɻ�����¼��ص�����
 * @param huart UART���
 * @param Size ָʾ���¼�����ǰ��DMA�Ѿ��ɹ������˶����ֽڵ�����
 * @retval None
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	// 1. ȷ����Ŀ�괮�� (USART1)
	if (huart->Instance == UART5) { tune_rx_idle(Size); return; }
    if (huart->Instance == USART1)
	{
		// 2. ����ֹͣ��ǰ�� DMA ���� (������ڽ�����)
		//    ��Ϊ�����ж���ζ�ŷ��ͷ��Ѿ�ֹͣ����ֹ DMA �����ȴ������
		HAL_UART_DMAStop(huart);

		rt_ringbuffer_put(&uart_ringbuffer, uart_rx_dma_buffer, Size);

		// 5. ��� DMA ���ջ�������Ϊ�´ν�����׼��
		//    ��Ȼ memcpy ֻ������ Size �������������������������
		memset(uart_rx_dma_buffer, 0, sizeof(uart_rx_dma_buffer));

		// 6. **�ؼ�������������һ�� DMA ���н���**
		//    �����ٴε��ã�����ֻ�������һ��
		HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uart_rx_dma_buffer, sizeof(uart_rx_dma_buffer));

		// 7. ���֮ǰ�ر��˰����жϣ�������Ҫ�������ٴιر� (������Ҫ)
		__HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);
	}
}


void uart_task(void)
{
	uint16_t length;

	tune_poll();
    length = rt_ringbuffer_data_len(&uart_ringbuffer);

//	my_printf(&huart1, "666\r\n");
	
	if (length == 0)
		return;

	rt_ringbuffer_get(&uart_ringbuffer, uart_dma_buffer, length);
	
	uint8_t num = 2;
	int8_t pwm = 2;
	sscanf(uart_dma_buffer, "set_%d:%d", &num, &pwm);
	if(num == 0)
	{
//		motor_set_l(pwm);
		pid_set_target(&pid_speed_left, pwm);
		my_printf(&huart1, "set_l_ok:%d\r\n", pwm);
	}
	else if(num == 1)
	{
		motor_set_r(pwm);
		pid_set_target(&pid_speed_right, pwm);
		my_printf(&huart1, "set_r_ok:%d\r\n", pwm);
	}
	else
	{
		my_printf(&huart1, "uart1:%s\r\n", uart_dma_buffer);
		my_printf(&huart5, "uart1:%s\r\n", uart_dma_buffer);
	}
		
	
	// ��ս��ջ�����
	memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
}

/* ===== 诊断输出：走 UART5（外接 USB-TTL 蓝牙槽, 115200 8N1） ===== */

/* 上电扫描 I2C1(IMU) + I2C2(OLED) 总线，报告在线地址（诊断 OLED / BNO08x） */
void i2c2_scan_report(void)
{
	uint8_t found;

	/* I2C1: BNO08x(0x4A/0x4B) / AHT20(0x38) / ICM20608(0x68) */
	my_printf(&huart5, "\r\n=== I2C1 scan (IMU bus PB6/PB7) ===\r\n");
	found = 0;
	for(uint8_t a = 0x08; a < 0x78; a++)
	{
		if(bno_probe_addr(a)) { my_printf(&huart5, "  found 0x%02X\r\n", a); found++; }
	}
	if(found == 0) my_printf(&huart5, "  NONE! BNO08x not on bus (check wiring)\r\n");
	else           my_printf(&huart5, "  %d dev. BNO08x=0x4A(ADR=GND)/0x4B(ADR=VCC)\r\n", found);

	/* I2C2: OLED(0x3C) */
	my_printf(&huart5, "=== I2C2 scan (OLED bus PB10/PB11) ===\r\n");
	found = 0;
	for(uint8_t a = 0x08; a < 0x78; a++)
	{
		if(OLED_ProbeAddr(a)) { my_printf(&huart5, "  found 0x%02X\r\n", a); found++; }
	}
	if(found == 0) my_printf(&huart5, "  NONE! check OLED power/orientation\r\n");
	else           my_printf(&huart5, "  %d dev. OLED expect 0x3C\r\n", found);
}

/* 周期打印三路验证数据到 UART5：yaw / 8路灰度+在线 / 左右轮速(cm/s) */
void diag_task(void)
{
	my_printf(&huart5,
		"yaw=%.1f G=%d%d%d%d%d%d%d%d on=%d L=%.1f R=%.1f P=%d pY=%.1f\r\n",
		get_yaw(),
		(Digtal>>0)&0x01, (Digtal>>1)&0x01, (Digtal>>2)&0x01, (Digtal>>3)&0x01,
		(Digtal>>4)&0x01, (Digtal>>5)&0x01, (Digtal>>6)&0x01, (Digtal>>7)&0x01,
		get_gray_online(),
		left_encoder.speed_cm_s, right_encoder.speed_cm_s,
		get_point_count(), get_point_yaw());
}
