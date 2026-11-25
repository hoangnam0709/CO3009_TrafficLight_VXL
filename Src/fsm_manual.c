#include "fsm_manual.h"
#include "global.h"
#include "button.h"
#include "traffic_light.h"

void fsm_manual_run(void) {
    if (status != MAN_RED_GREEN && status != MAN_RED_AMBER &&
        status != MAN_GREEN_RED && status != MAN_AMBER_RED) {
        return;
    }

    switch (status) {
        case MAN_RED_GREEN:
            traffic_set(ROAD_1, RED); traffic_set(ROAD_2, GREEN);
            if (isButtonPressed(BUTTON_2)) status = MAN_RED_AMBER;
            break;
        case MAN_RED_AMBER:
            traffic_set(ROAD_1, RED); traffic_set(ROAD_2, AMBER);
            if (isButtonPressed(BUTTON_2)) status = MAN_GREEN_RED;
            break;
        case MAN_GREEN_RED:
            traffic_set(ROAD_1, GREEN); traffic_set(ROAD_2, RED);
            if (isButtonPressed(BUTTON_2)) status = MAN_AMBER_RED;
            break;
        case MAN_AMBER_RED:
            traffic_set(ROAD_1, AMBER); traffic_set(ROAD_2, RED);
            if (isButtonPressed(BUTTON_2)) status = MAN_RED_GREEN;
            break;
        default:
            break;
    }

    /* BTN1: thoat Manual -> ve Automatic (INIT khoi tao lai tu pha dau voi time_* hien tai) */
    if (isButtonPressed(BUTTON_1)) {
        button_clear_flags();
        status = INIT;
    }
}
