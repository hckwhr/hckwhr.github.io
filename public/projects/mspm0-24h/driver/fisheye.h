// Author: 郝晨凯
/**
 * fisheye.h —— 鱼眼循迹模块 Path Fish（12 路带 MCU 智能灰度条，UART1 串口版）
 *
 * 硬件（米醋 M0 转接板"灰度(AF)口"，08_M0转接板.md §四 / KB 07）：
 *   AF_AD0(7脚)=PB6=UART1_TX   AF_AD1(8脚)=PA9=UART1_RX   115200 8N1
 *   模块 200Hz 回传一帧：'#' + 12×ASCII'0'/'1' + '!'，'1'=压线(在黑线上)、'0'=背景。
 *   主控只需 RX(PA9) 收；TX(PB6) 一般不用（模块自带 K1/K2 板载标定，主机不参与）。
 *
 * 用法：main 里 fisheye_init() → UART_FE_INST_IRQHandler 在中断里逐字节喂状态机 →
 *   control_app 调 fisheye_line_error(&e) 拿加权质心偏差(与旧 8 路灰度同量纲 ±12.5)。
 *
 * ⚠ 本模块与"感为 2 线灰度"占用同两脚(PA9/PB6)但功能不同(UART vs GPIO 位带)，二选一，勿同接。
 * ⚠ 12 字节每路的"1=压线"极性来自厂家 UART 例程；若你的模块相反，改 FISHEYE_LINE_ON。
 */
#ifndef __FISHEYE_H
#define __FISHEYE_H

#include "bsp/bsp_system.h"

#define FISHEYE_CH_NUM      12      /* 通道数（Path Fish = 12 路，板宽 150mm）*/
#define FISHEYE_LINE_ON      1      /* 帧内 '1'=压线（厂家 UART 例程协议）。极性相反则改 0 */
#define FISHEYE_TIMEOUT_MS 100      /* 超过此毫秒未收到有效帧 → 判离线（200Hz 正常 5ms/帧）*/
#define FISHEYE_PRINT_TEST   0      /* 1=独立打印任务(需在 scheduler 注册 fisheye_task)；默认 0，由 display_task 统一显示 */

void    fisheye_init(void);                                  /* 使能 UART_FE RX 中断（NVIC）*/
uint8_t fisheye_get_channels(uint8_t ch[FISHEYE_CH_NUM]);    /* 拷最近一帧 12 路(1=压线)；返回是否曾收到过帧 */
uint8_t fisheye_line_error(float *e);                        /* 加权质心偏差(±12.5)；1=检测到线，0=丢线/离线 */
uint8_t fisheye_is_online(void);                             /* 1=FISHEYE_TIMEOUT_MS 内收到过有效帧 */
uint32_t fisheye_rx_count(void);                             /* 累计收到字节数(诊断:增加=在收,不动=没收到) */

#if FISHEYE_PRINT_TEST
void    fisheye_task(void);                                  /* 调度器任务：周期打印 12 路（默认关）*/
#endif

#endif /* __FISHEYE_H */
