void fsm_run(void) {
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

void fsm_automatic_run(void) {
    switch (status) {
        case SYS_INIT:
            time_red   = 5;
            time_amber = 2;
            time_green = 3;
            traffic_set(1, RED);
            traffic_set(2, RED);
            if (!isButtonHeld(BTN_USER_RESET)) {
                clear_all_button_flags();
                status = AUTO_INIT;
            }
            break;

        case AUTO_INIT:
            traffic_set(1, RED);
            traffic_set(2, GREEN);
            count_road1 = (int)time_red;
            count_road2 = (int)time_green;
            setTimer(0, 1000);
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
            if (isButtonPressed(0)) {
                status = MAN_INIT;
            }
            break;

        default:
            break;
    }
}