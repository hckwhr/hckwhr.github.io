// Author: 红尘客
/**
 * task.c —— 系统初始化与任务注册（MultiTimer 调度）
 *
 * MultiTimer 说明：`multiTimerStart(&t, period, cb, NULL)` 注册后**自动周期重装**
 * （见 MultiTimer.c：period>0 时回调返回后会推进 deadline 并重新入表），
 * 回调签名固定为 `void (MultiTimer*, void*)`。
 * 本工程的任务函数写成 `void f(void)`（不绑定具体调度器），故在此用一层薄包装转接。
 *
 * ★ 注册顺序要求：Encoder_Task 必须排在 Control_Task **之前**，
 *   控制环要用本拍刚采到的速度反馈。
 */
#include "task.h"

uint64_t bsp_get_systick(void)
{
    return (uint64_t)uwTick;
}

/* ---- MultiTimer 实例（每个周期任务一个） ---- */
static MultiTimer mt_usart, mt_oled, mt_key, mt_aht;
static MultiTimer mt_encoder, mt_control, mt_fisheye, mt_bno, mt_disp, mt_comm;

/* ---- void(void) → MultiTimer 回调 的适配包装 ---- */

/* ★Encoder_Task + Control_Loop（控制律）已搬到 **TIM2 1ms 硬件中断**（ctrl_tick.c），
 *   不再由本调度器驱动 —— 协作式调度保证不了 5ms 节拍，详见 ctrl_tick.h。
 *   这里注册的 Control_Task 只剩按键/日志/停车兜底，可以被推迟。*/
/* ★摆杆板：这一路从循迹车的 Control_Task 换成 Bar_Task（日志/状态上报）。
 * 闭环本体 Bar_Loop() 在 TIM2 ISR 里，不在这。*/
static void mt_control_cb(MultiTimer *t, void *u)
{
    (void)t; (void)u;
    BarC_Task();       /* 闭环日志/状态上报 */
    Mission_Task();    /* 赛题状态机推进（控制律本身在 TIM2 ISR）*/
}
/* 循迹车专用回调，摆杆板不注册（对应模块已停用）。留着但注释掉，
 * 避免 "declared but never referenced" 警告；日后复用直接解开。*/
/* static void mt_fisheye_cb(MultiTimer *t, void *u) { (void)t; (void)u; Fisheye_Update();} */
/* static void mt_bno_cb    (MultiTimer *t, void *u) { (void)t; (void)u; BNO_Task();      } */
static void mt_disp_cb   (MultiTimer *t, void *u) { (void)t; (void)u; Display_Task();  }
/* static void mt_comm_cb   (MultiTimer *t, void *u) { (void)t; (void)u; Comm_Task();     } */

void task_init(void)
{
    multiTimerInstall(bsp_get_systick);

    /* ===== 1. 基础外设 ===== */
    my_printf("\r\n==== Micu v2 STM32F407 RaceTemplate (Fisheye + BNO085) ====\r\n");
    my_printf("[SYS] SYSCLK=%lu Hz\r\n", (unsigned long)HAL_RCC_GetSysClockFreq());

    /* ★★ 必须在任何 I2C2 通信（OLED / 鱼眼）之前做一次总线死锁恢复。
     * 鱼眼上电即持续刷新数据，MCU 若在"读到一半"时复位，从机会一直拉低 SDA，
     * 导致 I2C2 永久 BUSY —— 同总线的 OLED 也会跟着瘫（表现为卡在初始化进不去）。
     * 详见 i2c.h 的 I2C2_BusRecover()。*/
    my_printf("[I2C2] bus recover: %s\r\n",
              I2C2_BusRecover() ? "OK (bus idle)" : "FAIL (SDA still low, check hw)");

    test_spi_flash();
    Uart_Init();
    Key_Init();
    /* ★已停用 AHT20（温湿度）：其驱动读一次要 HAL_Delay(85) 纯阻塞，
     * 任务每 200ms 跑一次 = 每 200ms 全系统停摆 85ms（协作式调度下所有任务一起停），
     * 控制环连续 17 拍不执行 → **电机转一下卡一下**。循迹车用不到它。
     * 要恢复：解开下面两行，并把 driver_aht20 改成非阻塞状态机（触发→隔85ms再读）。*/
    /* bsp_aht20_init(); */
    /* ★已停用步进电机初始化 —— 它会往**鱼眼的串口**发数据。
     * step_motor_app.c 里 `Emm_Create(&y_motor, &huart4, ...)` 把 Y 轴步进绑在 UART4 上，
     * 紧接着的 Emm_SetEnableControl() 会立刻通过 UART4 发一帧使能命令。
     * 而 UART4（控制板 STEP1 口）现在插的是**鱼眼循迹模块**：
     *   → 上电瞬间会朝鱼眼吐一串 Emm 协议字节，毫无意义，还可能干扰它。
     * 本车是循迹车，不用步进电机。真要用步进：先解决 UART4 归属冲突
     * （鱼眼改插别的口，或 Y 轴改用别的串口），再打开这一行。*/
    /* Step_Motor_Init(); */

    /* ⚠ 原模板此处还有 Gray_Init()：那是「感为 8 路灰度」走 I2C2 的驱动。
     *   本车的 AF 槽位已插**鱼眼循迹**，同一个槽位不能同时插两个模块 →
     *   不再初始化灰度，避免对不存在的器件做 I2C 探测而阻塞。
     *   若要换回灰度：注释掉下面的 Fisheye_Init()，恢复 Gray_Init() 与 mt_gray 任务。*/

    /* ===== 2. 摆杆控制链 =====
     * ★本板是**摆杆控制板**，不是循迹车。循迹车那套（编码电机 / 编码器 / 鱼眼 /
     *   速度环循线环）全部停用 —— 不初始化就等于禁用，代码保留以便日后复用。
     *   停用理由逐条：
     *     Motor_Init   本板不接编码电机，初始化会白占 TIM1 四路 PWM
     *     Encoder_Init 无编码器，TIM3/TIM4 空转
     *     Fisheye_Init AF 口没插循迹条，对不存在的器件做探测会拖慢启动
     *     BNO_Init     内含硬件复位 + 约 1s 阻塞等待，本板用不到姿态
     *     Control_Init 速度环/循线环是给两轮差速车的，本板没有轮子
     */
    /* Motor_Init();   Encoder_Init();   Fisheye_Init();   BNO_Init();   Control_Init(); */

    BallCam_Init();      /* ★MaixCAM2 钢珠位置接收：USART6(CAM口) RX 中断 + 帧状态机 */
    /* ★摆杆串级闭环：位置环→球速环→管角速度→Emm_V5 速度模式。
     * 内部会 Step_Init（建链/使能/清零）并明确发一次 0 速度停住。
     * 旧的位置式 PD（bar_app.c）保留未删，但不再初始化 —— 两者都会往
     * UART4 发指令，同时开会互相打架。*/
    BarC_Init();

    /* Comm_Init();      双车 Zigbee（UART5）。将来循迹板要把 a_cmd 发过来做前馈时再开，
     *                   现在没插模块，初始化会朝空串口发数据。*/
    /* ★步进行程标定工具：必须在 Bar_Init() 之后（它内部已 Step_Init 建好链）。
     * 上电即可用按键点动找摆杆两端极限，OLED 显示当前脉冲数。*/
    StepCalib_Init();

    /* 赛题任务状态机：KEY1 reset / KEY2 select / KEY3 start / KEY4 stop。
     * 必须在 BarC_Init 与 StepCalib_Init 之后 —— 它要调这两者的接口。*/
    Mission_Init();

    Display_Init();      /* OLED（放最后：内部含 OLED_Init + 开机页） */

    /* ★★控制环硬节拍：必须放在 BallCam/Bar 初始化之后 —— 一开中断就会每 5ms
     * 调 Bar_Loop()，它要读 BallCam 的数据、往 Emm 发指令，被调对象必须已就绪。*/
    CtrlTick_Init();

    /* ===== 3. 注册周期任务 ===== */
    multiTimerStart(&mt_usart,   UART_TASK_TIME,    Uart_Task,     NULL);
    multiTimerStart(&mt_key,     KEY_TASK_TIME,     Key_Task,      NULL);
    /* multiTimerStart(&mt_aht, AHT20_TASK_TIME, aht20_task, NULL); */
    (void)mt_aht;

    /* 循迹车的周期任务全部不注册（对应上面停用的模块） */
    (void)mt_fisheye; (void)mt_encoder; (void)mt_bno; (void)mt_comm;

    multiTimerStart(&mt_control, CONTROL_TASK_TIME, mt_control_cb, NULL);  /* 20ms 摆杆日志（闭环在 TIM2 ISR）*/
    multiTimerStart(&mt_disp,    DISP_TASK_TIME,    mt_disp_cb,    NULL);  /* 20ms 扫按键 + 刷屏 */

    /* ⚠ 模板原有的 mt_oled(Oled_Task 显示 uwTick) 已由 Display_Task 取代，不再注册
     *   （两者都写同一块屏，同时开会互相覆盖）。*/
    (void)mt_oled;

    my_printf("=== System Init Done ===\r\n");
    my_printf("KEY1=reset(->HOME)  KEY2=select problem  KEY3=start  KEY4=stop\r\n");
    my_printf("problem 0 = calib: KEY1 x1=set HOME x2=go HOME |");
    my_printf(" KEY3 x1=jog+ x2=step size | KEY4=jog-\r\n");

    /* ⚠ 原模板此处有 `Step_Motor_Set_Speed(10000, 10000);` —— 一上电就让两台步进电机全速转。
     *   本车是循迹车不用步进，且上电即动是安全隐患 → 已移除。需要步进时自行调用。*/
}

void task_run(void)
{
    multiTimerYield();
}
