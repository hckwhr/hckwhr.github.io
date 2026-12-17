// Author: 红尘客
/**
 * ballcam_app.h —— MaixCAM2 钢珠位置接收（2026 电赛 H 题 · 摆杆控制板）
 *
 * ============================ 数据来源 ============================
 * MaixCAM2（爱芯 AX630C）跑 YOLO26 检测钢珠 → 两点标定换算成摆杆坐标(cm)
 * → 经 UART 发到本板 → 本板做摆杆闭环、驱动步进电机。
 * 视觉端代码见 `keil project/H_demo/main.py`。
 *
 * 对应题目说明 7：「凹槽内钢球位置检测**必须采用摄像头**」
 *
 * ============================ 接线（★CAM 口）============================
 * 走控制板「CAM 座子」= **USART6 (PC6/PC7)**，接口名与用途对应，不易插错：
 *     MaixCAM2 A21(UART4_TX) → 本板 **PC7 (USART6_RX)**   ← 只需这一根收数据
 *     MaixCAM2 A22(UART4_RX) ← 本板 PC6 (USART6_TX)       （可不接）
 *     GND ↔ GND                                            ★必须共地
 *
 * ⚠ MaixCAM2 与 MaixCAM/Pro 的串口引脚**完全不同**（Pro 是 A16/A17）。
 *   视觉端按 sys.device_name() 自动选，启动时会打印识别结果，接线前核对。
 *
 * ============================ 帧协议（10 字节定长）============================
 *     0xAA 0x55 | pos_i16 | vel_i16 | valid_u8 | frame_u8 | crc16_u16
 *       帧头       0.01cm    0.1cm/s    0/1       0~255      MODBUS
 *
 *   pos   摆杆坐标，**中心点 O = 0**，范围 ±1250 (=±12.5cm)，与题目坐标系一致
 *   vel   沿摆杆速度。★由视觉端的 α-β 滤波器估出，不在本板对位置做差分 ——
 *         差分会把量化噪声放大 fs 倍（1 像素抖动 @100fps ≈ 4cm/s 假速度），
 *         乘上 PID 的 D 项会让摆杆乱抖。
 *   valid 0 = 该帧没检到球。**丢检也会发**，否则本板无法区分"球没动"与
 *         "视觉挂了"，会一直拿旧坐标做闭环 —— 最危险的失效模式。
 *   frame 帧号，用于检测丢帧、推算真实 dt（控制律的微分/积分依赖准确 dt）
 */
#ifndef __BALLCAM_APP_H
#define __BALLCAM_APP_H

#include "MyDefine.h"

/** 通信超时（ms）：超过此时长没收到有效帧 → 判视觉离线，摆杆必须回中并停机 */
#define BALLCAM_TIMEOUT_MS     150u

/** 初始化：清状态 + 抽空 RX + 使能 USART6 RX 中断 */
void     BallCam_Init(void);

/** USART6 中断服务实体（收字节喂帧状态机 + 清错误标志），由 it.c 转调 */
void     BallCam_UartIsr(void);

/** 喂一个字节进帧状态机。ISR 纪律：只搬字节走状态机，无 printf / 无延时 */
void     BallCam_FeedByte(uint8_t rx);

/**
 * @brief  取最近一次钢珠位置
 * @param  pos_cm  输出位置 cm（中心 O = 0）
 * @param  vel_cms 输出速度 cm/s
 * @retval 1 = 数据新鲜且 valid；0 = 丢检 / 超时 / 从未收到帧
 */
uint8_t  BallCam_GetBall(float *pos_cm, float *vel_cms);

/** 1 = BALLCAM_TIMEOUT_MS 内收到过有效帧（视觉在线） */
uint8_t  BallCam_IsOnline(void);

/* ---- 诊断 ---- */
uint32_t BallCam_GetRxBytes(void);   /* 累计字节数（一直增 = 线通） */
uint32_t BallCam_GetOkCount(void);   /* 累计有效帧数 */
uint32_t BallCam_GetErrCount(void);  /* 累计坏帧数（CRC 错/帧头错） */
uint8_t  BallCam_GetLostFrames(void);/* 最近一次检测到的丢帧数（帧号不连续） */

#endif /* __BALLCAM_APP_H */
