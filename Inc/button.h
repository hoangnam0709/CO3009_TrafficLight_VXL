/*
 * button.h
 *
 *  Created on: 6 thg 11, 2026
 *      Author: cuong
 */

#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include <stdint.h>

#define NO_OF_BUTTONS      4

#define BUTTON_1           0   /* BTN_1 - D7  - PA8 : doi mode        */
#define BUTTON_2           1   /* BTN_2 - D8  - PA9 : tang            */
#define BUTTON_3           2   /* BTN_3 - D9  - PC7 : giam            */
#define BUTTON_4           3   /* BTN_4 - D10 - PB6 : luu (set)       */

void button_init(void);
void button_read(void);                   /* task 10 ms */
void button_reading(void);                /* task 10 ms (ten dung trong main.c) */

uint8_t isButtonPressed(uint8_t index);   /* 1 mot lan moi lan nhan (tu xoa co) */
uint8_t isButtonHeld(uint8_t index);      /* 1 khi nut dang duoc giu on dinh */
void    button_clear_flags(void);         /* bo cac lan nhan chua xu ly (goi khi doi mode) */

#endif /* INC_BUTTON_H_ */
