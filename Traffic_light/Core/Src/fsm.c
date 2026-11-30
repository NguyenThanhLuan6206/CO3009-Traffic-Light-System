#include "fsm.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"
#include "dht20.h"
#include <stdio.h>

// Global light durations declared in global.h (Unit: Seconds)
// Safety constraint: time_red = time_green + time_amber
uint32_t time_red   = 5;
uint32_t time_green = 3;
uint32_t time_amber = 2;

// Global variable storing the current state of the system FSM
uint8_t status = SYS_INIT;

// Internal variables for Tuning Mode
static uint32_t temp_val        = 0;
static uint32_t draft_red       = 5;
static uint32_t draft_amber     = 2;
static uint32_t draft_green     = 3;
static uint8_t  red_saved       = 0;
static uint8_t  amber_saved     = 0;
static uint8_t  green_saved     = 0;
static uint8_t  tuning_is_valid = 1;
static uint8_t  tuning_blink    = 0;

// Countdown timers displayed on the LCD for Road 1 and Road 2 (Unit: Seconds)
static int count_road1 = 0;
static int count_road2 = 0;

// Flag requesting an LCD refresh (prevents continuous I2C writes every 10ms)
static uint8_t lcd_need_update = 1;

/* --------------------------------------------------------------------------
 * Internal helper: Clear single-press and long-press flags for all 4 buttons
 * -------------------------------------------------------------------------- */
static void clear_all_button_flags(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        (void)isButtonPressed(i);
        (void)isButtonLongPressed(i);
    }
}

/* --------------------------------------------------------------------------
 * Internal helper: Read DHT20 sensor and update LCD in Automatic Mode (AUTO)
 * -------------------------------------------------------------------------- */
static void auto_update_sensor_and_lcd(void) {
    // Periodically trigger/read DHT20 sensor (via Timer 1 - 1s interval per step)
    if (timer_flag[1] == 1) {
        setTimer(1, 1000);
        dht20_read();
        lcd_need_update = 1;
    }

    // Refresh LCD only when displayed data changes
    if (lcd_need_update) {
        lcd_need_update = 0;
        char str_line1[17];
        char str_line2[17];

        // Row 0: Countdown timers for Road 1 and Road 2
        snprintf(str_line1, sizeof(str_line1), "R1:%02ds | R2:%02ds ", count_road1, count_road2);

        // Row 1: Temperature and Humidity from DHT20
        int temp_int = (int)dht20_get_temperature();
        int hum_int  = (int)dht20_get_humidity();
        snprintf(str_line2, sizeof(str_line2), "T:%02dC  | H:%02d%%  ", temp_int, hum_int);

        lcd_set_cursor(0, 0);
        lcd_print_string(str_line1);
        lcd_set_cursor(1, 0);
        lcd_print_string(str_line2);
    }
}

/* --------------------------------------------------------------------------
 * Internal helper: Read DHT20 sensor and update LCD in Manual Mode (MANUAL)
 * -------------------------------------------------------------------------- */
static void manual_update_sensor_and_lcd(const char *state_str) {
    // Keep periodic DHT20 readings active
    if (timer_flag[1] == 1) {
        setTimer(1, 1000);
        dht20_read();
    }

    if (lcd_need_update) {
        lcd_need_update = 0;
        lcd_set_cursor(0, 0);
        lcd_print_string("MODE: MANUAL    ");
        lcd_set_cursor(1, 0);
        lcd_print_string((char *)state_str);
    }
}

/* --------------------------------------------------------------------------
 * FSM INITIALIZATION (fsm_init)
 * -------------------------------------------------------------------------- */
void fsm_init(void) {
    lcd_init();
    dht20_init();

    // Start at SYS_INIT
    status = SYS_INIT;

    // Timer 1: 1s periodic timer for DHT20 sensor readings
    setTimer(1, 1000);
}

/* --------------------------------------------------------------------------
 * MODE 1: AUTOMATIC MODE
 * State flow: SYS_INIT -> AUTO_INIT -> AUTO_RED1_GREEN2 -> AUTO_RED1_AMBER2
 *             -> AUTO_GREEN1_RED2 -> AUTO_AMBER1_RED2 -> AUTO_RED1_GREEN2
 * Event: Pressing Button 1 (index 0) transitions to MAN_INIT (Manual Mode)
 * -------------------------------------------------------------------------- */
void fsm_automatic_run(void) {
    switch (status) {
        case SYS_INIT:
            // Reset light durations to default values (Red = 5s, Amber = 2s, Green = 3s)
            time_red   = 5;
            time_amber = 2;
            time_green = 3;

            // Keep both roads ALL RED while in SYS_INIT (including while PC13 is held down)
            traffic_set(1, RED);
            traffic_set(2, RED);

            if (isButtonHeld(BTN_USER_RESET)) {
                if (lcd_need_update) {
                    lcd_need_update = 0;
                    lcd_set_cursor(0, 0);
                    lcd_print_string("SYSTEM RESET    ");
                    lcd_set_cursor(1, 0);
                    lcd_print_string("R1:RED  | R2:RED");
                }
            } else {
                // Move to AUTO_INIT once PC13 is released
                clear_all_button_flags();
                status = AUTO_INIT;
            }
            break;

        case AUTO_INIT:
            // Initialize the first phase of Automatic Mode: AUTO_RED1_GREEN2
            traffic_set(1, RED);
            traffic_set(2, GREEN);

            count_road1 = (int)time_red;
            count_road2 = (int)time_green;

            // Timer 0: 1-second (1000ms) countdown timer
            setTimer(0, 1000);

            // Clear any stale button flags before starting the automatic cycle
            clear_all_button_flags();

            lcd_clear();
            lcd_need_update = 1;

            status = AUTO_RED1_GREEN2;
            break;

        case AUTO_RED1_GREEN2:
            traffic_set(1, RED);
            traffic_set(2, GREEN);

            if (timer_flag[0] == 1) {
                setTimer(0, 1000);
                count_road1--;
                count_road2--;

                if (count_road2 <= 0) {
                    status = AUTO_RED1_AMBER2;
                    count_road2 = (int)time_amber;
                    traffic_set(1, RED);
                    traffic_set(2, AMBER);
                }
                lcd_need_update = 1;
            }

            auto_update_sensor_and_lcd();

            // Button 1 pressed -> switch to Manual Mode
            if (isButtonPressed(0)) {
                status = MAN_INIT;
            }
            break;

        case AUTO_RED1_AMBER2:
            traffic_set(1, RED);
            traffic_set(2, AMBER);

            if (timer_flag[0] == 1) {
                setTimer(0, 1000);
                count_road1--;
                count_road2--;

                if (count_road2 <= 0) {
                    status = AUTO_GREEN1_RED2;
                    count_road1 = (int)time_green;
                    count_road2 = (int)time_red;
                    traffic_set(1, GREEN);
                    traffic_set(2, RED);
                }
                lcd_need_update = 1;
            }

            auto_update_sensor_and_lcd();

            // Button 1 pressed -> switch to Manual Mode
            if (isButtonPressed(0)) {
                status = MAN_INIT;
            }
            break;

        case AUTO_GREEN1_RED2:
            traffic_set(1, GREEN);
            traffic_set(2, RED);

            if (timer_flag[0] == 1) {
                setTimer(0, 1000);
                count_road1--;
                count_road2--;

                if (count_road1 <= 0) {
                    status = AUTO_AMBER1_RED2;
                    count_road1 = (int)time_amber;
                    traffic_set(1, AMBER);
                    traffic_set(2, RED);
                }
                lcd_need_update = 1;
            }

            auto_update_sensor_and_lcd();

            // Button 1 pressed -> switch to Manual Mode
            if (isButtonPressed(0)) {
                status = MAN_INIT;
            }
            break;

        case AUTO_AMBER1_RED2:
            traffic_set(1, AMBER);
            traffic_set(2, RED);

            if (timer_flag[0] == 1) {
                setTimer(0, 1000);
                count_road1--;
                count_road2--;

                if (count_road1 <= 0) {
                    status = AUTO_RED1_GREEN2;
                    count_road1 = (int)time_red;
                    count_road2 = (int)time_green;
                    traffic_set(1, RED);
                    traffic_set(2, GREEN);
                }
                lcd_need_update = 1;
            }

            auto_update_sensor_and_lcd();

            // Button 1 pressed -> switch to Manual Mode
            if (isButtonPressed(0)) {
                status = MAN_INIT;
            }
            break;

        default:
            break;
    }
}

/* --------------------------------------------------------------------------
 * MODE 2: MANUAL MODE
 * - MAN_INIT -> MAN_RED1_GREEN2
 * - Button 2 (index 1):
 *     + Cycles: MAN_RED1_GREEN2 -> MAN_RED1_AMBER2 -> MAN_GREEN1_RED2
 *               -> MAN_AMBER1_RED2 -> MAN_RED1_GREEN2
 *     + From MAN_ALL_RED -> returns to MAN_RED1_GREEN2
 * - Button 3 (index 2): Switches to MAN_ALL_RED (both roads Red)
 * - Button 1 (index 0): Switches to TUN_INIT (Tuning Mode)
 * -------------------------------------------------------------------------- */
void fsm_manual_run(void) {
    switch (status) {
        case MAN_INIT:
            traffic_set(1, RED);
            traffic_set(2, GREEN);

            // Clear any stale button flags before entering Manual Mode
            clear_all_button_flags();

            lcd_clear();
            lcd_need_update = 1;

            status = MAN_RED1_GREEN2;
            break;

        case MAN_RED1_GREEN2:
            traffic_set(1, RED);
            traffic_set(2, GREEN);
            manual_update_sensor_and_lcd("R1:RED  | R2:GRN");

            if (isButtonPressed(1)) {
                status = MAN_RED1_AMBER2;
                traffic_set(1, RED);
                traffic_set(2, AMBER);
                lcd_need_update = 1;
            } else if (isButtonPressed(2)) {
                status = MAN_ALL_RED;
                traffic_set(1, RED);
                traffic_set(2, RED);
                lcd_need_update = 1;
            } else if (isButtonPressed(0)) {
                status = TUN_INIT;
            }
            break;

        case MAN_RED1_AMBER2:
            traffic_set(1, RED);
            traffic_set(2, AMBER);
            manual_update_sensor_and_lcd("R1:RED  | R2:AMB");

            if (isButtonPressed(1)) {
                status = MAN_GREEN1_RED2;
                traffic_set(1, GREEN);
                traffic_set(2, RED);
                lcd_need_update = 1;
            } else if (isButtonPressed(2)) {
                status = MAN_ALL_RED;
                traffic_set(1, RED);
                traffic_set(2, RED);
                lcd_need_update = 1;
            } else if (isButtonPressed(0)) {
                status = TUN_INIT;
            }
            break;

        case MAN_GREEN1_RED2:
            traffic_set(1, GREEN);
            traffic_set(2, RED);
            manual_update_sensor_and_lcd("R1:GRN  | R2:RED");

            if (isButtonPressed(1)) {
                status = MAN_AMBER1_RED2;
                traffic_set(1, AMBER);
                traffic_set(2, RED);
                lcd_need_update = 1;
            } else if (isButtonPressed(2)) {
                status = MAN_ALL_RED;
                traffic_set(1, RED);
                traffic_set(2, RED);
                lcd_need_update = 1;
            } else if (isButtonPressed(0)) {
                status = TUN_INIT;
            }
            break;

        case MAN_AMBER1_RED2:
            traffic_set(1, AMBER);
            traffic_set(2, RED);
            manual_update_sensor_and_lcd("R1:AMB  | R2:RED");

            if (isButtonPressed(1)) {
                status = MAN_RED1_GREEN2;
                traffic_set(1, RED);
                traffic_set(2, GREEN);
                lcd_need_update = 1;
            } else if (isButtonPressed(2)) {
                status = MAN_ALL_RED;
                traffic_set(1, RED);
                traffic_set(2, RED);
                lcd_need_update = 1;
            } else if (isButtonPressed(0)) {
                status = TUN_INIT;
            }
            break;

        case MAN_ALL_RED:
            traffic_set(1, RED);
            traffic_set(2, RED);
            manual_update_sensor_and_lcd("R1:RED  | R2:RED");

            // Pressing Button 2 in MAN_ALL_RED returns to MAN_RED1_GREEN2
            if (isButtonPressed(1)) {
                status = MAN_RED1_GREEN2;
                traffic_set(1, RED);
                traffic_set(2, GREEN);
                lcd_need_update = 1;
            } else if (isButtonPressed(2)) {
                // Already in MAN_ALL_RED; consume repeated Button 3 press flag
            } else if (isButtonPressed(0)) {
                status = TUN_INIT;
            }
            break;

        default:
            break;
    }
}

/* --------------------------------------------------------------------------
 * Internal helper: Blink active light color and refresh LCD in Tuning Mode
 * -------------------------------------------------------------------------- */
static void tuning_blink_and_update_lcd(uint8_t color, const char *title) {
    // Timer 2: Blink the light color being tuned at 2Hz (250ms half-period)
    if (timer_flag[2] == 1) {
        setTimer(2, 250);
        tuning_blink = !tuning_blink;
        if (tuning_blink) {
            traffic_set(1, color);
            traffic_set(2, color);
        } else {
            traffic_clear(1);
            traffic_clear(2);
        }
    }

    // Keep periodic DHT20 readings active
    if (timer_flag[1] == 1) {
        setTimer(1, 1000);
        dht20_read();
    }

    // Update LCD when the tuned value changes
    if (lcd_need_update) {
        lcd_need_update = 0;
        char str_line2[17];
        snprintf(str_line2, sizeof(str_line2), "VAL:%02lus (B4:SET)", (unsigned long)temp_val);

        lcd_set_cursor(0, 0);
        lcd_print_string((char *)title);
        lcd_set_cursor(1, 0);
        lcd_print_string(str_line2);
    }
}

/* --------------------------------------------------------------------------
 * MODE 3: TIMING ADJUSTMENT MODE (TUNING MODE)
 * - TUN_INIT -> TUN_RED
 * - TUN_RED / TUN_AMBER / TUN_GREEN:
 *     + Button 1 (single click): Skip saving current light, advance to next stage
 *     + Button 2 (click or hold >= 0.5s): Increase value (Red/Green: [1..99], Amber: [1..9], clamp at max)
 *     + Button 3 (click or hold >= 0.5s): Decrease value (clamp at min = 1)
 *     + Button 4 (single click): Enter *_SAVE stage to save value, then advance to next stage
 * - TUN_AUTO_BALANCE: Enforce Red = Amber + Green; mark invalid if constraint cannot be satisfied
 * - TUN_VALIDATION:
 *     + Valid: Display "VALID" on LCD, apply new durations, and transition to AUTO_INIT
 *     + Invalid: Display "INVALID" on LCD, keep previous durations, and transition to AUTO_INIT
 * -------------------------------------------------------------------------- */
void fsm_tuning_run(void) {
    switch (status) {
        case TUN_INIT:
            draft_red       = time_red;
            draft_amber     = time_amber;
            draft_green     = time_green;
            red_saved       = 0;
            amber_saved     = 0;
            green_saved     = 0;
            tuning_is_valid = 1;
            tuning_blink    = 1;

            temp_val = draft_red;
            if (temp_val < 1)  temp_val = 1;
            if (temp_val > 99) temp_val = 99;

            traffic_set(1, RED);
            traffic_set(2, RED);
            setTimer(2, 250);

            clear_all_button_flags();
            lcd_clear();
            lcd_need_update = 1;

            status = TUN_RED;
            break;

        case TUN_RED:
            tuning_blink_and_update_lcd(RED, "TUNING: RED     ");

            // Button 2 (click or hold 0.5s): Increase within [1..99], clamp at 99
            if (isButtonPressed(1) || isButtonLongPressed(1)) {
                if (temp_val < 99) {
                    temp_val++;
                }
                lcd_need_update = 1;
            }

            // Button 3 (click or hold 0.5s): Decrease within [1..99], clamp at 1
            if (isButtonPressed(2) || isButtonLongPressed(2)) {
                if (temp_val > 1) {
                    temp_val--;
                }
                lcd_need_update = 1;
            }

            // Button 1 (single click only): Advance to TUN_AMBER without saving Red
            if (isButtonPressed(0)) {
                temp_val = draft_amber;
                if (temp_val < 1) temp_val = 1;
                if (temp_val > 9) temp_val = 9;
                clear_all_button_flags();
                lcd_clear();
                lcd_need_update = 1;
                status = TUN_AMBER;
            }
            // Button 4 (single click only): Enter RED_SAVE
            else if (isButtonPressed(3)) {
                status = RED_SAVE;
            }
            break;

        case RED_SAVE:
            draft_red = temp_val;
            red_saved = 1;

            temp_val = draft_amber;
            if (temp_val < 1) temp_val = 1;
            if (temp_val > 9) temp_val = 9;
            clear_all_button_flags();
            lcd_clear();
            lcd_need_update = 1;

            status = TUN_AMBER;
            break;

        case TUN_AMBER:
            tuning_blink_and_update_lcd(AMBER, "TUNING: AMBER   ");

            // Button 2 (click or hold 0.5s): Increase within [1..9], clamp at 9
            if (isButtonPressed(1) || isButtonLongPressed(1)) {
                if (temp_val < 9) {
                    temp_val++;
                }
                lcd_need_update = 1;
            }

            // Button 3 (click or hold 0.5s): Decrease within [1..9], clamp at 1
            if (isButtonPressed(2) || isButtonLongPressed(2)) {
                if (temp_val > 1) {
                    temp_val--;
                }
                lcd_need_update = 1;
            }

            // Button 1 (single click only): Advance to TUN_GREEN without saving Amber
            if (isButtonPressed(0)) {
                temp_val = draft_green;
                if (temp_val < 1)  temp_val = 1;
                if (temp_val > 99) temp_val = 99;
                clear_all_button_flags();
                lcd_clear();
                lcd_need_update = 1;
                status = TUN_GREEN;
            }
            // Button 4 (single click only): Enter AMBER_SAVE
            else if (isButtonPressed(3)) {
                status = AMBER_SAVE;
            }
            break;

        case AMBER_SAVE:
            draft_amber = temp_val;
            amber_saved = 1;

            temp_val = draft_green;
            if (temp_val < 1)  temp_val = 1;
            if (temp_val > 99) temp_val = 99;
            clear_all_button_flags();
            lcd_clear();
            lcd_need_update = 1;

            status = TUN_GREEN;
            break;

        case TUN_GREEN:
            tuning_blink_and_update_lcd(GREEN, "TUNING: GREEN   ");

            // Button 2 (click or hold 0.5s): Increase within [1..99], clamp at 99
            if (isButtonPressed(1) || isButtonLongPressed(1)) {
                if (temp_val < 99) {
                    temp_val++;
                }
                lcd_need_update = 1;
            }

            // Button 3 (click or hold 0.5s): Decrease within [1..99], clamp at 1
            if (isButtonPressed(2) || isButtonLongPressed(2)) {
                if (temp_val > 1) {
                    temp_val--;
                }
                lcd_need_update = 1;
            }

            // Button 1 (single click only): Advance to TUN_AUTO_BALANCE without saving Green
            if (isButtonPressed(0)) {
                clear_all_button_flags();
                status = TUN_AUTO_BALANCE;
            }
            // Button 4 (single click only): Enter GREEN_SAVE
            else if (isButtonPressed(3)) {
                status = GREEN_SAVE;
            }
            break;

        case GREEN_SAVE:
            draft_green = temp_val;
            green_saved = 1;
            clear_all_button_flags();

            status = TUN_AUTO_BALANCE;
            break;

        case TUN_AUTO_BALANCE:
            // Turn off both roads' lights while balancing and validating (prevents both roads staying Green)
            traffic_clear(1);
            traffic_clear(2);
            tuning_is_valid = 1;

            if (red_saved && amber_saved && green_saved) {
                // All 3 durations were explicitly saved: check Red == Amber + Green directly
                if (draft_red != (draft_amber + draft_green)) {
                    tuning_is_valid = 0;
                }
            } else if (red_saved && amber_saved && !green_saved) {
                // Red and Amber saved -> compute Green = Red - Amber (must be in [1..99])
                if (draft_red > draft_amber && (draft_red - draft_amber) <= 99) {
                    draft_green = draft_red - draft_amber;
                } else {
                    tuning_is_valid = 0;
                }
            } else if (red_saved && !amber_saved && green_saved) {
                // Red and Green saved -> compute Amber = Red - Green (must be in [1..9])
                if (draft_red > draft_green && (draft_red - draft_green) <= 9) {
                    draft_amber = draft_red - draft_green;
                } else {
                    tuning_is_valid = 0;
                }
            } else if (!red_saved && amber_saved && green_saved) {
                // Amber and Green saved -> compute Red = Amber + Green (must be in [1..99])
                if ((draft_amber + draft_green) <= 99) {
                    draft_red = draft_amber + draft_green;
                } else {
                    tuning_is_valid = 0;
                }
            } else if (red_saved && !amber_saved && !green_saved) {
                // Only Red saved -> prefer keeping old Amber and setting Green = Red - Amber
                if (draft_red > draft_amber && (draft_red - draft_amber) <= 99) {
                    draft_green = draft_red - draft_amber;
                } else if (draft_red >= 2) {
                    // If Red <= old Amber but Red >= 2, set Amber = 1 and Green = Red - 1
                    draft_amber = 1;
                    draft_green = draft_red - 1;
                } else {
                    // Red == 1 cannot be split into Amber (>=1) + Green (>=1)
                    tuning_is_valid = 0;
                }
            } else if (!red_saved && amber_saved && !green_saved) {
                // Only Amber saved -> compute Red = Amber + old Green
                if ((draft_amber + draft_green) <= 99) {
                    draft_red = draft_amber + draft_green;
                } else if (draft_amber < 99) {
                    draft_green = 99 - draft_amber;
                    draft_red   = 99;
                } else {
                    tuning_is_valid = 0;
                }
            } else if (!red_saved && !amber_saved && green_saved) {
                // Only Green saved -> compute Red = old Amber + Green
                if ((draft_amber + draft_green) <= 99) {
                    draft_red = draft_amber + draft_green;
                } else if (draft_green <= 98 && (99 - draft_green) <= 9) {
                    draft_amber = 99 - draft_green;
                    draft_red   = 99;
                } else {
                    // E.g. Green == 99 requires Red >= 99 + 1 = 100 (> 99, invalid)
                    tuning_is_valid = 0;
                }
            } else {
                // No light was saved: verify current durations are balanced
                if (draft_red != (draft_amber + draft_green)) {
                    tuning_is_valid = 0;
                }
            }

            // Final range check: Red [1..99], Amber [1..9], Green [1..99], and Red == Amber + Green
            if (draft_red < 1 || draft_red > 99 ||
                draft_amber < 1 || draft_amber > 9 ||
                draft_green < 1 || draft_green > 99 ||
                draft_red != (draft_amber + draft_green)) {
                tuning_is_valid = 0;
            }

            // Display result in TUN_VALIDATION for 1.5s before returning to AUTO_INIT
            lcd_clear();
            lcd_need_update = 1;
            setTimer(0, 1500);
            status = TUN_VALIDATION;
            break;

        case TUN_VALIDATION:
            if (lcd_need_update) {
                lcd_need_update = 0;
                char str_line2[17];

                if (tuning_is_valid) {
                    // Valid configuration: commit new durations to global variables
                    time_red   = draft_red;
                    time_amber = draft_amber;
                    time_green = draft_green;

                    lcd_set_cursor(0, 0);
                    lcd_print_string("VALID           ");
                    snprintf(str_line2, sizeof(str_line2), "R:%02lu A:%02lu G:%02lu  ",
                             (unsigned long)time_red, (unsigned long)time_amber, (unsigned long)time_green);
                    lcd_set_cursor(1, 0);
                    lcd_print_string(str_line2);
                } else {
                    // Invalid configuration: display "INVALID" and preserve previous durations
                    lcd_set_cursor(0, 0);
                    lcd_print_string("INVALID         ");
                    snprintf(str_line2, sizeof(str_line2), "R:%02lu A:%02lu G:%02lu  ",
                             (unsigned long)time_red, (unsigned long)time_amber, (unsigned long)time_green);
                    lcd_set_cursor(1, 0);
                    lcd_print_string(str_line2);
                }
            }

            // Return to AUTO_INIT after displaying the validation message
            if (timer_flag[0] == 1) {
                status = AUTO_INIT;
            }
            break;

        default:
            break;
    }
}

/* --------------------------------------------------------------------------
 * MAIN FSM DISPATCHER (Called every 10ms by the Scheduler)
 * -------------------------------------------------------------------------- */
void fsm_run(void) {
    // Pressing or holding USER_BUTTON (PC13) in any mode forces the system into SYS_INIT
    if (isButtonPressed(BTN_USER_RESET) || isButtonHeld(BTN_USER_RESET)) {
        if (status != SYS_INIT) {
            status = SYS_INIT;
            lcd_clear();
            lcd_need_update = 1;
        }
    }

    fsm_automatic_run();
    fsm_manual_run();
    fsm_tuning_run();
}
