/*
 * fsm_tuning.h
 *
 *  Created on: Nov 4, 2026
 *      Author: Duy
 */

#ifndef INC_FSM_TUNING_H_
#define INC_FSM_TUNING_H_

#include "main.h"
#include "global.h"
#include <stdint.h>

/*
 * Cac mode:
 *   Mode 1 : Automatic (fsm_automatic)
 *   Mode 2 : sua thoi gian DO     (status = TUNE_RED)   - 2 duong cung sang DO
 *   Mode 3 : sua thoi gian VANG   (status = TUNE_AMBER) - 2 duong cung sang VANG
 *   Mode 4 : sua thoi gian XANH   (status = TUNE_GREEN) - 2 duong cung sang XANH
 *
 * Nut:
 *   BTN1 : doi mode (1 -> 2 -> 3 -> 4 -> 1). Doi mode se bo thay doi chua luu.
 *   BTN2 : tang gia tri (giu > 1s: tu lap)
 *   BTN3 : giam gia tri (giu > 1s: tu lap)
 *   BTN4 : luu gia tri (set)
 *
 * Rang buoc (2 duong dung chung mot bo thoi gian):  RED = GREEN + AMBER, moi gia tri 1..99
 *   Sua Do   -> Xanh = Do - Vang  (Do khong the < Vang + 1)
 *   Sua Vang/Xanh -> Do = Xanh + Vang (khong vuot 99)
 * => gia tri luon hop le, BTN4 luu duoc.
 */

/* ------------------------------- Gioi han -------------------------------- */
#define TUNE_GREEN_MIN      1
#define TUNE_GREEN_MAX      98
#define TUNE_AMBER_MIN      1
#define TUNE_AMBER_MAX      98
#define TUNE_RED_MIN        (TUNE_GREEN_MIN + TUNE_AMBER_MIN)   /* 2  */
#define TUNE_RED_MAX        99

/* ------------------------------ Chi so nut ------------------------------- */
#define TUNE_BTN_MODE       BUTTON_1
#define TUNE_BTN_INC        BUTTON_2
#define TUNE_BTN_DEC        BUTTON_3
#define TUNE_BTN_SET        BUTTON_4

/* --------------------------------- API ----------------------------------- */
void    fsm_tuning_run(void);        /* task 10 ms cua scheduler */
void    fsm_tuning_enter(void);      /* bat dau phien tinh chinh (tu goi tu fsm_tuning_run) */
void    fsm_tuning_exit(void);       /* thoat ve Automatic: 2 duong Do, status = INIT */
uint8_t fsm_tuning_is_active(void);
void    fsm_tuning_display(void);    /* ve lai LCD */

/* Gia tri nhap dang chinh */
extern int tune_draft_green;
extern int tune_draft_amber;
extern int tune_draft_red;

#endif /* INC_FSM_TUNING_H_ */
