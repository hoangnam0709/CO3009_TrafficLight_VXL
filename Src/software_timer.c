#include "software_timer.h"
#include <stdint.h>

int timer_flag[MAX_TIMERS] = {0};
int timer_counter[MAX_TIMERS] = {0};

/* Dem tick that tu ngat. timerRun() tru theo so tick da troi qua, nen du task bi
 * tre (do LCD / I2C chan CPU vai chuc ms) thoi gian van khong bi troi cham di. */
static volatile uint32_t isr_ticks = 0;
static uint32_t last_ticks = 0;

void timerTick(void) {
    isr_ticks++;
}

void setTimer(int index, int duration_ms) {
    if (index < 0 || index >= MAX_TIMERS) return;
    timer_counter[index] = duration_ms / TIMER_TICK;
    timer_flag[index] = 0;
}

void clearTimer(int index) {
    if (index < 0 || index >= MAX_TIMERS) return;
    timer_counter[index] = 0;
    timer_flag[index] = 0;
}

void timerRun(void) {
    uint32_t now = isr_ticks;
    uint32_t elapsed = now - last_ticks;
    last_ticks = now;

    if (elapsed == 0) return;

    for (int i = 0; i < MAX_TIMERS; i++) {
        if (timer_counter[i] > 0) {
            if ((uint32_t)timer_counter[i] <= elapsed) {
                timer_counter[i] = 0;
                timer_flag[i] = 1;
            } else {
                timer_counter[i] -= (int)elapsed;
            }
        }
    }
}
