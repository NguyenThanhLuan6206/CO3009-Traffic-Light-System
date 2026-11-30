#include "software_timer.h"

// Timeout flag and countdown counter arrays for software timers
uint8_t timer_flag[NUM_TIMERS] = {0};
uint32_t timer_counter[NUM_TIMERS] = {0};

// System timer interrupt tick period in milliseconds
#define TICK 10

/* --------------------------------------------------------
 * 1. Set software timer countdown duration (in ms)
 * -------------------------------------------------------- */
void setTimer(uint8_t index, uint32_t duration) {
    if (index >= NUM_TIMERS) return; // Guard against out-of-bounds access

    // Convert milliseconds to number of 10ms ticks
    timer_counter[index] = duration / TICK;

    // Clear timeout flag while timer is counting
    timer_flag[index] = 0;
}

/* --------------------------------------------------------
 * 2. Update active software timers (called every 10ms by the Scheduler)
 * -------------------------------------------------------- */
void timer_run(void) {
    for (int i = 0; i < NUM_TIMERS; i++) {
        if (timer_counter[i] > 0) {
            timer_counter[i]--;

            // Raise flag when countdown reaches 0
            if (timer_counter[i] == 0) {
                timer_flag[i] = 1;
            }
        }
    }
}
