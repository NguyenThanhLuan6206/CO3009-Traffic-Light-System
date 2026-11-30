#ifndef TRAFFIC_LIGHT_H
#define TRAFFIC_LIGHT_H

#include <stdint.h>
#include "global.h" // For RED, GREEN, AMBER color definitions

// Internal light state definitions for set_traffic_light_NS / WE
#define OFF_LIGHT       0
#define RED_LIGHT       1
#define YELLOW_LIGHT    2
#define GREEN_LIGHT     3

// Initialize traffic light outputs
void traffic_light_init(void);

// Set light state for each direction (NS: Road 1 - D3/D4, WE: Road 2 - D5/D6)
void set_traffic_light_NS(uint8_t state);
void set_traffic_light_WE(uint8_t state);

// Set traffic light state by road index (road: 1 or 2; color: RED, GREEN, AMBER)
// Example: traffic_set(1, RED)
void traffic_set(uint8_t road, uint8_t color);

// Turn off all lights for a specific road (road: 1 or 2)
void traffic_clear(uint8_t road);

#endif
