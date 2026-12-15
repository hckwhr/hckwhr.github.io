// Author: 郝晨凯
/**
 * ctrl_tick.c —— 控制环硬件节拍（TIM2 1ms 中断）实现
 * 设计理由（为什么必须走中断、为什么优先级是 0,0）见 ctrl_tick.h。
 */
#include "ctrl_tick.h"

static TIM_HandleTypeDef s_htim_ctrl;
static volatile uint32_t s_tick_cnt = 0;
static volatile uint8_t  s_paused   = 0;   /* 1 = 暂停执行控制链（中断照常来，只是不干活） */

void CtrlTick_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    /* APB1 Timer Clock = 84MHz（APB1=42MHz，预分频≠1 时定时器时钟翻倍）
     * 84MHz / 84 = 1MHz 计数；1MHz / 1000 = 1kHz → 1ms 更新中断 */
    s_htim_ctrl.Instance               = TIM2;
    s_htim_ctrl.Init.Prescaler         = 84U - 1U;
    s_htim_ctrl.Init.CounterMode       = TIM_COUNTERMODE_UP;
    s_htim_ctrl.Init.Period            = 1000U - 1U;
    s_htim_ctrl.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    s_htim_ctrl.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_Base_Init(&s_htim_ctrl) != HAL_OK) {
        my_printf("[TICK] TIM2 init FAIL\r\n");
        return;
    }

    /* ★优先级必须 = 0,0：与 UART4(鱼眼)/UART5/SysTick 同级，互不抢占。
     * 调高会在鱼眼逐字节写 s_ch[12] 的中途插入，读到撕裂帧。详见 .h */
    HAL_NVIC_SetPriority(TIM2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    HAL_TIM_Base_Start_IT(&s_htim_ctrl);

    my_printf("[TICK] TIM2 1ms started, ctrl loop = %dms (hard real-time)\r\n",
              (int)CTRL_TICK_DIV);
}

uint32_t CtrlTick_GetCount(void)
{
    return s_tick_cnt;
}

/* 暂停用置标志而不是 NVIC_DisableIRQ：中断照常进、照常清 UIF，
 * 避免恢复时积压一个立刻触发的挂起中断，节拍更干净。*/
void CtrlTick_Pause(void)  { s_paused = 1; }
void CtrlTick_Resume(void) { s_paused = 0; }

/**
 * TIM2 中断服务程序（1ms）
 * @note startup_*.s 里 TIM2_IRQHandler 是弱符号，这里定义即覆盖。
 *       stm32f4xx_it.c 中**没有** TIM2_IRQHandler，不会重复定义。
 * @note 不走 HAL_TIM_PeriodElapsedCallback：那是所有 TIM 共用的回调，
 *       与 TIM1(PWM)/TIM3/TIM4(编码器) 混在一起要多一层 if 判断，没必要。
 */
void TIM2_IRQHandler(void)
{
    static uint8_t div = 0;

    if ((__HAL_TIM_GET_FLAG(&s_htim_ctrl, TIM_FLAG_UPDATE) != RESET) &&
        (__HAL_TIM_GET_IT_SOURCE(&s_htim_ctrl, TIM_IT_UPDATE) != RESET)) {

        __HAL_TIM_CLEAR_IT(&s_htim_ctrl, TIM_IT_UPDATE);

        if (s_paused) { div = 0; return; }   /* 暂停期：清分频，恢复后从整拍开始 */

        if (++div >= CTRL_TICK_DIV) {
            div = 0;
            s_tick_cnt++;

            /* ---- 控制链：顺序固定，全程无阻塞调用 ---- */
            /* ★摆杆控制板：本板不跑循迹车那套（无编码电机、无循迹），
             * 控制链只有球杆闭环。BarC_Loop 内部读 BallCam 的最新位置 →
             * 位置环→球速环→管角速度 → 经 Emm_V5 速度模式下发。
             * 无 printf / 无 I2C / 无阻塞。
             *
             * ★从 Bar_Loop（位置式 PD，绝对角度）换成 BarC_Loop（串级速度）：
             *   位置式要先标定传动比和零位才能工作，而串级"控制器不需要知道
             *   管子的实际角度"，那两个未标定量直接消失。详见 bar_cascade.h。
             *   旧的 bar_app.c 保留未删，要回退把这行换回 Bar_Loop() 即可。*/
            BarC_Loop();
        }
    }
}
