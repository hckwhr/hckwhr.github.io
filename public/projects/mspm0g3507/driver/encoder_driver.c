#include "encoder_driver.h"


/*
 * 正交编码器 GPIO 外部中断解码
 *
 * 编码器每转过一个基本电气周期，AB 两相会依次经历 4 次有效状态变化。
 * A、B 两相都配置成上升沿和下降沿触发，因此 4 次变化都会进入中断，
 * 每个基本周期累计 4 个计数，即“双边沿 4× 解码”。
 *
 * 本文件规定的正方向状态顺序为：
 *     00 -> 10 -> 11 -> 01 -> 00，每次状态变化计数 +1
 * 反方向的状态顺序与之相反：
 *     00 -> 01 -> 11 -> 10 -> 00，每次状态变化计数 -1
 *
 * 将上面的状态变化化简后，可得到当前使用的判向规则：
 *     A 相任意边沿触发后：A != B 为正向，A == B 为反向
 *     B 相任意边沿触发后：A == B 为正向，A != B 为反向
 *
 * 解码时只读取边沿发生后的当前 AB 电平，不保存“上一次 AB 状态”。
 * 因此偶尔漏掉一个边沿时，只会损失该边沿对应的一个计数，不会因为
 * 历史状态错误而让后续边沿持续判错；已经漏掉的计数仍然无法补回。
 * 小车实际前进方向与上述逻辑正方向不一致时，由 reverse 统一取反。
 */

#define ENCODER_NUM  (2)

/*
 * 中断与周期任务之间的计数缓冲区：
 *     GROUP1_IRQHandler/encoder_func 是生产者，在每个有效边沿到来时加减；
 *     encoder_update 是消费者，每 10 ms 读取本周期计数并将缓冲区清零。
 *
 * volatile 保证任务每次都真正访问内存，避免编译器缓存 ISR 会修改的数据；
 * 但 volatile 不保证“读取后清零”这两个操作不可被中断打断，所以读取端
 * 仍需使用一个很短的关中断临界区，防止恰好到来的边沿计数被清零覆盖。
 */
static volatile int16_t encoder_get_count[ENCODER_NUM];  /* [0]=左轮，[1]=右轮 */

/* 对外提供的左右轮测量结果，由 encoder_task 每 10 ms 更新一次。 */
encoder encoder_left;
encoder encoder_right;

/* ----------------------------------------------------------------
 * A 相任意边沿解码：A 上升沿和下降沿共用同一套判向公式
 *
 * DL_GPIO_readPins 一次读取同一 GPIO 端口中的 A、B 电平，pins 是读取结果
 * 的位掩码。a_high/b_high 将对应位转换为便于比较的布尔电平。
 *
 * 正方向中，A 相变化后的状态是 10 或 01，此时 A != B；
 * 反方向中，A 相变化后的状态是 11 或 00，此时 A == B。
 * id 用于选择左轮或右轮的中断计数缓冲区。
 * ---------------------------------------------------------------- */
static void encoder_decode_a(uint8_t id, uint32_t a_pin, uint32_t b_pin)
{
    uint32_t pins = DL_GPIO_readPins(ENCODER_PORT, a_pin | b_pin);
    bool a_high = (pins & a_pin) != 0;
    bool b_high = (pins & b_pin) != 0;

    encoder_get_count[id] += (a_high != b_high) ? 1 : -1;
}

/* ----------------------------------------------------------------
 * B 相任意边沿解码：B 上升沿和下降沿共用同一套判向公式
 *
 * 正方向中，B 相变化后的状态是 11 或 00，此时 A == B；
 * 反方向中，B 相变化后的状态是 01 或 10，此时 A != B。
 * 该规则与 A 相规则互补，使 AB 两相的四种边沿都能按同一方向累计。
 * ---------------------------------------------------------------- */
static void encoder_decode_b(uint8_t id, uint32_t a_pin, uint32_t b_pin)
{
    uint32_t pins = DL_GPIO_readPins(ENCODER_PORT, a_pin | b_pin);
    bool a_high = (pins & a_pin) != 0;
    bool b_high = (pins & b_pin) != 0;

    encoder_get_count[id] += (a_high == b_high) ? 1 : -1;
}

/* ----------------------------------------------------------------
 * 中断内正交解码核心函数
 *
 * 左右轮共 4 个编码器引脚都属于 GPIOB，并通过 GROUP1 汇总到同一个 IRQ。
 * GPIOB 的组中断只能说明“GPIOB 有已使能中断待处理”，不能直接区分具体
 * 引脚，所以这里读取一次 MIS 状态快照，再逐位检查 4 个引脚的 pending 位。
 * DL_GPIO_getEnabledInterruptStatus 只返回已经使能且当前待处理的引脚，
 * 与编码器无关的 GPIOB 位不会被传入的引脚掩码选中。
 *
 * 每发现一个 pending 位，先依据当前 AB 电平完成一次计数，再清除该引脚
 * 的中断标志。4 个 if 相互独立，因而左右轮或不同相同时 pending 时都能处理，
 * 不能改成互斥的 else-if。
 * ---------------------------------------------------------------- */
static void encoder_func(void)
{
    /* 保存本次 ISR 入口时 PB8～PB11 中所有已使能的待处理中断。 */
    uint32_t status = DL_GPIO_getEnabledInterruptStatus(
        ENCODER_PORT,
        ENCODER_left_a_PIN | ENCODER_left_b_PIN |
        ENCODER_right_a_PIN | ENCODER_right_b_PIN);

    /* 左轮 M2A/PB9：A 相规则解码，结果累计到下标 0。 */
    if (status & ENCODER_left_a_PIN) {
        encoder_decode_a(0, ENCODER_left_a_PIN, ENCODER_left_b_PIN);
        DL_GPIO_clearInterruptStatus(ENCODER_PORT, ENCODER_left_a_PIN);
    }

    /* 左轮 M2B/PB8：B 相规则解码，结果累计到下标 0。 */
    if (status & ENCODER_left_b_PIN) {
        encoder_decode_b(0, ENCODER_left_a_PIN, ENCODER_left_b_PIN);
        DL_GPIO_clearInterruptStatus(ENCODER_PORT, ENCODER_left_b_PIN);
    }

    /* 右轮 M1A/PB10：A 相规则解码，结果累计到下标 1。 */
    if (status & ENCODER_right_a_PIN) {
        encoder_decode_a(1, ENCODER_right_a_PIN, ENCODER_right_b_PIN);
        DL_GPIO_clearInterruptStatus(ENCODER_PORT, ENCODER_right_a_PIN);
    }

    /* 右轮 M1B/PB11：B 相规则解码，结果累计到下标 1。 */
    if (status & ENCODER_right_b_PIN) {
        encoder_decode_b(1, ENCODER_right_a_PIN, ENCODER_right_b_PIN);
        DL_GPIO_clearInterruptStatus(ENCODER_PORT, ENCODER_right_b_PIN);
    }
}

/* ----------------------------------------------------------------
 * GROUP1 中断服务函数
 *
 * GROUP1 可能汇总多个外设中断源。DL_Interrupt_getPendingGroup 读取组内
 * 优先级编码结果；只有待处理源是 GPIOB（ENCODER_INT_IIDX）时才进入
 * 编码器解码，其他 GROUP1 中断源留给各自的处理分支。
 * ---------------------------------------------------------------- */
void GROUP1_IRQHandler(void)
{
    switch (DL_Interrupt_getPendingGroup(DL_INTERRUPT_GROUP_1)) {
        case ENCODER_INT_IIDX:
            encoder_func();
            break;
        default:
            break;
    }
}

/* ----------------------------------------------------------------
 * 单个编码器软件数据初始化
 *
 * id 同时是 encoder_get_count[] 和 Data_MotorEncoder[] 的数组下标：
 * id=0 表示左轮，id=1 表示右轮。reverse 仅在输出测量值时改变符号，
 * 不修改 GPIO 中断中的原始判向规则。调用者必须保证 id 小于 ENCODER_NUM。
 * ---------------------------------------------------------------- */
void encoder_init(encoder *enc, uint8_t id, uint8_t reverse)
{
    enc->id          = id;
    enc->reverse     = reverse;
    enc->count       = 0;
    enc->total_count = 0;
    enc->speed_cm_s  = 0.0f;
    encoder_get_count[id] = 0;
}

/* ----------------------------------------------------------------
 * 编码器数据更新，在调度器 10ms 任务中周期调用
 * 同时更新 Data_MotorEncoder 供 Motor_GetSpeed 使用
 *
 * 数据流：中断累计原始边沿数 -> 临界区取出本周期快照 -> 按安装方向取反
 *       -> 更新累计计数和线速度 -> 同步给电机控制模块。
 * ---------------------------------------------------------------- */
void encoder_update(encoder *enc)
{
    uint32_t primask;
    int16_t count;

    /*
     * 原子地完成“读取当前计数 + 缓冲区清零”。
     * 保存进入函数前的 PRIMASK，退出临界区时恢复原值，而不是直接开中断；
     * 这样即使调用本函数前系统本来就处于关中断状态，也不会被意外打开。
     * 临界区只包含两个内存操作，尽量缩短对编码器边沿响应时间的影响。
     */
    primask = __get_PRIMASK();
    __disable_irq();
    count = encoder_get_count[enc->id];
    encoder_get_count[enc->id] = 0;
    __set_PRIMASK(primask);

    enc->count = count;

    /* 补偿左右电机镜像安装或 AB 接线方向差异，使“小车前进”统一为正值。 */
    if (enc->reverse) enc->count = -enc->count;

    /* 保存从初始化开始的有符号累计计数，可用于里程或位置计算。 */
    enc->total_count += enc->count;

    /*
     * 速度计算：
     *     count / ENCODER_PRR       = 10 ms 内车轮转过的圈数
     *     上述圈数 * WHEEL_C        = 10 ms 内行驶的距离（cm）
     *     上述距离 / SAMPLE_TIME_S = 线速度（cm/s）
     *
     * 当前 ENCODER_PRR 为 13 * 28 * 4 = 1456，末尾的 4 对应本文件的
     * 双边沿 4× 解码；SAMPLE_TIME_S 必须与 encoder_task 的实际周期一致。
     */
    enc->speed_cm_s = (float)enc->count / ENCODER_PRR * WHEEL_C / SAMPLE_TIME_S;

    /* 电机闭环继续使用原有接口，不需要感知本编码器驱动的内部缓冲结构。 */
    Data_MotorEncoder[enc->id] = enc->count;
}

/* ----------------------------------------------------------------
 * 调度器任务入口，10ms 周期调用
 *
 * 每次任务分别结算左右轮在上一个采样窗口中累计的计数，然后打印本周期
 * 计数和换算后的线速度。输出中的 count 是单周期增量，不是 total_count。
 * ---------------------------------------------------------------- */
void encoder_task(void)
{
    encoder_update(&encoder_left);
    encoder_update(&encoder_right);
//    my_printf(UART_0_INST,
//              "count:%d speed:%.2f | R_count:%d R_speed:%.2f\r\n",
//              encoder_left.count, encoder_left.speed_cm_s,
//              encoder_right.count, encoder_right.speed_cm_s);
}

/* ----------------------------------------------------------------
 * 配置入口，在 main 中 Motor_Start() 后、__enable_irq() 前调用
 *
 * 调用顺序很重要：先清零软件计数并配置边沿，再清外设和 NVIC 残留标志，
 * 最后使能 GPIOB 的 NVIC 通道；main 随后统一执行 __enable_irq()。这样可
 * 避免初始化尚未完成时响应编码器中断。
 *
 * reverse 参数说明：若小车前进时某轮速度为负值，将该轮 reverse 改为 1。
 * ---------------------------------------------------------------- */
void encoder_config(void)
{
    /* 当前安装下两侧原始计数都需取反，使小车前进时速度统一为正值。 */
    encoder_init(&encoder_left,  0, 1);  /* 左轮 M2：PB9/PB8 */
    encoder_init(&encoder_right, 1, 1);  /* 右轮 M1：PB10/PB11 */

    /*
     * SysConfig 已为 PB8～PB11 生成 RISE（上升沿）配置。DriverLib 的
     * DL_GPIO_setLowerPinsPolarity 使用按位或写入 POLARITY15_0，所以这里
     * 加入 FALL（下降沿）不会删除原有 RISE，最终四个引脚均为双边沿触发。
     * PB8～PB11 位于 0～15 范围，因此使用 LowerPinsPolarity 接口。
     * 若只在 SysConfig 中配置“A 上升沿、B 下降沿”，每周期只能得到 2 个
     * 计数，不再是本文件公式和 ENCODER_PRR 所对应的 4× 解码。
     */
    DL_GPIO_setLowerPinsPolarity(
        ENCODER_PORT,
        DL_GPIO_PIN_11_EDGE_FALL | DL_GPIO_PIN_10_EDGE_FALL |
        DL_GPIO_PIN_9_EDGE_FALL | DL_GPIO_PIN_8_EDGE_FALL);

    /* 清除配置过程中或上电电平变化可能留下的 GPIOB 引脚 pending 标志。 */
    DL_GPIO_clearInterruptStatus(
        ENCODER_PORT,
        ENCODER_left_a_PIN | ENCODER_left_b_PIN |
        ENCODER_right_a_PIN | ENCODER_right_b_PIN);

    NVIC_ClearPendingIRQ(GPIOB_INT_IRQn);   /* 再清 NVIC 侧的 GPIOB 残留请求。 */
    NVIC_EnableIRQ(GPIOB_INT_IRQn);         /* 打开 NVIC 通道，等待 main 全局开中断。 */
}


