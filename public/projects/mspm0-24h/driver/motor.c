// Author: 郝晨凯
/**
 * motor.c —— DRV8871 双 PWM 编码电机驱动（占空比抽象采用逐飞 zf_driver_pwm 思路）
 *
 * 关键：TimerA/TimerG 的 setCaptureCompareValue/startCounter 均 #define 到通用
 *      DL_Timer_*(GPTIMER_Regs*, …)，且 TIMA1/TIMG7 都是 GPTIMER_Regs*，
 *      故左(TIMG7)/右(TIMA1)可共用一个 helper，无需区分定时器类型。
 *
 * ★占空比抽象（对齐逐飞 pwm_set_duty，见其 zf_driver_pwm.c）：对外 duty ∈ [-MOTOR_DUTY_MAX,
 *   +MOTOR_DUTY_MAX]（10000=100%），motor.c 内部读该定时器实际周期 LOAD，比较值 =
 *   LOAD × |duty| / MOTOR_DUTY_MAX（与硬件周期解耦）；干净 0%/100%：duty=0 → 比较值 0（输出低）；
 *   duty≥满量程 → 比较值 = LOAD+1（比较永不触发=全高，逐飞同款技巧）。
 */
#include "driver/motor.h"

/* 占空比限幅到 [-MAX, +MAX] */
static int16_t motor_clamp(int16_t duty)
{
    if (duty >  MOTOR_DUTY_MAX) return  MOTOR_DUTY_MAX;
    if (duty < -MOTOR_DUTY_MAX) return -MOTOR_DUTY_MAX;
    return duty;
}

/* 归一占空比(0..MOTOR_DUTY_MAX) → 该定时器的比较值（照逐飞：按 LOAD 换算 + 干净 0/100）。
 * LOAD = 定时器自动重装载值（周期）；直接读寄存器 COUNTERREGS.LOAD，与逐飞 pwm_set_duty 同源。 */
static uint32_t motor_duty_to_cc(GPTIMER_Regs *timx, uint32_t duty)
{
    uint32_t period = timx->COUNTERREGS.LOAD;               /* 定时器周期（syscfg timerCount）*/
    if (duty == 0u)              return 0u;                  /* 0%   → 比较值 0，输出低         */
    if (duty >= MOTOR_DUTY_MAX)  return period + 1u;         /* 100% → LOAD+1，比较不触发=全高   */
    return (uint32_t)((uint64_t)period * duty / MOTOR_DUTY_MAX);
}

/* 单个电机换向（严格照 DRV8871 真值表）：
 *   duty>=0 正转：C1(IN1)=PWM、C0(IN2)=0
 *   duty< 0 反转：C1(IN1)=0  、C0(IN2)=PWM */
static void motor_drive(GPTIMER_Regs *timx, uint32_t c0_idx, uint32_t c1_idx, int16_t duty)
{
    duty = motor_clamp(duty);
    if (duty >= 0) {
        DL_Timer_setCaptureCompareValue(timx, motor_duty_to_cc(timx, (uint32_t)duty),    c1_idx);  /* IN1 = PWM */
        DL_Timer_setCaptureCompareValue(timx, 0u,                                        c0_idx);  /* IN2 = 0   */
    } else {
        DL_Timer_setCaptureCompareValue(timx, 0u,                                        c1_idx);  /* IN1 = 0   */
        DL_Timer_setCaptureCompareValue(timx, motor_duty_to_cc(timx, (uint32_t)(-duty)), c0_idx);  /* IN2 = PWM */
    }
}

/* 方向校正：实测 +duty 时整车后退，故两轮都取反 → 约定 +duty = 整车前进。
 * 日后若换电机/改接线导致某轮方向不对，只改对应符号(±1)即可，别动 motor_drive。 */
#define MOTOR_L_DIR   (-1)   /* 左轮:实测需取反 */
#define MOTOR_R_DIR   (+1)   /* 右轮:实测正向即正确(与左轮相反,符合镜像安装) */

void motor_left(int16_t duty)
{
    motor_drive(PWM_MOTOR_L_INST, GPIO_PWM_MOTOR_L_C0_IDX, GPIO_PWM_MOTOR_L_C1_IDX,
                (int16_t)(MOTOR_L_DIR * duty));
}

void motor_right(int16_t duty)
{
    motor_drive(PWM_MOTOR_R_INST, GPIO_PWM_MOTOR_R_C0_IDX, GPIO_PWM_MOTOR_R_C1_IDX,
                (int16_t)(MOTOR_R_DIR * duty));
}

void motor_set(int16_t left, int16_t right)
{
    motor_left(left);
    motor_right(right);
}

/* 刹车：两通道都满占空比 → IN1=IN2=1（DRV8871 制动）。满量程比较值经 motor_duty_to_cc 取 LOAD+1。 */
void motor_brake(void)
{
    uint32_t cc_l = motor_duty_to_cc(PWM_MOTOR_L_INST, MOTOR_DUTY_MAX);
    uint32_t cc_r = motor_duty_to_cc(PWM_MOTOR_R_INST, MOTOR_DUTY_MAX);
    DL_Timer_setCaptureCompareValue(PWM_MOTOR_L_INST, cc_l, GPIO_PWM_MOTOR_L_C0_IDX);
    DL_Timer_setCaptureCompareValue(PWM_MOTOR_L_INST, cc_l, GPIO_PWM_MOTOR_L_C1_IDX);
    DL_Timer_setCaptureCompareValue(PWM_MOTOR_R_INST, cc_r, GPIO_PWM_MOTOR_R_C0_IDX);
    DL_Timer_setCaptureCompareValue(PWM_MOTOR_R_INST, cc_r, GPIO_PWM_MOTOR_R_C1_IDX);
}

/* 滑行：两通道都置 0 → IN1=IN2=0（DRV8871 高阻/自由滑行） */
void motor_coast(void)
{
    DL_Timer_setCaptureCompareValue(PWM_MOTOR_L_INST, 0u, GPIO_PWM_MOTOR_L_C0_IDX);
    DL_Timer_setCaptureCompareValue(PWM_MOTOR_L_INST, 0u, GPIO_PWM_MOTOR_L_C1_IDX);
    DL_Timer_setCaptureCompareValue(PWM_MOTOR_R_INST, 0u, GPIO_PWM_MOTOR_R_C0_IDX);
    DL_Timer_setCaptureCompareValue(PWM_MOTOR_R_INST, 0u, GPIO_PWM_MOTOR_R_C1_IDX);
}

void motor_init(void)
{
    /* SYSCFG 已 timerStartTimer=true 启动两路 PWM，这里保险再启一次并置滑行(安全默认) */
    DL_Timer_startCounter(PWM_MOTOR_L_INST);
    DL_Timer_startCounter(PWM_MOTOR_R_INST);
    motor_coast();
}
