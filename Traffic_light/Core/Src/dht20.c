#include "dht20.h"
#include "main.h"

extern I2C_HandleTypeDef hi2c1;
#define DHT20_ADDR (0x38 << 1) // Địa chỉ I2C của DHT20

static float temperature = 0.0f;
static float humidity = 0.0f;
static uint8_t dht20_state = 0; // 0: gửi lệnh đo (Trigger), 1: đọc kết quả (Read)

void dht20_init(void) {
    uint8_t read_buf[1];
    HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, read_buf, 1, 100);
    dht20_state = 0;
}

// Hàm đọc DHT20 không dùng HAL_Delay (non-blocking cho Scheduler)
// Gọi định kỳ bởi Timer/Scheduler (ví dụ mỗi 1s):
// - Lần gọi 1 (state 0): gửi lệnh bắt đầu đo (0xAC, 0x33, 0x00)
// - Lần gọi 2 (state 1, sau >= 80ms): đọc 7 byte kết quả và tính nhiệt độ, độ ẩm
void dht20_read(void) {
    if (dht20_state == 0) {
        uint8_t send_buf[3] = {0xAC, 0x33, 0x00};
        if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, send_buf, 3, 50) == HAL_OK) {
            dht20_state = 1;
        }
    } else {
        uint8_t read_buf[7];
        if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, read_buf, 7, 50) == HAL_OK) {
            if ((read_buf[0] & 0x80) == 0) { // Kiểm tra bit bận (busy bit == 0)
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
