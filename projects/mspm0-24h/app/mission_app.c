// Author: 郝晨凯
/**
 * mission_app.c —— 2024 H 题任务状态机（角度环直线 + 鱼眼循弧 + 黑白跨越计点）· 精简版
 * 见 mission_app.h。参考 24_h_ok_bno08x 四问逻辑，8 路灰度换成本车鱼眼"有线/丢线"。
 *
 * 就一句话逻辑：**每段把目标航向喂给角度环（纯 P），角度环边走边把车拧到该角度并保持；圆弧走鱼眼循迹。**
 *   段类型只有两种：直线(角度环稳 yaw) / 圆弧(鱼眼循黑弧)。大转弯也是"换个目标角度让角度环去拧",不单独 pivot。
 *   过点：直线时鱼眼"找到线"=入弧点；圆弧时鱼眼"丢线"=出弧点。每点声光一次。
 * ⚠ 斜线航向 YAW_AC/YAW_BD 你场地实测标定（每过点已打印 yaw）。
 */
#include "app/mission_app.h"
#include "driver/pid.h"

/* ===================== 可调参数 ===================== */
/* ---- 速度 ---- */
#define V_STRAIGHT_CMS  40.0f      /* 直线段基础速度 cm/s */
#define V_ARC_CMS       30.0f      /* 圆弧段基础速度 cm/s */

/* ---- ★角度环（直线，全题共用一套）：纯 P 起步 ----
 * 逻辑=误差(目标−实测航向,取最短) → 轮速差 corr。就调这一个 KP。
 * 需要时再加：往一侧固定偏消不掉→点 KI(0.05起)；来回摆(画龙)→点 KD(2起)。一次只动一个。*/
#define ANGLE_KP        1.0f       /* 对齐参考 24_h_ok_bno08x（连续 yaw + 5ms 采样） */
#define ANGLE_KI        0.005f      /* ★消直线稳态左偏:纯 P 消不掉你车固定的机械偏,积分补上。太慢加大,回0过头/来回荡减小 */
#define ANGLE_KD        6.0f       /* ★阻尼:大转弯(问3边走边拧)冲过头来回摆(花龙)靠它压住。还摆加大(3/4),发高频抖减小 */
#define ANGLE_LIMIT     40.0f      /* 航向轮速差上限 cm/s */
/* 起步大转角:先原地转到位再启动前进(避免"高速拧大角"的饱和极限环/波浪)。小误差(问1/2、C→D)不触发,直接走。*/
#define ALIGN_TRIG_DEG  12.0f      /* 起步|误差|>此 → 先原地转 */
#define ALIGN_DONE_DEG   4.0f      /* 转到 |误差|<此 = 到位 → 开走(余几度行进中角度环收) */
#define ALIGN_LIMIT     22.0f      /* 原地转最大轮速差 cm/s(比 ANGLE_LIMIT 小→转慢少冲过) */

/* ---- 速度环（增量式，每轮独立；沿用 RaceTemplate 已调值，一般别动）---- */
#define SPD_KP_L 7.0f
#define SPD_KI_L 0.7f
#define SPD_KD_L 0.0f
#define SPD_KP_R 7.0f
#define SPD_KI_R 0.7f
#define SPD_KD_R 0.0f
#define SPD_LIMIT 999.0f

/* ---- 循弧环（位置式 PD，鱼眼）---- */
#define LINE_KP  1.7f
#define LINE_KD  1.0f
#define LINE_LIMIT 30.0f

/* ---- 各段目标航向(度,相对起点 A 朝 B=0°)——★场地实测标定 ---- */
#define YAW_AB    0.0f
#define YAW_CD  (-180.0f)
#define YAW_AC  (-40.23f)
#define YAW_BD  (-146.35f)

/* ---- 跨越去抖 / 声光 ---- */
#define CROSS_ENTER_TICKS  1u    /* 指定侧一压线即入弧(1拍);靠 CROSS_LOCK 防重复 */
#define CROSS_EXIT_TICKS  12u    /* 圆弧丢线:12×5ms=60ms 才算真出弧 */
#define CROSS_LOCK_TICKS  40u    /* ★过点后锁定 40×5ms=200ms 不检测:防同一点触发两次(识别两次→过点跳→提前停) */
#define ARC_BRAKE_TICKS   20u    /* ★入弧先刹停 20×5ms=100ms(停稳再循迹,避开线快扫)。太顿减小,不够停加大 */
#define SIGNAL_TICKS     100u    /* 100×5ms=500ms 声光脉冲 */

/* ---- 命令→duty（PID 命令空间 0~999 → motor 归一 ±10000）---- */
#define CMD_LIMIT 999.0f
#define CMD_TO_DUTY(x) ((int16_t)((x) * ((float)MOTOR_DUTY_MAX / CMD_LIMIT)))

/* ---- 三键 ---- */
#define KEY_SEL_PORT  GPIOB
#define KEY_SEL_PIN   DL_GPIO_PIN_24   /* KEY2 选题 */
#define KEY_GO_PORT   GPIOA
#define KEY_GO_PIN    DL_GPIO_PIN_27   /* KEY3 启动 */
#define KEY_STOP_PORT GPIOA
#define KEY_STOP_PIN  DL_GPIO_PIN_26   /* KEY4 停止 */

/* ---- 声光 LED（LED2=PA23）---- */
#define SIG_LED_PORT  LED2_PORT
#define SIG_LED_PIN   LED2_PIN

/* ---- VOFA+ 波形：1=直线段每拍打 "目标,实测"(0.1°)。调好置 0 ---- */
#define MISSION_TUNE_PRINT  1

/* ---- Q5：沿黑色正方框循迹，直角弯计数记圈（4 直角=1 圈）---- */
#define Q5_LAPS            1u       /* 走几圈后停(先 1 圈验;可加大) */
#define CORNER_ENTER_TICKS 36u       /* 角点确认:全白连续 2×5ms=10ms 才算(滤过缝/毛刺的瞬时丢线)。误触发调大(4/6) */
#define CORNER_TURN_DEG  (-90.0f)   /* 每个直角原地转的角度(左转=负;绕框转反了改 +90) */
/* Q5 转弯「匀速原地转,转到中间见线才走」：base=0 匀速原地转(不前进),★停转判据=中心 5/6/7 压到黑线,
 * 不是角度到 90°——线没到中间就一直转,不会像角度环那样到 90° corr→0 冻住。转向由 CORNER_TURN_DEG 符号定。*/
#define PIVOT_SPEED      16.0f      /* 匀速原地转的轮速差 cm/s(小=转慢,线更易稳稳落到中间;大=快但易冲过) */
#define SEEK_CH_LO       5u         /* 中心通道窗口下界(含) */
#define SEEK_CH_HI       7u         /* 中心通道窗口上界(含):5/6/7 三路任一压线即起步走 */
#define SEEK_CONFIRM_TICKS 2u       /* 5/6/7 连续压线 2×5ms 才确认(滤单拍毛刺);误起步调大 */
#define SEEK_MAX_DEG     150.0f     /* 安全:转过此角仍没见线(线丢了)才强制退出,防原地空转 */
#define SEEK_BRAKE_TICKS  20u       /* ★5/6/7识别到线后刹一下 20×5ms=100ms:消掉转动余速、车身转正,再循迹。不够正加大 */

/* ==================================================== */

typedef enum { LEG_STRAIGHT = 0, LEG_ARC, LEG_STOP,
               LEG_SQ_FOLLOW, LEG_SQ_TURN } leg_mode_t;   /* 后两个:Q5 方框循迹/直角转 */

static PID_T   s_angle, s_spd_l, s_spd_r, s_line;
static uint8_t s_sel   = 1;        /* 选中题号 1~4 */
static uint8_t s_run   = 0;        /* 0=停 1=跑 */
static uint8_t s_point = 0;        /* 已过点数 */
static uint8_t s_lap   = 0;        /* 已完成圈数(题4) */
static leg_mode_t s_leg = LEG_STOP;
static float   s_target_yaw = 0.0f;
static float   s_last_e     = 0.0f; /* 弧上丢线保持偏差 */
static uint8_t  s_armed      = 0;   /* 直线段:需先丢线(离开起点弧)才武装"找到线"检测 */
static uint8_t  s_aligning   = 0;   /* 1=起步大转角,先原地转到位,期间不前进 */
static float    s_piv_prev_err = 0.0f; /* pivot 的 D 项用(上帧误差) */
static uint16_t s_cross_cnt = 0;
static uint16_t s_cross_lock = 0;   /* 过点后锁定计数:>0 时不检测跨越,防同一点触发两次 */
static uint16_t s_seek_cnt   = 0;   /* Q5 转弯:中心5/6/7连续见线计数,达阈值才起步循下一边 */
static uint8_t  s_turn_done  = 0;   /* Q5 转弯:1=5/6/7已识别到线,当前刹停是"刹一下让车身转正",刹完转循迹 */
static uint8_t  s_entry_lo  = 0;    /* 入弧检测通道下界(默认全阵列 0) */
static uint8_t  s_entry_hi  = (FISHEYE_CH_NUM - 1); /* 入弧检测通道上界(默认 11) */
static uint16_t s_arc_brake = 0;    /* 入弧刹停剩余 tick */
static uint16_t s_corner_cnt = 0;   /* Q5 已过直角弯数(÷4=圈) */
static uint16_t s_signal    = 0;    /* 声光剩余 tick */

/* KEY 去抖下降沿（按下=低，连续 2×5ms 稳定）。*/
static uint8_t key_fell(GPIO_Regs *port, uint32_t pin, uint8_t *stable, uint8_t *cnt)
{
    uint8_t raw = (DL_GPIO_readPins(port, pin) == 0) ? 0u : 1u;
    if (raw != *stable) { if (++(*cnt) >= 2u) { *cnt = 0; *stable = raw; if (*stable == 0u) return 1u; } }
    else *cnt = 0;
    return 0u;
}

void mission_init(void)
{
    pid_init(&s_angle, ANGLE_KP, ANGLE_KI, ANGLE_KD, 0.0f, ANGLE_LIMIT);
    pid_init(&s_spd_l, SPD_KP_L, SPD_KI_L, SPD_KD_L, 0.0f, SPD_LIMIT);
    pid_init(&s_spd_r, SPD_KP_R, SPD_KI_R, SPD_KD_R, 0.0f, SPD_LIMIT);
    pid_init(&s_line,  LINE_KP, 0.0f, LINE_KD, 0.0f, LINE_LIMIT);
    s_sel = 1; s_run = 0; s_point = 0; s_lap = 0; s_leg = LEG_STOP;
}

/* 底层：两轮速度环 → duty */
static void drive(void)
{
    float ol = pid_calculate_incremental(&s_spd_l, encoder_get_speed_left_cms());
    float orr= pid_calculate_incremental(&s_spd_r, encoder_get_speed_right_cms());
    motor_left (CMD_TO_DUTY(pid_constrain(ol,  -CMD_LIMIT, CMD_LIMIT)));
    motor_right(CMD_TO_DUTY(pid_constrain(orr, -CMD_LIMIT, CMD_LIMIT)));
}

/* 角度差折算到 [-180,180]，取最短路径（get_yaw 现为 ±180，过接缝会跳 360）*/
static float wrap180(float a) { while (a > 180.0f) a -= 360.0f; while (a <= -180.0f) a += 360.0f; return a; }

/* ---- 段控制器 ---- */
/* 直线：角度环把 yaw 稳到 s_target_yaw；误差取最短路径喂位置式 PID → 轮速差注入速度环目标侧。*/
static void run_straight(void)
{
    float base = s_aligning ? 0.0f : V_STRAIGHT_CMS;   /* 原地转期间 base=0,不前进 */
    float corr = 0.0f;
    if (gyro_is_ready()) {
        float err = wrap180(s_target_yaw - get_yaw()); /* ±180 yaw:必须 wrap 取最短路径误差 */
        if (s_aligning) {
            /* 原地转到位:纯 P+D(不含 Ki 免 windup),限幅更小转慢点,少冲过 */
            float d = wrap180(err - s_piv_prev_err);
            corr = pid_constrain(ANGLE_KP * err + ANGLE_KD * d, -ALIGN_LIMIT, ALIGN_LIMIT);
            s_piv_prev_err = err;
            float ae = err < 0.0f ? -err : err;
            if (ae < ALIGN_DONE_DEG) { s_aligning = 0; base = V_STRAIGHT_CMS; pid_reset(&s_angle); } /* 到位→清积分,开走 */
        } else {
            /* 直线:满 PID(Ki 消静差 + Kd 阻尼)。喂 yaw_eff 让 PID 内部误差=wrap 后的 err(消 ±180 接缝)。*/
            float yaw_eff = s_target_yaw - err;
            pid_set_target(&s_angle, s_target_yaw);
            corr = pid_constrain(pid_calculate_positional(&s_angle, yaw_eff), -ANGLE_LIMIT, ANGLE_LIMIT);
        }
    }
    pid_set_target(&s_spd_l, base - corr);             /* 极性若转反,把 −/＋ 对调 */
    pid_set_target(&s_spd_r, base + corr);
    drive();
}
/* 圆弧：鱼眼循黑弧，丢线用保持偏差。*/
static void run_arc(void)
{
    if (s_arc_brake) {                                 /* ★入弧先刹停:停稳再循迹,避开线快扫紊乱 */
        s_arc_brake--;
        motor_brake();
        if (s_arc_brake == 0) { pid_reset(&s_spd_l); pid_reset(&s_spd_r); }  /* 停稳→清速度环,准备循迹 */
        return;
    }
    float e = 0.0f;
    uint8_t on = fisheye_line_error(&e);
    if (on) s_last_e = e;
    float steer = pid_constrain(pid_calculate_positional(&s_line, on ? -e : -s_last_e),
                                -LINE_LIMIT, LINE_LIMIT);
    pid_set_target(&s_spd_l, V_ARC_CMS + steer);       /* 追反了对调 */
    pid_set_target(&s_spd_r, V_ARC_CMS - steer);
    drive();
}

/* ==== Q5：沿黑色正方框循迹 + 直角弯计数 ==== */
/* 循一条边(和 run_arc 循线相同,无入弧刹停) */
static void run_sq_follow(void)
{
    float e = 0.0f;
    uint8_t on = fisheye_line_error(&e);
    if (on) s_last_e = e;
    float steer = pid_constrain(pid_calculate_positional(&s_line, on ? -e : -s_last_e),
                                -LINE_LIMIT, LINE_LIMIT);
    pid_set_target(&s_spd_l, V_ARC_CMS + steer);
    pid_set_target(&s_spd_r, V_ARC_CMS - steer);
    drive();
}
/* 直角:原地转到 s_target_yaw(P+D,base=0),转到位→恢复循下一边 */
static void run_sq_turn(void)
{
    if (s_arc_brake) {                                 /* 刹停中:转前刹(全白到角先停) 或 转正刹(5/6/7见线后停) */
        s_arc_brake--;
        motor_brake();
        if (s_arc_brake == 0) {
            pid_reset(&s_spd_l); pid_reset(&s_spd_r);
            if (s_turn_done) {                         /* ★"转正刹"结束→车身已转正,起步循下一边 */
                s_leg = LEG_SQ_FOLLOW; s_last_e = 0.0f; pid_reset(&s_line);
                s_cross_lock = CROSS_LOCK_TICKS; s_turn_done = 0;
            } else {                                   /* "转前刹"结束→准备原地转 */
                s_piv_prev_err = wrap180(s_target_yaw - get_yaw());
            }
            s_seek_cnt = 0;
        }
        return;
    }
    /* ★匀速原地转(base=0,不前进),转向由 CORNER_TURN_DEG 符号定。停转判据=中心 5/6/7 压到线,
     * 不是角度到 90°——线没到中间就一直转,不会像角度环那样到 90° corr→0 冻住。
     * 安全:转过 SEEK_MAX_DEG 仍无线(线丢了)才强制退出,防空转。*/
    float corr = (CORNER_TURN_DEG < 0.0f) ? -PIVOT_SPEED : PIVOT_SPEED;

    uint8_t seen = 0;
    uint8_t ch[FISHEYE_CH_NUM];
    if (fisheye_get_channels(ch) && fisheye_is_online()) {
        for (uint8_t i = SEEK_CH_LO; i <= SEEK_CH_HI; i++)
            if (ch[i] == FISHEYE_LINE_ON) { seen = 1; break; }
    }
    if (seen) s_seek_cnt++; else s_seek_cnt = 0;

    float turned = 0.0f;                       /* 已转角(相对起转),仅作安全上限 */
    if (gyro_is_ready()) {
        turned = CORNER_TURN_DEG - wrap180(s_target_yaw - get_yaw());
        if (turned < 0.0f) turned = -turned;
    }
    if (s_seek_cnt >= SEEK_CONFIRM_TICKS || turned >= SEEK_MAX_DEG) {  /* 中间见线(或转过头兜底) */
        s_turn_done = 1;                       /* ★标记已转到位→进入"转正刹"(刹一下消余速、车身转正) */
        s_arc_brake = SEEK_BRAKE_TICKS;
        s_seek_cnt  = 0;
        motor_brake();                         /* 本拍立即开刹,不再驱动转 */
        return;
    }
    pid_set_target(&s_spd_l, -corr);          /* 匀速原地转;两轮反向,不前进 */
    pid_set_target(&s_spd_r,  corr);
    drive();
}
/* 角点检测:循迹全白(一路都不压=丢线)=到直角弯(线在此拐走,车循到边尽头)。带锁防重复计。*/
static uint8_t q5_corner_hit(void)
{
    if (s_cross_lock) { s_cross_lock--; return 0u; }
    uint8_t ch[FISHEYE_CH_NUM];
    if (!fisheye_get_channels(ch) || !fisheye_is_online()) { s_cross_cnt = 0; return 0u; }
    uint8_t any = 0;
    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) if (ch[i] == FISHEYE_LINE_ON) { any = 1; break; }
    if (!any) { if (++s_cross_cnt >= CORNER_ENTER_TICKS) return 1u; } else s_cross_cnt = 0;  /* 全白=角点 */
    return 0u;
}

/* ---- 段切换助手 ---- */
static void set_straight(float yaw)
{
    /* 目标归一到当前连续航向 ±180 内 → 误差干净、走近路,多圈(题4)也不绕远(同参考 pid_pivot_to)。*/
    s_leg = LEG_STRAIGHT; s_target_yaw = yaw; s_armed = 0; s_cross_cnt = 0;
    s_entry_lo = 0; s_entry_hi = (FISHEYE_CH_NUM - 1);  /* 默认入弧检测全阵列;需指定侧的段用 set_straight_side 覆盖 */
    /* 起步|误差|大 → 先原地转到位再走;小误差直接走。err 取最短路径(±180)。*/
    float err = wrap180(yaw - get_yaw());
    float ae = err < 0.0f ? -err : err;
    s_aligning = (ae > ALIGN_TRIG_DEG) ? 1u : 0u;
    s_piv_prev_err = err;                              /* 播种 D:首拍 Δ≈0 */
    pid_reset(&s_angle);
}
/* 直线段 + 指定"入弧检测通道范围"[lo,hi]:只有该侧压线才算到达弧口(斜进弧忽略先亮的另一侧)。*/
static void set_straight_side(float yaw, uint8_t lo, uint8_t hi)
{
    set_straight(yaw);
    s_entry_lo = lo; s_entry_hi = hi;
}
static void set_arc(void)           { s_leg = LEG_ARC;   s_cross_cnt = 0; s_last_e = 0.0f; s_arc_brake = ARC_BRAKE_TICKS; pid_reset(&s_line); }
static void set_stop(void)          { s_leg = LEG_STOP;  s_run = 0; motor_coast(); }

/* ---- 声光：500ms 亮 LED2 ---- */
static void signal_fire(void)   { s_signal = SIGNAL_TICKS; }
static void signal_update(void)
{
    if (s_signal) { s_signal--; LED_ON(SIG_LED_PORT, SIG_LED_PIN); }
    else          { LED_OFF(SIG_LED_PORT, SIG_LED_PIN); }
}

/* ---- 过点：计数 + 声光 + 打印 yaw(标定用) + 按题排下一段 ---- */
static void advance(void)
{
    s_point++;
    signal_fire();
    s_cross_cnt = 0;
    s_cross_lock = CROSS_LOCK_TICKS;                /* ★过点后锁定,防同一点线抖/快扫重复触发 */
    float y = get_yaw(); int neg = (y < 0.0f); if (neg) y = -y;
    long c = (long)(y * 100.0f + 0.5f);
    my_printf(UART_0_INST, "PT %d yaw=%s%ld.%02ld\r\n", s_point, neg ? "-" : "", c / 100, c % 100);

    switch (s_sel) {
    case 1:                                     /* A→B：到 B 停 */
        set_stop();
        break;
    case 2:                                     /* A→B→C→D→A */
        if      (s_point == 1) set_arc();            /* B 入右弧 */
        else if (s_point == 2) set_straight(YAW_CD); /* C 出弧 → 直线 -180 */
        else if (s_point == 3) set_arc();            /* D 入左弧 */
        else                   set_stop();           /* A 停 */
        break;
    case 3:                                     /* A→C→B→D→A（起始 p=1=A→C）*/
        if      (s_point == 2) set_arc();            /* C 入右弧 */
        else if (s_point == 3) set_straight_side(YAW_BD, 5, 11); /* B→直线-146;到 D 只认 5~11 路入弧 */
        else if (s_point == 4) set_arc();            /* D 入左弧 */
        else                   set_stop();           /* A 停 */
        break;
    case 4:                                     /* 题3 路径 ×4 圈 */
        if      (s_point == 2) set_arc();
        else if (s_point == 3) set_straight_side(YAW_BD, 5, 11); /* 到 D 只认 5~11 路入弧 */
        else if (s_point == 4) set_arc();
        else {                                       /* p5=到 A 完成一圈 */
            s_lap++;
            if (s_lap >= 4u) { set_stop(); }
            else { s_point = 1; set_straight_side(YAW_AC, 0, 6); } /* 到 C 只认 0~6 路入弧 */
        }
        break;
    default:
        set_stop();
        break;
    }
}

/* ---- 跨越检测：按当前段类型看鱼眼"找到线/丢线"，去抖后触发过点 ---- */
static uint8_t detect_cross(void)
{
    if (s_cross_lock) { s_cross_lock--; return 0u; }   /* ★过点锁定期:不检测,防识别两次 */

    uint8_t ch[FISHEYE_CH_NUM];
    if (!fisheye_get_channels(ch) || !fisheye_is_online()) { s_cross_cnt = 0; return 0u; }
    uint8_t any = 0;                                    /* 全阵列有无压线 */
    for (uint8_t i = 0; i < FISHEYE_CH_NUM; i++) if (ch[i] == FISHEYE_LINE_ON) { any = 1; break; }

    if (s_leg == LEG_STRAIGHT) {
        if (!s_armed) { if (!any) s_armed = 1; s_cross_cnt = 0; return 0u; }  /* 先离开起点弧(全清才武装) */
        /* ★只认指定侧 [s_entry_lo,s_entry_hi] 压线才算到达弧口:斜进弧时先亮的另一侧不理会,
         * 等线扫到这一侧(车已骑到弧上)才触发 → 上层入弧先刹停,停稳再循迹。*/
        uint8_t hit = 0;
        for (uint8_t i = s_entry_lo; i <= s_entry_hi; i++) if (ch[i] == FISHEYE_LINE_ON) { hit = 1; break; }
        if (hit) { if (++s_cross_cnt >= CROSS_ENTER_TICKS) return 1u; } else s_cross_cnt = 0;
    } else if (s_leg == LEG_ARC) {
        if (!any) { if (++s_cross_cnt >= CROSS_EXIT_TICKS) return 1u; } else s_cross_cnt = 0;  /* 全丢线=出弧 */
    }
    return 0u;
}

static void mission_start(void)
{
    yaw_reset();                                /* 当前朝向记为 0°（车须摆正朝 B）*/
    pid_reset(&s_angle); pid_reset(&s_spd_l); pid_reset(&s_spd_r); pid_reset(&s_line);
    s_point = 0; s_lap = 0; s_last_e = 0.0f; s_signal = 0; s_cross_cnt = 0; s_cross_lock = 0; s_corner_cnt = 0;
    if      (s_sel == 5u)                { s_leg = LEG_SQ_FOLLOW; pid_reset(&s_line); }    /* Q5:方框循迹,直接循边 */
    else if (s_sel == 3u || s_sel == 4u) { s_point = 1; set_straight_side(YAW_AC, 0, 6); } /* 首段 A→C(p1):到 C 只认 0~6 路入弧 */
    else                                 {              set_straight(YAW_AB); }            /* 题1/2 首段 A→B */
    s_run = 1;
    my_printf(UART_0_INST, "Q%d START\r\n", s_sel);
}

void mission_task(void)
{
    static uint8_t st2 = 1, cn2 = 0, st3 = 1, cn3 = 0, st4 = 1, cn4 = 0;

    if (key_fell(KEY_STOP_PORT, KEY_STOP_PIN, &st4, &cn4)) {      /* KEY4 停止 */
        if (s_run) { set_stop(); my_printf(UART_0_INST, "STOP\r\n"); }
    }

    if (!s_run) {                                                /* 停车态：选题 / 启动 */
        if (key_fell(KEY_SEL_PORT, KEY_SEL_PIN, &st2, &cn2)) {
            s_sel = (uint8_t)(s_sel % 5u + 1u);   /* 1→2→3→4→5→1（含 Q5 方框）*/
            my_printf(UART_0_INST, "SEL Q%d\r\n", s_sel);
        }
        if (key_fell(KEY_GO_PORT, KEY_GO_PIN, &st3, &cn3)) mission_start();
        motor_coast();
        signal_update();
        return;
    }

    switch (s_leg) {                                             /* 运行态：跑当前段 + 过点推进 */
    case LEG_STRAIGHT: run_straight(); if (detect_cross()) advance(); break;
    case LEG_ARC:      run_arc();      if (detect_cross()) advance(); break;
    case LEG_SQ_FOLLOW:                                          /* Q5 循边 + 直角弯计数 */
        run_sq_follow();
        if (q5_corner_hit()) {
            s_corner_cnt++;
            s_lap   = (uint8_t)(s_corner_cnt / 4u);
            s_point = (uint8_t)s_corner_cnt;                    /* OLED: P=角数 L=圈数 */
            signal_fire();
            s_cross_lock = CROSS_LOCK_TICKS;                    /* 锁一下防同一角重复计 */
            my_printf(UART_0_INST, "CORNER %d LAP %d\r\n", s_corner_cnt, s_corner_cnt / 4u);
            if (s_corner_cnt >= 4u * Q5_LAPS) { set_stop(); }   /* 走够圈数停 */
            else {                                              /* 全白→先刹停→匀速转到见线→转正刹→循下一边 */
                s_target_yaw   = wrap180(get_yaw() + CORNER_TURN_DEG);
                s_piv_prev_err = wrap180(s_target_yaw - get_yaw());
                s_arc_brake    = ARC_BRAKE_TICKS;               /* 转前先刹停 100ms 再转 */
                s_turn_done    = 0;                             /* 清转正标志:本次刹是"转前刹",不是"转正刹" */
                s_seek_cnt     = 0;
                s_leg = LEG_SQ_TURN;
            }
        }
        break;
    case LEG_SQ_TURN:  run_sq_turn(); break;                     /* Q5 直角原地转 */
    default:           set_stop();     break;
    }
    signal_update();

#if MISSION_TUNE_PRINT
    if (s_leg == LEG_STRAIGHT) {                                 /* VOFA+ FireWater:目标,实测(0.1°) */
        my_printf(UART_0_INST, "%d,%d\n", (int)(s_target_yaw * 10.0f), (int)(get_yaw() * 10.0f));
    }
#endif
}

/* ---- 对外 getter（OLED/调试）---- */
uint8_t mission_get_sel(void)     { return s_sel; }
uint8_t mission_is_running(void)  { return s_run; }
uint8_t mission_get_point(void)   { return s_point; }
uint8_t mission_get_lap(void)     { return s_lap; }
float   mission_get_target_yaw(void) { return s_target_yaw; }
