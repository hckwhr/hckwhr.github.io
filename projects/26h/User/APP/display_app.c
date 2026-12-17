// Author: 红尘客
/**
 * display_app.c —— OLED 单页显示实现（Yaw + 12 路循迹）
 * 页面内容、总线共用、刷新节流的理由见 display_app.h。
 */
#include "display_app.h"
#include "step_calib.h"
#include "mission_app.h"

/* ⚠ 原来这里有个 fmt1()（float→"±d.d"）。现在两页的文本都由
 *   StepCalib_GetLine* / Mission_GetLine* 自己格式化好再传出来，
 *   display 层只负责定宽写屏，不再做数值格式化 —— 少一处重复实现。*/

/** 定宽 16 字符写一行（右补空格覆盖上帧残留，避免"脏字符"） */
static void oled_line(uint8_t page_y, const char *s)
{
    char buf[17];
    uint8_t i;

    for (i = 0; i < 16u && s[i] != '\0'; i++) { buf[i] = s[i]; }
    for (; i < 16u; i++) { buf[i] = ' '; }
    buf[16] = '\0';

    OLED_ShowStr(0, page_y, buf, 16);   /* 8×16 字体：page_y 取 0 / 2 */
}

/* ===================== 初始化 ===================== */
void Display_Init(void)
{
    /* 先探一下屏在不在，省得"没显示"时靠猜。OLED 写地址 0x78 = 7-bit 0x3C */
    uint8_t ack = (HAL_I2C_IsDeviceReady(&hi2c2, 0x78, 3, 20) == HAL_OK) ? 1U : 0U;
    my_printf("[OLED] I2C2 addr=0x78(0x3C) %s\r\n",
              ack ? "ACK (found)" : "NO-ACK (check wiring / OLED slot H10)");

    OLED_Init();
    OLED_Clear();

    oled_line(0, "FIND HOME");
    oled_line(2, "K1home K2+ K3-");

    my_printf("[OLED] init done\r\n");
}

/* ===================== 周期任务 ===================== */
#define DISP_REFRESH_DIV   8u        /* 20ms × 8 = 160ms 刷一次 */

void Display_Task(void)
{
    static uint8_t div_cnt = 0;
    char    l0[24], l1[24];

    /* ★"跑车时不刷屏"的限制已解除。
     * 以前控制律和 OLED 抢同一个主循环，全刷 ~13ms 会把 5ms 控制环顶飞，
     * 只能靠 `if (Control_IsRunning()) return;` 整帧跳过 —— 代价是**跑起来就看不到数据**。
     * 现在控制律在 TIM2 硬件中断里（ctrl_tick.c），主循环刷屏再久也推不动它，
     * 这个规避措施就成了纯粹的功能损失。删掉后跑车时也能看 Yaw 与循迹位图。*/

    if (++div_cnt < DISP_REFRESH_DIV) { return; }
    div_cnt = 0;

    /* ================= 摆杆板：两页自动切换 =================
     *
     * ★原本这里是 `#if COMM_LINK_TEST` 的双车链路测试页，而 comm_app.h 里
     *   那个宏是 1，所以屏上一直显示 "C1 LINK NC / T0 R0 L0"。摆杆板上
     *   Comm_Init() 根本没调（见 task.c 停用清单），那页永远是 NC ——
     *   已把条件编译整个删掉。循迹车要用它请翻 git 历史。
     *
     * 闭环跑起来之后再看脉冲数就没意义了，所以按运行状态自动切页：
     *
     *   闭环中(KEY4 单击启动)：
     *     行0:  B+1.23 v+18      球位置(cm) + 球速(cm/s)
     *     行1:  T+2.1 W+15 OK    摆杆角度(deg) + 角速度(deg/s) + 视觉状态
     *   标定中：
     *     行0:  P+1200 S800      绝对脉冲 + 点动步进量
     *     行1:  D+135.0 n37      换算角度 + 下发次数
     */
    if (Mission_GetProblem() == 0u) {
        /* 题号 0 = 行程标定页 */
        StepCalib_GetLine0(l0, sizeof l0);
        oled_line(0, l0);
        StepCalib_GetLine1(l1, sizeof l1);
        oled_line(2, l1);
    } else {
        /* 赛题页：
         *   行0  Q3 P5   2.3s     题号 + 状态 + 计时（KEY3 按下开始计）
         *   行1  B+4.82 >+5.0     球位置 + 当前目标（视觉丢失时右侧标 NC）
         * 计时是评分项（第三问要求 ≤5s），所以放第一行最显眼处。*/
        Mission_GetLine0(l0, sizeof l0);
        oled_line(0, l0);
        Mission_GetLine1(l1, sizeof l1);
        oled_line(2, l1);
    }
}
