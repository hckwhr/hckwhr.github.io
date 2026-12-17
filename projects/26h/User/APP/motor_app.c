// Author: 红尘客
/**
 * motor_app.c —— 编码电机应用层实现
 * 硬件配对与驱动特性见 motor_app.h 头注释。
 */
#include "motor_app.h"

static Motor_t s_motor_l;    /* 左轮：A 组 DRV8871 U36，TIM1_CH1/CH2，接插件 U39 */
static Motor_t s_motor_r;    /* 右轮：B 组 DRV8871 U37，TIM1_CH3/CH4，接插件 U38 */

void Motor_Init(void)
{
    /* 左轮 = A 组：TIM1_CH1(PE9) / TIM1_CH2(PE11)
     * 注：原理图把 PE9 标 AIN2、PE11 标 AIN1，此处按驱动形参顺序传 (ain1=PE9, ain2=PE11)。
     *     DRV8871 两个输入是对称的，谁当 IN1/IN2 只影响转向，而转向由 reverse 标定修正，
     *     故与同平台实测工程保持完全一致的传参即可复用其 reverse 值。*/
    Motor_Create(&s_motor_l, &htim1,
                 TIM_CHANNEL_1, TIM_CHANNEL_2,
                 GPIOE, GPIO_PIN_9,  GPIO_AF1_TIM1,
                 GPIOE, GPIO_PIN_11, GPIO_AF1_TIM1,
                 MOTOR_L_REVERSE);

    /* 右轮 = B 组：TIM1_CH3(PE13) / TIM1_CH4(PE14) */
    Motor_Create(&s_motor_r, &htim1,
                 TIM_CHANNEL_3, TIM_CHANNEL_4,
                 GPIOE, GPIO_PIN_13, GPIO_AF1_TIM1,
                 GPIOE, GPIO_PIN_14, GPIO_AF1_TIM1,
                 MOTOR_R_REVERSE);

    /* 默认快衰减（Motor_Create 内部已设，这里显式声明意图） */
    Motor_SetDecayBoth(MOTOR_DECAY_FAST);

    Motor_StopAll();      /* 安全默认：上电制动，不会一上电就冲 */

    my_printf("[MOT] L=TIM1_CH1/CH2(PE9/PE11,U39) R=TIM1_CH3/CH4(PE13/PE14,U38) "
              "rev L=%d R=%d decay=FAST\r\n", MOTOR_L_REVERSE, MOTOR_R_REVERSE);
}

/* ★★为什么这几个 API 要关中断
 * ------------------------------------------------------------------
 * 控制律跑在 TIM2 中断里（ctrl_tick.c），而主循环（按键、停车兜底、Mission_ReInit）
 * 也会调 Motor_*。DRV8871 驱动为了实现快衰减，会按当前状态在 **PWM 复用 ↔ GPIO 输出**
 * 之间切引脚模式（motor_driver.c 的 Set_Pin_Mode → HAL_GPIO_Init），那是对
 * GPIOE->MODER / OSPEEDR / PUPDR / AFR 的 **read-modify-write**，还带一份
 * current_mode 状态缓存。并发场景：
 *      主循环 Motor_StopAll  → 读 MODER
 *      ↑被 TIM2 中断打断     → Motor_SetBoth 改 MODER 并写回
 *      回到主循环            → 用**旧值**运算后写回 → 中断那次的 AF 配置被抹掉
 * 后果是某个 PWM 引脚退化成普通 GPIO：电机某个转向突然失效或抽搐。
 * 关中断几十个时钟周期即可根除，对 5ms 节拍完全无影响。
 *
 * 用 PRIMASK 存取而非直接 __enable_irq()：本函数也可能被 ISR 调用，
 * 粗暴开中断会在中断上下文里打开嵌套，破坏原本的屏蔽状态。
 */
static void motor_set_l_unsafe(float speed)
{
    if (speed >  MOTOR_CMD_LIMIT) { speed =  MOTOR_CMD_LIMIT; }
    if (speed < -MOTOR_CMD_LIMIT) { speed = -MOTOR_CMD_LIMIT; }
    Motor_SetSpeed(&s_motor_l, speed);
}

static void motor_set_r_unsafe(float speed)
{
    if (speed >  MOTOR_CMD_LIMIT) { speed =  MOTOR_CMD_LIMIT; }
    if (speed < -MOTOR_CMD_LIMIT) { speed = -MOTOR_CMD_LIMIT; }
    Motor_SetSpeed(&s_motor_r, speed);
}

void Motor_SetL(float speed)
{
    uint32_t pm = __get_PRIMASK();
    __disable_irq();
    motor_set_l_unsafe(speed);
    __set_PRIMASK(pm);
}

void Motor_SetR(float speed)
{
    uint32_t pm = __get_PRIMASK();
    __disable_irq();
    motor_set_r_unsafe(speed);
    __set_PRIMASK(pm);
}

void Motor_SetBoth(float left, float right)
{
    /* 一个临界区覆盖两轮：顺带保证左右轮在同一拍内原子地一起更新 */
    uint32_t pm = __get_PRIMASK();
    __disable_irq();
    motor_set_l_unsafe(left);
    motor_set_r_unsafe(right);
    __set_PRIMASK(pm);
}

void Motor_StopAll(void)
{
    uint32_t pm = __get_PRIMASK();
    __disable_irq();
    Motor_Stop(&s_motor_l);
    Motor_Stop(&s_motor_r);
    __set_PRIMASK(pm);
}

void Motor_SetDecayBoth(MotorDecayMode_t mode)
{
    Motor_SetDecayMode(&s_motor_l, mode);
    Motor_SetDecayMode(&s_motor_r, mode);
}

float Motor_GetSpeedCmdL(void) { return s_motor_l.speed; }
float Motor_GetSpeedCmdR(void) { return s_motor_r.speed; }
