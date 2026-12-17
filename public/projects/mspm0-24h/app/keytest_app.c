// Author: 红尘客
/**
 * keytest_app.c —— 按键电机验证实现
 * 每轮一个三态状态机:0=停 1=正转 2=反转;KEY 松→按 边沿触发切换(20ms 轮询即天然消抖)。
 * 用现成 motor_left/motor_right(±duty,符号=方向,0=滑行)驱动,验证 DRV8871 双 PWM 四种情形。
 */
#include "app/keytest_app.h"

#define TEST_DUTY   6000   /* 测试占空比 60%（motor 归一标度 MOTOR_DUTY_MAX=10000；30%起不来,100%能转,取60%保证起步。车轮务必离地）*/

/* 三态: 0=停 1=正转 2=反转; 按键循环 停→正→反→停(与所选映射一致) */
static uint8_t s_left  = 0;
static uint8_t s_right = 0;

static uint8_t key_down(GPIO_Regs *port, uint32_t pin)   /* 按下=低 → 返回 1 */
{
    return (DL_GPIO_readPins(port, pin) == 0) ? 1u : 0u;
}

static int16_t state_to_duty(uint8_t st)
{
    if (st == 1) return  TEST_DUTY;   /* 正转 = +duty */
    if (st == 2) return -TEST_DUTY;   /* 反转 = -duty */
    return 0;                          /* 停 = 滑行 */
}

static const char *st_name(uint8_t st)
{
    return (st == 1) ? "FWD" : (st == 2) ? "REV" : "STOP";
}

void keytest_task(void)
{
    static uint8_t p2 = 0, p3 = 0, p4 = 0;   /* 上一拍按下状态,用于松→按边沿检测 */

    uint8_t k2 = key_down(KEY2_PORT, KEY2_PIN);
    uint8_t k3 = key_down(KEY3_PORT, KEY3_PIN);
    uint8_t k4 = key_down(KEY4_PORT, KEY4_PIN);

    if (k2 && !p2) {                         /* KEY2 按下:左轮切换 */
        s_left = (s_left + 1) % 3;
        my_printf(UART_0_INST, "KEY2 -> LEFT  = %s\r\n", st_name(s_left));
    }
    if (k3 && !p3) {                         /* KEY3 按下:右轮切换 */
        s_right = (s_right + 1) % 3;
        my_printf(UART_0_INST, "KEY3 -> RIGHT = %s\r\n", st_name(s_right));
    }
    if (k4 && !p4) {                         /* KEY4 按下:全停 */
        s_left = 0; s_right = 0;
        my_printf(UART_0_INST, "KEY4 -> STOP ALL\r\n");
    }
    p2 = k2; p3 = k3; p4 = k4;

    motor_left (state_to_duty(s_left));      /* 应用到电机 */
    motor_right(state_to_duty(s_right));

    /* 诊断:每 ~1s 打印三个键的原始电平。松开应为 1(上拉高),按下对应位应变 0。
     * 若按下时某位不变 = 该脚没被拉低 → 硬件(按钮没接到该脚/转接板没插好/按错按钮)。 */
    static uint16_t dbg = 0;
    if (++dbg >= 50) {                       /* 50 × 20ms = 1s */
        dbg = 0;
        my_printf(UART_0_INST, "KEYlvl(1=松 0=按) K2=%d K3=%d K4=%d\r\n",
                  DL_GPIO_readPins(KEY2_PORT, KEY2_PIN) ? 1 : 0,
                  DL_GPIO_readPins(KEY3_PORT, KEY3_PIN) ? 1 : 0,
                  DL_GPIO_readPins(KEY4_PORT, KEY4_PIN) ? 1 : 0);
    }
}
