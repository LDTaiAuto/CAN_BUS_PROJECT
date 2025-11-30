// lcd_i2c.h
#ifndef __LCD_I2C_H__
#define __LCD_I2C_H__

#include "stm32f10x.h"
#include "i2c_drive.h"

void lcd_init(void);
void lcd_clear(void);
void lcd_home(void);
void lcd_goto(uint8_t row, uint8_t col);
void lcd_putc(char c);
void lcd_puts(const char *s);
void lcd_backlight_on(void);
void lcd_backlight_off(void);

#endif

