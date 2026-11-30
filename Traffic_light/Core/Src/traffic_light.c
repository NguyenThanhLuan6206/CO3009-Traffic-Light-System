#include "traffic_light.h"
#include "main.h"

/* --------------------------------------------------------
 * Cấu hình chân điều khiển từ sơ đồ Schematic & Bảng trạng thái thực tế (Mục 3.2):
 * Cụm 1 (Bắc - Nam / Road 1): Chân D3 (PB3 - Signal A), D4 (PB5 - Signal B)
 * Cụm 2 (Đông - Tây / Road 2): Chân D5 (PB4 - Signal A), D6 (PB10 - Signal B)
 *
 * Bảng tổ hợp tín hiệu (Signal A, Signal B):
 * - 00: OFF
 * - 01: YELLOW (AMBER)
 * - 10: GREEN
 * - 11: RED
 * -------------------------------------------------------- */

void traffic_light_init(void) {
    // Đặt mặc định đưa cả 2 cụm về trạng thái Đỏ (11)
    set_traffic_light_NS(RED_LIGHT);
    set_traffic_light_WE(RED_LIGHT);
}

// Bảng trạng thái tín hiệu cho cụm Bắc - Nam (Road 1: D3 = Signal A, D4 = Signal B)
void set_traffic_light_NS(uint8_t state) {
    switch (state) {
        case RED_LIGHT: // Mã 11 (D3=1, D4=1)
            HAL_GPIO_WritePin(D3_GPIO_Port, D3_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(D4_GPIO_Port, D4_Pin, GPIO_PIN_SET);
            break;
        case GREEN_LIGHT: // Mã 10 (D3=1, D4=0)
            HAL_GPIO_WritePin(D3_GPIO_Port, D3_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(D4_GPIO_Port, D4_Pin, GPIO_PIN_RESET);
            break;
        case YELLOW_LIGHT: // Mã 01 (D3=0, D4=1)
            HAL_GPIO_WritePin(D3_GPIO_Port, D3_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(D4_GPIO_Port, D4_Pin, GPIO_PIN_SET);
            break;
        case OFF_LIGHT: default: // Mã 00 (D3=0, D4=0)
            HAL_GPIO_WritePin(D3_GPIO_Port, D3_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(D4_GPIO_Port, D4_Pin, GPIO_PIN_RESET);
            break;
    }
}

// Bảng trạng thái tín hiệu cho cụm Đông - Tây (Road 2: D5 = Signal A, D6 = Signal B)
void set_traffic_light_WE(uint8_t state) {
    switch (state) {
        case RED_LIGHT: // Mã 11 (D5=1, D6=1)
            HAL_GPIO_WritePin(D5_GPIO_Port, D5_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(D6_GPIO_Port, D6_Pin, GPIO_PIN_SET);
            break;
        case GREEN_LIGHT: // Mã 10 (D5=1, D6=0)
            HAL_GPIO_WritePin(D5_GPIO_Port, D5_Pin, GPIO_PIN_SET);
            HAL_GPIO_WritePin(D6_GPIO_Port, D6_Pin, GPIO_PIN_RESET);
            break;
        case YELLOW_LIGHT: // Mã 01 (D5=0, D6=1)
            HAL_GPIO_WritePin(D5_GPIO_Port, D5_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(D6_GPIO_Port, D6_Pin, GPIO_PIN_SET);
            break;
        case OFF_LIGHT: default: // Mã 00 (D5=0, D6=0)
            HAL_GPIO_WritePin(D5_GPIO_Port, D5_Pin, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(D6_GPIO_Port, D6_Pin, GPIO_PIN_RESET);
            break;
    }
}

// Hàm chuẩn theo Guide: traffic_set(road, color) với road = 1 hoặc 2, color = RED / GREEN / AMBER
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

// Hàm tắt đèn của một tuyến đường (road = 1 hoặc 2)
void traffic_clear(uint8_t road) {
    if (road == 1) {
        set_traffic_light_NS(OFF_LIGHT);
    } else if (road == 2) {
        set_traffic_light_WE(OFF_LIGHT);
    }
}
