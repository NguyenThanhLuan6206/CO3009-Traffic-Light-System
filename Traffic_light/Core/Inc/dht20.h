#ifndef DHT20_H
#define DHT20_H

#include <stdint.h>

// Initialize the DHT20 sensor
void dht20_init(void);

// Communicate via I2C to trigger/read sensor data (called periodically by Timer/Scheduler)
void dht20_read(void);

// Get the latest converted temperature (Celsius) and relative humidity (%)
float dht20_get_temperature(void);
float dht20_get_humidity(void);

#endif
