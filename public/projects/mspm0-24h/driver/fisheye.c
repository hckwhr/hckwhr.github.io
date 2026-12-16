// Author: 郝晨凯
/**
 * fisheye.c —— 鱼眼循迹模块 Path Fish（UART1 串口版）实现
 *
 * 帧协议（厂家 UART 例程逐字核对，循迹/demo/MSPM0G3507/UART）：
 *   '#'(帧头) + 12×ASCII'0'/'1'(每路,'1'=压线) + '!'(帧尾)。
 *   收到帧头开始收，收满 12 位遇帧尾即一帧有效；中途非法字符/超长则丢弃本帧重新等帧头。
 *   全部在 UART1 RX 中断里逐字节喂状态机（ISR 只搬字节+置标志，不做重活）。
 *
 * 偏差：12 路对称线性权重(±12.5)加权质心 → 与旧 8 路灰度同量纲，
 *       循线 PID 增益 LINE_KP/LINE_KD 可逐字复用（KB 07 §五）。
 */
#include "driver/fisheye.h"

#define FE_START  '#'
#define FE_END    '!'

/* ---- 供上层读取的最近一帧（volatile：中断写、主循环读）---- */
static volatile uint8_t  s_ch[FISHEYE_CH_NUM] = {0};  /* 最近一帧 12 路（1=压线）*/
static volatile uint8_t  s_ready   = 0;               /* 曾收到过至少一帧有效数据 */
static volatile uint32_t s_last_ms = 0;               /* 最近一帧 uwTick（判在线）*/
static volatile uint32_t s_rx_bytes = 0;              /* 累计收到字节数（诊断:一直增=在收;不动=没收到）*/

/* ---- 中断内帧解析状态机的私有缓存 ---- */
static uint8_t s_buf[FISHEYE_CH_NUM];                 /* 当前帧累积 */
static uint8_t s_idx    = 0;                          /* 已收位数 */
static uint8_t s_recv   = 0;                          /* 1=已收到帧头，正在帧内 */

/* 逐字节状态机（厂家 UART_Process 同款）。仅在 RX 中断里调用。*/
static void fisheye_feed(uint8_t rx)
{
    if (!s_recv) {                       /* 帧外：只等帧头 */
        if (rx == FE_START) { s_recv = 1; s_idx = 0; }
        return;
    }
    if (rx == FE_END) {                  /* 帧尾：收满 12 位才算有效 */
        if (s_idx == FISHEYE_CH_NUM) {
            for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) s_ch[i] = s_buf[i];
            s_ready   = 1;
            s_last_ms = uwTick;
        }
        s_recv = 0;
        return;
    }
    if (rx == '0' || rx == '1') {        /* 数据位 */
        if (s_idx < FISHEYE_CH_NUM) s_buf[s_idx++] = (rx == '1') ? 1u : 0u;
        else                        s_recv = 0;      /* 超长 → 丢帧 */
    } else {
        s_recv = 0;                                   /* 非法字符 → 丢帧 */
    }
}

void fisheye_init(void)
{
    s_ready = 0; s_recv = 0; s_idx = 0; s_last_ms = 0; s_rx_bytes = 0;
    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) { s_ch[i] = 0; s_buf[i] = 0; }

    /* ★关键：NRST 复位不给鱼眼断电,鱼眼一直在连续发流。复位可能正好落在某个字节中间,
     * 导致 UART 上电时锁到错误的位边界 / 置位溢出·帧错误标志 → 该复位相位起来就一直收不到有效帧(NC)。
     * 所以开中断前先"抽空 RX FIFO + 清掉 RX/溢出/帧/断/校验 全部标志",让 UART 从干净状态起步,
     * 下一个帧间空闲(≈3.8ms)到来时自然重新对齐字节边界 → 与复位相位无关,不再时好时坏。*/
    while (!DL_UART_Main_isRXFIFOEmpty(UART_FE_INST))
        (void)DL_UART_Main_receiveData(UART_FE_INST);
        DL_UART_Main_clearInterruptStatus(UART_FE_INST,
        DL_UART_INTERRUPT_RX            | DL_UART_INTERRUPT_OVERRUN_ERROR |
        DL_UART_INTERRUPT_FRAMING_ERROR | DL_UART_INTERRUPT_BREAK_ERROR   |
        DL_UART_INTERRUPT_PARITY_ERROR);

    NVIC_ClearPendingIRQ(UART_FE_INST_INT_IRQN);
    NVIC_EnableIRQ(UART_FE_INST_INT_IRQN);
}

/* UART1(鱼眼) RX 中断入口。SysConfig $name=UART_FE → 宏 UART_FE_INST_IRQHandler。
 * 与 UART0 控制台(UART_0_INST_IRQHandler)不同向量，互不干扰。*/
void UART_FE_INST_IRQHandler(void)
{
    /* 不判具体中断源，进来就把 RX FIFO 一次抽空 —— 防溢出/错误标志把 RX 卡死
     * (这正是"通一次、重上电又收不到"的常见软件原因)。顺带累加收字节数供诊断。*/
    (void)DL_UART_Main_getPendingInterrupt(UART_FE_INST);   /* 读 IIDX 顺带清中断 */
    while (!DL_UART_Main_isRXFIFOEmpty(UART_FE_INST)) {
        uint8_t rx = DL_UART_Main_receiveData(UART_FE_INST);
        s_rx_bytes++;
        fisheye_feed(rx);
    }
    /* 清错误标志(溢出/帧/断/校验)：mid-stream 造成的帧/溢出错误就地自恢复,不 latch 锁死 RX。*/
    DL_UART_Main_clearInterruptStatus(UART_FE_INST,
        DL_UART_INTERRUPT_OVERRUN_ERROR | DL_UART_INTERRUPT_FRAMING_ERROR |
        DL_UART_INTERRUPT_BREAK_ERROR   | DL_UART_INTERRUPT_PARITY_ERROR);
}

uint32_t fisheye_rx_count(void) { return s_rx_bytes; }   /* 诊断:累计收到的字节数 */

uint8_t fisheye_get_channels(uint8_t ch[FISHEYE_CH_NUM])
{
    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) ch[i] = s_ch[i];
    return s_ready;
}

uint8_t fisheye_is_online(void)
{
    return (s_ready && (uwTick - s_last_ms) < (uint32_t)FISHEYE_TIMEOUT_MS) ? 1u : 0u;
}

/* 12 路对称线性权重（bit0 最左 .. bit11 最右），两端 ±12.5、等间距：
 *   w[i] = (i - 5.5) * (12.5 / 5.5)
 * 极值 ±12.5 与旧 8 路灰度一致 → 循线增益 LINE_KP/LINE_KD 直接复用。*/
static const float FE_W[FISHEYE_CH_NUM] = {
    -12.500f, -10.227f, -7.955f, -5.682f, -3.409f, -1.136f,
      1.136f,   3.409f,  5.682f,  7.955f, 10.227f, 12.500f
};

/* 压线路数上限:超过多半是斜切/垂直跨线(非可循的线) → 判丢线,让上层保持上次偏差 */
#define FISHEYE_CROSS_MAX  8u

uint8_t fisheye_line_error(float *e)
{
    uint8_t ch[FISHEYE_CH_NUM];
    if (!fisheye_get_channels(ch)) return 0;   /* 从未收到帧 */
    if (!fisheye_is_online())      return 0;   /* 超时=断线/离线 → 上层保持上次偏差 */

    /* 取"最长连续压线段"(=主线),用它两端中点作偏差 → 比质心平均稳:
     * 只认主线段范围中心,不被"一边压线多一边少"/另一侧零散误检把平均拉偏。*/
    uint8_t best_lo = 0, best_hi = 0, best_len = 0;
    uint8_t cur_lo = 0, cur_len = 0, total = 0;
    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) {
        if (ch[i] == FISHEYE_LINE_ON) {
            total++;
            if (cur_len == 0) cur_lo = i;
            cur_len++;
            if (cur_len > best_len) { best_len = cur_len; best_lo = cur_lo; best_hi = i; }
        } else {
            cur_len = 0;
        }
    }
    if (best_len == 0)             return 0;    /* 全丢线（没有一路压线）*/
    if (total > FISHEYE_CROSS_MAX) return 0;    /* 压线过宽=跨线,判丢线让上层保持,不乱打方向 */

    if (e) *e = (FE_W[best_lo] + FE_W[best_hi]) * 0.5f;  /* 主线段中点。e>0偏右/<0偏左/=0居中 */
    return 1;
}

#if FISHEYE_PRINT_TEST
void fisheye_task(void)
{
    uint8_t ch[FISHEYE_CH_NUM];
    uint8_t on = fisheye_get_channels(ch) && fisheye_is_online();
    if (!on) { my_printf(UART_0_INST, "FE NC\r\n"); return; }
    char s[FISHEYE_CH_NUM + 1];
    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) s[i] = ch[i] ? '1' : '0';
    s[FISHEYE_CH_NUM] = '\0';
    float e = 0.0f; (void)fisheye_line_error(&e);
    my_printf(UART_0_INST, "FE %s e=%d\r\n", s, (int)e);
}
#endif
