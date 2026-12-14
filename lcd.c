#include "lcd.h"
#include <xc.h>

#ifndef _XTAL_FREQ
#error Define _XTAL_FREQ in Hz for this translation unit
#endif

#define EXPANDER  0x20
#define IODIRA    0x00
#define OLATA     0x14
#define LIGHT     0x02
#define STROBE    0x40
#define SELECT_RS 0x80

// DB4 to DB7 run backwards from GPA5 to GPA2.
static bool pulse(uint8_t nibble, uint8_t select)
{
	uint8_t outputs = LIGHT | select;

	for (uint8_t mask = 0x20; mask >= 0x04; mask >>= 1) {
		if (nibble & 1) {
			outputs |= mask;
		}
		nibble >>= 1;
	}

	return lcd_i2c_write(EXPANDER, OLATA, outputs)
		&& lcd_i2c_write(EXPANDER, OLATA, outputs | STROBE)
		&& lcd_i2c_write(EXPANDER, OLATA, outputs);
}

// Send the upper half first. R/W is grounded, so use fixed delays.
static bool send_byte(uint8_t byte, uint8_t select)
{
	if (!pulse(byte >> 4, select) || !pulse(byte, select)) {
		return false;
	}
	__delay_us(60);
	return true;
}

// Clearing DDRAM takes longer than a character write.
bool lcd_clear(void)
{
	if (!send_byte(0x01, 0)) {
		return false;
	}
	__delay_ms(3);
	return true;
}

// Preload E low, then synchronize the display before selecting 4-bit mode.
bool lcd_init(void)
{
	if (!lcd_i2c_write(EXPANDER, OLATA, LIGHT)
		|| !lcd_i2c_write(EXPANDER, IODIRA, 0x01)) {
		return false;
	}
	__delay_ms(50);
	for (uint8_t i = 0; i < 3; i++) {
		if (!pulse(3, 0)) {
			return false;
		}
		__delay_ms(5);
	}
	if (!pulse(2, 0)) {
		return false;
	}
	__delay_us(100);

	return send_byte(0x28, 0)  // Two rows, 5x8 font
		&& send_byte(0x08, 0)  // Display off
		&& lcd_clear()
		&& send_byte(0x06, 0)  // Advance right
		&& send_byte(0x0C, 0); // Display on, cursor hidden
}

// Accept only strings that fit entirely on the selected row.
bool lcd_print_at(uint8_t row, uint8_t column, const char *text)
{
	if (row > 1 || column > 15 || !text) {
		return false;
	}
	for (uint8_t i = 0; text[i]; i++) {
		if (i >= 16 - column) {
			return false;
		}
	}

	uint8_t start = row ? 0xC0 : 0x80;
	if (!send_byte(start | column, 0)) {
		return false;
	}
	while (*text) {
		if (!send_byte((uint8_t)*text++, SELECT_RS)) {
			return false;
		}
	}
	return true;
}
