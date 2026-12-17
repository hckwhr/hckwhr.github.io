// Author: 红尘客
/**
 * mission_app.c —— 赛题任务状态机实现
 * 按键分配、第三问判据与时间预算见 mission_app.h
 */
#include "mission_app.h"
#include "bar_cascade.h"
#include "step_calib.h"
#include "key_driver.h"

/* ===================== 状态 ===================== */
static uint8_t        s_problem = 0;         /* 0=标定, 3..6=题号 */
static MissionState_t s_state   = MS_IDLE;
static uint32_t       s_t_start = 0;         /* 本次运行起点(ms) */
static uint32_t       s_t_hold  = 0;         /* 进入"到位"条件的起点(ms) */
static uint32_t       s_result  = 0;         /* 完成用时(ms) */
static uint8_t        s_evt     = 0;

#define EVT_START     0x01u
#define EVT_P5        0x02u
#define EVT_DONE      0x04u
#define EVT_ABORT     0x08u
#define EVT_PROB      0x10u

/* 题号循环表：0=标定，其余为题号 */
static const uint8_t k_problems[] = { 0u, 3u, 4u, 5u, 6u };
#define PROB_N  (sizeof(k_problems) / sizeof(k_problems[0]))
static uint8_t s_prob_ix = 0;

/* ===================== 小工具 ===================== */
static float absf(float v) { return (v < 0.0f) ? -v : v; }

static int put_str(char *b, int p, int n, const char *s)
{
    while (*s != '\0' && p < n - 1) { b[p++] = *s++; }
    return p;
}

static int put_uint(char *b, int p, int n, unsigned long v)
{
    char t[12];
    int d = 0, i;
    if (v == 0u) { t[d++] = '0'; }
    while (v > 0u && d < (int)sizeof(t)) { t[d++] = (char)('0' + (v % 10u)); v /= 10u; }
    for (i = d - 1; i >= 0 && p < n - 1; i--) { b[p++] = t[i]; }
    return p;
}

/** float → "±d.d"，不用 %f（ARMCC microlib 对 %f 支持有限且体积大） */
static int put_f1(char *b, int p, int n, float v)
{
    long c;
    int neg = (v < 0.0f);
    if (neg) { v = -v; }
    c = (long)(v * 10.0f + 0.5f);
    if (p < n - 1) { b[p++] = neg ? '-' : '+'; }
    p = put_uint(b, p, n, (unsigned long)(c / 10));
    if (p < n - 2) { b[p++] = '.'; b[p++] = (char)('0' + (c % 10)); }
    return p;
}

static const char *state_str(void)
{
    switch (s_state) {
    case MS_IDLE:  return "IDLE";
    case MS_TO_P5: return "P5";
    case MS_TO_M5: return "M5";
    case MS_DONE:  return "DONE";
    default:       return "ABRT";
    }
}

/**
 * 判"到位"：位置和速度**必须同时**满足。
 * ★只判位置会把"高速路过"误判成"到达" —— 球冲向 +8cm 的途中会经过 +5cm，
 *   那一瞬间位置误差是 0，但它根本没停下来。加上速度条件才是真到位。
 */
static uint8_t at_target(float target_cm)
{
    if (!BarC_IsBallOk()) { return 0u; }
    if (absf(BarC_GetBallCm() - target_cm) > Q3_REACH_TOL_CM) { return 0u; }
    if (absf(BarC_GetBallVelCms()) > Q3_VEL_TOL_CMS) { return 0u; }
    return 1u;
}

/** 保持判定：条件连续满足 hold_ms 才算数，单帧抖动不作数 */
static uint8_t held(uint8_t cond_now, uint32_t hold_ms)
{
    if (!cond_now) { s_t_hold = 0u; return 0u; }
    if (s_t_hold == 0u) { s_t_hold = uwTick; return 0u; }
    return (uint8_t)((uwTick - s_t_hold) >= hold_ms);
}

static void goto_state(MissionState_t st)
{
    s_state  = st;
    s_t_hold = 0u;
}

static void mission_abort(void)
{
    goto_state(MS_ABORT);
    BarC_SetRefCm(0.0f);
    BarC_SetEnable(0);
    s_evt |= EVT_ABORT;
}

/* ===================== 生命周期 ===================== */
void Mission_Init(void)
{
    /* ★上电默认停在**题号 0 = 标定模式**（2026-07-30 改，原为题号 3）。
     *
     * 决定性理由在 display_app.c:77 —— 它是
     *     if (Mission_GetProblem() == 0u) 显示 StepCalib 页(P/S、H/n)
     *     else                            显示赛题页(球位置/目标)
     * 而当前 key_app.c 是**直连 StepCalib_OnClick**、绕过了 Mission_OnKey，
     * 所以"KEY2 切题号"这条路不存在，题号一旦是 3 就永远回不到 0
     * → OLED 永远显示赛题页 → **点动时看不到脉冲数 P**。
     * 而行程标定的唯一产出就是读两端的 P，看不到等于标定做不下去。
     *
     * 反过来也成立：key_app 不调 Mission_OnKey ⇒ 题号不会被任何按键改动
     * ⇒ 停在 0 就稳定停在 0，标定页常驻。正是现在这个阶段要的。
     *
     * ⚠ 等行程测完、要跑 Q3 自动流程(O→+5→−5)时，两件事一起做：
     *     ① key_app.c 改回 Mission_OnKey(btn->key_id, click_cnt)
     *     ② 这里改回 s_prob_ix = 1u
     *   只改一个都不行：只改①则开机进标定页但按键走 Mission 转发映射，
     *   只改②则按键还是直连、题号又回不到 0。*/
    s_prob_ix = 0u;                       /* k_problems[0] = 0 (calib) */
    s_problem = k_problems[s_prob_ix];
    s_state   = MS_IDLE;
    s_t_start = 0u;
    s_t_hold  = 0u;
    s_result  = 0u;
    s_evt     = 0u;

    my_printf("[MIS] KEY1=reset(beam->HOME %ld) KEY2=select KEY3=start KEY4=stop\r\n",
              (long)StepCalib_GetHome());
    my_printf("[MIS] problem 0=calib(jog) 3/4/5/6=task, now %u\r\n",
              (unsigned)s_problem);
    /* ⚠ printf 字符串字面量只能 ASCII，中文会被 ARMCC 判为
     *   invalid multibyte character sequence。注释里随便写。*/
}

/* ===================== 按键 ===================== */
void Mission_OnKey(uint16_t key_id, uint16_t click_cnt)
{
    /* ---- 题号 0 = 标定模式：转发给 step_calib ----
     * KEY2 必须留给"选题"，否则进了标定模式就出不去，所以四个键这样分：
     *   KEY1 → step_calib 的 KEY1（单击记 HOME / 双击回 HOME），click_cnt 原样透传
     *   KEY2 → 选题（落到下面的分支）
     *   KEY3 → 单击点动 +，**双击切步进量**（step_calib 里这功能挂在 KEY4 双击上，
     *          而 KEY4 在这儿要当点动 −，只能借 KEY3 的双击）
     *   KEY4 → 点动 −
     * ★注意不要给 step_calib 的 KEY4 传 click_cnt=1 —— 那是"启停闭环"，
     *   标定期间误触发会让摆杆按速度模式跑起来。*/
    if (s_problem == 0u) {
        if (key_id == USER_BUTTON_0) {
            StepCalib_OnClick(USER_BUTTON_0, click_cnt);
            return;
        }
        if (key_id == USER_BUTTON_2) {
            if (click_cnt >= 2u) { StepCalib_OnClick(USER_BUTTON_3, 2u); }  /* 切步进量 */
            else                 { StepCalib_OnClick(USER_BUTTON_1, 1u); }  /* 点动 + */
            return;
        }
        if (key_id == USER_BUTTON_3) {
            StepCalib_OnClick(USER_BUTTON_2, 1u);                           /* 点动 - */
            return;
        }
        /* KEY2 落到下面的选题分支 */
    }

    switch (key_id) {
    case USER_BUTTON_0:                            /* KEY1 复位 */
        /* ★复位 = 状态机归零 **+ 摆杆回到水平位**，两件事都要做。
         * 只清状态机是不够的：起控时 BarC_SetEnable(1) 会把当时的机械位置
         * 当成 theta_est=0，摆杆歪着就起控，整个软限位窗口跟着歪，
         * 一侧提前撞死另一侧永远用不满。
         * 顺序不能反 —— 先失能（速度模式必须显式发 0 才会停），
         * 再发位置指令；两帧连发靠 TxCpltCallback 接力。*/
        BarC_SetEnable(0);
        StepCalib_GoHome();
        goto_state(MS_IDLE);
        s_result  = 0u;
        s_t_start = 0u;
        BarC_SetRefCm(0.0f);
        my_printf("[MIS] reset -> beam back to HOME %ld\r\n",
                  (long)StepCalib_GetHome());
        break;

    case USER_BUTTON_1:                            /* KEY2 选题 */
        if (s_state == MS_TO_P5 || s_state == MS_TO_M5) {
            my_printf("[MIS] running, stop first (KEY4)\r\n");
            break;
        }
        s_prob_ix = (uint8_t)((s_prob_ix + 1u) % PROB_N);
        s_problem = k_problems[s_prob_ix];
        goto_state(MS_IDLE);
        s_result = 0u;
        /* 切题一律先失能：不同题目的目标和起控条件不同，
         * 带着上一题的闭环状态切过去会莫名其妙地动 */
        BarC_SetEnable(0);
        BarC_SetRefCm(0.0f);
        s_evt |= EVT_PROB;
        break;

    case USER_BUTTON_2:                            /* KEY3 开始 */
        if (s_problem == 3u) {
            if (s_state == MS_TO_P5 || s_state == MS_TO_M5) {
                my_printf("[MIS] already running\r\n");
                break;
            }
            /* 起控：先使能闭环，目标给 +5 */
            BarC_SetEnable(1);
            BarC_SetRefCm(Q3_TARGET_CM);
            s_t_start = uwTick;
            s_result  = 0u;
            goto_state(MS_TO_P5);
            s_evt |= EVT_START;
        } else if (s_problem != 0u) {
            my_printf("[MIS] Q%u not implemented on this board yet\r\n",
                      (unsigned)s_problem);
        }
        break;

    case USER_BUTTON_3:                            /* KEY4 停止 */
        if (s_state == MS_TO_P5 || s_state == MS_TO_M5) {
            my_printf("[MIS] manual stop\r\n");
        }
        mission_abort();
        break;

    default:
        break;
    }
    (void)click_cnt;
}

/* ===================== 状态机（20ms） ===================== */
void Mission_Task(void)
{
    uint8_t e;

    switch (s_state) {
    case MS_TO_P5:
        if ((uwTick - s_t_start) > Q3_TIMEOUT_MS) {
            my_printf("[MIS] TIMEOUT at TO_P5\r\n");
            mission_abort();
            break;
        }
        /* 到达 +5cm：位置和速度同时满足并保持 Q3_REACH_MS */
        if (held(at_target(Q3_TARGET_CM), Q3_REACH_MS)) {
            BarC_SetRefCm(-Q3_TARGET_CM);          /* 折返 */
            goto_state(MS_TO_M5);
            s_evt |= EVT_P5;
        }
        break;

    case MS_TO_M5:
        if ((uwTick - s_t_start) > Q3_TIMEOUT_MS) {
            my_printf("[MIS] TIMEOUT at TO_M5\r\n");
            mission_abort();
            break;
        }
        /* -5cm 处要求"稳定"，保持时间比 +5cm 长 */
        if (held(at_target(-Q3_TARGET_CM), Q3_STABLE_MS)) {
            s_result = uwTick - s_t_start;
            goto_state(MS_DONE);
            s_evt |= EVT_DONE;
        }
        break;

    case MS_DONE:
        /* 完成后继续保持 -5cm，闭环不撤 —— 评委可能还要看稳态 */
        break;

    default:
        break;
    }

    /* ---- 日志（邮箱式，避免在状态切换处直接 printf 拖慢判定）---- */
    e = s_evt;
    if (e == 0u) { return; }
    s_evt = 0u;

    if (e & EVT_PROB) {
        my_printf("[MIS] problem -> %u%s\r\n", (unsigned)s_problem,
                  (s_problem == 0u) ? " (calib: KEY3=jog+ KEY4=jog-)" : "");
    }
    if (e & EVT_START) { my_printf("[MIS] Q3 start -> +5cm\r\n"); }
    if (e & EVT_P5) {
        my_printf("[MIS] reached +5cm at %lums -> turn to -5cm\r\n",
                  (unsigned long)(uwTick - s_t_start));
    }
    if (e & EVT_DONE) {
        my_printf("[MIS] Q3 DONE  total=%lums  (limit 5000ms)  %s\r\n",
                  (unsigned long)s_result,
                  (s_result <= 5000u) ? "PASS" : "OVER");
        my_printf("[MIS] final ball=%d.%02dcm\r\n",
                  (int)BarC_GetBallCm(),
                  (int)(absf(BarC_GetBallCm() -
                             (float)(int)BarC_GetBallCm()) * 100.0f));
    }
    if (e & EVT_ABORT) { my_printf("[MIS] ABORT (loop disabled)\r\n"); }
}

/* ===================== 状态读取 ===================== */
uint8_t Mission_GetProblem(void) { return s_problem; }
MissionState_t Mission_GetState(void) { return s_state; }

uint32_t Mission_GetElapsedMs(void)
{
    if (s_state == MS_TO_P5 || s_state == MS_TO_M5) { return uwTick - s_t_start; }
    return s_result;
}

uint32_t Mission_GetResultMs(void) { return s_result; }

/* ===================== OLED ===================== */
void Mission_GetLine0(char *buf, int n)
{
    /* "Q3 P5   2.34s"  题号 + 状态 + 计时 */
    uint32_t ms = Mission_GetElapsedMs();
    int p = 0;

    if (s_problem == 0u) {
        p = put_str(buf, p, n, "CALIB ");
    } else {
        p = put_str(buf, p, n, "Q");
        p = put_uint(buf, p, n, (unsigned long)s_problem);
        p = put_str(buf, p, n, " ");
    }
    p = put_str(buf, p, n, state_str());
    p = put_str(buf, p, n, " ");
    p = put_uint(buf, p, n, (unsigned long)(ms / 1000u));
    if (p < n - 2) { buf[p++] = '.'; buf[p++] = (char)('0' + ((ms / 100u) % 10u)); }
    p = put_str(buf, p, n, "s");
    buf[p] = '\0';
}

void Mission_GetLine1(char *buf, int n)
{
    /* "B+4.82 >+5.0" 球位置 + 当前目标；视觉丢失时右侧标 NC */
    int p = 0;
    p = put_str(buf, p, n, "B");
    p = put_f1(buf, p, n, BarC_GetBallCm());
    p = put_str(buf, p, n, " >");
    p = put_f1(buf, p, n, BarC_GetRefCm());
    if (!BarC_IsBallOk()) { p = put_str(buf, p, n, " NC"); }
    buf[p] = '\0';
}
