/*
 * lcd.c
 *
 *  Created on: Nov 4, 2026
 *      Author: Duy
 */

#include "lcd.h"
#include "i2c_bus.h"
#include <string.h>

/*
 * Driver LCD 16x2 qua PCF8574, 4-bit. Mot ky tu/lenh = 4 byte gui trong MOT giao dich I2C:
 *      [hi|E] [hi] [lo|E] [lo]       (E=1 roi E=0 cho moi nibble)
 * Chi lenh Clear / Home can cho them ~1.6 ms (xem lcd_delay_us()).
 */

/* Cac bit dieu khien tren PCF8574 */
#define LCD_RS          0x01u
#define LCD_RW          0x02u   /* luon = 0: chi ghi */
#define LCD_EN          0x04u

/* ---------------------------- Bien noi bo -------------------------------- */
static uint8_t lcd_addr  = LCD_I2C_ADDRESS;          /* dia chi 7-bit dang dung */
static uint8_t lcd_bl    = LCD_BACKLIGHT_ON;
static uint8_t lcd_ready = 0u;
static uint8_t lcd_row   = 0u;                       /* hang cua con tro hien tai */
static char    lcd_shadow[LCD_ROWS][LCD_COLS];       /* noi dung dang hien thi */
static uint8_t lcd_shadow_ok[LCD_ROWS];              /* 1 = lcd_shadow[row] khop voi man hinh */

/* ------------------- Doi ngan, tu co gian theo SystemCoreClock ----------- */
static void lcd_delay_us(uint32_t us)
{
    volatile uint32_t n = us * (SystemCoreClock / 4000000u) + 1u;

    while (n > 0u) {
        n--;
    }
}

/* ------------------------------ Ghi xuong bus ---------------------------- */
static void lcd_bus_write(const uint8_t *buf, uint16_t len)
{
    if (i2c_bus_write(lcd_addr, buf, len, LCD_I2C_TIMEOUT) != I2C_BUS_OK) {
        lcd_ready = 0u;           /* LCD khong phan hoi: ham ve bo qua, task thu lai se goi lcd_init() */
    }
}

static void lcd_invalidate(void)
{
    uint8_t r;

    for (r = 0u; r < LCD_ROWS; r++) {
        lcd_shadow_ok[r] = 0u;
    }
}

/* Chot 1 nibble (dung rieng cho chuoi khoi tao) */
static void lcd_write_nibble(uint8_t nib)
{
    uint8_t d = (uint8_t)(((nib & 0x0Fu) << 4) | lcd_bl);
    uint8_t buf[2];

    buf[0] = (uint8_t)(d | LCD_EN);
    buf[1] = d;
    lcd_bus_write(buf, 2u);
}

/* Ghi 1 byte lenh (rs = 0) hoac du lieu (rs = 1) */
static void lcd_write_byte(uint8_t value, uint8_t rs)
{
    uint8_t ctl = (uint8_t)(lcd_bl | ((rs != 0u) ? LCD_RS : 0u));
    uint8_t hi  = (uint8_t)((value & 0xF0u) | ctl);
    uint8_t lo  = (uint8_t)(((uint8_t)(value << 4) & 0xF0u) | ctl);
    uint8_t buf[4];

    buf[0] = (uint8_t)(hi | LCD_EN);
    buf[1] = hi;
    buf[2] = (uint8_t)(lo | LCD_EN);
    buf[3] = lo;
    lcd_bus_write(buf, 4u);
}

static void lcd_cmd(uint8_t cmd)
{
    lcd_write_byte(cmd, 0u);
    if ((cmd == 0x01u) || (cmd == 0x02u)) {
        lcd_delay_us(2000u);       /* Clear / Return home can ~1.52 ms */
    }
}

static void lcd_data(uint8_t data)
{
    lcd_write_byte(data, 1u);
}

/* ------------------------------ Khoi tao --------------------------------- */
/* Co the goi lai nhieu lan: moi lan deu do lai dia chi (0x27 roi 0x3F) va khoi tao lai. */
void lcd_init(void)
{
    /* PCF8574: 0x20..0x27, PCF8574A: 0x38..0x3F. Bo qua 0x38 vi la dia chi cua DHT20. */
    static const uint8_t candidates[] = {
        LCD_I2C_ADDRESS, LCD_I2C_ADDRESS_ALT,
        0x26u, 0x25u, 0x24u, 0x23u, 0x22u, 0x21u, 0x20u,
        0x3Eu, 0x3Du, 0x3Cu, 0x3Bu, 0x3Au, 0x39u
    };
    uint8_t i;
    uint8_t found = 0u;

    lcd_bl = LCD_BACKLIGHT_ON;
    lcd_ready = 0u;
    lcd_invalidate();
    lcd_row = 0u;

    for (i = 0u; i < (uint8_t)sizeof(candidates); i++) {
        if (i2c_bus_probe_fast(candidates[i]) == I2C_BUS_OK) {
            lcd_addr = candidates[i];
            found = 1u;
            break;
        }
    }
    if (found == 0u) {
        return;                            /* khong thay LCD: lcd_ready = 0, se duoc thu lai sau */
    }
    lcd_ready = 1u;

    HAL_Delay(50);                         /* cho nguon LCD on dinh */

    /* Trinh tu khoi tao 4-bit theo datasheet HD44780 */
    lcd_write_nibble(0x03u); HAL_Delay(5);
    lcd_write_nibble(0x03u); HAL_Delay(2);
    lcd_write_nibble(0x03u); HAL_Delay(2);
    lcd_write_nibble(0x02u); HAL_Delay(2); /* chuyen sang 4-bit */

    lcd_cmd(0x28u);   /* 4-bit, 2 dong, font 5x8 */
    lcd_cmd(0x0Cu);   /* bat hien thi, tat con tro */
    lcd_cmd(0x06u);   /* tu tang dia chi, khong dich man hinh */
    lcd_cmd(0x01u);   /* xoa man hinh */
}

uint8_t lcd_is_present(void)
{
    return (i2c_bus_probe_fast(lcd_addr) == I2C_BUS_OK) ? 1u : 0u;
}

uint8_t lcd_is_ready(void)
{
    return lcd_ready;
}

uint8_t lcd_get_address(void)
{
    return lcd_addr;
}

void lcd_backlight(uint8_t on)
{
    uint8_t v;

    lcd_bl = (on != 0u) ? LCD_BACKLIGHT_ON : LCD_BACKLIGHT_OFF;
    v = lcd_bl;
    if (lcd_ready != 0u) {
        lcd_bus_write(&v, 1u);
    }
}

/* ------------------------------ Hien thi --------------------------------- */
void lcd_clear(void)
{
    if (lcd_ready == 0u) {
        return;
    }
    lcd_cmd(0x01u);
    lcd_invalidate();
    lcd_row = 0u;
}

void lcd_goto_XY(uint8_t row, uint8_t col)
{
    uint8_t addr;

    if (lcd_ready == 0u) {
        return;
    }
    if (row >= LCD_ROWS) { row = 0u; }
    if (col >= LCD_COLS) { col = (uint8_t)(LCD_COLS - 1u); }

    addr = (row == 0u) ? col : (uint8_t)(0x40u + col);
    lcd_cmd((uint8_t)(0x80u | addr));     /* Set DDRAM address */
    lcd_row = row;
}

/* Ghi truc tiep tai con tro -> noi dung dong do khong con khop voi ban nho dem */
void lcd_putchar(char c)
{
    if (lcd_ready == 0u) {
        return;
    }
    lcd_shadow_ok[lcd_row] = 0u;
    lcd_data((uint8_t)c);
}

void lcd_puts(const char *s)
{
    while ((s != 0) && (*s != '\0')) {
        lcd_putchar(*s);
        s++;
    }
}

/* --------------------------- Dinh dang so (RAM) -------------------------- */
/* Ghi vao dst (>= 24 byte), tra ve do dai. width tinh ca dau '-'. */
static uint8_t lcd_fmt_int(char *dst, int32_t num, uint8_t width, char pad)
{
    char     tmp[11];
    uint8_t  n = 0u;
    uint8_t  len = 0u;
    uint8_t  neg = (num < 0) ? 1u : 0u;
    uint8_t  total;
    uint32_t u = (neg != 0u) ? ((uint32_t)0u - (uint32_t)num) : (uint32_t)num;

    do {
        tmp[n++] = (char)('0' + (u % 10u));
        u /= 10u;
    } while ((u > 0u) && (n < 10u));

    total = (uint8_t)(n + neg);

    if (pad == '0') {                                   /* -007 */
        if (neg != 0u) { dst[len++] = '-'; }
        for (; total < width; total++) { dst[len++] = '0'; }
    } else {                                            /*   -7 */
        for (; total < width; total++) { dst[len++] = pad; }
        if (neg != 0u) { dst[len++] = '-'; }
    }
    while (n > 0u) {
        dst[len++] = tmp[--n];
    }
    dst[len] = '\0';
    return len;
}

static uint8_t lcd_fmt_float(char *dst, float value, uint8_t decimals)
{
    int32_t scale = 1;
    int32_t scaled;
    int32_t mag;
    uint8_t i;
    uint8_t len = 0u;

    if (decimals > 3u) { decimals = 3u; }
    for (i = 0u; i < decimals; i++) { scale *= 10; }

    if (value >  999999.0f) { value =  999999.0f; }     /* tranh tran khi ep kieu */
    if (value < -999999.0f) { value = -999999.0f; }

    scaled = (int32_t)((value * (float)scale) + ((value >= 0.0f) ? 0.5f : -0.5f));
    if (scaled < 0) {
        dst[len++] = '-';
        mag = -scaled;
    } else {
        mag = scaled;
    }

    len = (uint8_t)(len + lcd_fmt_int(&dst[len], mag / scale, 0u, ' '));
    if (decimals > 0u) {
        dst[len++] = '.';
        len = (uint8_t)(len + lcd_fmt_int(&dst[len], mag % scale, decimals, '0'));
    }
    dst[len] = '\0';
    return len;
}

void lcd_put_num(int32_t num)
{
    char t[24];

    (void)lcd_fmt_int(t, num, 0u, ' ');
    lcd_puts(t);
}

void lcd_put_num_pad(int32_t num, uint8_t width)
{
    char t[24];

    if (width > LCD_COLS) { width = LCD_COLS; }
    (void)lcd_fmt_int(t, num, width, '0');
    lcd_puts(t);
}

void lcd_put_float(float value, uint8_t decimals)
{
    char t[24];

    (void)lcd_fmt_float(t, value, decimals);
    lcd_puts(t);
}

/* ---------------------------- Bo dung 1 dong ----------------------------- */
void lcd_line_begin(LcdLine_t *line)
{
    line->len = 0u;
    line->buf[0] = '\0';
}

void lcd_line_char(LcdLine_t *line, char c)
{
    if (line->len < LCD_COLS) {
        line->buf[line->len] = c;
        line->len++;
        line->buf[line->len] = '\0';
    }
}

void lcd_line_str(LcdLine_t *line, const char *s)
{
    while ((s != 0) && (*s != '\0')) {
        lcd_line_char(line, *s);
        s++;
    }
}

void lcd_line_int(LcdLine_t *line, int32_t num, uint8_t width, char pad)
{
    char t[24];

    if (width > LCD_COLS) { width = LCD_COLS; }
    (void)lcd_fmt_int(t, num, width, pad);
    lcd_line_str(line, t);
}

void lcd_line_float(LcdLine_t *line, float value, uint8_t decimals)
{
    char t[24];

    (void)lcd_fmt_float(t, value, decimals);
    lcd_line_str(line, t);
}

/* ------------------------------ In ca dong ------------------------------- */
void lcd_fill_line(uint8_t row, const char *s)
{
    char    text[LCD_COLS];
    uint8_t i;

    if ((lcd_ready == 0u) || (row >= LCD_ROWS)) {
        return;
    }

    for (i = 0u; i < LCD_COLS; i++) {                   /* cat / dem khoang trang du 16 ky tu */
        if ((s != 0) && (*s != '\0')) {
            text[i] = *s;
            s++;
        } else {
            text[i] = ' ';
        }
    }

    if ((lcd_shadow_ok[row] != 0u) && (memcmp(text, lcd_shadow[row], LCD_COLS) == 0)) {
        return;                                         /* noi dung khong doi: khoi ve lai */
    }

    lcd_goto_XY(row, 0u);
    for (i = 0u; i < LCD_COLS; i++) {
        lcd_data((uint8_t)text[i]);
    }
    if (lcd_ready != 0u) {                              /* chi ghi nho neu cac lan ghi deu thanh cong */
        memcpy(lcd_shadow[row], text, LCD_COLS);
        lcd_shadow_ok[row] = 1u;
    }
}

void lcd_show_line(uint8_t row, const LcdLine_t *line)
{
    lcd_fill_line(row, line->buf);
}
