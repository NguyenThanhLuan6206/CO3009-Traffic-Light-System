#ifndef GLOBAL_H
#define GLOBAL_H

#include <stdint.h>

// System initialization and Automatic Mode FSM states
#define SYS_INIT            0
#define AUTO_INIT           1
#define AUTO_RED1_GREEN2    2
#define AUTO_RED1_AMBER2    3
#define AUTO_GREEN1_RED2    4
#define AUTO_AMBER1_RED2    5

// Manual Mode FSM states
#define MAN_INIT            10
#define MAN_RED1_GREEN2     11
#define MAN_RED1_AMBER2     12
#define MAN_GREEN1_RED2     13
#define MAN_AMBER1_RED2     14
#define MAN_ALL_RED         15

// Tuning Mode FSM states
#define TUN_INIT            20
#define TUN_RED             21
#define RED_SAVE            22
#define TUN_AMBER           23
#define AMBER_SAVE          24
#define TUN_GREEN           25
#define GREEN_SAVE          26
#define TUN_AUTO_BALANCE    27
#define TUN_VALIDATION      28

// Traffic light color constants
#define RED     0
#define GREEN   1
#define AMBER   2

// Global variables for configured light durations (in seconds)
extern uint32_t time_red;
extern uint32_t time_green;
extern uint32_t time_amber;

// Global variable storing the current FSM state
extern uint8_t status;

#endif
