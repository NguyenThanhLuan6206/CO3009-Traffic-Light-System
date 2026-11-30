#include "lcd.h"
#include "main.h"
#include <stdio.h>

extern I2C_HandleTypeDef hi2c1;

// Auto-detection support for the two common I2C 16x2 LCD controllers used in the lab:
// 1. Grove 16x2 LCD (AIP31068L / JHD1804): 7-bit address 0x3E (8-bit: 0x7C)
// 2. PCF8574 I2C LCD Backpack: 7-bit address 0x27 or 0x3F
#define LCD_ADDR_GROVE      (0x3E << 1)
#define LCD_ADDR_PCF8574_1  (0x27 << 1)
#define LCD_ADDR_PCF8574_2  (0x3F << 1)

static uint16_t lcd_i2c_addr = LCD_ADDR_PCF8574_1;
static uint8_t  lcd_is_grove = 0; // 1 if Grove I2C LCD (0x3E), 0 if PCF8574 (0x27/0x3F)

static void lcd_send_cmd(char cmd) {
    if (lcd_is_grove) {
        // Standard Grove 16x2 LCD (AIP31068L) protocol: [Control Byte = 0x80, Command Byte]
        uint8_t buf[2] = {0x80, (uint8_t)cmd};
        HAL_I2C_Master_Transmit(&hi2c1, lcd_i2c_addr, buf, 2, 20);
    } else {
        // 4-bit protocol via PCF8574 I/O expander
        char data_u, data_l;
        uint8_t data_t[4];
        data_u = (cmd & 0xf0);
        data_l = ((cmd << 4) & 0xf0);
        data_t[0] = data_u | 0x0C;  // en=1, rs=0
        data_t[1] = data_u | 0x08;  // en=0, rs=0
        data_t[2] = data_l | 0x0C;  // en=1, rs=0
        data_t[3] = data_l | 0x08;  // en=0, rs=0
        HAL_I2C_Master_Transmit(&hi2c1, lcd_i2c_addr, data_t, 4, 20);
    }
}

static void lcd_send_data(char data) {
    if (lcd_is_grove) {
        // Standard Grove 16x2 LCD (AIP31068L) protocol: [Control Byte = 0x40, Data Byte]
        uint8_t buf[2] = {0x40, (uint8_t)data};
        HAL_I2C_Master_Transmit(&hi2c1, lcd_i2c_addr, buf, 2, 20);
    } else {
        char data_u, data_l;
        uint8_t data_t[4];
        data_u = (data & 0xf0);
        data_l = ((data << 4) & 0xf0);
        data_t[0] = data_u | 0x0D;  // en=1, rs=1
        data_t[1] = data_u | 0x09;  // en=0, rs=1
        data_t[2] = data_l | 0x0D;  // en=1, rs=1
        data_t[3] = data_l | 0x09;  // en=0, rs=1
        HAL_I2C_Master_Transmit(&hi2c1, lcd_i2c_addr, data_t, 4, 20);
    }
}

void lcd_init(void) {
    HAL_Delay(50);

    // Automatically scan for the LCD I2C address on hi2c1 (per Guide Section 3.4)
    if (HAL_I2C_IsDeviceReady(&hi2c1, LCD_ADDR_GROVE, 2, 10) == HAL_OK) {
        lcd_i2c_addr = LCD_ADDR_GROVE;
        lcd_is_grove = 1;
    } else if (HAL_I2C_IsDeviceReady(&hi2c1, LCD_ADDR_PCF8574_1, 2, 10) == HAL_OK) {
        lcd_i2c_addr = LCD_ADDR_PCF8574_1;
        lcd_is_grove = 0;
    } else if (HAL_I2C_IsDeviceReady(&hi2c1, LCD_ADDR_PCF8574_2, 2, 10) == HAL_OK) {
        lcd_i2c_addr = LCD_ADDR_PCF8574_2;
        lcd_is_grove = 0;
    } else {
        // Fallback scan across valid 7-bit addresses (skipping 0x38 used by DHT20)
        for (uint8_t addr = 0x20; addr < 0x7F; addr++) {
            if (addr == 0x38) continue; // Skip DHT20
            if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1), 1, 5) == HAL_OK) {
                lcd_i2c_addr = (uint16_t)(addr << 1);
                lcd_is_grove = (addr == 0x3E) ? 1 : 0;
                break;
            }
        }
    }

    if (lcd_is_grove) {
        // Initialize Grove 16x2 LCD (8-bit I2C native command set)
        lcd_send_cmd(0x38); // 2 lines, 5x8 character matrix
        HAL_Delay(5);
        lcd_send_cmd(0x0C); // Display ON, Cursor OFF
        HAL_Delay(5);
        lcd_send_cmd(0x01); // Clear display
        HAL_Delay(2);
        lcd_send_cmd(0x06); // Entry mode: auto-increment cursor
    } else {
        // Initialize PCF8574 LCD in 4-bit mode
        lcd_send_cmd(0x30);
        HAL_Delay(5);
        lcd_send_cmd(0x30);
        HAL_Delay(1);
        lcd_send_cmd(0x32);
        HAL_Delay(10);

        lcd_send_cmd(0x28); // 4-bit mode, 2 lines, 5x8 font
        lcd_send_cmd(0x08); // Display OFF
        lcd_send_cmd(0x01); // Clear display
        HAL_Delay(2);
        lcd_send_cmd(0x06); // Auto-increment cursor
        lcd_send_cmd(0x0C); // Display ON, Cursor OFF
    }
}

void lcd_clear(void) {
    // Overwrite both rows with 16 spaces instead of command 0x01 + HAL_Delay(2) to avoid blocking tasks
    lcd_set_cursor(0, 0);
    lcd_print_string("                ");
    lcd_set_cursor(1, 0);
    lcd_print_string("                ");
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 0) ? (0x80 + col) : (0xC0 + col);
    lcd_send_cmd(addr);
}

void lcd_print_string(char *str) {
    while (*str) lcd_send_data(*str++);
}

void lcd_print_number(int num) {
    char buffer[12];
    snprintf(buffer, sizeof(buffer), "%d", num);
    lcd_print_string(buffer);
}
