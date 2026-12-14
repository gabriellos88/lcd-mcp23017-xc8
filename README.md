# DEM16216 over I²C with PIC and XC8

A small, blocking driver for a 16×2 HD44780-compatible character LCD wired to an MCP23017 in 4-bit mode. The wiring and OLATA approach come from the author's prototype. This standalone implementation was written independently for this repository.

## Wiring

Use 5 V, common ground and a 5 V compatible I²C bus with SDA and SCL pull-ups. Tie MCP23017 A0, A1 and A2 to ground for **7-bit address 0x20**. Hold RESET high and use the reset register layout (BANK = 0). Connect LCD R/W to ground and adjust VO for contrast.

| MCP23017 | LCD connection |
| --- | --- |
| GPA0 | Unused input |
| GPA1 | BL, active high via backlight transistor |
| GPA2 | DB7 |
| GPA3 | DB6 |
| GPA4 | DB5 |
| GPA5 | DB4 |
| GPA6 | E |
| GPA7 | RS |

Use a backlight driver and current limiting appropriate to the module. Leave DB0–DB3 unused. Reserve port A for the LCD. The driver preloads OLATA (0x14) with 0x02 and writes 0x01 to IODIRA (0x00). It leaves port B alone.

Each byte goes out high nibble first. Each nibble takes three OLATA writes with E low, high, then low. For example, the character A (0x41) gives 8A CA 8A followed by A2 E2 A2 in hex. RS stays high for data and low for commands.

## Hello world

1. Add `lcd.c`, `lcd.h` and optionally `hello.c` to your XC8 project. Use C99 or later. Define `_XTAL_FREQ` for **lcd.c** in your compiler settings, e.g. `-D_XTAL_FREQ=16000000UL` for a 16 MHz oscillator. This sets the delay calculation only.
2. Provide one function using your board's I²C master. The prototype is in `lcd.h`.

```c
bool lcd_i2c_write(uint8_t address7, uint8_t reg, uint8_t data);
```

Send START, address + write (0x40 on the wire), register, data and STOP. Check each ACK, bound waits and attempt STOP on failure after START. Return true only on success. Pass 0x20 directly to a bus API that expects a 7-bit address. Use 100 kHz for a first test.

3. Initialize your clock and bus, then call the example from your main function.

```c
extern bool hello_world(void);
if (!hello_world()) {
    // Handle the error in your application.
}
```

Expected visible text, left aligned:

```text
Hello, world!
PIC + MCP23017
```

## API

- `lcd_init()` selects 4-bit mode, clears the screen and hides the cursor.
- `lcd_clear()` blanks both rows and returns the cursor to the origin.
- `lcd_print_at(row, column, text)` writes a zero-terminated string of LCD character codes. Rows are 0–1 and columns 0–15. Invalid coordinates, a null pointer or text exceeding the remaining columns return false before any transfer. Short strings leave trailing cells unchanged.

All calls return bool. A failed transfer stops the operation. Restore the bus and call `lcd_init()` before retrying because the display may have received a partial byte. An ACK confirms communication with the expander only.

XC8 supplies `<xc.h>`, `__delay_ms` and `__delay_us`. Allow 50 ms at startup, 5 ms after each of three reset pulses, 100 µs after switching modes, 60 µs per byte and another 3 ms for clear, plus bus time. The driver does not read the busy flag.

## Protocol references

- [Hitachi HD44780U, Figure 24 and Table 6](https://digilent.com/reference/_media/learn/instrumentation/tutorials/hd44780.pdf#page=46)
- [Microchip MCP23017, register map with BANK = 0](https://ww1.microchip.com/downloads/en/DeviceDoc/20001952C.pdf#page=16)
