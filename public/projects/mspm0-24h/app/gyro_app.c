// Author: 红尘客
/**
 * gyro_app.c —— 六轴模块集成层实现（★连续 yaw 版，对齐参考工程 24_h_ok_bno08x）
 * 模块给的是 -180~180 绝对航向；对外 get_yaw() 做「相对起点 + 连续累加(过界不跳)」，
 * 与参考 BNO080 的 get_yaw() 同款：航向可超 ±180、累计圈数，角度环误差干净单调(不必处理 ±180 接缝)。
 */
#include "app/gyro_app.h"

static float   s_yaw_cont = 0.0f;   /* 连续化(累计圈)的绝对航向 */
static float   s_zero     = 0.0f;   /* 连续化零点(yaw_reset 时的连续航向) */
static float   s_last_raw = 0.0f;   /* 上帧原始 yaw，判过界 */
static int     s_rev      = 0;      /* 累计圈数 */
static float   s_roll = 0.0f, s_pitch = 0.0f;
static uint8_t s_first = 0;
static uint8_t s_ready = 0;

/* 原始 ±180 → 连续：过 +180/−180 边界时累计圈数(阈值 300，同参考 WRAP_AROUND_THRESHOLD)。*/
static void update_cont(float raw)
{
    if (!s_first) { s_first = 1; s_last_raw = raw; s_rev = 0; s_yaw_cont = raw; s_zero = raw; return; }
    float d = raw - s_last_raw;
    if      (d >  300.0f) s_rev--;   /* +179→-179 的反向跳:实际在往负(顺时针)走 */
    else if (d < -300.0f) s_rev++;   /* -179→+179 的反向跳:实际在往正(逆时针)走 */
    s_last_raw = raw;
    s_yaw_cont = raw + (float)s_rev * 360.0f;
}

/* float 角度 → "±d.dd"(整数拆分,不用 %f)。*/
static void fmt2(char *buf, float v)
{
    int  neg = (v < 0.0f);
    if (neg) v = -v;
    long c = (long)(v * 100.0f + 0.5f);
    snprintf(buf, 12, "%s%ld.%02ld", neg ? "-" : "", c / 100, c % 100);
}

void gyro_init(void)
{
    float r, p, y;
    s_ready = (sixaxis_read_angle(&r, &p, &y) == 0);   /* 探 0x48 在线 */
    my_printf(UART_0_INST, "SixAxis @0x48 %s\r\n",
              s_ready ? "OK" : "NO-ACK (查接线/供电/地址)");
    if (s_ready) {
        char rb[12], pb[12], yb[12];
        fmt2(rb, r); fmt2(pb, p); fmt2(yb, y);
        my_printf(UART_0_INST, "  first R=%s P=%s Y=%s\r\n", rb, pb, yb);
    }
}

void gyro_task(void)
{
    static uint8_t primed = 0;                         /* 0=还没发过请求(首拍只发不读) */
    float r, p, y;

    if (!primed) {                                     /* 首拍:只请求,下拍才读(隔一个周期=数据就绪) */
        if (sixaxis_request_angle() == 0) primed = 1;
        return;
    }
    /* 读上拍请求好的角度(此刻早就绪,无 DL_Delay),随即请求下一拍 → 全程不阻塞主控 */
    if (sixaxis_fetch_angle(&r, &p, &y) != 0) { s_ready = 0; primed = 0; return; }  /* 读失败:重新握手 */
    s_ready = 1;
    s_roll  = r;
    s_pitch = p;
    update_cont(y);                                    /* 推进连续化 */
    sixaxis_request_angle();                           /* 为下一拍发请求(不等,下拍读) */
}

/* 相对连续航向 wrap 到 [-180,180) 输出：内部仍连续累加(防原始读跳变),对外只给 ±180。*/
static float wrap180(float a) { while (a >= 180.0f) a -= 360.0f; while (a < -180.0f) a += 360.0f; return a; }
float   get_yaw(void)      { return wrap180(s_yaw_cont - s_zero); }  /* 相对起点、[-180,180) */
float   get_roll(void)     { return s_roll;  }
float   get_pitch(void)    { return s_pitch; }
uint8_t gyro_is_ready(void){ return s_ready; }

/* 软件把当前朝向记为 0°：当前连续航向定为零点(保持累计圈,get_yaw 是相对差值,不受影响)。*/
void yaw_reset(void)
{
    s_zero  = s_yaw_cont;
    s_first = 1;
}
