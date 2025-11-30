// lcd_i2c.c
#include "lcd_i2c.h"

// Dùng I2C1, ð?a ch? 7-bit c?a PCF8574 (thý?ng 0x27 ho?c 0x3F)
#define LCD_I2C_BUS        1
#define LCD_I2C_ADDR       0x27

// Bit mask trên PCF8574
#define LCD_RS  0x01
#define LCD_RW  0x02
#define LCD_EN  0x04
#define LCD_BL  0x08   // Backlight
// Data D4..D7 n?m ? bit 4..7 (0x10, 0x20, 0x40, 0x80)

static uint8_t lcd_backlight = LCD_BL;

// delay thô (rough delay)
static void lcd_delay(volatile uint32_t t)
{
    while (t--) __asm__("nop");
}

// G?i 1 byte ra PCF8574
static void lcd_i2c_send_byte(uint8_t data)
{
    uint8_t buf = data | lcd_backlight;
    i2c_write_bytes(LCD_I2C_BUS, LCD_I2C_ADDR, &buf, 1);
}

// T?o xung EN
static void lcd_pulse_enable(uint8_t data)
{
    // EN = 1
    lcd_i2c_send_byte(data | LCD_EN);
    lcd_delay(3000);
    // EN = 0
    lcd_i2c_send_byte(data & ~LCD_EN);
    lcd_delay(3000);
}

// G?i 4 bit (nibble) + RS
static void lcd_write4bits(uint8_t nibble, uint8_t rs)
{
    uint8_t data = 0;

    if (rs) data |= LCD_RS;       // RS = 1: data, 0: command
    // RW luôn = 0 -> write
    data |= (nibble & 0xF0);      // D4..D7 ? bit 4..7

    lcd_pulse_enable(data);
}

// G?i 1 l?nh/1 data 8-bit
static void lcd_send(uint8_t value, uint8_t rs)
{
    uint8_t high = value & 0xF0;
    uint8_t low  = (value << 4) & 0xF0;

    lcd_write4bits(high, rs);
    lcd_write4bits(low, rs);
}

static void lcd_send_cmd(uint8_t cmd)
{
    lcd_send(cmd, 0);
}

static void lcd_send_data(uint8_t data)
{
    lcd_send(data, 1);
}

void lcd_backlight_on(void)
{
    lcd_backlight = LCD_BL;
    lcd_i2c_send_byte(0); // update
}

void lcd_backlight_off(void)
{
    lcd_backlight = 0;
    lcd_i2c_send_byte(0);
}

void lcd_clear(void)
{
    lcd_send_cmd(0x01);  // Clear display
    lcd_delay(50000);
}

void lcd_home(void)
{
    lcd_send_cmd(0x02);  // Return home
    lcd_delay(50000);
}

void lcd_goto(uint8_t row, uint8_t col)
{
    uint8_t addr = 0;

    switch (row)
    {
    case 0:
        addr = 0x00 + col;
        break;
    case 1:
        addr = 0x40 + col;
        break;
    default:
        addr = 0x00 + col;
        break;
    }

    lcd_send_cmd(0x80 | addr);
}

void lcd_putc(char c)
{
    lcd_send_data((uint8_t)c);
}

void lcd_puts(const char *s)
{
    while (*s)
    {
        lcd_putc(*s++);
    }
}

void lcd_init(void)
{
    // Kh?i t?o I2C trý?c
    // 100kHz v?i PCLK1 = 8MHz => CCR = 40
    i2c_init(LCD_I2C_BUS, 40);

    lcd_backlight_on();

    lcd_delay(50000);

    // Theo datasheet HD44780 initialization 4-bit mode
    // G?i 0x30 3 l?n
    lcd_write4bits(0x30, 0);
    lcd_delay(50000);
    lcd_write4bits(0x30, 0);
    lcd_delay(50000);
    lcd_write4bits(0x30, 0);
    lcd_delay(50000);

    // G?i 0x20 ð? vào 4-bit mode
    lcd_write4bits(0x20, 0);
    lcd_delay(50000);

    // Function set: 4-bit, 2 line, 5x8 font
    lcd_send_cmd(0x28);

    // Display off
    lcd_send_cmd(0x08);

    // Clear display
    lcd_clear();

    // Entry mode set: increment, no shift
    lcd_send_cmd(0x06);

    // Display on, cursor off, blink off
    lcd_send_cmd(0x0C);
}

