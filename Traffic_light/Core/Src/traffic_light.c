#include "traffic_light.h"
#include "main.h"

/* --------------------------------------------------------
 * Pin assignment from schematic & signal combination table (Guide Section 3.2):
 * Module 1 (North - South / Road 1): D3 (PB3 - Signal A), D4 (PB5 - Signal B)
 * Module 2 (West - East / Road 2):   D5 (PB4 - Signal A), D6 (PB10 - Signal B)
 *
 * 2-bit Signal Combination Table (Signal A, Signal B):
 * - 00: OFF
 * - 01: YELLOW (AMBER)
 * - 10: GREEN
 * - 11: RED
 * -------------------------------------------------------- */

void traffic_light_init(void) {
    // Default both roads to RED (11) at startup
    set_traffic_light_NS(RED_LIGHT);
    set_traffic_light_WE(RED_LIGHT);
}

// Set light state for Road 1 / North-South (D3 = Signal A, D4 = Signal B)
void set_traffic_light_NS(uint8_t state) {
    switch (state) {
        case RED_LIGHT: // Code 11 (D3=1, D4=1)
            HAL_GPIO_WritePin(D3_GPIO_Port, D3_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(D4_GPIO_Port, D4_Pin, GPIO_PIN_SET);
            break;
        case GREEN_LIGHT: // Code 10 (D3=1, D4=0)
            HAL_GPIO_WritePin(D3_GPIO_Port, D3_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(D4_GPIO_Port, D4_Pin, GPIO_PIN_RESET);
            break;
        case YELLOW_LIGHT: // Code 01 (D3=0, D4=1)
            HAL_GPIO_WritePin(D3_GPIO_Port, D3_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(D4_GPIO_Port, D4_Pin, GPIO_PIN_SET);
            break;
        case OFF_LIGHT: default: // Code 00 (D3=0, D4=0)
            HAL_GPIO_WritePin(D3_GPIO_Port, D3_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(D4_GPIO_Port, D4_Pin, GPIO_PIN_RESET);
            break;
    }
}

// Set light state for Road 2 / West-East (D5 = Signal A, D6 = Signal B)
void set_traffic_light_WE(uint8_t state) {
    switch (state) {
        case RED_LIGHT: // Code 11 (D5=1, D6=1)
            HAL_GPIO_WritePin(D5_GPIO_Port, D5_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(D6_GPIO_Port, D6_Pin, GPIO_PIN_SET);
            break;
        case GREEN_LIGHT: // Code 10 (D5=1, D6=0)
            HAL_GPIO_WritePin(D5_GPIO_Port, D5_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(D6_GPIO_Port, D6_Pin, GPIO_PIN_RESET);
            break;
        case YELLOW_LIGHT: // Code 01 (D5=0, D6=1)
            HAL_GPIO_WritePin(D5_GPIO_Port, D5_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(D6_GPIO_Port, D6_Pin, GPIO_PIN_SET);
            break;
        case OFF_LIGHT: default: // Code 00 (D5=0, D6=0)
            HAL_GPIO_WritePin(D5_GPIO_Port, D5_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(D6_GPIO_Port, D6_Pin, GPIO_PIN_RESET);
            break;
    }
}

// Standard Guide API: traffic_set(road, color) with road = 1 or 2, color = RED / GREEN / AMBER
void traffic_set(uint8_t road, uint8_t color) {
    uint8_t state = OFF_LIGHT;
    if (color == RED) {
        state = RED_LIGHT;
    } else if (color == GREEN) {
        state = GREEN_LIGHT;
    } else if (color == AMBER) {
        state = YELLOW_LIGHT;
    }

    if (road == 1) {
        set_traffic_light_NS(state);
    } else if (road == 2) {
        set_traffic_light_WE(state);
    }
}

// Turn off lights for a given road (road = 1 or 2)
void traffic_clear(uint8_t road) {
    if (road == 1) {
        set_traffic_light_NS(OFF_LIGHT);
    } else if (road == 2) {
        set_traffic_light_WE(OFF_LIGHT);
    }
}
