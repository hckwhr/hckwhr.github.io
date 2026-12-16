// Author: 郝晨凯
/**
 * bar_app.c —— 摆杆球杆闭环实现
 * 机械结构、控制律推导、参数依据见 bar_app.h。
 */
#include "bar_app.h"
#include "step_ctrl.h"
#include <math.h>

/* ===================== 机械参数 —— ⚠ 上板必须按实物核实 ===================== */

/** 铰链到驱动点的距离（mm）。摆杆全长 250mm，驱动点通常内收留出挡片空间。
 *  目前只在文档里说明结构，换算走 step_ctrl 的等效传动比；
 *  等实测发现两端角度不对称，再在 step_ctrl 里加曲柄反解会用到它。*/
#define BAR_L1_MM           200.0f

/** 摆杆工作角度上限（度）。±8° 足够覆盖 5cm 误差恢复 + 0.3m/s² 前馈(1.75°) */
#define BAR_ANGLE_LIM_DEG    8.0f

/* ⚠ 传动比 / 每圈脉冲 / 转速 / 加速度 / 方向取反 已全部迁到 step_ctrl.h
 *   （STEP_GEAR_RATIO / STEP_PPR / STEP_VEL_RPM / STEP_ACC / STEP_DIR_INVERT）。
 *   这里不再重复定义 —— 两处各有一份最后必然对不上。*/

/* ===================== 控制律参数 ===================== */
/* 球杆：s̈ = −(5/7)g·sinθ ≈ −7.01·θ   →  G(s)=7.01/s²（纯双积分器）
 * PD：闭环 s² + 7.01·Kd·s + 7.01·Kp = 0，匹配 s²+2ζωn·s+ωn²
 *     Kp = ωn²/7.01   Kd = 2ζωn/7.01
 * ωn 受总延迟限制：ωn ≤ 0.35/T_lag，T_lag≈26ms → ≤13。取 6 留足余量。   */
#define BAR_WN              6.0f
#define BAR_ZETA            0.8f
#define BAR_G               9.81f
#define BAR_PLANT_K         7.01f          /* (5/7)·g */

/* 单位换算：位置用 **m** 参与运算（与 9.81 量纲一致），对外接口用 cm */
#define BAR_KP   (BAR_WN * BAR_WN / BAR_PLANT_K)          /* rad per m   = 5.13 */
#define BAR_KD   (2.0f * BAR_ZETA * BAR_WN / BAR_PLANT_K) /* rad per m/s = 1.37 */
/** 积分项：只消除摆杆安装残余倾角与机械零位偏差，必须小且带抗饱和 */
#define BAR_KI              0.8f
#define BAR_I_LIM_RAD       0.026f         /* 积分贡献上限 1.5° */
#define BAR_I_ZONE_CM       2.0f           /* 仅 |误差|<2cm 时积分，防大误差期间饱和 */

/** 前馈增益修正系数。理论 1.0；实测若补偿不足调大、过冲调小 */
#define BAR_FF_GAIN         1.0f

/* ===================== 步进电机 ===================== */
#define BAR_STEP_UART       huart4         /* 控制板 STEP1 座子 = UART4(PA0/PA1) */

/* ===================== 状态 ===================== */
static volatile uint8_t s_enable    = 0;
static volatile float   s_x_ref_cm  = 0.0f;   /* ★Q5=0 / Q6=指定位置 */
static volatile float   s_x_cm      = 0.0f;
static volatile float   s_v_cms     = 0.0f;
static volatile float   s_a_car     = 0.0f;   /* 小车纵向加速度 cm/s²（前馈输入） */
static volatile float   s_integ     = 0.0f;
static volatile float   s_theta_deg = 0.0f;
static volatile uint8_t s_ball_ok   = 0;
static volatile uint8_t s_out_range = 0;
/* ⚠ 原来的 s_step_last（"位置没变就不发"）已删 —— 这个节流现在由
 *   step_ctrl 统一做（分频 STEP_SEND_DIV + 死区 STEP_DEADBAND_DEG），
 *   两边各做一套会互相干扰，且死区语义不同（步数 vs 角度）。*/

/* 日志邮箱（Bar_Loop 在 ISR 里，禁止 printf） */
#define EVT_LOST      0x01u
#define EVT_RECOVER   0x02u
#define EVT_OUTRANGE  0x04u
static volatile uint8_t s_evt = 0;

/* ===================== 小工具 ===================== */
static float clampf(float v, float lo, float hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

/* ⚠ 原 theta_to_steps() 已删 —— 角度→脉冲的换算搬到 step_ctrl.c 的
 *   deg_to_steps()，和传动比/每圈脉冲数放在同一个文件里。
 *   换算逻辑和它依赖的常量分家，是最容易改一半漏一半的地方。
 *   曲柄反解 β = arcsin(L1·sinθ / r_arm) 若要加，也加在那边。*/

/* ===================== 初始化 ===================== */
void Bar_Init(void)
{
    s_enable = 0; s_x_ref_cm = 0.0f; s_x_cm = 0.0f; s_v_cms = 0.0f;
    s_a_car = 0.0f; s_integ = 0.0f; s_theta_deg = 0.0f;
    s_ball_ok = 0; s_out_range = 0; s_evt = 0;

    /* 步进的建链/使能/零位/协议细节全在 step_ctrl 里，
     * 这里只管控制律 —— 两层的职责别混。*/
    Step_Init(&BAR_STEP_UART);

    my_printf("[BAR] Kp=%d.%02d Kd=%d.%02d (wn=%d zeta=0.8)  angle_lim=%dDEG\r\n",
              (int)BAR_KP, (int)((BAR_KP - (int)BAR_KP) * 100),
              (int)BAR_KD, (int)((BAR_KD - (int)BAR_KD) * 100),
              (int)BAR_WN, (int)BAR_ANGLE_LIM_DEG);
    /* ⚠ printf 的**字符串字面量里只能用 ASCII** —— 中文/★ 会被 ARMCC 判为
     *   "invalid multibyte character sequence"。注释里随便写，字符串里不行。*/
    my_printf("[BAR] >> put the beam HORIZONTAL before power-on: zero point taken here\r\n");
}

/* ===================== 使能 / 目标 ===================== */
void Bar_SetEnable(uint8_t on)
{
    if (on && !s_enable) {
        s_integ = 0.0f;                    /* 每次起控清积分，避免上次残留 */
        /* ★闭环启动前必须把脉冲限幅开回来 —— 标定模式下它是关掉的（见 step_calib.c）。
         * 忘了这一步，控制器一旦饱和就会把摆杆顶到机械死点，堵转甚至压坏连杆。*/
        Step_SetLimitEnable(1);
        s_enable = 1;
    } else if (!on && s_enable) {
        s_enable = 0;
        s_theta_deg = 0.0f;
        /* 用 SetRawSteps(0) 而不是 SetAngleDeg(0)：前者绕过分频和死区，
         * 立即下发。停控要马上回水平，不能等下一个发送窗口。*/
        Step_SetRawSteps(0);
    }
}

uint8_t Bar_IsEnabled(void) { return s_enable; }

void Bar_SetRef(float x_ref_cm)
{
    s_x_ref_cm = clampf(x_ref_cm, -BAR_RANGE_CM, BAR_RANGE_CM);
}
float Bar_GetRef(void) { return s_x_ref_cm; }

void Bar_SetCarAccel(float a_cms2) { s_a_car = a_cms2; }

/* ===================== 闭环主体（5ms 节拍） ===================== */
void Bar_Loop(void)
{
    float x_cm, v_cms, e_cm, th_fb, th_ff, theta;
    uint8_t ok;

    ok = BallCam_GetBall(&x_cm, &v_cms);

    if (!ok) {
        /* ★视觉丢失：**必须**停止闭环并回中。
         * 继续拿旧坐标做闭环是最危险的失效模式 —— 球早已滚开，
         * 控制器却按陈旧位置死命打角，会把球直接甩出摆杆。*/
        if (s_ball_ok) { s_evt |= EVT_LOST; }
        s_ball_ok = 0;
        if (s_enable && s_theta_deg != 0.0f) {
            s_theta_deg = 0.0f;
            Step_SetRawSteps(0);      /* 立即回水平，不走分频/死区 */
        }
        return;
    }

    if (!s_ball_ok) { s_evt |= EVT_RECOVER; }
    s_ball_ok = 1;
    s_x_cm  = x_cm;
    s_v_cms = v_cms;

    /* 出界保护：球接近端点时停止追控，让它靠挡片停住，避免越打越出去 */
    if (fabsf(x_cm) > BAR_RANGE_CM) {
        if (!s_out_range) { s_evt |= EVT_OUTRANGE; }
        s_out_range = 1;
    } else {
        s_out_range = 0;
    }

    if (!s_enable) { return; }

    /* ---- PID 反馈（位置用 m 参与运算，与 g=9.81 量纲一致）---- */
    e_cm = s_x_ref_cm - x_cm;

    if (fabsf(e_cm) < BAR_I_ZONE_CM) {
        s_integ += (e_cm * 0.01f) * 0.005f;              /* cm→m，dt=5ms */
        s_integ = clampf(s_integ, -BAR_I_LIM_RAD / BAR_KI, BAR_I_LIM_RAD / BAR_KI);
    } else {
        s_integ *= 0.995f;                                /* 大误差时缓慢泄放，抗饱和 */
    }

    th_fb = BAR_KP * (e_cm * 0.01f)          /* cm → m */
          - BAR_KD * (v_cms * 0.01f)         /* cm/s → m/s */
          + BAR_KI * s_integ;

    /* ---- 前馈：抵消小车纵向加速度（Q4~Q6 的主扰动源）----
     * 车体系中球的方程 (7/5)s̈ = −(g·sinθ + a_x)，令 s̈=0 → θ_ff = −arcsin(a_x/g)
     * ★注意前馈角与滚动系数 5/7 无关 —— 5/7 只影响动态响应，不影响静态平衡角。*/
    th_ff = -asinf(clampf((s_a_car * 0.01f) / BAR_G, -0.3f, 0.3f)) * BAR_FF_GAIN;

    theta = clampf(th_fb + th_ff,
                   -BAR_ANGLE_LIM_DEG * 0.017453f,
                    BAR_ANGLE_LIM_DEG * 0.017453f);
    s_theta_deg = theta * 57.2958f;

    /* ---- 下发步进 ----
     * 角度→脉冲换算、绝对位置协议、发送节流(分频+死区)、非阻塞发送
     * 全部由 step_ctrl 负责。这里只交出一个角度值。
     * ★关键：Step_SetAngleDeg **不阻塞**，可以安全地在 5ms ISR 里调 ——
     *   原来直接调 Emm_PositionControl 会走 HAL_UART_Transmit + HAL_Delay(50)，
     *   在 ISR 里等于系统死锁。*/
    Step_SetAngleDeg(s_theta_deg);
}

/* ===================== 主循环任务（20ms） ===================== */
void Bar_Task(void)
{
    uint8_t e = s_evt;

    if (e == 0u) { return; }
    s_evt = 0;

    if (e & EVT_LOST)     { my_printf("[BAR] !! ball LOST -> beam centered, loop held\r\n"); }
    if (e & EVT_RECOVER)  { my_printf("[BAR] ball recovered\r\n"); }
    if (e & EVT_OUTRANGE) { my_printf("[BAR] !! ball near beam end (>%dcm)\r\n",
                                      (int)BAR_RANGE_CM); }
}

/* ===================== 状态读取 ===================== */
float   Bar_GetBallCm(void)    { return s_x_cm; }
float   Bar_GetBallVel(void)   { return s_v_cms; }
float   Bar_GetAngleDeg(void)  { return s_theta_deg; }
uint8_t Bar_IsBallOk(void)     { return s_ball_ok; }
uint8_t Bar_IsOutOfRange(void) { return s_out_range; }
