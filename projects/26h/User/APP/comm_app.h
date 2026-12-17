// Author: 红尘客
/**
 * comm_app.h —— 双车协同应用层（基于 Zigbee 透传链路）
 *
 * ============================ 这一层干什么 ============================
 * · 每 COMM_HEARTBEAT_MS 向对方发一个**心跳**（带自增序号 + 本车状态）
 * · 收到对方心跳 → 记录其序号/状态，并**用序号差算丢包数**
 * · 对外提供"链路是否在线 / 对方状态 / 收发计数 / 丢包数"，供 OLED 与上层决策用
 *
 * ============================ 先跑通链路 ============================
 * 两台车烧同一份代码，**只改 zigbee.h 里的 ZB_MY_ID**（一台填 1，一台填 2）。
 * 上电后看 OLED 第一行：
 *      `C1 LINK OK  TX123 RX120`   → 通了，RX 应该紧跟 TX 一起涨
 *      `C1 LINK NC  TX123 RX0`     → 没通（只发不收）
 * 排查顺序见 comm_app.c 里 Comm_Init() 的打印提示。
 *
 * ⚠ 两台车的 Zigbee 模块必须**配到同一信道/同一波特率**（模块按钮配置），
 *   本工程 MCU 侧固定 115200。
 */
#ifndef __COMM_APP_H
#define __COMM_APP_H

#include "MyDefine.h"

/** 心跳周期（ms）。太快占串口、太慢发现掉线迟钝 */
#define COMM_HEARTBEAT_MS   200

/**
 * ★1 = **链路测试显示**：OLED 两行都用来显示双车链路状态（而不是 Yaw + 12 路循迹）
 *          行0  `C1 LINK OK`  /  `C1 LINK NC`
 *          行1  `T123 R120 L3`   （T=已发帧 R=已收帧 L=按序号差算出的丢包数）
 *     链路调通后置 0，OLED 恢复显示 Yaw + 循迹。
 */
#define COMM_LINK_TEST      1

/** 本车运行状态（放进心跳载荷，让对方知道我在干什么） */
typedef enum {
    COMM_STATE_IDLE = 0,    /* 停车 */
    COMM_STATE_RUN,         /* 运行中 */
    COMM_STATE_DONE,        /* 任务完成 */
    COMM_STATE_FAULT        /* 故障 */
} CommState_t;

void        Comm_Init(void);
void        Comm_Task(void);          /* 周期任务（建议 COMM_HEARTBEAT_MS） */

/** 设置本车状态（会随下一个心跳发给对方） */
void        Comm_SetMyState(CommState_t st);

/** 给对方发一条命令（type=ZB_MSG_CMD，载荷首字节为命令码） */
uint8_t     Comm_SendCmd(uint8_t cmd);

/* ---- 对方与链路状态 ---- */
uint8_t     Comm_IsLinked(void);      /* 1 = 链路在线 */
CommState_t Comm_GetPeerState(void);  /* 对方最近上报的状态 */
uint16_t    Comm_GetPeerSeq(void);    /* 对方最近的心跳序号 */
uint32_t    Comm_GetLost(void);       /* 按序号差累计的丢包数 */
uint8_t     Comm_GetLastCmd(void);    /* 最近收到的命令码（收到后自动清 0） */

#endif /* __COMM_APP_H */
