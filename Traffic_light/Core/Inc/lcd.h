#ifndef LCD_H
#define LCD_H

#include <stdint.h>

// Initialize the 16x2 I2C LCD
void lcd_init(void);

// Clear the entire LCD screen
void lcd_clear(void);

// Set cursor position (row: 0..1, col: 0..15)
void lcd_set_cursor(uint8_t row, uint8_t col);

// Print a null-terminated string to the LCD
void lcd_print_string(char *str);

// Print an integer number to the LCD
void lcd_print_number(int num);

#endif
