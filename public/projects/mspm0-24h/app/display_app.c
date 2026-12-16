// Author: 郝晨凯
/**
 * display_app.c —— OLED/串口显示（128x32, 8x16 字体 2 行）· H题任务版
 *   行0(y=0): Q<题号> RDY P<过点数> L<圈数>
 *   行1(y=2): Y<航向±d.dd°>  T<当前段目标航向>
 * 只在**停车态**刷新（跑题时 OLED 全刷走 I2C 阻塞 ~11ms 会抖控制环）——选题菜单正是停车态,照常可见。
 * 角度 2 位小数：float 本身全精度(≈0.0055°/LSB)，此处整数拆分格式化,不用 %f(无 FPU/nano-printf 不可靠)。
 */
#include "app/display_app.h"

void display_init(void)
{
    OLED_Init();   /* 每帧全刷，无静态前缀 */
}

/* float 角度 → "±d.dd"（整数拆分,不用 %f）。*/
static void fmt_deg(char *buf, int n, float v)
{
    int  neg = (v < 0.0f);
    if (neg) v = -v;
    long c = (long)(v * 100.0f + 0.5f);
    snprintf(buf, n, "%s%ld.%02ld", neg ? "-" : "", c / 100, c % 100);
}

/* 定宽 16 字符写一行（右补空格覆盖上帧残留）。*/
static void oled_line(uint8_t y, const char *s)
{
    char buf[17]; uint8_t i;
    for (i = 0; i < 16u && s[i]; i++) buf[i] = s[i];
    for (; i < 16u; i++) buf[i] = ' ';
    buf[16] = '\0';
    OLED_ShowStr(0, y, buf, 16);
}

void display_task(void)
{
    /* 跑题时整帧跳过：护 5ms 控制环。停车态(选题/待发/停后)正常刷新。*/
    if (mission_is_running()) return;

    char l0[24], l1[24], yb[16];

    /* 行0：题号 + 过点 + 圈数（选题时看这行切 Q1~Q4）*/
    snprintf(l0, sizeof l0, "Q%d RDY P%d L%d",
             mission_get_sel(), mission_get_point(), mission_get_lap());
    oled_line(0, l0);

    /* 行1：航向(2 位小数) + 当前段目标航向（起题前应≈0°）*/
    if (gyro_is_ready()) {
        fmt_deg(yb, sizeof yb, get_yaw());
        snprintf(l1, sizeof l1, "Y%s T%d", yb, (int)mission_get_target_yaw());
        oled_line(2, l1);
    } else {
        oled_line(2, "Y NC");
    }

    /* 串口(115200)：题/点/圈 + 航向 + 六轴状态 + 两轮 cm/s。*/
    fmt_deg(yb, sizeof yb, get_yaw());
    my_printf(UART_0_INST, "Q%d P%d L%d  Y=%s Gyro=%s  L=%d R=%d\r\n",
              mission_get_sel(), mission_get_point(), mission_get_lap(),
              yb, gyro_is_ready() ? "OK" : "NC",
              (int)encoder_get_speed_left_cms(), (int)encoder_get_speed_right_cms());
}
