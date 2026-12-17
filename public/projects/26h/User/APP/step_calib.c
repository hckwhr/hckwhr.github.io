// Author: 红尘客
/**
 * step_calib.c —— 步进行程标定实现
 * 按键分配、用法、安全注意见 step_calib.h
 */
#include "step_calib.h"
#include "step_ctrl.h"
#include "key_driver.h"          /* USER_BUTTON_0..3 */

/* 步进量档位：粗调找范围用 200/50，精调逼极限用 10/1。
 * 1 脉冲 = 电机最小分辨率：16 细分下 1.8°/16 = **0.1125°** 电机角，
 * 折到摆杆约 0.1125/7 ≈ 0.016°（传动比 BAR_GEAR）。
 * 找机械极限时用小档逐格逼近，不会一脚踩过头把连杆顶死。
 *
 * ⚠ 原来最大档是 800 —— 机械全行程按图纸只有约 971 脉冲，一下 800 等于
 *   从一端直接冲到另一端，"先粗调"在这个行程下不成立。最大档收到 200
 *   （全行程约 5 步），并补一个 20 档给中等逼近。*/
static const int32_t k_steps[] = { 1, 10, 20, 50, 200 };
#define STEP_TABLE_N   (sizeof(k_steps) / sizeof(k_steps[0]))

static int32_t  s_pulse   = 0;      /* 当前绝对脉冲（与驱动器零位对齐） */
static uint8_t  s_step_ix = 3;      /* 默认从 800 起（先粗调） */
static uint32_t s_send_n  = 0;      /* 累计下发次数，用来确认按键真的生效了 */

/* ⚠ 原来这里有个 s_home 变量，可以被 KEY1 运行时覆盖。已删：
 *   坐标原点改成**机械最低点**之后 HOME 就是一个可重复的固定偏移，
 *   不需要每次开机重新记 —— 直接用 STEP_HOME_PULSE 宏。
 *   （而且"记 HOME"没法挂在点动键的双击上：点动时连按太频繁，必然误触发。）*/

/* ===================== 小工具 ===================== */

/**
 * long → "±ddd"。
 * 不用 snprintf 的 %+ld：ARMCC microlib 对格式化的支持有限，
 * 而且这里只要固定形态，手写更小更确定。
 */
static int put_signed(char *buf, int pos, int n, long v)
{
    int  d = 0, i;
    char tmp[12];

    if (pos >= n - 1) { return pos; }
    buf[pos++] = (v < 0) ? '-' : '+';
    if (v < 0) { v = -v; }

    if (v == 0) { tmp[d++] = '0'; }
    while (v > 0 && d < (int)sizeof(tmp)) { tmp[d++] = (char)('0' + (v % 10)); v /= 10; }
    for (i = d - 1; i >= 0 && pos < n - 1; i--) { buf[pos++] = tmp[i]; }
    return pos;
}

/** long → "ddd"（无符号前缀） */
static int put_uint(char *buf, int pos, int n, long v)
{
    int  d = 0, i;
    char tmp[12];

    if (v < 0) { v = 0; }
    if (v == 0) { tmp[d++] = '0'; }
    while (v > 0 && d < (int)sizeof(tmp)) { tmp[d++] = (char)('0' + (v % 10)); v /= 10; }
    for (i = d - 1; i >= 0 && pos < n - 1; i--) { buf[pos++] = tmp[i]; }
    return pos;
}

static int put_str(char *buf, int pos, int n, const char *s)
{
    while (*s != '\0' && pos < n - 1) { buf[pos++] = *s++; }
    return pos;
}

/* ⚠ 原来这里有个 pulse_to_deg10()（脉冲→摆杆角度）。已删：
 *   它依赖 STEP_GEAR_RATIO，而那个值现在还是占位的 1.0 —— 算出来的
 *   度数是假的，显示在 OLED 上只会误导。传动比实测出来后再加回。*/

/* ===================== 生命周期 ===================== */

void StepCalib_Init(void)
{
    s_pulse   = 0;
    /* ★默认 50。机械全行程约 971 脉冲 → 50 走全程约 19 步，够粗定位；
     * 逼近机械极限时按 KEY4 切到 20 / 10 / 1。
     * 不用 200 起步：那是 5 步走完全程，容易一脚踩过头把连杆顶死。*/
    s_step_ix = 3u;                     /* k_steps[3] = 50 */
    s_send_n  = 0;

    /* ★标定期放开 step_ctrl 的 ±240 脉冲限幅 —— 否则点不到 -50/600 的机械极限。
     * 本模块自己的 STEP_CALIB_LIMIT 负责防手抖。闭环启动前会由 Bar_SetEnable 开回来。*/
    Step_SetLimitEnable(0);

    my_printf("[CALIB] jog ready, step %ld (1/10/20/50/200), soft limit +-%d\r\n",
              (long)k_steps[s_step_ix], (int)STEP_CALIB_LIMIT);
    my_printf("[CALIB] KEY1 x1=set ZERO here  x2=goto HOME(%d)\r\n",
              (int)STEP_HOME_PULSE);
    my_printf("[CALIB] KEY2=jog UP  KEY3=jog DOWN  KEY4=step size (x3=loop on/off)\r\n");
    /* ⚠ printf 字符串字面量只能 ASCII，中文会被 ARMCC 判为
     *   invalid multibyte character sequence。注释里随便写。*/
    my_printf("[CALIB] >> TASK: jog to BOTH mech ends, read P on OLED, write down both\r\n");
    my_printf("[CALIB] >> if KEY2 goes DOWN instead of UP: set STEP_DIR_INVERT=1\r\n");
    my_printf("[CALIB] >> predict: full travel ~971 pulse, level offset ~461 from bottom\r\n");
}

/* ===================== 按键 ===================== */

void StepCalib_OnClick(uint16_t key_id, uint16_t click_cnt)
{
    int32_t st = k_steps[s_step_ix];

    /* ---- KEY4：切步进量（单击即切）/ 三击启停闭环 ----
     *
     * ★为什么把"启停闭环"从单击挪到三击：
     *   标定阶段 KEY4 就在 jog− (KEY3) 旁边，会被反复按。原来单击=启停闭环，
     *   点动时手一抖就把摆杆推进**速度模式** —— 而速度模式下电机不发 0 是
     *   不会自己停的，摆杆会一路转到撞死点。标定期间根本用不到闭环，
     *   把它挪到三击（连点三下）就基本不可能误触，又保留了入口。
     *   （mission_app.c 转发标定按键时刻意不传 KEY4 单击，就是同一个顾虑。）
     *
     * ★单击/双击都只切一格：ebtn 的 ONCLICK 在多击序列结束后只发一次，
     *   click_cnt 是累计值。写成 ">=3 才是闭环、否则切一格"，双击就是切一格，
     *   不会"按两下跳两格"，手感和单击一致。*/
    if (key_id == USER_BUTTON_3) {
        if (click_cnt >= 3u) {
            uint8_t on = BarC_IsEnabled() ? 0u : 1u;
            BarC_SetEnable(on);
            my_printf("[CALIB] closed-loop %s\r\n", on ? "ON" : "OFF");
            if (on) {
                /* 起控前提示：串级不需要真零位，但限位窗口以起控点为中心，
                 * 所以起控时摆杆应大致水平 */
                my_printf("[CALIB] >> beam should be near HORIZONTAL at start\r\n");
            }
        } else {
            s_step_ix = (uint8_t)((s_step_ix + 1u) % STEP_TABLE_N);
            my_printf("[CALIB] step size -> %ld\r\n", (long)k_steps[s_step_ix]);
        }
        return;
    }

    /* ---- 闭环运行时禁止点动 ----
     * 点动走位置模式(0xFD)、闭环走速度模式(0xF6)，同时发会互相打架：
     * 位置指令刚让电机去某个角度，速度指令又让它一直转。*/
    if (BarC_IsEnabled()) {
        my_printf("[CALIB] jog ignored: closed-loop is running (KEY4 to stop)\r\n");
        return;
    }

    switch (key_id) {
    case USER_BUTTON_0:                  /* KEY1：单击归零 / 双击去 HOME */
        if (click_cnt >= 2u) {
            StepCalib_GoHome();
        } else {
            /* 单击 = 把当前位置设为坐标原点。
             * ★用法：**在机械最低点按**。最低点是物理死点，每次都能顶到
             *   同一个地方 —— 以它为 0，水平位就是一个可重复的固定偏移
             *   （STEP_HOME_PULSE），不用每次开机靠肉眼找球静止的位置。
             *   这是"上电落点随机"这个麻烦的唯一根治办法：落点不可重复，
             *   机械死点可重复。*/
            my_printf("[CALIB] zero set here (was %ld)\r\n", (long)s_pulse);
            Step_ZeroHere();
            s_pulse  = 0;
            s_send_n = 0;
        }
        break;

    case USER_BUTTON_1:                  /* KEY2：抬升（脉冲 +） */
        /* ★"+脉冲 = 摆杆抬升"这件事**代码保证不了**，取决于电机转向与
         *   曲柄装配方向。上板按 KEY2 若摆杆反而下降 →
         *   改 step_ctrl.h 的 STEP_DIR_INVERT = 1。
         * ⚠ 不要在这里把 += 改成 -= 来"纠正方向"：那只纠正了点动，
         *   闭环走的是速度模式(0xF6)、另一条路径，方向依然是反的，
         *   最后会出现"点动是对的、闭环往反方向发散"这种极难查的现象。
         *   方向只在 STEP_DIR_INVERT 这一个地方定义（方案 §11.1）。*/
        s_pulse += st;
        if (s_pulse >  STEP_CALIB_LIMIT) { s_pulse =  STEP_CALIB_LIMIT; }
        Step_SetRawSteps(s_pulse);
        s_send_n++;
        my_printf("[CALIB] UP   pulse %ld (step %ld)\r\n", (long)s_pulse, (long)st);
        break;

    case USER_BUTTON_2:                  /* KEY3：下降（脉冲 −） */
        s_pulse -= st;
        if (s_pulse < -STEP_CALIB_LIMIT) { s_pulse = -STEP_CALIB_LIMIT; }
        Step_SetRawSteps(s_pulse);
        s_send_n++;
        my_printf("[CALIB] DOWN pulse %ld (step %ld)\r\n", (long)s_pulse, (long)st);
        break;

    /* KEY4 已在函数开头处理（单击启停闭环 / 双击切步进量），走不到这里 */

    default:
        break;
    }
}

/* ===================== OLED 文本 ===================== */

void StepCalib_GetLine0(char *buf, int n)
{
    int p = 0;
    /* "P+12800 S800" —— 脉冲数是标定的硬事实，放第一位 */
    p = put_str(buf, p, n, "P");
    p = put_signed(buf, p, n, (long)s_pulse);
    p = put_str(buf, p, n, " S");
    p = put_uint(buf, p, n, (long)k_steps[s_step_ix]);
    buf[p] = '\0';
}

void StepCalib_GetLine1(char *buf, int n)
{
    int p = 0;

    /* "H+461 n37" —— HOME 脉冲 + 下发次数。
     * ★原来这行显示换算角度，已换掉：STEP_GEAR_RATIO 还是占位的 1.0，
     *   算出来的度数没有任何意义，占着一行显示假数据。
     *   显示 HOME 才有用 —— 和行0 的 P 一对比就知道离水平位还差多少脉冲。
     * n 是下发次数：按了键但 n 不涨 = 按键事件没进来，别去怀疑电机。
     *
     * ⚠ 用 STEP_HOME_PULSE **宏**，不是变量：s_home 已随"坐标原点改成机械
     *   最低点"那次重构删除（见文件顶部注释），这里是那次漏改的最后一处
     *   引用 —— 它让全量编译报 `identifier "s_home" is undefined`，
     *   而增量编译不重编本文件所以一直没暴露。*/
    p = put_str(buf, p, n, "H");
    p = put_signed(buf, p, n, (long)STEP_HOME_PULSE);
    p = put_str(buf, p, n, " n");
    p = put_uint(buf, p, n, (long)s_send_n);
    buf[p] = '\0';
}

int32_t StepCalib_GetPulse(void) { return s_pulse; }
int32_t StepCalib_GetStep(void)  { return k_steps[s_step_ix]; }
int32_t StepCalib_GetHome(void)  { return STEP_HOME_PULSE; }

void StepCalib_GoHome(void)
{
    /* 绝对位置模式：直接发 HOME 的脉冲值就到位，不用一格格点回去。
     * ★前提：零点必须已经设在**机械最低点**（KEY1 单击）。
     *   若零点设错了地方，这一下会往错误方向冲 STEP_HOME_PULSE 那么多脉冲。
     * ★调用方若刚发过速度指令（如 BarC_SetEnable(0)），两帧会连发 ——
     *   这依赖 step_ctrl.c 的 HAL_UART_TxCpltCallback 把第二帧踢出去，
     *   没有它位置帧会永久卡在发送槽里。*/
    s_pulse = STEP_HOME_PULSE;
    Step_SetRawSteps(s_pulse);
    s_send_n++;
    my_printf("[CALIB] -> HOME %ld\r\n", (long)s_pulse);
}
