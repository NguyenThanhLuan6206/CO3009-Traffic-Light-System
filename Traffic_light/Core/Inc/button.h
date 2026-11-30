#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>

#define NUM_BUTTONS 5
#define BTN_USER_RESET 4

// Initialize button debounce buffers and states
void button_init(void);

// Read and debounce buttons (called periodically every 10ms by the Scheduler)
void button_read(void);

// Check if a button was pressed (returns 1 if pressed, clears flag on read)
uint8_t isButtonPressed(uint8_t index);

// Check if a button is being held down (long press >= 0.5s, auto-repeat flag)
uint8_t isButtonLongPressed(uint8_t index);

// Check if a button is currently held down (returns 1 while pressed, 0 when released)
uint8_t isButtonHeld(uint8_t index);

#endif
