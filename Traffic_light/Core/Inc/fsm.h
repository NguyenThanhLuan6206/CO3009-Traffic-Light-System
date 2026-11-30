#ifndef FSM_H
#define FSM_H

#include <stdint.h>

// Các Mode chính của hệ thống (Đầy đủ Automatic, Manual, Tuning theo yêu cầu BTL)
#define MODE_AUTOMATIC      1
#define MODE_MANUAL         2
#define MODE_TUNING_RED     3
#define MODE_TUNING_YELLOW  4
#define MODE_TUNING_GREEN   5

// Khởi tạo trạng thái FSM
void fsm_init(void);

// Hàm FSM chính được Scheduler gọi định kỳ (mỗi 10ms)
void fsm_run(void);

#endif
