#include "button.h"
#include "main.h"

/* Muc logic khi nhan: 0 (nut keo len, nhan xuong GND). Doi thanh 1 neu module cua ban nguoc lai. */
#define BUTTON_PRESSED_LEVEL   0

static int button_flag[NO_OF_BUTTONS] = {0};
static GPIO_TypeDef* btn_ports[NO_OF_BUTTONS] = {BTN_1_GPIO_Port, BTN_2_GPIO_Port, BTN_3_GPIO_Port, BTN_4_GPIO_Port};
static uint16_t btn_pins[NO_OF_BUTTONS] = {BTN_1_Pin, BTN_2_Pin, BTN_3_Pin, BTN_4_Pin};

static int KeyReg0[NO_OF_BUTTONS] = {1, 1, 1, 1};
static int KeyReg1[NO_OF_BUTTONS] = {1, 1, 1, 1};
static int KeyReg2[NO_OF_BUTTONS] = {1, 1, 1, 1};
static int KeyReg3[NO_OF_BUTTONS] = {1, 1, 1, 1};   /* trang thai on dinh sau khi chong doi */

void button_init(void) {}

void button_reading(void) {
    for (int i = 0; i < NO_OF_BUTTONS; i++) {
        KeyReg0[i] = KeyReg1[i];
        KeyReg1[i] = KeyReg2[i];
        KeyReg2[i] = (HAL_GPIO_ReadPin(btn_ports[i], btn_pins[i]) == GPIO_PIN_SET) ? 1 : 0;

        if ((KeyReg0[i] == KeyReg1[i]) && (KeyReg1[i] == KeyReg2[i])) {
            if (KeyReg3[i] != KeyReg2[i]) {
                KeyReg3[i] = KeyReg2[i];
                if (KeyReg2[i] == BUTTON_PRESSED_LEVEL) {
                    button_flag[i] = 1;
                }
            }
        }
    }
}

void button_read(void) { button_reading(); }

uint8_t isButtonPressed(uint8_t index) {
    if (index >= NO_OF_BUTTONS) return 0;
    if (button_flag[index] == 1) {
        button_flag[index] = 0;
        return 1;
    }
    return 0;
}

uint8_t isButtonHeld(uint8_t index) {
    if (index >= NO_OF_BUTTONS) return 0;
    return (KeyReg3[index] == BUTTON_PRESSED_LEVEL) ? 1 : 0;
}

void button_clear_flags(void) {
    for (int i = 0; i < NO_OF_BUTTONS; i++) {
        button_flag[i] = 0;
    }
}
