#include "fsm.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"
#include "dht20.h"
#include <stdio.h>

// Biến quản lý Chế độ (Mode) hiện tại
static uint8_t system_mode = MODE_AUTOMATIC;

// Thời gian mặc định cho các đèn (Đơn vị: Giây)
// Ràng buộc an toàn: red_duration = green_duration + yellow_duration
static uint8_t red_duration = 5;
static uint8_t yellow_duration = 2;
static uint8_t green_duration = 3;

// Giá trị tạm dùng khi Tinh chỉnh (Tuning)
static uint8_t temp_duration = 0;

// 4 trạng thái kết hợp của 2 tuyến đường (Đảm bảo KHÔNG BAO GIỜ 2 đường cùng Xanh)
typedef enum {
    PHASE_RED1_GREEN2 = 0,
    PHASE_RED1_YELLOW2,
    PHASE_GREEN1_RED2,
    PHASE_YELLOW1_RED2
} IntersectionPhase;

static IntersectionPhase current_phase = PHASE_RED1_GREEN2;

// Biến đếm ngược hiển thị ra LCD (Đơn vị: Giây)
static int count_ns = 0;
static int count_we = 0;

// Cờ yêu cầu cập nhật LCD (Tránh ghi I2C liên tục mỗi 10ms làm nghẽn bus)
static uint8_t lcd_need_update = 1;

/* --------------------------------------------------------------------------
 * Hàm nội bộ: Áp dụng màu đèn cho 2 tuyến đường dựa trên pha hiện tại
 * -------------------------------------------------------------------------- */
static void apply_phase_lights(IntersectionPhase phase) {
    switch (phase) {
        case PHASE_RED1_GREEN2:
            set_traffic_light_NS(RED_LIGHT);
            set_traffic_light_WE(GREEN_LIGHT);
            break;
        case PHASE_RED1_YELLOW2:
            set_traffic_light_NS(RED_LIGHT);
            set_traffic_light_WE(YELLOW_LIGHT);
            break;
        case PHASE_GREEN1_RED2:
            set_traffic_light_NS(GREEN_LIGHT);
            set_traffic_light_WE(RED_LIGHT);
            break;
        case PHASE_YELLOW1_RED2:
            set_traffic_light_NS(YELLOW_LIGHT);
            set_traffic_light_WE(RED_LIGHT);
            break;
    }
}

/* --------------------------------------------------------------------------
 * Hàm nội bộ: Khởi tạo lại chu kỳ đèn Tự động từ đầu
 * -------------------------------------------------------------------------- */
static void start_automatic_mode(void) {
    system_mode = MODE_AUTOMATIC;
    current_phase = PHASE_RED1_GREEN2;

    count_ns = red_duration;
    count_we = green_duration;

    apply_phase_lights(current_phase);

    // Timer 0: Chu kỳ 1s đếm ngược thời gian đèn
    setTimer(0, 1000);

    // Timer 1: Chu kỳ 1s cho DHT20 (1s trigger, 1s read -> cập nhật mỗi 2s không dùng HAL_Delay)
    setTimer(1, 1000);

    lcd_clear();
    lcd_need_update = 1;
}

/* --------------------------------------------------------------------------
 * HÀM KHỞI TẠO (fsm_init)
 * -------------------------------------------------------------------------- */
void fsm_init(void) {
    lcd_init();
    dht20_init();
    start_automatic_mode();
}

/* --------------------------------------------------------------------------
 * XỬ LÝ MODE 1: TỰ ĐỘNG (MODE_AUTOMATIC)
 * -------------------------------------------------------------------------- */
static void fsm_automatic_run(void) {
    // 1. Cập nhật đếm ngược mỗi 1 Giây (dựa vào Timer 0)
    if (timer_flag[0] == 1) {
        setTimer(0, 1000);

        count_ns--;
        count_we--;

        // Chuyển pha dựa trên trạng thái kết hợp của 2 đường
        switch (current_phase) {
            case PHASE_RED1_GREEN2:
                if (count_we <= 0) {
                    current_phase = PHASE_RED1_YELLOW2;
                    count_we = yellow_duration;
                    if (count_ns <= 0) count_ns = yellow_duration;
                    apply_phase_lights(current_phase);
                }
                break;

            case PHASE_RED1_YELLOW2:
                if (count_we <= 0 || count_ns <= 0) {
                    current_phase = PHASE_GREEN1_RED2;
                    count_ns = green_duration;
                    count_we = red_duration;
                    apply_phase_lights(current_phase);
                }
                break;

            case PHASE_GREEN1_RED2:
                if (count_ns <= 0) {
                    current_phase = PHASE_YELLOW1_RED2;
                    count_ns = yellow_duration;
                    if (count_we <= 0) count_we = yellow_duration;
                    apply_phase_lights(current_phase);
                }
                break;

            case PHASE_YELLOW1_RED2:
                if (count_ns <= 0 || count_we <= 0) {
                    current_phase = PHASE_RED1_GREEN2;
                    count_ns = red_duration;
                    count_we = green_duration;
                    apply_phase_lights(current_phase);
                }
                break;
        }

        lcd_need_update = 1;
    }

    // 2. Đọc cảm biến DHT20 định kỳ (dựa vào Timer 1)
    if (timer_flag[1] == 1) {
        setTimer(1, 1000);
        dht20_read();
        lcd_need_update = 1;
    }

    // 3. Hiển thị lên màn hình LCD (chỉ ghi I2C khi có thay đổi dữ liệu)
    if (lcd_need_update) {
        lcd_need_update = 0;
        char str_line1[17];
        char str_line2[17];

        // Dòng 1: Đếm ngược tín hiệu đèn 2 hướng
        snprintf(str_line1, sizeof(str_line1), "NS:%02ds | WE:%02ds ", count_ns, count_we);
        // Dòng 2: Nhiệt độ và Độ ẩm từ DHT20
        int temp_int = (int)dht20_get_temperature();
        int hum_int  = (int)dht20_get_humidity();
        snprintf(str_line2, sizeof(str_line2), "T:%02dC  | H:%02d%%  ", temp_int, hum_int);

        lcd_set_cursor(0, 0);
        lcd_print_string(str_line1);
        lcd_set_cursor(1, 0);
        lcd_print_string(str_line2);
    }

    // 4. Nhấn Button 1 (D7 - index 0): Chuyển sang Mode Thủ công (MODE_MANUAL)
    if (isButtonPressed(0)) {
        system_mode = MODE_MANUAL;
        apply_phase_lights(current_phase);
        lcd_clear();
        lcd_need_update = 1;
    }
}

/* --------------------------------------------------------------------------
 * XỬ LÝ MODE 2: THỦ CÔNG (MODE_MANUAL)
 * - Button 1 (index 0): Chuyển sang Mode Tuning Red
 * - Button 2 (index 1): Chuyển pha đèn giao thông tiếp theo bằng tay
 * -------------------------------------------------------------------------- */
static void fsm_manual_run(void) {
    // Nhấn Button 2 (D8 - index 1) để đổi trạng thái đèn giữa các pha an toàn
    if (isButtonPressed(1)) {
        current_phase = (IntersectionPhase)((current_phase + 1) % 4);
        apply_phase_lights(current_phase);
        lcd_need_update = 1;
    }

    // Vẫn cập nhật DHT20 định kỳ
    if (timer_flag[1] == 1) {
        setTimer(1, 1000);
        dht20_read();
    }

    if (lcd_need_update) {
        lcd_need_update = 0;
        char str_line2[17];

        lcd_set_cursor(0, 0);
        lcd_print_string("MODE: MANUAL    ");

        switch (current_phase) {
            case PHASE_RED1_GREEN2:
                snprintf(str_line2, sizeof(str_line2), "NS:RED  | WE:GRN");
                break;
            case PHASE_RED1_YELLOW2:
                snprintf(str_line2, sizeof(str_line2), "NS:RED  | WE:YEL");
                break;
            case PHASE_GREEN1_RED2:
                snprintf(str_line2, sizeof(str_line2), "NS:GRN  | WE:RED");
                break;
            case PHASE_YELLOW1_RED2:
                snprintf(str_line2, sizeof(str_line2), "NS:YEL  | WE:RED");
                break;
        }
        lcd_set_cursor(1, 0);
        lcd_print_string(str_line2);
    }

    // Nhấn Button 1 (D7 - index 0): Chuyển sang Mode Tinh chỉnh Đèn Đỏ
    if (isButtonPressed(0)) {
        system_mode = MODE_TUNING_RED;
        temp_duration = red_duration;
        setTimer(2, 250); // Timer 2 dùng để nhấp nháy LED 2Hz trong Tuning mode
        lcd_clear();
        lcd_need_update = 1;
    }
}

/* --------------------------------------------------------------------------
 * XỬ LÝ MODE 3, 4, 5: TINH CHỈNH THỜI GIAN (MODE_TUNING)
 * - Button 1 (index 0): Chuyển qua lại TUNING_RED -> TUNING_YELLOW -> TUNING_GREEN -> AUTOMATIC
 * - Button 2 (index 1): Tăng giá trị (1..99s, hỗ trợ nhấn giữ)
 * - Button 3 (index 2): Giảm giá trị (1..99s, hỗ trợ nhấn giữ)
 * - Button 4 (index 3): Lưu giá trị (SET / CONFIRM) và tự động cân bằng Red = Green + Yellow
 * -------------------------------------------------------------------------- */
static void fsm_tuning_run(void) {
    // 1. Timer nhấp nháy LED hiển thị trạng thái đang tinh chỉnh (250ms)
    if (timer_flag[2] == 1) {
        setTimer(2, 250);

        static uint8_t toggle = 0;
        toggle = !toggle;

        if (system_mode == MODE_TUNING_RED) {
            set_traffic_light_NS(toggle ? RED_LIGHT : OFF_LIGHT);
            set_traffic_light_WE(toggle ? RED_LIGHT : OFF_LIGHT);
        } else if (system_mode == MODE_TUNING_YELLOW) {
            set_traffic_light_NS(toggle ? YELLOW_LIGHT : OFF_LIGHT);
            set_traffic_light_WE(toggle ? YELLOW_LIGHT : OFF_LIGHT);
        } else if (system_mode == MODE_TUNING_GREEN) {
            set_traffic_light_NS(toggle ? GREEN_LIGHT : OFF_LIGHT);
            set_traffic_light_WE(toggle ? GREEN_LIGHT : OFF_LIGHT);
        }
    }

    // 2. Xử lý Nút 2 (D8 - index 1): Tăng thời gian
    if (isButtonPressed(1) || isButtonLongPressed(1)) {
        temp_duration++;
        if (temp_duration > 99) temp_duration = 1;
        lcd_need_update = 1;
    }

    // 3. Xử lý Nút 3 (D9 - index 2): Giảm thời gian (hoặc Lưu nếu chỉ dùng 3 nút)
    if (isButtonPressed(2) || isButtonLongPressed(2)) {
        if (temp_duration > 1) {
            temp_duration--;
        } else {
            temp_duration = 99;
        }
        lcd_need_update = 1;
    }

    // 4. Xử lý Nút 4 (D10 - index 3): Lưu giá trị (CONFIRM) và ràng buộc Red = Green + Yellow
    if (isButtonPressed(3)) {
        if (system_mode == MODE_TUNING_RED) {
            // Đảm bảo Red >= 2 để Green >= 1 và Yellow >= 1
            if (temp_duration < 2) temp_duration = 2;
            red_duration = temp_duration;
            if (red_duration <= yellow_duration) {
                yellow_duration = 1;
            }
            green_duration = red_duration - yellow_duration;
        } else if (system_mode == MODE_TUNING_YELLOW) {
            yellow_duration = temp_duration;
            if ( (uint16_t)green_duration + yellow_duration > 99 ) {
                green_duration = 99 - yellow_duration;
                if (green_duration < 1) green_duration = 1;
            }
            red_duration = green_duration + yellow_duration;
        } else if (system_mode == MODE_TUNING_GREEN) {
            green_duration = temp_duration;
            if ( (uint16_t)green_duration + yellow_duration > 99 ) {
                yellow_duration = 99 - green_duration;
                if (yellow_duration < 1) yellow_duration = 1;
            }
            red_duration = green_duration + yellow_duration;
        }
        lcd_need_update = 1;
    }

    // 5. Cập nhật màn hình LCD khi có thay đổi
    if (lcd_need_update) {
        lcd_need_update = 0;
        char str_line1[17];
        char str_line2[17];

        if (system_mode == MODE_TUNING_RED) {
            snprintf(str_line1, sizeof(str_line1), "MODE: TUNING RED");
        } else if (system_mode == MODE_TUNING_YELLOW) {
            snprintf(str_line1, sizeof(str_line1), "MODE: TUNING YEL");
        } else {
            snprintf(str_line1, sizeof(str_line1), "MODE: TUNING GRN");
        }

        snprintf(str_line2, sizeof(str_line2), "VAL:%02ds (B4:SET)", temp_duration);

        lcd_set_cursor(0, 0);
        lcd_print_string(str_line1);
        lcd_set_cursor(1, 0);
        lcd_print_string(str_line2);
    }

    // 6. Xử lý Nút 1 (D7 - index 0): Chuyển Mode tiếp theo
    if (isButtonPressed(0)) {
        if (system_mode == MODE_TUNING_RED) {
            system_mode = MODE_TUNING_YELLOW;
            temp_duration = yellow_duration;
            lcd_clear();
            lcd_need_update = 1;
        } else if (system_mode == MODE_TUNING_YELLOW) {
            system_mode = MODE_TUNING_GREEN;
            temp_duration = green_duration;
            lcd_clear();
            lcd_need_update = 1;
        } else if (system_mode == MODE_TUNING_GREEN) {
            // Quay về Mode 1 Tự động
            start_automatic_mode();
        }
    }
}

/* --------------------------------------------------------------------------
 * HÀM CHẠY FSM TỔNG THỂ (Được Scheduler Dispatch mỗi 10ms)
 * -------------------------------------------------------------------------- */
void fsm_run(void) {
    switch (system_mode) {
        case MODE_AUTOMATIC:
            fsm_automatic_run();
            break;

        case MODE_MANUAL:
            fsm_manual_run();
            break;

        case MODE_TUNING_RED:
        case MODE_TUNING_YELLOW:
        case MODE_TUNING_GREEN:
            fsm_tuning_run();
            break;

        default:
            start_automatic_mode();
            break;
    }
}
