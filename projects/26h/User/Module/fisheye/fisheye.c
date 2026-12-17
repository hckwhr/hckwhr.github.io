// Author: 红尘客
/**
 * fisheye.c —— 鱼眼循迹模块 Path Fish（UART4 串口版）实现
 *
 * 帧协议、接线、为什么从 I2C 换成 UART，见 fisheye.h。
 * 状态机与"上电清 RX"的处理逐字移植自 MSPM0 源工程
 * `Micu_MSPM0_RaceTemplate/driver/fisheye.c`（那版是同一模块的 UART 实现）。
 */
#include "fisheye.h"

#define FE_START  '#'
#define FE_END    '!'

/* ---- 供上层读取的最近一帧（volatile：中断写、主循环读）---- */
static volatile uint8_t  s_ch[FISHEYE_CH_NUM];   /* 最近一帧 12 路（1=压线） */
static volatile uint8_t  s_ready;                /* 曾收到过至少一帧有效数据 */
static volatile uint32_t s_last_ms;              /* 最近一帧时刻（判在线） */
static volatile uint32_t s_rx_bytes;             /* 累计收到字节数（诊断） */
static volatile uint32_t s_frame_ok;             /* 累计有效帧数 */
static volatile uint32_t s_frame_err;            /* 累计丢帧数 */

/* ---- 中断内帧解析状态机的私有缓存 ---- */
static uint8_t s_buf[FISHEYE_CH_NUM];            /* 当前帧累积 */
static uint8_t s_idx;                            /* 已收位数 */
static uint8_t s_recv;                           /* 1 = 已收到帧头，正在帧内 */

/* ===================== 帧状态机（仅在 RX 中断里调用） =====================
 * 帧外只等 '#'；帧内收 '0'/'1'，遇 '!' 且刚好收满 12 位才算一帧有效。
 * 非法字符或超长 → 丢弃本帧重新等帧头 —— 这就是**自动重新对齐**的机制：
 * 无论从字节流的哪个位置开始收，最多丢一帧就能对上。
 */
void Fisheye_FeedByte(uint8_t rx)
{
    if (!s_recv) {                       /* 帧外：只等帧头 */
        if (rx == FE_START) { s_recv = 1U; s_idx = 0U; }
        return;
    }

    if (rx == FE_END) {                  /* 帧尾：收满 12 位才算有效 */
        if (s_idx == FISHEYE_CH_NUM) {
            for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) { s_ch[i] = s_buf[i]; }
            s_ready   = 1U;
            s_last_ms = HAL_GetTick();
            s_frame_ok++;
        } else {
            s_frame_err++;               /* 位数不对 */
        }
        s_recv = 0U;
        return;
    }

    if ((rx == '0') || (rx == '1')) {    /* 数据位 */
        if (s_idx < FISHEYE_CH_NUM) {
            s_buf[s_idx++] = (rx == '1') ? 1U : 0U;
        } else {
            s_recv = 0U;                 /* 超长 → 丢帧 */
            s_frame_err++;
        }
    } else {
        s_recv = 0U;                     /* 非法字符 → 丢帧 */
        s_frame_err++;
    }
}

/* ===================== UART4 中断实体 =====================
 * 由 stm32f4xx_it.c 的 UART4_IRQHandler 转调（不走 HAL_UART_IRQHandler）。
 *
 * ★为什么绕开 HAL：HAL 遇到 ORE/FE 会走 ErrorCallback 并**停掉接收**，
 *   而鱼眼是持续发流的，一次溢出就会让接收永久停摆。这里自己收、自己清错误标志，
 *   任何错误都就地自恢复，不 latch 锁死 RX。
 *
 * F4 的 USART 清错误标志方式：**读 SR，再读 DR**。
 */
void Fisheye_UartIsr(void)
{
    uint32_t sr = UART4->SR;

    if (sr & USART_SR_RXNE) {                    /* 收到一字节（读 DR 同时清 RXNE） */
        uint8_t rx = (uint8_t)(UART4->DR & 0xFFU);
        s_rx_bytes++;
        Fisheye_FeedByte(rx);
    }

    /* 溢出/帧/噪声/校验错误：上面已读过 SR，这里补读 DR 即完成清除 */
    if (sr & (USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE)) {
        (void)UART4->DR;
    }
}

/* ===================== 初始化 ===================== */
void Fisheye_Init(void)
{
    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) { s_ch[i] = 0U; s_buf[i] = 0U; }
    s_ready = 0U; s_recv = 0U; s_idx = 0U;
    s_last_ms = 0U; s_rx_bytes = 0U; s_frame_ok = 0U; s_frame_err = 0U;

    /* ★★关键（移植自 MSPM0 版，正是"时好时坏/一直收不到"的根治手段）：
     * NRST 复位**不给鱼眼断电**，模块一直在连续发流。复位可能正好落在某个字节中间，
     * 导致 UART 上电时锁到错误的位边界，或置起溢出/帧错误标志 —— 该复位相位起来
     * 就一直收不到有效帧。
     * 所以开中断前先"抽空 RX + 清掉全部错误标志"，让 UART 从干净状态起步；
     * 下一个帧间空闲（200Hz → 约 3.8ms）到来时自然重新对齐字节边界
     * → 与复位落在什么时刻无关，不再时好时坏。*/
    __HAL_UART_DISABLE_IT(&huart4, UART_IT_RXNE);
    (void)UART4->SR;
    (void)UART4->DR;                 /* 读 SR 再读 DR：抽空 RX + 清 ORE/FE/NE/PE */
    (void)UART4->SR;
    (void)UART4->DR;                 /* 再来一次，确保 FIFO/影子寄存器都空 */

    __HAL_UART_ENABLE_IT(&huart4, UART_IT_RXNE);

    HAL_NVIC_ClearPendingIRQ(UART4_IRQn);
    /* 优先级设得比 SysTick(15) 高：115200 下一字节仅 87µs，中断被压太久会丢字节。
     * 数值越小优先级越高；1 与其它外设中断同档，够用且不会饿死系统。*/
    HAL_NVIC_SetPriority(UART4_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(UART4_IRQn);

    my_printf("[FE] UART4 115200  RX=PA1(STEP1 pin1) <- fisheye TX\r\n");
    my_printf("[FE] frame: '#' + 12x'0'/'1' + '!'   (power the module from 5V, NOT STEP1 pin8=+24V)\r\n");
}

/* ===================== 周期任务（仅诊断打印，不碰硬件） ===================== */
void Fisheye_Update(void)
{
#if FISHEYE_RAW_DEBUG
    static uint32_t dbg_ms = 0;

    if ((int32_t)(HAL_GetTick() - dbg_ms) < 0) { return; }
    dbg_ms = HAL_GetTick() + 500U;

    char s[FISHEYE_CH_NUM + 1];
    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) { s[i] = s_ch[i] ? '1' : '0'; }
    s[FISHEYE_CH_NUM] = '\0';

    my_printf("[FE-RAW] rx=%lu frame=%lu err=%lu %s %s\r\n",
              (unsigned long)s_rx_bytes, (unsigned long)s_frame_ok,
              (unsigned long)s_frame_err, s,
              Fisheye_IsOnline() ? "ONLINE" : "NC");
#endif
}

/* ===================== 查询接口 ===================== */
uint8_t Fisheye_GetChannels(uint8_t ch[FISHEYE_CH_NUM])
{
    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) { ch[i] = s_ch[i]; }
    return s_ready;
}

uint8_t Fisheye_IsOnline(void)
{
    return (s_ready && ((HAL_GetTick() - s_last_ms) < (uint32_t)FISHEYE_TIMEOUT_MS)) ? 1U : 0U;
}

uint32_t Fisheye_GetRxBytes(void)  { return s_rx_bytes;  }
uint32_t Fisheye_GetOkCount(void)  { return s_frame_ok;  }
uint32_t Fisheye_GetErrCount(void) { return s_frame_err; }

/* ★ 12 路对称线性权重（ch[0] 最左 .. ch[11] 最右），满量程 **±4.0**：
 *       w[i] = (i - 5.5) / 5.5 * 4.0
 * 对齐 24_h_ok_bno08x 的 8 路灰度权重 {-4,-3,-2,-1,1,2,3,4}（满量程也是 ±4.0），
 * 那台车实测丝滑的 LINE_KP=8.25 因此可逐字复用，无需按比例换算。
 * ⚠ 改这张表就必须同步改 control_app.c 的 LINE_KP，两者是绑定的一对。*/
static const float FE_W[FISHEYE_CH_NUM] = {
    -4.000f, -3.273f, -2.545f, -1.818f, -1.091f, -0.364f,
     0.364f,  1.091f,  1.818f,  2.545f,  3.273f,  4.000f
};

uint8_t Fisheye_LineError(float *e)
{
    uint8_t ch[FISHEYE_CH_NUM];

    if (!Fisheye_GetChannels(ch)) { return 0U; }   /* 从未收到帧 */
    if (!Fisheye_IsOnline())      { return 0U; }   /* 超时 → 上层保持上次偏差 */

    float sum = 0.0f;
    int   cnt = 0;

    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) {
        if (ch[i] == (uint8_t)FISHEYE_LINE_ON) {
            sum += FE_W[i];
            cnt++;
        }
    }

    if (cnt == 0) { return 0U; }                   /* 全丢线（没有一路压线） */
    if (e != NULL) { *e = sum / (float)cnt; }      /* e>0 线偏右，e<0 线偏左 */
    return 1U;
}

#if FISHEYE_PRINT_TEST
void Fisheye_Task(void)
{
    uint8_t ch[FISHEYE_CH_NUM];
    char    s[FISHEYE_CH_NUM + 1];
    float   e = 0.0f;

    if (!Fisheye_GetChannels(ch) || !Fisheye_IsOnline()) {
        my_printf("[FE] NC  rx=%lu\r\n", (unsigned long)s_rx_bytes);
        return;
    }
    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) { s[i] = ch[i] ? '1' : '0'; }
    s[FISHEYE_CH_NUM] = '\0';

    if (Fisheye_LineError(&e)) {
        my_printf("[FE] %s e=%d.%d\r\n", s, (int)e, (int)((e < 0 ? -e : e) * 10) % 10);
    } else {
        my_printf("[FE] %s LOST\r\n", s);
    }
}
#endif
