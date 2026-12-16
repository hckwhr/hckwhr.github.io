#include "app/scheduler.h"

volatile uint32_t uwTick = 0;
uint8_t task_num = 0;

typedef struct {
    void (*task_func)(void);
    uint32_t rate_ms;
    uint32_t last_run;
} task_t;

task_t scheduler_task[] = {
	   {led_task, 1, 0},
     {key_task, 10, 0},
     {uart_task, 10, 0},
//     {jy901s_app_task, 10, 0},
     {bno080_task, 5, 0},

     {oled_task, 100, 0},
		 {encoder_task, 10, 0},
		 {PID_Task, 10, 0},
		 {Gray_Task, 20, 0},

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
