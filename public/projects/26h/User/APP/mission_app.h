// Author: 红尘客
/**
 * mission_app.h —— 赛题任务状态机（2026 电赛 H 题 · 摆杆控制板）
 *
 * ============================ 按键分配 ============================
 *   KEY1  复位   **失能闭环 + 摆杆回 HOME(初始化位置)** + 回 IDLE + 清计时
 *   KEY2  选题   3 → 4 → 5 → 6 → 0(标定) → 3 循环
 *   KEY3  开始   启动当前题目（题号 0 时 = 点动 + / 双击切步进量）
 *   KEY4  停止   急停，闭环失能（题号 0 时 = 点动 −）
 *
 * ★上电默认停在**题号 3**，为的就是"开机按一下 KEY1 摆杆就初始化到位"。
 *   默认停题号 0 的话 KEY1 走的是 step_calib 的"记 HOME"，摆杆不动。
 *
 * ★KEY1 的复位为什么要连摆杆一起回：
 *   起控时 BarC_SetEnable(1) 把**当时的机械位置**当作 theta_est=0，
 *   摆杆歪着起控，整个软限位窗口就跟着歪 —— 一侧提前撞死，另一侧永远用不满。
 *   所以"复位"必须包含机械复位，只清状态机是不够的。
 *
 * ★题号 0 保留给行程标定：那时 KEY1/KEY3/KEY4 转发给 step_calib。
 *   KEY2 必须留给选题，否则进了标定就出不来，
 *   所以 step_calib 的"切步进量"只能借 KEY3 的双击。
 *   标定和闭环不能同时开 —— 点动走位置模式(0xFD)、闭环走速度模式(0xF6)，
 *   同时往 UART4 发会互相打架。
 *
 * ============================ 第三问（13 分）============================
 * 题目原文：
 *   "小车在静止状态时，摆杆控制装置控制小球从摆杆中心点 O 往 +5cm 处运行，
 *    到达后折返，再运行到 -5cm 处并稳定在该点附近，
 *    要求运行时间 ≤5s，±5cm 处的最大误差绝对值 ≤1cm"
 *
 * 状态机：
 *   IDLE --KEY3--> TO_P5 --到达--> TO_M5 --稳定--> DONE
 *                    |                |
 *                    +----超时/KEY4---+--> ABORT
 *
 * ★"到达"必须**位置和速度同时满足**，不能只判位置：
 *   球高速路过 +5cm 的那一瞬间位置也满足，但那不叫到达 ——
 *   只判位置会在冲过头的瞬间就误判折返，实际球还在往 +8cm 冲。
 *   加上 |v| ≤ Q3_VEL_TOL 才能确认它真的停在那儿了。
 *
 * 时间预算（仿真 simulation_report.txt）：
 *   到 +5cm  settle 1.07s
 *   折返 -5cm settle 2.20s
 *   两处保持 0.2 + 0.4 = 0.6s
 *   合计 ≈ 3.9s，对 5s 上限有余量
 */
#ifndef __MISSION_APP_H
#define __MISSION_APP_H

#include "MyDefine.h"

/* ===================== 第三问参数 ===================== */
#define Q3_TARGET_CM      5.0f      /* 往返目标 ±5cm */
/** 到达判据(cm)。取 0.6 而非 1.0：题目要求"最大误差 ≤1cm"，
 *  留 0.4cm 余量给视觉误差和最后的微小漂移 */
#define Q3_REACH_TOL_CM   0.6f
/** 到达判据(cm/s)：必须同时满足，否则会把"高速路过"误判成"到达" */
#define Q3_VEL_TOL_CMS    2.0f
#define Q3_REACH_MS       200u      /* +5cm 处确认到达的保持时长 */
#define Q3_STABLE_MS      400u      /* -5cm 处判稳的保持时长（题目要求"稳定"）*/
#define Q3_TIMEOUT_MS    8000u      /* 超时保护：超过就判失败，不无限等 */

/* ===================== 状态 ===================== */
typedef enum {
    MS_IDLE = 0,
    MS_TO_P5,          /* 去 +5cm */
    MS_TO_M5,          /* 折返去 -5cm */
    MS_DONE,           /* 完成，显示总时间 */
    MS_ABORT           /* 超时或急停 */
} MissionState_t;

void      Mission_Init(void);

/** 20ms 周期任务：状态机推进 + 日志。控制律本身在 TIM2 5ms 中断里 */
void      Mission_Task(void);

/**
 * @brief 按键事件入口
 * @param key_id    USER_BUTTON_0..3 → KEY1..KEY4
 * @param click_cnt 连击次数
 */
void      Mission_OnKey(uint16_t key_id, uint16_t click_cnt);

uint8_t   Mission_GetProblem(void);       /* 当前题号：0=标定, 3..6 */
MissionState_t Mission_GetState(void);
uint32_t  Mission_GetElapsedMs(void);     /* 本次运行已用时间 */
/** 完成时的总用时(ms)，未完成返回 0 */
uint32_t  Mission_GetResultMs(void);
/** OLED 两行文本（各不超过 16 字符 + 结束符） */
void      Mission_GetLine0(char *buf, int n);
void      Mission_GetLine1(char *buf, int n);

#endif /* __MISSION_APP_H */
