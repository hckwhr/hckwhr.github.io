#include "MultiTimer.h"
#include "MyDefine.h"
#include "stdio.h"

static MultiTimer *timerList = NULL;
static PlatformTicksFunction_t platformTicksFunction = NULL;

int multiTimerInstall(PlatformTicksFunction_t ticksFunc)
{
    if (ticksFunc == NULL)
    {
        return -1;
    }
    platformTicksFunction = ticksFunc;
    return 0;
}
static void removeTimer(MultiTimer *timer)
{
    MultiTimer **current = &timerList;
    while (*current)
    {
        if (*current == timer)
        {
            *current = timer->next;
            break;
        }
        current = &(*current)->next;
    }
}

static void insertTimer(MultiTimer *timer)
{
    MultiTimer **current = &timerList;
    while (*current && ((*current)->deadline < timer->deadline))
        current = &(*current)->next;
    
    timer->next = *current;
    *current = timer;
}
int multiTimerStart(MultiTimer *timer, uint64_t timing, MultiTimerCallback_t callback, void *userData)
{
    if (!timer || !callback || platformTicksFunction == NULL)
    {
        return -1;
    }

    removeTimer(timer);
    timer->deadline = platformTicksFunction() + timing;
    timer->period= timing;
    timer->callback = callback;
    timer->userData = userData;

    insertTimer(timer);
    return 0;
}
int multiTimerStop(MultiTimer *timer)
{
    if (!timer)
    {
        return -1;
    }
    removeTimer(timer);
    return 0;
}
uint64_t multiTimerYield(void) // 更改返回类型为 uint64_t，避免溢出
{
    // 检查时间源是否已安装
    // 理论上 multiTimerInstall 已经保证了，但为健壮性保留
    if (platformTicksFunction == NULL)
    {
        return 0; // 或者特定的错误码，这里返回0表示无定时器或错误
    }

    uint64_t currentTicks = platformTicksFunction();
    MultiTimer *timer; // 定义在循环外部，避免重复定义

    // 循环处理所有到期的定时器
    // 只要链表不为空且链表头部的定时器已到期
    while (timerList != NULL && currentTicks >= timerList->deadline)
    {
        timer = timerList; // 获取当前到期定时器
        timerList = timer->next; // 将其从链表头部移除

        // 执行定时器回调函数（如果有）
        if (timer->callback != NULL)
        {
            timer->callback(timer, timer->userData);
        }

        // 处理周期性定时器：重新计算deadline并重新插入链表
        // 只有当 timing > 0 时才是周期性定时器
        if (timer->period > 0)
        {
            // 确保定时器不会因为系统繁忙而累积误差
            // 循环推进 deadline，直到它超过当前的 ticks
            // 这样能保证即使跳过了一些周期，下一个触发点也是基于最新时间戳的未来点
            while (timer->deadline <= currentTicks)
            {
                timer->deadline += timer->period;
            }

            // 将定时器重新插入到链表中，保持按 deadline 排序
            // insertTimer 函数的逻辑是正确的，可以直接复用
            // 实际上，这里的代码块与 insertTimer 函数内容相同
            // 为了代码复用性和可读性，可以考虑将这部分逻辑封装成一个局部辅助函数
            // 或者直接调用 insertTimer，但那样需要将timerList传给它
            // 这里为了避免对全局 timerList 的依赖，保留局部插入逻辑也可以
            MultiTimer **current = &timerList;
            while (*current != NULL && (*current)->deadline < timer->deadline)
            {
                current = &(*current)->next;
            }
            timer->next = *current;
            *current = timer;
        }
        else // 对于一次性定时器 (timing == 0)
        {
            // 可选：标记一次性定时器为非活动状态，方便外部判断
            // 需要在 MultiTimer 结构体中添加一个 is_active 字段
            // timer->is_active = false;
        }
    }

    // 计算并返回下一个定时器到期所需的时间
    // 如果没有下一个定时器，则返回?0 (或 ULLONG_MAX 表示无限制)
    if (timerList != NULL)
    {
        // 确保返回的差值不会是负数（尽管逻辑上不会）
        // 并将uint64_t返回，避免int溢出
        return timerList->deadline - currentTicks;
    }
    else
    {
        return 0; // 表示没有更多定时器，或者可以返回一个最大值表示无限等待
    }
}
