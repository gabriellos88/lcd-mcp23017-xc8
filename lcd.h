#ifndef LCD_MCP23017_H
#define LCD_MCP23017_H

#include <stdbool.h>
#include <stdint.h>

// Implement this blocking register write in the board support code.
bool lcd_i2c_write(uint8_t address7, uint8_t reg, uint8_t data);

bool lcd_init(void);
bool lcd_clear(void);
bool lcd_print_at(uint8_t row, uint8_t column, const char *text);

#endif
