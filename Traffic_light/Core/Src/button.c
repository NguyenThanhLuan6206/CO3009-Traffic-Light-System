#include "button.h"
#include "main.h" // For HAL GPIO definitions and pin macros

// Active-low button logic states (pressed = GND / 0, released = VCC / 1)
#define BUTTON_IS_PRESSED  GPIO_PIN_RESET
#define BUTTON_IS_RELEASED GPIO_PIN_SET

// GPIO ports and pins for the 4 external buttons (D7, D8, D9, D10) and on-board USER button (PC13)
static GPIO_TypeDef* BUTTON_PORT[NUM_BUTTONS] = {
    D7_GPIO_Port, D8_GPIO_Port, D9_GPIO_Port, D10_GPIO_Port, USER_BUTTON_GPIO_Port
};
static uint16_t BUTTON_PIN[NUM_BUTTONS] = {
    D7_Pin, D8_Pin, D9_Pin, D10_Pin, USER_BUTTON_Pin
};

// 3-stage shift buffers for button debouncing
static GPIO_PinState debounceBuffer1[NUM_BUTTONS];
static GPIO_PinState debounceBuffer2[NUM_BUTTONS];
static GPIO_PinState debounceBuffer3[NUM_BUTTONS];

// Stable debounced button state
static GPIO_PinState buttonState[NUM_BUTTONS];

// Event flags for single press and long press
static uint8_t flagForButtonPressed[NUM_BUTTONS] = {0};
static uint8_t flagForButtonLongPressed[NUM_BUTTONS] = {0};

// Down-counter for long-press detection
// With a 10ms timer tick, counting 50 ticks corresponds to holding the button for 0.5 seconds (500ms)
static uint16_t counterForButtonPress3s[NUM_BUTTONS] = {0};

/* --------------------------------------------------------
 * 1. Initialize button states and debounce buffers
 * -------------------------------------------------------- */
void button_init(void) {
    for (int i = 0; i < NUM_BUTTONS; i++) {
        debounceBuffer1[i] = BUTTON_IS_RELEASED;
        debounceBuffer2[i] = BUTTON_IS_RELEASED;
        debounceBuffer3[i] = BUTTON_IS_RELEASED;
        buttonState[i]     = BUTTON_IS_RELEASED;
        flagForButtonPressed[i] = 0;
        flagForButtonLongPressed[i] = 0;
        counterForButtonPress3s[i] = 0;
    }
}

/* --------------------------------------------------------
 * 2. Read and debounce buttons (called every 10ms by the Scheduler)
 * -------------------------------------------------------- */
void button_read(void) {
    for (int i = 0; i < NUM_BUTTONS; i++) {
        // Shift debounce samples
        debounceBuffer1[i] = debounceBuffer2[i];
        debounceBuffer2[i] = debounceBuffer3[i];
        debounceBuffer3[i] = HAL_GPIO_ReadPin(BUTTON_PORT[i], BUTTON_PIN[i]);

        // Signal is considered stable when 3 consecutive readings match
        if ((debounceBuffer1[i] == debounceBuffer2[i]) &&
            (debounceBuffer2[i] == debounceBuffer3[i])) {

            // State transition detected
            if (buttonState[i] != debounceBuffer3[i]) {
                buttonState[i] = debounceBuffer3[i];

                // Button just pressed down
                if (buttonState[i] == BUTTON_IS_PRESSED) {
                    flagForButtonPressed[i] = 1;
                    // Initialize long-press countdown to 0.5s (50 * 10ms)
                    counterForButtonPress3s[i] = 50;
                }
                else {
                    // Button released
                    counterForButtonPress3s[i] = 0;
                    flagForButtonLongPressed[i] = 0;
                }
            }
            else { // Button remains in the same stable state
                if (buttonState[i] == BUTTON_IS_PRESSED) {
                    counterForButtonPress3s[i]--;

                    // Long-press threshold reached
                    if (counterForButtonPress3s[i] == 0) {
                        flagForButtonLongPressed[i] = 1;

                        // Reload counter for continuous auto-repeat while held (every 200ms)
                        counterForButtonPress3s[i] = 20;
                    }
                }
            }
        }
    }
}

/* --------------------------------------------------------
 * 3. Query functions used by the FSM
 * -------------------------------------------------------- */
uint8_t isButtonPressed(uint8_t index) {
    if (index >= NUM_BUTTONS) return 0;
    if (flagForButtonPressed[index] == 1) {
        flagForButtonPressed[index] = 0; // Clear flag after reading so each press is handled once
        return 1;
    }
    return 0;
}

uint8_t isButtonLongPressed(uint8_t index) {
    if (index >= NUM_BUTTONS) return 0;
    if (flagForButtonLongPressed[index] == 1) {
        flagForButtonLongPressed[index] = 0;
        return 1;
    }
    return 0;
}

uint8_t isButtonHeld(uint8_t index) {
    if (index >= NUM_BUTTONS) return 0;
    return (buttonState[index] == BUTTON_IS_PRESSED) ? 1 : 0;
}
