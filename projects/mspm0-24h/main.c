// Author: 红尘客
/**
 * ==========================================================================
 *  米醋 · 天猛星 MSPM0G3507 通用工程模板 —— 主入口
 *  框架：SysConfig 生成初始化 + 静态调度器(driver/scheduler) + app 任务
 *  main 只做三件事：外设初始化 → 各 app 初始化 → 进调度大循环
 *  新增外设时：在此加 xxx_init()，在 driver/scheduler.c 的 task 数组注册任务。
 * ==========================================================================
 */
#include "bsp/bsp_system.h"

int main(void)
{
    /* 1. SysConfig 生成的一站式外设初始化（时钟/GPIO/UART/DMA/SysTick…） */
    SYSCFG_DL_init();

    /* 2. 各 app / driver 模块初始化 */
    usart_init();          /* UART0 控制台 + DMA 循环收 + RingBuffer */
    my_printf(UART_0_INST, "\r\n==== Micu MSPM0 24H (Angle-loop + Fisheye-arc) ====\r\n");  /* 上电横幅:看到它=固件已跑起来 */
    motor_init();          /* DRV8871 编码电机双 PWM，初始滑行(0)，安全默认 */
    encoder_init();        /* 双轮编码器：开 TXS0102 使能 + A 相中断，清零计数 */
    fisheye_init();        /* 鱼眼循迹：使能 UART1(AF口 PB6/PA9) RX 中断，逐字节收帧 */
    mission_init();        /* H题任务：初始化角度环+速度环+循弧环 PID，默认停(等 KEY3 起题) */

    /* 3. 调度器：统计任务数 */
    scheduler_init();

    /* 4. 打开全局中断（SysTick / UART RX 超时依赖它） */
    __enable_irq();

    /* 5. OLED + 六轴模块初始化（放在 __enable_irq 之后：都用 DL_Delay/I2C 依赖 SysTick）
     *    gyro_init 探测 0x48，串口打印 OK/NO-ACK + 首帧角度。*/
    display_init();
    gyro_init();

    /* 6. 主循环：按各任务 rate_ms 到点执行 */
    while (1) {
        scheduler_run();
    }
}
