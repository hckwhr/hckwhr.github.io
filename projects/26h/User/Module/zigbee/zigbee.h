// Author: 红尘客
/**
 * zigbee.h —— 双车协同无线链路（CC2530 2.4G 串口透传模块）
 *
 * ============================ 模块事实 ============================
 * · CC2530 **透传**模块：对 MCU 而言就是一个普通串口，模块内部把字节无线搬到对端。
 *   点对点 / 广播模式由模块按钮配置，MCU 侧不需要发任何 AT 命令。
 * · 供电 3 ~ 5.5V，UART 通信，波特率由模块按钮配置（本工程按 **115200** 对接）。
 * · 透传 = **不保证可靠**：可能丢包、可能粘包/拆包。所以本文件自己做
 *   帧头同步 + 长度 + 校验和，收端逐字节走状态机重新对齐（与鱼眼同思路）。
 *
 * ============================ 接线（★UART5 = 控制板蓝牙口 H9）============================
 * 座子丝印 `TXD RXD GND +5V` 是**MCU 视角**，对应关系：
 *
 *     H9 pin1 (丝印TXD, 网络BT_RXD) = **PC12 = UART5_TX**  →  接 Zigbee 的 **RX**
 *     H9 pin2 (丝印RXD, 网络BT_TXD) = **PD2  = UART5_RX**  ←  接 Zigbee 的 **TX**
 *     H9 pin3 = GND                                        →  接 Zigbee GND
 *     H9 pin4 = +5V                                        →  接 Zigbee VCC（模块 3~5.5V 通吃）
 *
 * ⚠ TX/RX 必须交叉。两台车接法完全一样。
 * ⚠ UART5 与 SDIO(TF卡) 共用 PC12/PD2 —— 本工程不用 TF 卡，无冲突。
 *
 * ============================ 帧格式 ============================
 *     字节0   0xA5        帧头1
 *     字节1   0x5A        帧头2
 *     字节2   src_id      发送方车号（1 / 2）
 *     字节3   type        消息类型（见 ZbMsg_t）
 *     字节4   len         载荷长度（0 ~ ZB_PAYLOAD_MAX）
 *     字节5.. payload     载荷
 *     末字节  checksum    校验和 = (src_id + type + len + 所有载荷字节) & 0xFF
 *
 * 总长 = 6 + len。收端只要有一个字节对不上就回到"等帧头"，最多丢一帧即可重新对齐。
 */
#ifndef __ZIGBEE_H
#define __ZIGBEE_H

#include "MyDefine.h"

/* ===================== 配置 ===================== */

/**
 * ★本车车号：**两台车烧同一份代码，只改这一个宏**（车A 填 1，车B 填 2）。
 * 上电时串口与 OLED 都会显示当前车号，烧录前后都能核对，避免烧错。
 */
#define ZB_MY_ID            1

/** 对方车号（自动取反：1↔2） */
#define ZB_PEER_ID          ((ZB_MY_ID == 1) ? 2 : 1)

/** 载荷最大字节数 */
#define ZB_PAYLOAD_MAX      16

/** 一帧最大总长 */
#define ZB_FRAME_MAX        (6 + ZB_PAYLOAD_MAX)

/** 超过此毫秒没收到对方任何帧 → 判链路断开 */
#define ZB_LINK_TIMEOUT_MS  1000

/* ===================== 消息类型 ===================== */
typedef enum {
    ZB_MSG_HEARTBEAT = 0x01,   /* 心跳：载荷 = [seq_lo, seq_hi, state] */
    ZB_MSG_STATE     = 0x02,   /* 状态同步：过点/圈数/航向等 */
    ZB_MSG_CMD       = 0x03,   /* 命令：启动/停止/同步 */
    ZB_MSG_ACK       = 0x04    /* 应答 */
} ZbMsg_t;

/**
 * 收到一帧的回调原型。
 * @note 由 Zigbee_FeedByte() 在解析出完整帧时调用 —— 也就是在
 *       Uart_Task(10ms) 的上下文里，不是中断，可以放心做业务处理。
 */
typedef void (*ZbRxCallback_t)(uint8_t src_id, uint8_t type,
                               const uint8_t *payload, uint8_t len);

/* ===================== 接口 ===================== */

/** 初始化链路层并注册收帧回调（cb 可为 NULL） */
void     Zigbee_Init(ZbRxCallback_t cb);

/**
 * @brief 喂一个收到的字节进帧状态机
 * @note  由 huart5_general_handler() 批量转调（DMA+IDLE 收上来的数据）
 */
void     Zigbee_FeedByte(uint8_t rx);

/**
 * @brief 发一帧
 * @param type    消息类型
 * @param payload 载荷（可为 NULL）
 * @param len     载荷长度（0 ~ ZB_PAYLOAD_MAX）
 * @retval 1 = 已送入串口；0 = 参数非法
 */
uint8_t  Zigbee_Send(uint8_t type, const uint8_t *payload, uint8_t len);

/** 1 = ZB_LINK_TIMEOUT_MS 内收到过对方的帧 */
uint8_t  Zigbee_IsLinked(void);

/* ---- 诊断统计 ---- */
uint32_t Zigbee_GetTxCount(void);    /* 已发帧数 */
uint32_t Zigbee_GetRxCount(void);    /* 收到的合法帧数 */
uint32_t Zigbee_GetErrCount(void);   /* 校验/长度错误丢弃的帧数 */
uint32_t Zigbee_GetRxBytes(void);    /* 累计收到字节数（一直涨=线通） */

#endif /* __ZIGBEE_H */
