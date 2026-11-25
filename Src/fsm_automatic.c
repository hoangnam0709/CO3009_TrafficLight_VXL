#include "fsm_automatic.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"

/*
 * Mode 1 - Automatic. Chu ky day du (vi du R=7, G=5, A=2):
 *   R1 G2 (G giay) -> R1 A2 (A giay) -> G1 R2 (G giay) -> A1 R2 (A giay) -> lap lai
 *   => moi duong: Do 7s = Xanh 5s + Vang 2s cua duong kia, khong bao gio 2 duong cung Xanh.
 *
 * Nhan BTN1 -> sang Mode 2 (tuning Do).
 */

/* Dem nguoc moi 1 giay cho LCD */
static void auto_countdown_tick(void) {
    if (timer_flag[1] == 1) {
        setTimer(1, 1000);
        if (road1_countdown > 1) road1_countdown--;
        if (road2_countdown > 1) road2_countdown--;
    }
}

/* Roi Automatic: dung timer, bo cac lan nhan cu, vao Mode 2 */
static void auto_go_tuning(void) {
    clearTimer(0);
    clearTimer(1);
    button_clear_flags();
    status = TUNE_RED;
}

void fsm_automatic_run(void) {
    switch (status) {
        case INIT:
            traffic_set(ROAD_1, LIGHT_OFF);
            traffic_set(ROAD_2, LIGHT_OFF);
            button_clear_flags();

            status = AUTO_RED_GREEN;
            road1_countdown = time_red;
            road2_countdown = time_green;
            traffic_set(ROAD_1, LIGHT_RED);
            traffic_set(ROAD_2, LIGHT_GREEN);

            setTimer(0, time_green * 1000); // Timer 0: thoi gian pha hien tai
            setTimer(1, 1000);              // Timer 1: nhip dem nguoc 1 giay
            break;

        case AUTO_RED_GREEN:
            traffic_set(ROAD_1, LIGHT_RED);
            traffic_set(ROAD_2, LIGHT_GREEN);
            auto_countdown_tick();

            if (timer_flag[0] == 1) {
                status = AUTO_RED_AMBER;
                road1_countdown = time_amber;
                road2_countdown = time_amber;
                setTimer(0, time_amber * 1000);
                setTimer(1, 1000);
            }
            if (isButtonPressed(BUTTON_1)) auto_go_tuning();
            break;

        case AUTO_RED_AMBER:
            traffic_set(ROAD_1, LIGHT_RED);
            traffic_set(ROAD_2, LIGHT_AMBER);
            auto_countdown_tick();

            if (timer_flag[0] == 1) {
                status = AUTO_GREEN_RED;
                road1_countdown = time_green;
                road2_countdown = time_red;
                setTimer(0, time_green * 1000);
                setTimer(1, 1000);
            }
            if (isButtonPressed(BUTTON_1)) auto_go_tuning();
            break;

        case AUTO_GREEN_RED:
            traffic_set(ROAD_1, LIGHT_GREEN);
            traffic_set(ROAD_2, LIGHT_RED);
            auto_countdown_tick();

            if (timer_flag[0] == 1) {
                status = AUTO_AMBER_RED;
                road1_countdown = time_amber;
                road2_countdown = time_amber;
                setTimer(0, time_amber * 1000);
                setTimer(1, 1000);
            }
            if (isButtonPressed(BUTTON_1)) auto_go_tuning();
            break;

        case AUTO_AMBER_RED:
            traffic_set(ROAD_1, LIGHT_AMBER);
            traffic_set(ROAD_2, LIGHT_RED);
            auto_countdown_tick();

            if (timer_flag[0] == 1) {
                status = AUTO_RED_GREEN;
                road1_countdown = time_red;
                road2_countdown = time_green;
                setTimer(0, time_green * 1000);
                setTimer(1, 1000);
            }
            if (isButtonPressed(BUTTON_1)) auto_go_tuning();
            break;

        default:
            break;
    }
}
