// Author: 郝晨凯
/**
 * comm_app.c —— 双车协同应用层实现
 * 职责与"先跑通链路"的判读方法见 comm_app.h。
 */
#include "comm_app.h"
#include "zigbee.h"

static uint16_t    s_my_seq;          /* 本车心跳序号（自增） */
static CommState_t s_my_state;        /* 本车状态 */

static uint16_t    s_peer_seq;        /* 对方最近序号 */
static uint8_t     s_peer_seq_valid;  /* 是否已收到过对方序号（用于首包不算丢包） */
static CommState_t s_peer_state;
static uint32_t    s_lost;            /* 按序号差累计的丢包数 */
static uint8_t     s_last_cmd;        /* 最近收到的命令码 */

/* ===================== 收帧回调 =====================
 * 由 Zigbee_FeedByte() 解析出完整帧时调用 —— 运行在 Uart_Task(10ms) 上下文，
 * 不是中断，可以安全做业务处理。
 */
static void comm_on_frame(uint8_t src_id, uint8_t type,
                          const uint8_t *payload, uint8_t len)
{
    (void)src_id;   /* 链路层已过滤掉自己的帧，这里必是对方 */

    switch (type) {

    case ZB_MSG_HEARTBEAT:
        if (len >= 3U) {
            uint16_t seq = (uint16_t)payload[0] | ((uint16_t)payload[1] << 8);

            /* ★丢包统计：对方序号是连续自增的，中间缺几个就是丢了几个。
             * 首包不算（那时还没有基准）。uint16 自然回绕，差值仍然正确。*/
            if (s_peer_seq_valid) {
                uint16_t gap = (uint16_t)(seq - s_peer_seq);
                if (gap > 1U) { s_lost += (uint32_t)(gap - 1U); }
            }
            s_peer_seq       = seq;
            s_peer_seq_valid = 1U;
            s_peer_state     = (CommState_t)payload[2];
        }
        break;

    case ZB_MSG_CMD:
        if (len >= 1U) {
            s_last_cmd = payload[0];
            my_printf("[COMM] cmd from peer: 0x%02X\r\n", s_last_cmd);
        }
        break;

    case ZB_MSG_STATE:
    case ZB_MSG_ACK:
    default:
        break;      /* 预留给后续赛题逻辑 */
    }
}

/* ===================== 初始化 ===================== */
void Comm_Init(void)
{
    s_my_seq   = 0;
    s_my_state = COMM_STATE_IDLE;

    s_peer_seq       = 0;
    s_peer_seq_valid = 0;
    s_peer_state     = COMM_STATE_IDLE;
    s_lost           = 0;
    s_last_cmd       = 0;

    Zigbee_Init(comm_on_frame);

    my_printf("[COMM] dual-car link ready. heartbeat %dms\r\n", COMM_HEARTBEAT_MS);
    my_printf("[COMM] if RX stays 0: (1) both modules same channel/baud(115200)?\r\n");
    my_printf("[COMM]                (2) TX/RX crossed? Zigbee RX->H9 pin1, TX->H9 pin2\r\n");
    my_printf("[COMM]                (3) the other car flashed with ZB_MY_ID = the other value?\r\n");
}

/* ===================== 周期任务 ===================== */
void Comm_Task(void)
{
    uint8_t pl[3];

    s_my_seq++;
    pl[0] = (uint8_t)(s_my_seq & 0xFFU);
    pl[1] = (uint8_t)(s_my_seq >> 8);
    pl[2] = (uint8_t)s_my_state;

    (void)Zigbee_Send(ZB_MSG_HEARTBEAT, pl, 3U);
}

/* ===================== 对外接口 ===================== */
void Comm_SetMyState(CommState_t st) { s_my_state = st; }

uint8_t Comm_SendCmd(uint8_t cmd)
{
    return Zigbee_Send(ZB_MSG_CMD, &cmd, 1U);
}

uint8_t     Comm_IsLinked(void)    { return Zigbee_IsLinked(); }
CommState_t Comm_GetPeerState(void){ return s_peer_state; }
uint16_t    Comm_GetPeerSeq(void)  { return s_peer_seq; }
uint32_t    Comm_GetLost(void)     { return s_lost; }

uint8_t Comm_GetLastCmd(void)
{
    uint8_t c = s_last_cmd;
    s_last_cmd = 0;        /* 读后自动清零，避免重复执行同一条命令 */
    return c;
}
