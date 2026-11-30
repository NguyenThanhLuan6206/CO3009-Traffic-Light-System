#ifndef SOFTWARE_TIMER_H
#define SOFTWARE_TIMER_H

#include <stdint.h>

// Maximum number of concurrent software timers
#define NUM_TIMERS 4

extern uint8_t timer_flag[NUM_TIMERS];

// Set timer countdown duration (in milliseconds)
void setTimer(uint8_t index, uint32_t duration);

// Update active software timers (called every 10ms by the Scheduler)
void timer_run(void);

#endif
