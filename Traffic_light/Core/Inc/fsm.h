#ifndef FSM_H
#define FSM_H

#include <stdint.h>
#include "global.h"

// Initialize FSM and peripherals (LCD, DHT20)
void fsm_init(void);

// Automatic Mode FSM
void fsm_automatic_run(void);

// Manual Mode FSM
void fsm_manual_run(void);

// Tuning Mode FSM
void fsm_tuning_run(void);

// Main FSM dispatcher called periodically by the Scheduler (every 10ms)
void fsm_run(void);

#endif
