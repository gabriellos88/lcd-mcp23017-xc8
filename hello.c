#include "lcd.h"

// Call after setting up the clock and I2C on your board.
bool hello_world(void)
{
	return lcd_init()
		&& lcd_print_at(0, 0, "Hello, world!")
		&& lcd_print_at(1, 0, "PIC + MCP23017");
}
