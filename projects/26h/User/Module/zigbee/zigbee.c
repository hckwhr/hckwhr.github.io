// Author: 红尘客
/**
 * zigbee.c —— 双车协同无线链路实现（UART5 + CC2530 透传）
 * 帧格式与接线见 zigbee.h。
 */
#include "zigbee.h"

#define ZB_H1   0xA5U
#define ZB_H2   0x5AU

/* 收帧状态机 */
typedef enum {
    ST_H1 = 0,      /* 等帧头1 */
    ST_H2,          /* 等帧头2 */
    ST_SRC,         /* 收发送方 ID */
    ST_TYPE,        /* 收类型 */
    ST_LEN,         /* 收长度 */
    ST_PAYLOAD,     /* 收载荷 */
    ST_CHK          /* 收校验和 */
} ZbState_t;

static ZbState_t      s_st;
static uint8_t        s_src, s_type, s_len, s_idx;
static uint8_t        s_pl[ZB_PAYLOAD_MAX];
static ZbRxCallback_t s_cb;

static uint32_t s_tx_cnt, s_rx_cnt, s_err_cnt, s_rx_bytes;
static uint32_t s_last_rx_ms;

/* ===================== 初始化 ===================== */
void Zigbee_Init(ZbRxCallback_t cb)
{
    s_st  = ST_H1;
    s_cb  = cb;
    s_src = 0; s_type = 0; s_len = 0; s_idx = 0;

    s_tx_cnt = 0; s_rx_cnt = 0; s_err_cnt = 0; s_rx_bytes = 0;
    s_last_rx_ms = 0;

    my_printf("[ZB] UART5 115200  TX=PC12(H9 pin1) RX=PD2(H9 pin2)\r\n");
    my_printf("[ZB] this car = ID %d   peer = ID %d\r\n", ZB_MY_ID, ZB_PEER_ID);
}

/* ===================== 接收状态机 =====================
 * 逐字节推进；任何一步对不上就回到 ST_H1 重新找帧头。
 * 透传链路会丢包/粘包，这样最多丢一帧就能重新对齐。
 */
void Zigbee_FeedByte(uint8_t rx)
{
    s_rx_bytes++;

    switch (s_st) {

    case ST_H1:
        if (rx == ZB_H1) { s_st = ST_H2; }
        break;

    case ST_H2:
        /* 收到 H1H1 时留在 ST_H2（可能是上一帧尾巴 + 新帧头），避免漏掉真帧头 */
        if      (rx == ZB_H2) { s_st = ST_SRC; }
        else if (rx == ZB_H1) { s_st = ST_H2;  }
        else                  { s_st = ST_H1;  }
        break;

    case ST_SRC:
        s_src = rx;
        s_st  = ST_TYPE;
        break;

    case ST_TYPE:
        s_type = rx;
        s_st   = ST_LEN;
        break;

    case ST_LEN:
        if (rx > ZB_PAYLOAD_MAX) {          /* 长度非法 → 丢帧 */
            s_err_cnt++;
            s_st = ST_H1;
        } else {
            s_len = rx;
            s_idx = 0;
            s_st  = (rx == 0U) ? ST_CHK : ST_PAYLOAD;
        }
        break;

    case ST_PAYLOAD:
        s_pl[s_idx++] = rx;
        if (s_idx >= s_len) { s_st = ST_CHK; }
        break;

    case ST_CHK: {
        uint8_t sum = (uint8_t)(s_src + s_type + s_len);
        for (uint8_t i = 0; i < s_len; i++) { sum = (uint8_t)(sum + s_pl[i]); }

        if (sum == rx) {
            /* ★只认对方发来的帧：广播模式下自己的帧可能被回环，忽略掉 */
            if (s_src != (uint8_t)ZB_MY_ID) {
                s_rx_cnt++;
                s_last_rx_ms = HAL_GetTick();
                if (s_cb != NULL) { s_cb(s_src, s_type, s_pl, s_len); }
            }
        } else {
            s_err_cnt++;                    /* 校验错 → 丢帧 */
        }
        s_st = ST_H1;
        break;
    }

    default:
        s_st = ST_H1;
        break;
    }
}

/* ===================== 发送 ===================== */
uint8_t Zigbee_Send(uint8_t type, const uint8_t *payload, uint8_t len)
{
    if (len > ZB_PAYLOAD_MAX) { return 0U; }
    if ((payload == NULL) && (len > 0U)) { return 0U; }

    uint8_t buf[ZB_FRAME_MAX];
    uint8_t n = 0;

    buf[n++] = ZB_H1;
    buf[n++] = ZB_H2;
    buf[n++] = (uint8_t)ZB_MY_ID;
    buf[n++] = type;
    buf[n++] = len;

    uint8_t sum = (uint8_t)((uint8_t)ZB_MY_ID + type + len);
    for (uint8_t i = 0; i < len; i++) {
        buf[n++] = payload[i];
        sum = (uint8_t)(sum + payload[i]);
    }
    buf[n++] = sum;

    /* 阻塞发送：一帧最长 22 字节 @115200 ≈ 1.9ms。
     * 心跳 200ms 一次，占比很低；若以后要高频发，改 DMA 发送。*/
    HAL_UART_Transmit(&huart5, buf, n, 20);
    s_tx_cnt++;

    return 1U;
}

/* ===================== 查询 ===================== */
uint8_t Zigbee_IsLinked(void)
{
    if (s_rx_cnt == 0U) { return 0U; }
    return ((HAL_GetTick() - s_last_rx_ms) < (uint32_t)ZB_LINK_TIMEOUT_MS) ? 1U : 0U;
}

uint32_t Zigbee_GetTxCount(void)  { return s_tx_cnt;   }
uint32_t Zigbee_GetRxCount(void)  { return s_rx_cnt;   }
uint32_t Zigbee_GetErrCount(void) { return s_err_cnt;  }
uint32_t Zigbee_GetRxBytes(void)  { return s_rx_bytes; }
