// Author: 郝晨凯
/**
 * ballcam_app.c —— MaixCAM2 钢珠位置接收实现
 * 接线、协议、设计理由见 ballcam_app.h。
 */
#include "ballcam_app.h"

/* 帧格式：0xAA 0x55 | pos_i16 | vel_i16 | valid_u8 | frame_u8 | crc16_u16 */
#define FRAME_LEN        10u
#define HDR0             0xAAu
#define HDR1             0x55u

/* ===================== 接收状态（volatile：ISR 写、主循环读） ===================== */
static volatile uint8_t  s_buf[FRAME_LEN];
static volatile uint8_t  s_idx      = 0;      /* 帧内字节索引 */
static volatile uint8_t  s_recving  = 0;      /* 1 = 已收到帧头，正在收帧体 */

static volatile float    s_pos_cm   = 0.0f;
static volatile float    s_vel_cms  = 0.0f;
static volatile uint8_t  s_valid    = 0;
static volatile uint8_t  s_frame_no = 0;
static volatile uint8_t  s_lost     = 0;      /* 最近一次丢帧数 */
static volatile uint8_t  s_first    = 1;      /* 首帧不判丢帧 */
static volatile uint32_t s_last_ms  = 0;

static volatile uint32_t s_rx_bytes = 0;
static volatile uint32_t s_ok_cnt   = 0;
static volatile uint32_t s_err_cnt  = 0;

/* ===================== CRC16-MODBUS（与视觉端 Python 实现必须一致） ===================== */
static uint16_t crc16(const volatile uint8_t *d, uint8_t len)
{
    uint16_t crc = 0xFFFFu;
    uint8_t  i, j;

    for (i = 0; i < len; i++) {
        crc ^= (uint16_t)d[i];
        for (j = 0; j < 8u; j++) {
            crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0xA001u) : (uint16_t)(crc >> 1);
        }
    }
    return crc;
}

/* ===================== 帧解析 ===================== */
static void parse_frame(void)
{
    uint16_t rx_crc = (uint16_t)s_buf[8] | ((uint16_t)s_buf[9] << 8);
    int16_t  pos_raw, vel_raw;
    uint8_t  fno;

    if (crc16(s_buf, 8u) != rx_crc) {
        s_err_cnt++;
        return;                              /* CRC 不过：整帧丢弃，不污染控制律 */
    }

    pos_raw = (int16_t)((uint16_t)s_buf[2] | ((uint16_t)s_buf[3] << 8));
    vel_raw = (int16_t)((uint16_t)s_buf[4] | ((uint16_t)s_buf[5] << 8));
    fno     = s_buf[7];

    /* 丢帧检测：帧号应逐帧 +1。丢帧会让控制律的 dt 假设失真，必须让上层知道。*/
    if (s_first) {
        s_first = 0;
        s_lost  = 0;
    } else {
        s_lost = (uint8_t)((uint8_t)(fno - s_frame_no) - 1u);
    }
    s_frame_no = fno;

    s_pos_cm  = (float)pos_raw * 0.01f;      /* 0.01cm → cm */
    s_vel_cms = (float)vel_raw * 0.1f;       /* 0.1cm/s → cm/s */
    s_valid   = (s_buf[6] != 0u) ? 1u : 0u;
    s_last_ms = HAL_GetTick();
    s_ok_cnt++;
}

/* ===================== 帧状态机（ISR 内调用） ===================== */
void BallCam_FeedByte(uint8_t rx)
{
    s_rx_bytes++;

    if (!s_recving) {
        /* 等帧头：连续 0xAA 0x55 才进入收帧体。
         * 单字节 0xAA 不够 —— 位置数据里也可能出现 0xAA，会误同步。*/
        if (s_idx == 0u) {
            if (rx == HDR0) { s_buf[0] = rx; s_idx = 1u; }
        } else {
            if (rx == HDR1) { s_buf[1] = rx; s_idx = 2u; s_recving = 1u; }
            else if (rx == HDR0) { s_idx = 1u; }   /* AA AA：留后一个当帧头 */
            else { s_idx = 0u; }
        }
        return;
    }

    s_buf[s_idx++] = rx;
    if (s_idx >= FRAME_LEN) {
        parse_frame();
        s_idx = 0u;
        s_recving = 0u;
    }
}

/* ===================== USART6 中断实体 =====================
 * 由 stm32f4xx_it.c 的 USART6_IRQHandler 转调（不走 HAL_UART_IRQHandler）。
 *
 * ★为什么绕开 HAL：HAL 遇到 ORE/FE 会走 ErrorCallback 并**停掉接收**，
 *   而视觉端是持续发流的，一次溢出就会让接收永久停摆 —— 摆杆随即失去位置反馈。
 *   这里自己收、自己清错误标志，任何错误都就地自恢复。
 * F4 清错误标志方式：**读 SR，再读 DR**。
 */
void BallCam_UartIsr(void)
{
    uint32_t sr = USART6->SR;

    if (sr & USART_SR_RXNE) {
        BallCam_FeedByte((uint8_t)(USART6->DR & 0xFFu));
    }
    if (sr & (USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE)) {
        (void)USART6->DR;
    }
}

/* ===================== 初始化 ===================== */
void BallCam_Init(void)
{
    s_idx = 0u; s_recving = 0u;
    s_pos_cm = 0.0f; s_vel_cms = 0.0f; s_valid = 0u;
    s_frame_no = 0u; s_lost = 0u; s_first = 1u; s_last_ms = 0u;
    s_rx_bytes = 0u; s_ok_cnt = 0u; s_err_cnt = 0u;

    /* 开中断前先抽空 RX + 清全部错误标志：
     * MCU 复位不会给 MaixCAM2 断电，它一直在连续发流，复位可能正好落在某字节中间，
     * 导致 UART 锁到错误的位边界或置起 ORE。清干净后靠帧间空隙自然重新对齐。*/
    __HAL_UART_DISABLE_IT(&huart6, UART_IT_RXNE);
    (void)USART6->SR; (void)USART6->DR;
    (void)USART6->SR; (void)USART6->DR;
    __HAL_UART_ENABLE_IT(&huart6, UART_IT_RXNE);

    HAL_NVIC_ClearPendingIRQ(USART6_IRQn);
    /* 优先级 1：比 SysTick(15) 高。115200 下一字节仅 87µs，中断被压太久会丢字节。*/
    HAL_NVIC_SetPriority(USART6_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(USART6_IRQn);

    my_printf("[CAM] USART6 115200  RX=PC7(CAM port) <- MaixCAM2 A21(UART4_TX)\r\n");
    my_printf("[CAM] frame: AA 55 | pos_i16 | vel_i16 | valid | frame | crc16   (10B)\r\n");
}

/* ===================== 对外接口 ===================== */
uint8_t BallCam_GetBall(float *pos_cm, float *vel_cms)
{
    if (!BallCam_IsOnline() || !s_valid) { return 0u; }
    if (pos_cm  != NULL) { *pos_cm  = s_pos_cm;  }
    if (vel_cms != NULL) { *vel_cms = s_vel_cms; }
    return 1u;
}

uint8_t BallCam_IsOnline(void)
{
    return (s_ok_cnt > 0u && (HAL_GetTick() - s_last_ms) < BALLCAM_TIMEOUT_MS) ? 1u : 0u;
}

uint32_t BallCam_GetRxBytes(void)   { return s_rx_bytes; }
uint32_t BallCam_GetOkCount(void)   { return s_ok_cnt;   }
uint32_t BallCam_GetErrCount(void)  { return s_err_cnt;  }
uint8_t  BallCam_GetLostFrames(void){ return s_lost;     }
