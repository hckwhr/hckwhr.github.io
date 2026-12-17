// Author: 红尘客
/**
 * bar_cascade.c —— 钢球位置角度 PD「停得住」版实现
 *
 * 逻辑（见 bar_cascade.h）：
 *   球停稳(|v|<V_STILL) → 梁保持水平(theta=0)，靠死区静摩擦锁球，梁不 twitch。
 *   球在滚(|v|>V_MOVE)  → 弱居中 Kp + 强阻尼 Kd 把它刹停；停下后回到"冻住"。
 *   迟滞(V_STILL<V_MOVE)避免状态来回抖。绝对角度以 BAR_P_LEVEL 为中心、位置模式下发。
 *
 * ⚠ printf 字面量只能 ASCII。前提：KEY3顶到底 → KEY1单击 建立机械底零点(BAR_P_LEVEL=真水平)。
 */
#include "bar_cascade.h"
#include "step_ctrl.h"
#include <math.h>

/* ===================== 状态 ===================== */
static volatile uint8_t  s_enable  = 0;
static volatile float    s_x_ref   = 0.0f;   /* 目标位置 m */
static volatile float    s_x       = 0.0f;   /* 球位置 m */
static volatile float    s_v       = 0.0f;   /* 球速 m/s(已夹幅) */
static volatile float    s_theta   = 0.0f;   /* 下发角度指令 rad(遥测 ch7) */
static volatile float    s_v_ref   = 0.0f;   /* 恒0(遥测 ch4) */
static volatile float    s_omega   = 0.0f;   /* 恒0(遥测 ch6) */
static volatile uint8_t  s_ball_ok = 0;
static volatile uint8_t  s_moving  = 0;      /* 迟滞：0=停稳(冻住) 1=在滚(PD刹停) */
static volatile uint32_t s_lim_hits = 0;
static uint8_t           s_send_div = 0;

#define EVT_LOST      0x01u
#define EVT_RECOVER   0x02u
static volatile uint8_t s_evt = 0;

/* ===================== 小工具 ===================== */
static float clampf(float v, float lo, float hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

/** 角度(rad) → 绝对脉冲(以机械底为零点,真水平在 BAR_P_LEVEL)。theta 已夹→pulse∈[58,442]⊂[0,850] */
static int32_t theta_to_pulse(float theta_rad)
{
    return BAR_P_LEVEL + (int32_t)(theta_rad * 57.2958f * BAR_PULSE_PER_DEG);
}

/* ===================== 初始化 ===================== */
void BarC_Init(void)
{
    s_enable = 0;
    s_x_ref = 0.0f; s_x = 0.0f; s_v = 0.0f;
    s_theta = 0.0f; s_v_ref = 0.0f; s_omega = 0.0f;
    s_ball_ok = 0; s_moving = 0; s_lim_hits = 0; s_evt = 0; s_send_div = 0;

    Step_Init(&huart4);           /* 控制板 STEP1 座子 = UART4 */

    my_printf("[BARC] ANGLE-PD HOLD  Kp=%d.%02d Kd=%d.%02d  v_still=%d v_move=%d(cm/s)\r\n",
              (int)BARC_PD_KP, (int)((BARC_PD_KP - (int)BARC_PD_KP) * 100.0f),
              (int)BARC_PD_KD, (int)((BARC_PD_KD - (int)BARC_PD_KD) * 100.0f),
              (int)(BARC_V_STILL * 100.0f), (int)(BARC_V_MOVE * 100.0f));
    my_printf("[BARC] level_pulse=%d theta_lim=%d(0.1deg) ppd=%d\r\n",
              (int)BAR_P_LEVEL, (int)(BARC_THETA_LIM * 572.958f), (int)BAR_PULSE_PER_DEG);
    my_printf("[BARC] >> ritual: KEY3 bottom -> KEY1 x1 (zero) -> ball on beam -> KEY4 x3\r\n");
}

/* ===================== 使能 / 目标 ===================== */
void BarC_SetEnable(uint8_t on)
{
    if (on && !s_enable) {
        /* 绝对脉冲以 BAR_P_LEVEL 为中心，起控时梁在哪都行。脉冲限幅关(theta 夹幅后
         * pulse∈[58,442]⊂[0,850] 天然安全)。前提：机械底零点已建立(KEY3底→KEY1单击)。*/
        Step_SetLimitEnable(0);
        s_theta = 0.0f; s_moving = 0; s_send_div = 0;
        s_enable = 1;
    } else if (!on && s_enable) {
        s_enable = 0;
        s_theta = 0.0f;
        Step_SetRawSteps(BAR_P_LEVEL);        /* 失能回真水平 */
    }
}

uint8_t BarC_IsEnabled(void) { return s_enable; }

void BarC_SetRefCm(float x_cm)
{
    s_x_ref = clampf(x_cm * 0.01f, -BARC_X_REF_LIM, BARC_X_REF_LIM);
}
float BarC_GetRefCm(void) { return s_x_ref * 100.0f; }

/* ===================== 控制主体（TIM2 5ms 中断调用） ===================== */
void BarC_Loop(void)
{
    float x_cm, v_cms, theta, ex, av;

    if (!BallCam_GetBall(&x_cm, &v_cms)) {
        /* 单帧丢检但视觉在线 → 保持上一拍角度，别抖 */
        if (BallCam_IsOnline()) { return; }
        /* 持续丢失(>150ms) = 球滑到最左盲区 → 梁往"球滑回右边(+x,入视野)"倾斜 */
        if (s_ball_ok) { s_evt |= EVT_LOST; }
        s_ball_ok = 0; s_moving = 0;
        if (s_enable) {
            s_theta = -BARC_RECOVER_RAD;
            if (++s_send_div >= STEP_SEND_DIV) {
                s_send_div = 0;
                Step_SetRawSteps(theta_to_pulse(-BARC_RECOVER_RAD));
            }
        }
        return;
    }
    if (!s_ball_ok) { s_evt |= EVT_RECOVER; }
    s_ball_ok = 1;
    s_x = x_cm * 0.01f;
    s_v = clampf(v_cms * 0.01f, -BARC_V_CLAMP, BARC_V_CLAMP);

    if (!s_enable) { return; }

    ex = s_x - s_x_ref;
    av = (s_v < 0.0f) ? -s_v : s_v;

    /* ★迟滞状态机：球滚起来(|v|>V_MOVE)才进"刹停"；停稳(|v|<V_STILL)回"冻住" */
    if (av > BARC_V_MOVE) { s_moving = 1; }
    else if (av < BARC_V_STILL) { s_moving = 0; }

    if (!s_moving) {
        /* ★球停稳 → 梁保持水平(theta=0)，靠死区静摩擦锁住球，梁不再 twitch。
         *   球停哪算哪(不追求精确)——关键是"停下不动、梁不抖"。*/
        theta = 0.0f;
    } else {
        /* ★球在滚 → 弱居中(Kp) + 强阻尼(Kd)把它刹停；停下后上面分支接管冻住。*/
        theta = BARC_PD_KP * ex + BARC_PD_KD * s_v;
        if (theta > BARC_THETA_LIM || theta < -BARC_THETA_LIM) {
            s_lim_hits++;
            theta = clampf(theta, -BARC_THETA_LIM, BARC_THETA_LIM);
        }
    }
    s_theta = theta; s_v_ref = 0.0f; s_omega = 0.0f;

    /* 分频到 20ms，以真水平 BAR_P_LEVEL 为中心下发绝对脉冲。
     * 停稳时反复发 level 是无害的(梁已在 level，驱动器保持不动)。*/
    if (++s_send_div >= STEP_SEND_DIV) {
        s_send_div = 0;
        Step_SetRawSteps(theta_to_pulse(theta));
    }
}

/* ===================== VOFA+ 波形输出 ===================== */
#if BARC_VOFA_PRINT
static void vofa_f2s(char *buf, int n, float v)
{
    long c;
    int neg = (v < 0.0f);
    if (neg) { v = -v; }
    c = (long)(v * 100.0f + 0.5f);
    snprintf(buf, n, "%s%ld.%02ld", neg ? "-" : "", c / 100, c % 100);
}

static void vofa_tick(void)
{
    static uint8_t div = 0;
    char c0[12], c1[12], c4[12], c5[12], c6[12], c7[12];

    if (++div < BARC_VOFA_DIV) { return; }
    div = 0;

    vofa_f2s(c0, sizeof c0, BarC_GetRefCm());
    vofa_f2s(c1, sizeof c1, BarC_GetBallCm());
    vofa_f2s(c4, sizeof c4, BarC_GetVRefCms());
    vofa_f2s(c5, sizeof c5, BarC_GetBallVelCms());
    vofa_f2s(c6, sizeof c6, BarC_GetOmegaDps());
    vofa_f2s(c7, sizeof c7, BarC_GetThetaDeg());

#if BARC_VOFA_BAND
    my_printf("%s,%s,1.00,-1.00,%s,%s,%s,%s,%d\n",
              c0, c1, c4, c5, c6, c7, (int)BarC_IsBallOk());
#else
    my_printf("%s,%s,%s,%s,%s,%s,%d\n",
              c0, c1, c4, c5, c6, c7, (int)BarC_IsBallOk());
#endif
}
#else
#define vofa_tick()   ((void)0)
#endif

/* ===================== 主循环任务（20ms） ===================== */
void BarC_Task(void)
{
    uint8_t e;

    vofa_tick();

    e = s_evt;
    if (e == 0u) { return; }
    s_evt = 0;

    if (e & EVT_LOST)    { my_printf("[BARC] !! ball LOST(>150ms) -> recover slide\r\n"); }
    if (e & EVT_RECOVER) { my_printf("[BARC] ball recovered\r\n"); }
}

/* ===================== 状态读取 ===================== */
float BarC_GetBallCm(void)     { return s_x * 100.0f; }
float BarC_GetBallVelCms(void) { return s_v * 100.0f; }
float BarC_GetVRefCms(void)    { return s_v_ref * 100.0f; }
float BarC_GetOmegaDps(void)   { return s_omega * 57.2958f; }
float BarC_GetThetaDeg(void)   { return s_theta * 57.2958f; }
uint8_t  BarC_IsBallOk(void)   { return s_ball_ok; }
uint32_t BarC_GetLimitHits(void) { return s_lim_hits; }
