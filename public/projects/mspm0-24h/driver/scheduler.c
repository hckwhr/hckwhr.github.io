#include "driver/scheduler.h"

volatile uint32_t uwTick = 0;
uint8_t task_num = 0;

typedef struct {
    void (*task_func)(void);
    uint32_t rate_ms;
    uint32_t last_run;
} task_t;

/* ============ 电机台架自检（默认关闭；验向时才开）============
 * 用法：把 MOTOR_BENCH_TEST 改成 1 → 重新编译烧录。
 * 现象：每 500ms 换一相，循环[左轮前进30% → 停 → 右轮前进30% → 停]，逐轮验转向。
 * ⚠ 开启前务必：① 已插米醋 M0 转接板 + 接 12V 电机电源；② 车架起来、车轮离地！
 * 若转向反了：交换该电机 syscfg 的 ccp0/ccp1 引脚，或在 motor_left/right 传负值。 */
#define MOTOR_BENCH_TEST  0

#if MOTOR_BENCH_TEST
static void motor_test_task(void)
{
    static uint8_t phase = 0;
    switch (phase++ & 0x03) {
        case 0: motor_set(3000, 0); break;   /* 左轮前进 30%（归一标度 10000）*/
        case 1: motor_coast();      break;   /* 停          */
        case 2: motor_set(0, 3000); break;   /* 右轮前进 30% */
        default: motor_coast();   break;   /* 停          */
    }
}
#endif

/* ========================== 任务注册表 ==========================
 * 新增任务 = 在此加一行 {任务函数, 周期ms, 0}，并在对应 app 里实现该函数。
 * 任务函数须为 void f(void)，且其声明经 bsp/bsp_system.h 可见。
 * ================================================================ */
task_t scheduler_task[] = {
    {led_task,            500, 0},   /* LED1 心跳，证明框架跑通                    */
    /* {uart_task,        10, 0}, */ /* 回显暂关：诊断期避免 RX 噪声被回发污染输出 */
    {encoder_speed_update,  5, 0},   /* 定速采样(唯一read_clear)：脉冲→cm/s。5ms 对齐八字小车 ENCODER_TASK_TIME */
    {mission_task,          5, 0},   /* H题任务状态机 + 角度环/循弧控制：5ms;须紧跟编码器采样 */
    {gyro_task,             5, 0},   /* 六轴模块：读 0x48 角度 → yaw/roll/pitch。★5ms:对齐参考 BNO080 采样,角度环反馈最新鲜(减滞后画龙) */
    {display_task,        200, 0},   /* 显示：鱼眼12路 + cm/s速度 + yaw → OLED + 串口 */
    /* {keytest_task,     20, 0}, */ /* 按键电机验证已完成使命,让位给 control_task(共用 KEY2/KEY4);需手测电机再启用 */
#if ENCODER_PRINT_TEST
    {encoder_task, 200, 0},     /* 编码器速度打印（默认关，由 display_task 接管）*/
#endif
#if FISHEYE_PRINT_TEST
    {fisheye_task, 200, 0},     /* 鱼眼12路打印（默认关，由 display_task 接管）*/
#endif
#if MOTOR_BENCH_TEST
    {motor_test_task, 500, 0},  /* 电机台架自检：500ms 换一相（默认关）*/
#endif
};

void scheduler_init(void)
{
    task_num = sizeof(scheduler_task) / sizeof(task_t);
}

void scheduler_run(void)
{
    for (uint8_t i = 0; i < task_num; i++) {
        uint32_t now_time = uwTick;
        if (now_time >= scheduler_task[i].rate_ms + scheduler_task[i].last_run) {
            scheduler_task[i].last_run = now_time;
            scheduler_task[i].task_func();
        }
    }
}

void SysTick_Handler(void)
{
    uwTick++;
}

void DL_Delay(uint32_t delayMs)
{
    uint32_t startTick = uwTick;

    while ((uwTick - startTick) < delayMs) {
    }
}
