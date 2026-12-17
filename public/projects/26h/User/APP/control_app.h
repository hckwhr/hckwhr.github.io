// Author: 红尘客
/**
 * control_app.h —— 循迹 + 速度环 串级控制（移植自 MSPM0 RaceTemplate，电赛第六讲结构）
 *
 * 两种模式，用下面的 TUNE_MODE 切换：
 *   【TUNE_MODE = 1】单轮速度环调参（★默认，安全）
 *       只跑 TUNE_WHEEL 选中的那一个轮，另一轮停。KEY2 起停。
 *       运行中每 5ms 按 VOFA+ FireWater 格式打印 "目标,实测\n" → 看双曲线整定 PID。
 *   【TUNE_MODE = 0】正式循迹车
 *       鱼眼循线 PD(位置式) + 双轮速度环(增量式) 串级；KEY2 起停 / KEY4 急停。
 *
 * 控制周期 **5ms**（与 Encoder_Task 同周期，且必须紧跟其后执行）。
 *
 * ============================ ★参数来源：24_h_ok_bno08x 实测 ============================
 * 速度环 / 循线环的**结构与全部增益，逐字照搬 `24_h_ok_bno08x` 工程**（用户实测巡线丝滑）。
 * 之所以能逐字照搬而不必换算，是因为两者硬件与控制链**完全同构**：
 *     · 同一块米醋二号板（STM32F407 + DRV8871 ×2）
 *     · 同一份电机驱动（XiFeng 版，命令 ±100.0%）
 *     · 同为 TIM3/TIM4 硬件 4× 编码器、56000 计数/圈、轮径 8.5cm
 *     · 同为 5ms 控制周期、同一份 pid.c（已 diff 确认逐字节相同）
 *     · 循线偏差满量程已在 fisheye.c 归一到与其 8 路灰度相同的 **±4.0**
 *
 * 与 MSPM0 源工程的三处结构差异（**以 24_h 为准**）：
 *     1. 速度环用 **位置式**（`pid_calculate_positional`），不是 MSPM0 的增量式
 *     2. 速度环输出空间是 **±120**，再线性缩放到电机 ±100%（`out/120*100`）——
 *        增益是在 ±120 空间整定的，**这步缩放不能省**
 *     3. 循线环是**纯 P**（Kp=8.25, Ki=Kd=0），注入式 `左=base−out / 右=base+out`
 */
#ifndef __CONTROL_APP_H
#define __CONTROL_APP_H

#include "MyDefine.h"

/* ===================== 模式开关（优先级：MOTOR_TEST > TUNE_MODE > 循迹）===================== */

/**
 * ★1 = **电机开环校验模式**（上车第一步，标定电机与编码器方向用）
 *     KEY2 → 两轮**前转**   KEY3 → 两轮**后转**   KEY4 → 停
 *     全程开环给固定占空比（不走 PID），同时每 200ms 串口打印两轮 cm/s 与累计计数。
 *     为 1 时忽略 TUNE_MODE。
 *
 * 【怎么用】车轮离地 → 按 KEY2：
 *     · 两轮都朝**前进**方向转吗？某轮反了 → 翻 motor_app.h 里对应的 MOTOR_L/R_REVERSE
 *     · 串口打印的 L/R 速度都是**正**吗？某个为负 → 翻 encoder_app.h 里的 ENC_L/R_REVERSE
 *   两项都对了再把本宏置 0。
 * ⚠ 方向标定错 = 速度环变正反馈 → 输出饱和震荡，表现就是**电机一卡一卡**。
 */
#define CTRL_MOTOR_TEST 0

/** 电机校验的开环占空比（%）。太小可能因静摩擦不转，太大车会窜 */
#define MOTOR_TEST_DUTY 20.0f

/**
 * ★1 = 向 **VOFA+** 输出三通道波形（FireWater 协议）：
 *          `左轮cm/s , 右轮cm/s , 航向°`   每 20ms 一行（50Hz）
 *
 * 【VOFA+ 设置】串口 USART1 → 板载 DAP-LINK 虚拟 COM，**波特率 115200**，
 *   数据源选 **FireWater**，会自动出 3 条曲线：
 *   ch0 = 左轮速度   ch1 = 右轮速度   ch2 = 航向角
 *
 * 用途：比较两轮速度是否一致（同一命令下两条曲线应基本重合）、看航向漂移。
 *
 * ⚠ 打开后会**自动静默 [TEST] 周期文本**，否则文本会混进波形干扰解析；
 *   按键事件的单次提示仍保留。TUNE_MODE 有自己的"目标,实测"波形，两者互斥。
 */
#define CTRL_VOFA_PRINT 0

/** VOFA+ 输出周期（× 5ms）：4 → 20ms/50Hz */
#define VOFA_DIV        4u

/** 1 = 单轮速度环调参模式；0 = 正式循迹车。（CTRL_MOTOR_TEST=1 时本项被忽略） */
#define TUNE_MODE       0

#define TUNE_LEFT       0
#define TUNE_RIGHT      1
/** 调参模式下调哪个轮：先 TUNE_LEFT 调左轮，记下增益后改 TUNE_RIGHT 调右轮 */
#define TUNE_WHEEL      TUNE_LEFT

/* ===================== 接口 ===================== */

void    Control_Init(void);         /* 初始化三个 PID，默认停车（等 KEY2 起步） */

/**
 * ★控制律本体 —— 由 **TIM2 中断**每 5ms 调用（ctrl_tick.c），不是主循环任务。
 * 内部禁止 printf / HAL_Delay / I2C 等阻塞调用；需要打日志的事件只置标志。
 * 为什么必须在中断里跑：见 ctrl_tick.h（协作调度器会让控制周期在 5~20ms 抖）。
 */
void    Control_Loop(void);

/**
 * 主循环任务（MultiTimer）：按键、日志、停车兜底 —— 只放**允许阻塞**的事。
 * 被主循环推迟几十 ms 不影响循迹品质。
 */
void    Control_Task(void);
uint8_t Control_IsRunning(void);    /* 1 = 正在跑 */
void    Control_Stop(void);         /* 外部强制停车 */

#endif /* __CONTROL_APP_H */

/*
 * ============================ 上板流程 ============================
 *
 * 【推荐路径】增益已是实测丝滑值，正常不需要重调 →
 *   直接把 TUNE_MODE 改 **0** 上赛道即可。TUNE_MODE=1 只是给"换了电机/轮子/编码器"
 *   或想验证单轮阶跃响应时用的复核工具。
 *
 * 【TUNE_MODE=1 单轮复核】
 *   工具：USART1(PA9/PA10) → 板载 DAP-LINK 虚拟串口 → **VOFA+，115200，协议 FireWater**
 *        （逐行 "目标,实测\n"，值已 ×10 → 曲线单位是 0.1cm/s）
 *   步骤：车轮离地 → 烧录 → 按 KEY2 → 串口回 "TUNE RUN wheel=LEFT target=60"
 *        → 看实测能否平滑爬到 60 且不过冲/不抖。
 *        换 TUNE_WHEEL=TUNE_RIGHT 复核右轮。
 *
 * 【真要重调时的方向】（当前值：左 7.5/0.22/0.7，右 6.5/0.18/0.6，输出空间 ±120）
 *   · 爬不上目标 / 太肉      → 加 Kp
 *   · 到目标附近高频抖、啸叫 → 减 Kp
 *   · 稳但差一截上不去(静差) → 加 Ki（步长 0.02）
 *   · 冲过头再回落           → 减 Ki 或加 Kd
 *   ⚠ 改增益前先确认 V_L_MAX/V_R_MAX 仍是 120——增益与这个输出空间绑定。
 *
 * 【循线手感调整】（当前 LINE_KP=8.25 纯 P，限幅 ±80）
 *   · 弯道切不进去 → 加 LINE_KP
 *   · 直道画龙     → 减 LINE_KP，或加一点 LINE_KD（从 0.5 起）
 *   · 整体太快压不住 → 减 V_BASE_CMS（当前 60）
 *   ⚠ LINE_KP 与鱼眼偏差满量程(±4.0)绑定，别单独改 fisheye.c 的 FE_W。
 *
 * 提示：VOFA+ 不能在线下发参数，每改一次增益都要重新编译烧录。
 */
