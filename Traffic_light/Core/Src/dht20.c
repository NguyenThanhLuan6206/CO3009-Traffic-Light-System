#include "dht20.h"
#include "main.h"

extern I2C_HandleTypeDef hi2c1;
#define DHT20_ADDR (0x38 << 1) // 8-bit shifted I2C address of the DHT20 sensor (7-bit: 0x38)

static float temperature = 0.0f;
static float humidity = 0.0f;
static uint8_t dht20_state = 0; // 0: trigger measurement, 1: read measurement result

void dht20_init(void) {
    uint8_t read_buf[1];
    HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, read_buf, 1, 100);
    dht20_state = 0;
}

// Non-blocking DHT20 read routine (avoids HAL_Delay in Scheduler tasks)
// Called periodically every 1s by Software Timer / Scheduler:
// - Call 1 (state 0): send trigger measurement command (0xAC, 0x33, 0x00)
// - Call 2 (state 1, >= 80ms later): read 7-byte response and compute temperature & humidity
void dht20_read(void) {
    if (dht20_state == 0) {
        uint8_t send_buf[3] = {0xAC, 0x33, 0x00};
        if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, send_buf, 3, 50) == HAL_OK) {
            dht20_state = 1;
        }
    } else {
        uint8_t read_buf[7];
        if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, read_buf, 7, 50) == HAL_OK) {
            if ((read_buf[0] & 0x80) == 0) { // Check busy bit (bit 7 == 0 means data is ready)
                uint32_t raw_humidity = ((uint32_t)read_buf[1] << 12) | ((uint32_t)read_buf[2] << 4) | ((uint32_t)read_buf[3] >> 4);
                uint32_t raw_temperature = (((uint32_t)read_buf[3] & 0x0F) << 16) | ((uint32_t)read_buf[4] << 8) | (uint32_t)read_buf[5];

                humidity = ((float)raw_humidity / 1048576.0f) * 100.0f;
                temperature = ((float)raw_temperature / 1048576.0f) * 200.0f - 50.0f;
            }
        }
        dht20_state = 0;
    }
}

float dht20_get_temperature(void) {
    return temperature;
}

float dht20_get_humidity(void) {
    return humidity;
}
