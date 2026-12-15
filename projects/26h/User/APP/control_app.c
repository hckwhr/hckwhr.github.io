// Author: 郝晨凯
/**
 * control_app.c —— 速度环调参 / 循迹串级控制
 *
 * 控制律逐字移植自 MSPM0 源工程 Micu_MSPM0_RaceTemplate/app/control_app.c，
 * 仅做三处平台适配（控制结构完全不变）：
 *   1) 命令空间 0~999(整数) → **-100.0~+100.0(浮点百分比)**，增益按 ÷10 折算
 *   2) 速度反馈来自 **TIM3/TIM4 硬件 4× 编码器**（源工程是 GPIO 中断 1×）
 *   3) 循线偏差来自 **I2C 鱼眼**（源工程是 UART 鱼眼），量纲同为 ±12.5，逻辑不变
 *
 * 结构（电赛第六讲）：
 *   外环 循线PD(位置式) → 输出转向差速(cm/s) → 注入两轮**速度目标**
 *   内环 速度环(增量式) → 输出电机命令(%)   → Motor_SetBoth
 */
#include "control_app.h"

/* ===================== 可调参数 =====================
 * ★★ 以下**速度环 / 循线环全部参数与结构，逐字照搬 24_h_ok_bno08x 工程**
 *     （同一块米醋二号板 + 同款 DRV8871 驱动 + 同为 TIM3/TIM4 硬件 4× 编码器
 *      + 同为 5ms 周期 + 轮径 8.5cm），用户实测该套参数**巡线丝滑**。
 *     故这里**不做任何换算**，直接用其实测值；鱼眼偏差已在 fisheye.c 归一到
 *     与其 8 路灰度相同的 ±4.0 满量程，量纲对齐。
 */

/* ---- 目标速度（cm/s）---- */
#define V_BASE_CMS      60.0f      /* = 24_h 工程循迹模式的 basic_speed = 60 */

/* ---- 速度环（★位置式，左右轮独立增益，均为 24_h 实测值）----
 * ⚠ 注意是 **位置式** pid_calculate_positional，不是 MSPM0 源工程的增量式。
 *   位置式在这套硬件上实测更丝滑，且左右轮增益本就不同（电机个体差异）。*/
/* 左轮：24_h pid_params_left */
#define SPD_KP_L        7.5f
#define SPD_KI_L        0.22f
#define SPD_KD_L        0.7f
/* 右轮：24_h pid_params_right */
#define SPD_KP_R        6.5f
#define SPD_KI_R        0.18f
#define SPD_KD_R        0.6f

/* ---- 速度环输出空间（★关键：不是直接的电机百分比）----
 * 24_h 工程把速度环 PID 限幅在 ±120，再线性缩放到电机的 ±100%：
 *     duty = out / V_MAX * 100.0f
 * 这一步**不能省**：增益 7.5/0.22/0.7 是在"输出空间 ±120"下整定的，
 * 若把限幅直接改成 100 或去掉缩放，等效增益就变了，丝滑手感会丢。*/
#define V_L_MAX         120.0f
#define V_R_MAX         120.0f

/* ---- 循线环（★位置式纯 P，24_h 实测值）----
 * 输出 = 转向差速(cm/s)，注入两轮**速度目标**：
 *     左目标 = V_BASE − out;   右目标 = V_BASE + out
 * ⚠ LINE_KP=8.25 是在**偏差满量程 ±4.0**（8 路灰度权重 {-4..4}）下调的；
 *   本工程鱼眼 FE_W 已归一到同样的 ±4.0，故可逐字复用。
 *   若把 FE_W 改回 ±12.5 口径，这里必须除以 3.125。*/
#define LINE_KP         8.25f
#define LINE_KI         0.0f       /* 纯 P：不加积分（弯道会积分饱和 → 出弯超调） */
#define LINE_KD         0.0f       /* 24_h 实测 Kd=0 即丝滑，不画蛇添足 */
#define LINE_LIMIT      80.0f      /* 转向差速上限 ±80 cm/s */

/* ---- 丢线处理（仅 TUNE_MODE=0）：短暂丢线保持上次偏差，确认脱离即安全停车 ---- */
#define LOST_ENTER_MS     30       /* 全丢线多久算"真脱离"（避开过缝/十字/毛刺） */
#define LOST_ENTER_TICKS  (LOST_ENTER_MS / 5)   /* 控制周期 5ms → 6 拍 */

/* ---- 按键（米醋二号控制板，10k 上拉，按下 = 低电平）---- */
#define KEY_START_PORT  KEY2_GPIO_Port    /* KEY2 = PE1：起停 */
#define KEY_START_PIN   KEY2_Pin
#define KEY_ESTOP_PORT  KEY4_GPIO_Port    /* KEY4 = PE3：急停 */
#define KEY_ESTOP_PIN   KEY4_Pin

/* ==================================================== */

static PID_T   s_spd_l;             /* 左轮速度环（位置式） */
static PID_T   s_spd_r;             /* 右轮速度环（位置式） */

/* ★volatile：这些量由 TIM2 中断(Control_Loop) 写、主循环(Control_Task) 读，
 *   不加会被编译器在 -O2 下缓存进寄存器，主循环永远看不到 ISR 的修改。*/
#if !CTRL_MOTOR_TEST
static volatile uint8_t s_run = 0;  /* 0=停 1=运行（开环校验模式不用闭环状态） */
#endif

#if !TUNE_MODE
static PID_T    s_line;                      /* 循线补偿（位置式 PD），仅循迹车模式用 */
static float    s_last_e   = 0.0f;           /* 上次有效循线偏差（丢线保持用，仅 ISR 内访问） */
static uint16_t s_lost_cnt = 0;              /* 连续全丢线的拍数（仅 ISR 内访问） */
static volatile uint8_t s_lost_pending = 0;  /* ISR 置位 → 主循环补打 "LOST -> STOP" 日志 */
#endif

#if !CTRL_MOTOR_TEST
/**
 * @brief 速度环输出 → 电机命令百分比
 * @note  24_h 工程原式：duty = out / V_MAX * 100.0f。
 *        速度环增益是在输出空间 ±120 下整定的，必须保留这一步缩放。
 */
static float spd_out_to_duty(float out, float v_max)
{
    return out / v_max * 100.0f;
}
#endif

void Control_Init(void)
{
    pid_init(&s_spd_l, SPD_KP_L, SPD_KI_L, SPD_KD_L, V_BASE_CMS, V_L_MAX);
    pid_init(&s_spd_r, SPD_KP_R, SPD_KI_R, SPD_KD_R, V_BASE_CMS, V_R_MAX);

#if !CTRL_MOTOR_TEST
    s_run = 0;
#endif

#if !TUNE_MODE
    pid_init(&s_line, LINE_KP, LINE_KI, LINE_KD, 0.0f, LINE_LIMIT);
    s_last_e   = 0.0f;
    s_lost_cnt = 0;
#endif

#if CTRL_MOTOR_TEST
    my_printf("[CTL] *** MOTOR TEST *** duty=%d%%\r\n", (int)MOTOR_TEST_DUTY);
    my_printf("[CTL] KEY2=FORWARD  KEY3=BACKWARD  KEY4=STOP   (wheels off ground!)\r\n");
    my_printf("[CTL] check: both wheels go FORWARD on KEY2, and both L/R speeds are POSITIVE\r\n");
#elif TUNE_MODE
    my_printf("[CTL] TUNE mode, wheel=%s, target=%d cm/s. Press KEY2 to run.\r\n",
              (TUNE_WHEEL == TUNE_LEFT) ? "LEFT" : "RIGHT", (int)V_BASE_CMS);
#else
    my_printf("[CTL] TRACK mode. KEY2=start/stop  KEY4=estop\r\n");
#endif
}

#if CTRL_MOTOR_TEST
/* 开环校验不需要保护控制环节拍 → 恒返回 0，让 OLED 照常刷新，方便边转边看数据 */
uint8_t Control_IsRunning(void) { return 0u; }
#else
uint8_t Control_IsRunning(void) { return s_run; }
#endif

void Control_Stop(void)
{
#if !CTRL_MOTOR_TEST
    s_run = 0;
#endif
    Motor_StopAll();
}

#if !CTRL_MOTOR_TEST
/**
 * @brief KEY2 去抖上升沿检测（按下 = 低电平）
 * @note  5ms 轮询、连续 2 次读到同一电平（≈10ms）才认一次状态切换 →
 *        一按必响应、机械抖动不会连跳或漏按。
 * @retval 1 = 本拍"刚按下"
 */
static uint8_t key_start_pressed_edge(void)
{
    static uint8_t stable = 1;    /* 1=松开(高) 0=按下(低) */
    static uint8_t cnt    = 0;

    uint8_t raw = (HAL_GPIO_ReadPin(KEY_START_PORT, KEY_START_PIN) == GPIO_PIN_RESET) ? 0u : 1u;

    if (raw != stable) {
        if (++cnt >= 2u) {
            cnt    = 0;
            stable = raw;
            if (stable == 0u) { return 1u; }    /* 稳定到"按下" */
        }
    } else {
        cnt = 0;
    }
    return 0u;
}
#endif /* !CTRL_MOTOR_TEST */

/* ===================== VOFA+ 波形输出 =====================
 * FireWater 协议：一行 `v0,v1,v2\n`，纯文本逗号分隔。
 * 数值用整数拆分格式化（不用 %f —— ARMCC microlib 的 %f 支持有限且体积大）。
 */
#if CTRL_VOFA_PRINT
/** float → "±d.d" 写进 buf（保留 1 位小数） */
static void vofa_f2s(char *buf, int n, float v)
{
    int neg = (v < 0.0f);
    if (neg) { v = -v; }
    long c = (long)(v * 10.0f + 0.5f);
    snprintf(buf, n, "%s%ld.%ld", neg ? "-" : "", c / 10, c % 10);
}

/** 每 VOFA_DIV 拍输出一行三通道数据。由 Control_Task 每拍调用 */
static void vofa_tick(void)
{
    static uint8_t div = 0;

    if (++div < VOFA_DIV) { return; }
    div = 0;

    char l[12], r[12], y[12];
    vofa_f2s(l, sizeof l, Encoder_GetSpeedL());                  /* ch0 左轮 cm/s */
    vofa_f2s(r, sizeof r, Encoder_GetSpeedR());                  /* ch1 右轮 cm/s */
    vofa_f2s(y, sizeof y, BNO_IsReady() ? BNO_GetYaw() : 0.0f);  /* ch2 航向° */

    my_printf("%s,%s,%s\n", l, r, y);
}
#else
#define vofa_tick()   ((void)0)
#endif

#if CTRL_MOTOR_TEST
/* ==================== 电机开环校验模式 ====================
 * KEY2 双轮前转 / KEY3 双轮后转 / KEY4 停。全程开环，不经任何 PID，
 * 目的是**纯粹地**验证「电机转向」与「编码器符号」两件事。
 */

/** 通用去抖下降沿（按下 = 低），5ms 轮询连续 2 拍稳定 */
static uint8_t key_fell(GPIO_TypeDef *port, uint16_t pin, uint8_t *stable, uint8_t *cnt)
{
    uint8_t raw = (HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET) ? 0u : 1u;

    if (raw != *stable) {
        if (++(*cnt) >= 2u) {
            *cnt    = 0;
            *stable = raw;
            if (*stable == 0u) { return 1u; }
        }
    } else {
        *cnt = 0;
    }
    return 0u;
}

void Control_Task(void)
{
    static uint8_t st2 = 1, cn2 = 0;      /* KEY2 前进 */
    static uint8_t st3 = 1, cn3 = 0;      /* KEY3 后退 */
    static uint8_t st4 = 1, cn4 = 0;      /* KEY4 停止 */
    static uint8_t dir      = 0;          /* 0=停 1=前 2=后 */
    static uint16_t prt_cnt = 0;

    if (key_fell(KEY2_GPIO_Port, KEY2_Pin, &st2, &cn2)) {
        dir = 1;
        Motor_SetBoth(MOTOR_TEST_DUTY, MOTOR_TEST_DUTY);
        my_printf("\r\n[TEST] FORWARD  duty=+%d%%\r\n", (int)MOTOR_TEST_DUTY);
    }
    if (key_fell(KEY3_GPIO_Port, KEY3_Pin, &st3, &cn3)) {
        dir = 2;
        Motor_SetBoth(-MOTOR_TEST_DUTY, -MOTOR_TEST_DUTY);
        my_printf("\r\n[TEST] BACKWARD duty=-%d%%\r\n", (int)MOTOR_TEST_DUTY);
    }
    if (key_fell(KEY4_GPIO_Port, KEY4_Pin, &st4, &cn4)) {
        dir = 0;
        Motor_StopAll();
        my_printf("\r\n[TEST] STOP\r\n");
    }

    vofa_tick();                       /* VOFA+ 三通道波形（左轮/右轮/航向） */

#if CTRL_VOFA_PRINT
    /* VOFA+ 模式：静默周期文本，否则混进波形会干扰解析。
     * 速度直接看曲线（ch0=左 ch1=右），按键事件的单次提示仍在。*/
    (void)prt_cnt; (void)dir;
#else
    /* 每 200ms（40×5ms）打印一次，用于判定编码器符号 */
    if (++prt_cnt >= 40u) {
        prt_cnt = 0;
        int sl = (int)(Encoder_GetSpeedL() * 10.0f);   /* ×10 → 0.1cm/s */
        int sr = (int)(Encoder_GetSpeedR() * 10.0f);
        my_printf("[TEST] %s  L=%d.%d R=%d.%d cm/s   cntL=%ld cntR=%ld\r\n",
                  (dir == 1) ? "FWD " : ((dir == 2) ? "BACK" : "STOP"),
                  sl / 10, (sl < 0 ? -sl : sl) % 10,
                  sr / 10, (sr < 0 ? -sr : sr) % 10,
                  (long)Encoder_GetTotalL(), (long)Encoder_GetTotalR());
    }
#endif
}

#elif TUNE_MODE
/* ==================== 单轮速度环调参模式 ==================== */

static void tune_start(void)
{
    pid_reset(&s_spd_l);
    pid_reset(&s_spd_r);
    pid_set_target(&s_spd_l, V_BASE_CMS);
    pid_set_target(&s_spd_r, V_BASE_CMS);
}

void Control_Task(void)
{
    /* --- KEY2 起停：状态立即回串口，即使增益=0 轮子不转也能确认按键已生效 --- */
    if (key_start_pressed_edge()) {
        s_run ^= 1u;
        if (s_run) { tune_start(); }
        else       { Motor_StopAll(); }
        my_printf("TUNE %s wheel=%s target=%d\r\n",
                  s_run ? "RUN" : "STOP",
                  (TUNE_WHEEL == TUNE_LEFT) ? "LEFT" : "RIGHT", (int)V_BASE_CMS);
    }

    if (!s_run) { Motor_StopAll(); return; }

    /* --- 只跑被调的那一个轮，另一轮停（位置式速度环 + ±120→±100% 缩放）--- */
#if (TUNE_WHEEL == TUNE_LEFT)
    float actual = Encoder_GetSpeedL();
    float out    = pid_calculate_positional(&s_spd_l, actual);
    out = pid_constrain(out, -V_L_MAX, V_L_MAX);
    Motor_SetL(spd_out_to_duty(out, V_L_MAX));
    Motor_SetR(0.0f);
#else
    float actual = Encoder_GetSpeedR();
    float out    = pid_calculate_positional(&s_spd_r, actual);
    out = pid_constrain(out, -V_R_MAX, V_R_MAX);
    Motor_SetR(spd_out_to_duty(out, V_R_MAX));
    Motor_SetL(0.0f);
#endif

    /* --- VOFA+ FireWater：每 5ms 打印 "目标,实测"，×10 保留一位小数精度 --- */
    my_printf("%d,%d\n", (int)(V_BASE_CMS * 10.0f), (int)(actual * 10.0f));
}

#else
/* ==================== 正式循迹车模式 ==================== */

static void control_reset_all(void)
{
    pid_reset(&s_spd_l);
    pid_reset(&s_spd_r);
    pid_reset(&s_line);
    pid_set_target(&s_spd_l, V_BASE_CMS);
    pid_set_target(&s_spd_r, V_BASE_CMS);
    pid_set_target(&s_line,  0.0f);
    s_last_e   = 0.0f;
    s_lost_cnt = 0;
}

static uint8_t key_estop_down(void)     /* KEY4 急停，按下 = 低 */
{
    return (HAL_GPIO_ReadPin(KEY_ESTOP_PORT, KEY_ESTOP_PIN) == GPIO_PIN_RESET) ? 1u : 0u;
}

/**
 * ★★控制律本体 —— 由 TIM2 中断每 5ms 调用（ctrl_tick.c），**不在主循环里跑**
 *
 * 为什么必须在中断里：速度环增益 7.5/0.22/0.7 是在 dt=5ms 下整定的，Ki/Kd 里
 * 隐含了这个周期。放在协作式 MultiTimer 里，会被主循环的 OLED(13ms)/printf/
 * BNO-I2C 推着走，实际周期在 5~20ms 抖 → 同样误差算出的输出跳变 → **车轮发卡**。
 * 参考工程 24_h_ok_bno08x 的 PID_Task 同样跑在 TIM2 ISR 里。详见 ctrl_tick.h。
 *
 * ⚠ 本函数内**禁止**出现 my_printf / HAL_Delay / I2C / OLED 等阻塞调用。
 *   需要打日志的事件（如丢线停车）只置标志，交 Control_Task 在主循环里打印。
 */
void Control_Loop(void)
{
    if (!s_run) { return; }     /* 停车态由 Control_Task 负责调 Motor_StopAll */

    /* --- 1. 读循线偏差 + 全丢线计数 --- */
    float   e       = 0.0f;
    uint8_t on_line = Fisheye_LineError(&e);

    if (on_line) {
        s_last_e   = e;
        s_lost_cnt = 0;
    } else if (s_lost_cnt < 0xFFFFu) {
        s_lost_cnt++;
    }

    float base     = V_BASE_CMS;
    float line_out = 0.0f;

    if (on_line || (s_lost_cnt < LOST_ENTER_TICKS)) {
        /* --- 2a. 在线 / 短暂丢线(<30ms，过缝/十字/毛刺)：正常循线 P --- */
        /* 与 24_h 工程同写法：目标恒 0，直接把偏差 e 喂进去（内部 error = 0 − e） */
        line_out = pid_calculate_positional(&s_line, on_line ? e : s_last_e);
        line_out = pid_constrain(line_out, -LINE_LIMIT, LINE_LIMIT);
    } else {
        /* --- 2b. 确认脱离(≥30ms)：安全停车。★不原地自旋找线 ---
         * printf 不能在 ISR 里做（阻塞 20ms 会毁掉节拍）→ 只置标志，主循环去打印 */
        Motor_StopAll();
        s_run          = 0;
        s_lost_pending = 1;
        return;
    }

    /* --- 3. 串级：转向差速注入"速度目标"（24_h 原式：左 = base − out，右 = base + out）
     * 追线方向反了 → 把下面两行的 − / + 对调。*/
    pid_set_target(&s_spd_l, base - line_out);
    pid_set_target(&s_spd_r, base + line_out);

    /* --- 4. 速度环（★位置式）→ 限幅 ±120 → 缩放到 ±100% → 执行 --- */
    float out_l = pid_calculate_positional(&s_spd_l, Encoder_GetSpeedL());
    float out_r = pid_calculate_positional(&s_spd_r, Encoder_GetSpeedR());

    out_l = pid_constrain(out_l, -V_L_MAX, V_L_MAX);
    out_r = pid_constrain(out_r, -V_R_MAX, V_R_MAX);

    Motor_SetBoth(spd_out_to_duty(out_l, V_L_MAX),
                  spd_out_to_duty(out_r, V_R_MAX));
}

/**
 * 主循环任务（MultiTimer）—— 只做**允许阻塞**的事：按键、日志、停车态兜底。
 * @note 控制律已搬到 Control_Loop()（TIM2 ISR，5ms 硬节拍）。
 *       这里被主循环推迟几十 ms 都不影响循迹品质，按键手感也感觉不出来。
 */
void Control_Task(void)
{
    static uint8_t prev_estop = 0;

    vofa_tick();      /* VOFA+ 波形（左轮/右轮/航向）—— 停车态也输出，便于随时观察 */

    /* --- 1. 按键：KEY2 起停（去抖上升沿）、KEY4 急停 --- */
    if (key_start_pressed_edge()) {
        s_run ^= 1u;
        if (s_run) { control_reset_all(); }
        my_printf("TRACK %s\r\n", s_run ? "RUN" : "STOP");
    }

    uint8_t estop = key_estop_down();
    if (estop && !prev_estop) {
        s_run = 0;
        my_printf("TRACK ESTOP\r\n");
    }
    prev_estop = estop;

    /* --- 2. 补打 ISR 里发生的丢线停车（ISR 内不能 printf） --- */
    if (s_lost_pending) {
        s_lost_pending = 0;
        my_printf("TRACK LOST -> STOP\r\n");
    }

    /* --- 3. 停车态兜底：ISR 在 !s_run 时直接 return，由这里保证输出为 0 --- */
    if (!s_run) { Motor_StopAll(); }
}

#endif /* TUNE_MODE */

#if CTRL_MOTOR_TEST || TUNE_MODE
/**
 * 开环校验 / 单轮调参模式下的空控制律。
 * 这两个模式本就不需要硬实时闭环（TUNE 还要每拍 printf，必须留主循环），
 * TIM2 ISR 调进来直接返回即可。
 */
void Control_Loop(void) { }
#endif
