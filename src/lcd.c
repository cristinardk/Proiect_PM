#include "smart_desk.h"


#define LCD_RS  (1 << 0)
#define LCD_RW  (1 << 1)
#define LCD_EN  (1 << 2)
#define LCD_BL  (1 << 3)    /* Backlight */
#define LCD_D4  (1 << 4)
#define LCD_D5  (1 << 5)
#define LCD_D6  (1 << 6)
#define LCD_D7  (1 << 7)

static uint8_t _backlight = LCD_BL;    


static void lcd_i2c_write_byte(uint8_t byte)
{
    i2c_start();
    i2c_write(LCD_I2C_ADDR << 1);  /* Adresa + W bit        */
    i2c_write(byte);
    i2c_stop();
}

static void lcd_send_nibble(uint8_t nibble, uint8_t flags)
{
    uint8_t data = (nibble & 0xF0) | flags | _backlight;

    lcd_i2c_write_byte(data | LCD_EN);
    _delay_us(1);

    lcd_i2c_write_byte(data & ~LCD_EN);
    _delay_us(50);
}

static void lcd_send_byte(uint8_t byte, uint8_t flags)
{
    lcd_send_nibble(byte & 0xF0, flags);           /* High nibble */
    lcd_send_nibble((byte << 4) & 0xF0, flags);   /* Low nibble  */
}


void lcd_init(void)
{
    i2c_init();
    _delay_ms(50);      

    lcd_send_nibble(0x30, 0);   _delay_ms(5);
    lcd_send_nibble(0x30, 0);   _delay_us(150);
    lcd_send_nibble(0x30, 0);   _delay_us(150);
    lcd_send_nibble(0x20, 0);   _delay_us(150); /* Trece la 4-bit */

    /* Function Set: 4-bit, 2 linii, font 5x8               */
    lcd_send_byte(0x28, 0);     _delay_us(50);

    /* Display OFF                                           */
    lcd_send_byte(0x08, 0);     _delay_us(50);

    /* Clear Display                                         */
    lcd_send_byte(0x01, 0);     _delay_ms(2);

    /* Entry Mode: cursor la dreapta, fara shift             */
    lcd_send_byte(0x06, 0);     _delay_us(50);

    /* Display ON, cursor OFF, blink OFF                     */
    lcd_send_byte(0x0C, 0);     _delay_us(50);
}

void lcd_clear(void)
{
    lcd_send_byte(0x01, 0);
    _delay_ms(2);
}

void lcd_set_cursor(uint8_t col, uint8_t row)
{
    /* Adresele DDRAM: linia 0 = 0x00, linia 1 = 0x40       */
    uint8_t row_offsets[] = {0x00, 0x40};
    lcd_send_byte(0x80 | (row_offsets[row & 0x01] + col), 0);
    _delay_us(50);
}

void lcd_print_char(char c)
{
    lcd_send_byte((uint8_t)c, LCD_RS);
}

void lcd_print(const char *str)
{
    while (*str) {
        lcd_print_char(*str++);
    }
}

void lcd_print_num(int16_t num)
{
    char buf[7];
    int8_t i = 0;
    bool negative = false;

    if (num < 0) {
        negative = true;
        num = -num;
    }

    if (num == 0) {
        lcd_print_char('0');
        return;
    }

    while (num > 0) {
        buf[i++] = '0' + (num % 10);
        num /= 10;
    }

    if (negative) buf[i++] = '-';

    for (int8_t j = 0; j < i / 2; j++) {
        char tmp = buf[j];
        buf[j] = buf[i - 1 - j];
        buf[i - 1 - j] = tmp;
    }
    buf[i] = '\0';
    lcd_print(buf);
}

void lcd_backlight(bool on)
{
    _backlight = on ? LCD_BL : 0;
    lcd_i2c_write_byte(_backlight);
}
