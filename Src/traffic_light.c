#include "traffic_light.h"
#include "main.h"

static uint8_t tl_state[3] = {0, 0, 0};

/* Bang ma tin hieu (A, B) -> mau den that (da do tren phan cung):
 *   Do   : A=1 B=1
 *   Xanh : A=1 B=0
 *   Vang : A=0 B=1
 *   Tat  : A=0 B=0
 */
static void traffic_write(GPIO_TypeDef *port_a, uint16_t pin_a,
                          GPIO_TypeDef *port_b, uint16_t pin_b,
                          uint8_t color) {
    GPIO_PinState a = GPIO_PIN_RESET;
    GPIO_PinState b = GPIO_PIN_RESET;

    switch (color) {
        case RED:   a = GPIO_PIN_SET;   b = GPIO_PIN_SET;   break;
        case GREEN: a = GPIO_PIN_SET;   b = GPIO_PIN_RESET; break;
        case AMBER: a = GPIO_PIN_RESET; b = GPIO_PIN_SET;   break;
        default:    break;   /* OFF */
    }
    HAL_GPIO_WritePin(port_a, pin_a, a);
    HAL_GPIO_WritePin(port_b, pin_b, b);
}

void traffic_set(uint8_t road, uint8_t color) {
    if (road != ROAD_1 && road != ROAD_2) return;
    tl_state[road] = color;

    if (road == ROAD_1) {
        traffic_write(TL1_A_GPIO_Port, TL1_A_Pin, TL1_B_GPIO_Port, TL1_B_Pin, color);
    } else {
        traffic_write(TL2_A_GPIO_Port, TL2_A_Pin, TL2_B_GPIO_Port, TL2_B_Pin, color);
    }
}

uint8_t traffic_get(uint8_t road) {
    if (road != ROAD_1 && road != ROAD_2) return 0;
    return tl_state[road];
}
