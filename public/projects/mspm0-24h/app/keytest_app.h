// Author: 郝晨凯
/**
 * keytest_app.h —— 按键电机验证（循环切换 + 停键）
 *   KEY2(PB24): 左轮  每按一次  停→正转→反转→停…
 *   KEY3(PA27): 右轮  每按一次  停→正转→反转→停…
 *   KEY4(PA26): 立即全停(安全键)
 *   ⚠ KEY1=NRST(复位脚)在本转接板不可用,故只用 KEY2/3/4。测试占空比 60%(见 .c TEST_DUTY),**车轮务必离地**。
 * 按键上拉、按下=低(接 GND),由 empty.syscfg 配置为输入;引脚在此硬定义(与 syscfg 一致,改一处必同步)。
 * 厂商类型(GPIOA/DL_GPIO_*)经 bsp/bsp_system.h 间接引入。
 */
#ifndef __KEYTEST_APP_H
#define __KEYTEST_APP_H

#include "bsp/bsp_system.h"

/* 按键引脚(08_M0转接板.md §四) —— 硬定义,须与 empty.syscfg 的 KEY 组一致 */
#define KEY2_PORT   GPIOB
#define KEY2_PIN    DL_GPIO_PIN_24    /* PB24 左轮切换 */
#define KEY3_PORT   GPIOA
#define KEY3_PIN    DL_GPIO_PIN_27    /* PA27 右轮切换 */
#define KEY4_PORT   GPIOA
#define KEY4_PIN    DL_GPIO_PIN_26    /* PA26 全停 */

void keytest_task(void);   /* 调度器任务(~20ms):边沿检测按键 → 切换/停 电机 */

#endif /* __KEYTEST_APP_H */
