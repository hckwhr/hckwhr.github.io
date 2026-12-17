// Author: 红尘客
/**
 * ctrl_tick.h —— 控制环硬件节拍（TIM2 1ms 中断）
 *
 * ★为什么控制环必须走硬件中断，而不能待在 MultiTimer 协作调度器里
 * ------------------------------------------------------------------
 * MultiTimer 跑在 `while(1){ multiTimerYield(); }` 主循环里，是**协作式**的：
 * 任何一个任务不返回，后面所有任务都得等着。主循环里有 OLED 刷屏(~13ms)、
 * my_printf(阻塞发送)、BNO085 的 I2C 读、鱼眼诊断打印……
 * 于是控制环的**实际周期在 5ms ~ 20ms+ 之间抖动**。
 *
 * 速度环是位置式 PID，它的 Ki/Kd 里隐含了 dt=5ms（增益整定时的周期）：
 *     I 项 ≈ Ki·Σe   （每拍加一次，拍数变多/变少 = 等效 Ki 变了）
 *     D 项 ≈ Kd·Δe   （两拍间隔变长 = 等效 Kd 变了）
 * dt 一抖，同样的误差算出的输出就跳变 → **车轮发卡**。
 *
 * 参考工程 24_h_ok_bno08x 之所以不卡，正是因为它把 Encoder_Task / PID_Task
 * 放在 TIM2 硬件中断里（见其 my_timer.c），主循环再堵也推不动控制节拍：
 *     my_scheduler.c:  //{Encoder_Task,5,0},  // ISR中已每5ms调用，scheduler不重复
 *                      //{PID_Task,5,0},
 *
 * ★中断优先级 = 0,0，与 UART4(鱼眼) / UART5(Zigbee) / SysTick **同级**
 * ------------------------------------------------------------------
 * Cortex-M 同优先级中断**互不抢占**（只排队）。这是刻意的：
 *   - 鱼眼在 UART4 ISR 里逐字节写 s_ch[12]，不是原子操作。TIM2 若优先级更高，
 *     可能在写到一半时插进来 → 控制环读到**半新半旧的一帧**循迹数据。
 *   - 同级则 TIM2 最多等一个 UART ISR 结束（几 µs），代价可忽略。
 * ⚠ 因此 **不要**把 TIM2 优先级调高，那会引入数据撕裂。
 *
 * ★ISR 里只准跑纯控制律
 * ------------------------------------------------------------------
 * Encoder_Task() + Control_Loop() 全程无 printf / 无 HAL_Delay / 无 I2C。
 * 按键、日志、OLED、BNO 读取仍留在主循环（见 control_app.c 的 Control_Task）。
 */
#ifndef __CTRL_TICK_H
#define __CTRL_TICK_H

#include "MyDefine.h"

/** 分频：TIM2 1ms 中断 → 每 CTRL_TICK_DIV 次执行一遍控制链 */
#define CTRL_TICK_DIV   5U      /* 5ms，与速度环增益的整定周期一致，改这里要重新整定 PID */

/** 初始化并启动 TIM2 1ms 中断（在 Motor/Encoder/Control 初始化**之后**调用） */
void CtrlTick_Init(void);

/** 累计执行的控制拍数（诊断用：应约等于 运行秒数×200） */
uint32_t CtrlTick_GetCount(void);

/**
 * 暂停 / 恢复控制节拍中断。
 * @note 用于主循环里那些会**重建被控对象**的长阻塞操作（如 Mission_ReInit 的
 *       BNO 硬件复位约 1 秒，其间还要重跑 Fisheye_Init / Encoder_Reset）。
 *       若不暂停，ISR 会在 Encoder_Reset 清计数的瞬间读到计数 → 算出巨大速度
 *       尖峰污染 EMA 滤波器，恢复后头几拍速度全是错的。
 * @note 必须成对调用；Resume 时会清掉分频计数，从一个完整的 5ms 重新开始。
 */
void CtrlTick_Pause(void);
void CtrlTick_Resume(void);

#endif /* __CTRL_TICK_H */
