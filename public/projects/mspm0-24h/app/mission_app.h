// Author: 郝晨凯
/**
 * mission_app.h —— 2024 电赛 H 题「自动行驶小车」任务层
 *
 * 赛道（图13）：两段**黑色圆弧线**（左弧 A↔D / 右弧 B↔C）+ 空白直线段（A-B 上 / C-D 下）。
 *   直线段 = **六轴角度环**稳航向走（无线）；圆弧段 = **鱼眼循迹**走黑弧。
 *   过点计数 = 直线时"鱼眼找到线"(入弧) / 圆弧时"鱼眼丢线"(出弧)，参考 24_h_ok_bno08x 黑白跨越机。
 *
 * 三键操作（KEY1=NRST 不可用）：
 *   KEY2(PB24) 选题：停车态每按一次  题1→2→3→4→1…（OLED 显示题号）
 *   KEY3(PA27) 启动：yaw_reset() 归零航向 → 启动当前选中题
 *   KEY4(PA26) 停止：立即停车（安全键）
 *
 * 控制核心 = 角度环（直线段），供「试验角度环调 PID」。题1(A→B)只有直线,最适合先调角度环。
 * 题2/3/4 框架齐全；斜线航向(≈-39/-149°)需上场地实测标定(每过点打印 get_yaw)。
 */
#ifndef __MISSION_APP_H
#define __MISSION_APP_H

#include "bsp/bsp_system.h"

void    mission_init(void);        /* 初始化角度环 + 双轮速度环 + 循弧环 PID，默认停 */
void    mission_task(void);        /* 5ms：按键(选题/起停/停) + 当前题状态机 + 控制 */

uint8_t mission_get_sel(void);     /* 当前选中题号 1~4（OLED 显示） */
uint8_t mission_is_running(void);  /* 1=任务运行中（display_task 据此让路控制环） */
uint8_t mission_get_point(void);   /* 已过点数（OLED 显示） */
uint8_t mission_get_lap(void);     /* 已完成圈数（题4 用） */
float   mission_get_target_yaw(void); /* 当前段目标航向(度)，调试观察 */

#endif /* __MISSION_APP_H */
