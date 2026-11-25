/*
 * fsm_tuning.c
 *
 *  Created on: Nov 4, 2026
 *      Author: Duy
 */

#include "fsm_tuning.h"
#include "lcd.h"
#include "button.h"
#include "traffic_light.h"

/*
 * Mode 2/3/4: sua Do / Vang / Xanh.
 *   BTN1 : doi mode (Do -> Vang -> Xanh -> Automatic)
 *   BTN2 : +1   BTN3 : -1   (giu > 1 s: lap moi 0.2 s)
 *   BTN4 : luu
 * Khong goi HAL: chi dung traffic_set(), button va lcd_*.
 */

#define TUNE_REPEAT_START   100u    /* 100 tick x 10 ms = 1 s truoc khi tu lap */
#define TUNE_REPEAT_STEP    20u     /* 20 tick = 0.2 s moi lan lap */

/* ---------------------------- Bien noi bo -------------------------------- */
int tune_draft_green = 5;
int tune_draft_amber = 2;
int tune_draft_red   = 7;

static uint8_t  tune_sel    = 0u;   /* 0 = Do, 1 = Vang, 2 = Xanh */
static uint8_t  tune_active = 0u;
static uint8_t  tune_redraw = 1u;
static uint8_t  tune_saved  = 0u;   /* 1 = vua luu thanh cong */
static uint16_t hold_cnt[2] = {0u, 0u};

/* -------------------------- Ham tro giup noi bo -------------------------- */
static int tune_clamp(int v, int lo, int hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

static void tune_load_draft(void)
{
    tune_draft_green = time_green;
    tune_draft_amber = time_amber;
    tune_draft_red   = time_red;
}

/* 1 = ban nhap khac gia tri dang dung (hien dau '*') */
static uint8_t tune_is_dirty(void)
{
    return ((tune_draft_green != time_green) ||
            (tune_draft_amber != time_amber) ||
            (tune_draft_red   != time_red)) ? 1u : 0u;
}

/* 1 = ban nhap thoa toan bo rang buoc */
static uint8_t tune_is_valid(void)
{
    if ((tune_draft_green < TUNE_GREEN_MIN) || (tune_draft_green > TUNE_GREEN_MAX)) { return 0u; }
    if ((tune_draft_amber < TUNE_AMBER_MIN) || (tune_draft_amber > TUNE_AMBER_MAX)) { return 0u; }
    if ((tune_draft_red   < TUNE_RED_MIN)   || (tune_draft_red   > TUNE_RED_MAX))   { return 0u; }
    return (tune_draft_red == (tune_draft_green + tune_draft_amber)) ? 1u : 0u;
}

/* Giu RED = GREEN + AMBER tren ban nhap */
static void tune_recalc(void)
{
    if (tune_sel == 0u) {
        tune_draft_green = tune_draft_red - tune_draft_amber;
    } else {
        tune_draft_red = tune_draft_green + tune_draft_amber;
    }
}

/* Tang / giam gia tri cua muc dang chon, ke p bien de luon hop le */
static void tune_step_value(int delta)
{
    int lo;
    int hi;

    switch (tune_sel) {
    case 0u:   /* Do: Xanh = Do - Vang phai >= 1 */
        lo = tune_draft_amber + TUNE_GREEN_MIN;
        hi = TUNE_RED_MAX;
        tune_draft_red = tune_clamp(tune_draft_red + delta, lo, hi);
        break;
    case 1u:   /* Vang: Do = Xanh + Vang phai <= 99 */
        hi = TUNE_RED_MAX - tune_draft_green;
        if (hi > TUNE_AMBER_MAX) { hi = TUNE_AMBER_MAX; }
        if (hi < TUNE_AMBER_MIN) { hi = TUNE_AMBER_MIN; }
        tune_draft_amber = tune_clamp(tune_draft_amber + delta, TUNE_AMBER_MIN, hi);
        break;
    default:   /* Xanh: Do = Xanh + Vang phai <= 99 */
        hi = TUNE_RED_MAX - tune_draft_amber;
        if (hi > TUNE_GREEN_MAX) { hi = TUNE_GREEN_MAX; }
        if (hi < TUNE_GREEN_MIN) { hi = TUNE_GREEN_MIN; }
        tune_draft_green = tune_clamp(tune_draft_green + delta, TUNE_GREEN_MIN, hi);
        break;
    }
    tune_recalc();
}

/* Ghi ban nhap vao bien toan cuc; tra ve 1 neu hop le */
static uint8_t tune_apply(void)
{
    if (tune_is_valid() == 0u) {
        return 0u;
    }
    time_green = tune_draft_green;
    time_amber = tune_draft_amber;
    time_red   = tune_draft_red;
    return 1u;
}

/* Dong bo muc dang chon <- status dung chung */
static void tune_sel_from_status(void)
{
    if (status == TUNE_RED) {
        tune_sel = 0u;
    } else if (status == TUNE_AMBER) {
        tune_sel = 1u;
    } else {
        tune_sel = 2u;
    }
}

/* Xem truoc mau dang chinh: CA 2 duong cung sang mau do (Mode 2 = Do, Mode 3 = Vang, Mode 4 = Xanh).
 * Chi o che do chinh thoi gian, khong phai chay giao thong that. */
static void tune_preview(void)
{
    uint8_t color;

    switch (tune_sel) {
    case 0u:  color = LIGHT_RED;   break;
    case 1u:  color = LIGHT_AMBER; break;
    default:  color = LIGHT_GREEN; break;
    }
    traffic_set(ROAD_1, color);
    traffic_set(ROAD_2, color);
}

/* Tra ve 1 khi can lap lai buoc (giu nut > 1 s) */
static uint8_t tune_hold_repeat(uint8_t btn, uint8_t slot)
{
    if (isButtonHeld(btn) == 0u) {
        hold_cnt[slot] = 0u;
        return 0u;
    }
    hold_cnt[slot]++;
    if (hold_cnt[slot] >= TUNE_REPEAT_START) {
        hold_cnt[slot] = (uint16_t)(TUNE_REPEAT_START - TUNE_REPEAT_STEP);
        return 1u;
    }
    return 0u;
}

/* ------------------------------ Hien thi --------------------------------- */
void fsm_tuning_display(void)
{
    static const char * const name[3] = { "RED  ", "AMBER", "GREEN" };
    LcdLine_t l;
    int v;

    if (tune_sel == 0u) {
        v = tune_draft_red;
    } else if (tune_sel == 1u) {
        v = tune_draft_amber;
    } else {
        v = tune_draft_green;
    }

    /* Dong 1: "MODE 2 RED   07s" (16 ky tu) */
    lcd_line_begin(&l);
    lcd_line_str(&l, "MODE ");
    lcd_line_int(&l, (int32_t)tune_sel + 2, 1u, '0');
    lcd_line_char(&l, ' ');
    lcd_line_str(&l, name[tune_sel]);
    lcd_line_char(&l, ' ');
    lcd_line_int(&l, v, 2u, '0');
    lcd_line_char(&l, 's');
    lcd_show_line(0u, &l);

    /* Dong 2: thong bao hoac tong quan 3 gia tri */
    if (tune_is_valid() == 0u) {
        lcd_fill_line(1u, "INVALID! R=G+A  ");
    } else if (tune_saved != 0u) {
        lcd_fill_line(1u, "SAVED!          ");
    } else {
        lcd_line_begin(&l);
        lcd_line_str(&l, "R");  lcd_line_int(&l, tune_draft_red,   2u, '0');
        lcd_line_str(&l, " A"); lcd_line_int(&l, tune_draft_amber, 2u, '0');
        lcd_line_str(&l, " G"); lcd_line_int(&l, tune_draft_green, 2u, '0');
        lcd_line_str(&l, (tune_is_dirty() != 0u) ? " *" : "  ");
        lcd_show_line(1u, &l);
    }

    tune_redraw = 0u;
}

/* ------------------------------ Vao / thoat ------------------------------ */
void fsm_tuning_enter(void)
{
    tune_active = 1u;
    tune_saved  = 0u;
    hold_cnt[0] = 0u;
    hold_cnt[1] = 0u;
    tune_load_draft();
    button_clear_flags();      /* tranh an nham lan nhan cu tu mode truoc */
    tune_sel_from_status();
    tune_preview();
    fsm_tuning_display();
}

void fsm_tuning_exit(void)
{
    tune_active = 0u;

    /* Tra den ve trang thai an toan: ca 2 duong Do */
    traffic_set(ROAD_1, LIGHT_RED);
    traffic_set(ROAD_2, LIGHT_RED);

    status = INIT;
}

uint8_t fsm_tuning_is_active(void)
{
    return tune_active;
}

/* --------------------------------- Task ---------------------------------- */
void fsm_tuning_run(void)
{
    uint8_t in_tune = (uint8_t)((status == TUNE_RED) ||
                                (status == TUNE_AMBER) ||
                                (status == TUNE_GREEN));

    /* Module khac vua gan status = TUNE_* -> bat dau phien tinh chinh */
    if ((tune_active == 0u) && (in_tune != 0u)) {
        fsm_tuning_enter();
        return;
    }
    if (tune_active == 0u) {
        return;
    }
    /* Mode bi doi tu ben ngoai -> nhuong quyen */
    if (in_tune == 0u) {
        tune_active = 0u;
        return;
    }

    /* BTN1: doi mode  2 -> 3 -> 4 -> 5 (Manual) */
    if (isButtonPressed(TUNE_BTN_MODE) != 0u) {
        tune_load_draft();                 /* bo thay doi chua luu */
        tune_saved  = 0u;
        hold_cnt[0] = 0u;
        hold_cnt[1] = 0u;

        if (status == TUNE_RED) {
            status = TUNE_AMBER;
        } else if (status == TUNE_AMBER) {
            status = TUNE_GREEN;
        } else {                           /* Xanh -> ve Automatic (Mode 1) */
            button_clear_flags();
            fsm_tuning_exit();             /* status = INIT, Auto chay lai tu dau voi time_* hien tai */
            return;
        }
        tune_sel_from_status();
        tune_preview();
        tune_redraw = 1u;
    }

    /* BTN2: tang */
    if ((isButtonPressed(TUNE_BTN_INC) != 0u) || (tune_hold_repeat(TUNE_BTN_INC, 0u) != 0u)) {
        tune_step_value(1);
        tune_saved  = 0u;
        tune_redraw = 1u;
    }

    /* BTN3: giam */
    if ((isButtonPressed(TUNE_BTN_DEC) != 0u) || (tune_hold_repeat(TUNE_BTN_DEC, 1u) != 0u)) {
        tune_step_value(-1);
        tune_saved  = 0u;
        tune_redraw = 1u;
    }

    /* BTN4: luu */
    if (isButtonPressed(TUNE_BTN_SET) != 0u) {
        if (tune_apply() != 0u) {
            tune_saved = 1u;
        }                                  /* khong hop le: LCD da bao INVALID */
        tune_redraw = 1u;
    }

    if (tune_redraw != 0u) {
        fsm_tuning_display();
    }
}
