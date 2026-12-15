/* Included once in usart_app.c, which is already in the uVision target. */
#include "pid_tune.h"
#include <stdlib.h>
#include <ctype.h>

typedef struct {
    uint32_t seq, tick, revision, run;
    unsigned active, mode;
    float gains[6], target_l, speed_l, pwm_l, target_r, speed_r, pwm_r;
} TuneSample;

static volatile TuneSample latest;
static uint32_t revision, run_id, last_tx;
static unsigned was_active;
static uint8_t rx_dma[64], rx_queue[256];
static volatile unsigned head, tail, dropped;

/* Called after each 5 ms control tick, including ticks while stopped. */
void tune_sample(float left_pwm, float right_pwm)
{
    if (pid_running && !was_active) ++run_id;
    was_active = pid_running;
    latest.tick = HAL_GetTick();
    latest.run = run_id;
    latest.active = pid_running;
    latest.mode = pid_control_mode;
    latest.revision = revision;
    latest.gains[0] = pid_speed_left.kp;
    latest.gains[1] = pid_speed_left.ki;
    latest.gains[2] = pid_speed_left.kd;
    latest.gains[3] = pid_speed_right.kp;
    latest.gains[4] = pid_speed_right.ki;
    latest.gains[5] = pid_speed_right.kd;
    latest.target_l = pid_speed_left.target;
    latest.speed_l = left_encoder.speed_cm_s;
    latest.pwm_l = left_pwm;
    latest.target_r = pid_speed_right.target;
    latest.speed_r = right_encoder.speed_cm_s;
    latest.pwm_r = right_pwm;
}

static void arm_rx(void)
{
    if (HAL_UARTEx_ReceiveToIdle_DMA(&huart5, rx_dma, sizeof rx_dma) == HAL_OK)
        __HAL_DMA_DISABLE_IT(huart5.hdmarx, DMA_IT_HT);
}

void tune_rx_init(void) { arm_rx(); }

void tune_rx_idle(uint16_t size)
{
    unsigned i;
    for (i = 0; i < size && i < sizeof rx_dma; ++i) {
        unsigned next = (head + 1u) % sizeof rx_queue;
        if (next == tail) { dropped = 1; break; }
        rx_queue[head] = rx_dma[i];
        head = next;
    }
    arm_rx();
}

static void command(const char *line)
{
    char side, key[3], extra;
    float value;
    PID_T *pid;
    uint32_t mask;
    if (sscanf(line, "TUNE %c %2s %f %c", &side, key, &value, &extra) != 3)
        return;
    if ((side != 'L' && side != 'R') || !(value >= 0.0f && value <= 100000.0f)) return;
    if (strcmp(key, "kp") && strcmp(key, "ki") && strcmp(key, "kd")) return;
    pid = side == 'L' ? &pid_speed_left : &pid_speed_right;
    mask = __get_PRIMASK();
    __disable_irq();
    if (!strcmp(key, "kp")) pid->kp = value;
    else if (!strcmp(key, "ki")) pid->ki = value;
    else pid->kd = value;
    ++revision;
    __set_PRIMASK(mask);
}

void tune_poll(void)
{
    static char line[64];
    static unsigned length, discard;
    static uint32_t sent;
    TuneSample s;
    uint32_t mask;
    if (huart5.RxState == HAL_UART_STATE_READY) arm_rx();
    while (tail != head) {
        uint8_t c;
        if (dropped) {
            mask = __get_PRIMASK(); __disable_irq();
            tail = head; dropped = 0;
            __set_PRIMASK(mask);
            length = 0; discard = 1; break;
        }
        c = rx_queue[tail];
        tail = (tail + 1u) % sizeof rx_queue;
        if (c == '\n' || c == '\r') {
            if (!discard && length) { line[length] = 0; command(line); }
            length = discard = 0;
        } else if (isprint(c) && length + 1 < sizeof line) {
            line[length++] = (char)c;
        } else discard = 1;
    }
    if ((uint32_t)(HAL_GetTick() - last_tx) < 40u) return;
    last_tx = HAL_GetTick();
    mask = __get_PRIMASK(); __disable_irq();
    s = latest;
    __set_PRIMASK(mask);
    s.seq = ++sent;
    my_printf(&huart5, "HB085 seq=%lu ms=%lu run=%lu rev=%lu active=%u mode=%u "
              "lt=%.3f lv=%.3f lu=%.2f rt=%.3f rv=%.3f ru=%.2f "
              "lkp=%.7g lki=%.7g lkd=%.7g rkp=%.7g rki=%.7g rkd=%.7g\r\n",
              (unsigned long)s.seq, (unsigned long)s.tick, (unsigned long)s.run,
              (unsigned long)s.revision, s.active, s.mode, s.target_l, s.speed_l, s.pwm_l,
              s.target_r, s.speed_r, s.pwm_r, s.gains[0], s.gains[1], s.gains[2],
              s.gains[3], s.gains[4], s.gains[5]);
}
