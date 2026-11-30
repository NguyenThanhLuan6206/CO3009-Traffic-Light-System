#ifndef TRAFFIC_LIGHT_H
#define TRAFFIC_LIGHT_H

#include <stdint.h>
#include "global.h" // Để lấy định nghĩa RED, GREEN, AMBER

// Định nghĩa các trạng thái đèn cho hàm set_traffic_light_NS / WE
#define OFF_LIGHT       0
#define RED_LIGHT       1
#define YELLOW_LIGHT    2
#define GREEN_LIGHT     3

// Khởi tạo trạng thái đèn giao thông ban đầu
void traffic_light_init(void);

// Cài đặt trạng thái đèn cho từng cụm (NS: Cụm 1 - D3/D4, WE: Cụm 2 - D5/D6)
void set_traffic_light_NS(uint8_t state);
void set_traffic_light_WE(uint8_t state);

// Hàm cài đặt trạng thái đèn theo chuẩn Guide (road: 1 hoặc 2; color: RED, GREEN, AMBER)
// Ví dụ: traffic_set(1, RED)
void traffic_set(uint8_t road, uint8_t color);

// Hàm tắt toàn bộ đèn của một tuyến đường (road: 1 hoặc 2)
void traffic_clear(uint8_t road);

#endif
