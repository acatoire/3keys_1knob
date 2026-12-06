// ===================================================================================
// Hardware check: pins, LEDs and the clock (the hardware side, not unit tested)
// ===================================================================================

#pragma once
#include <stdint.h>

// Pins scanned: every pin of ports 1 and 3 except the LED (P3.4) and USB (P3.6, P3.7).
// All are inputs with a pull-up, never driven: a wrong guess cannot short anything.
#define IO_MASK_P1   0xFF
#define IO_MASK_P3   0x2F

void    IO_init(void);
uint8_t IO_lowP1(void);                 // pins pulled low now, as bits
uint8_t IO_lowP3(void);
uint8_t IO_isLow(uint8_t pin);          // pin as CHK_PIN(port, bit)

// Milliseconds since start, and one millisecond of waiting that also watches Caps Lock
// (3 presses: restart into the bootloader) and notes every pin that went low.
extern __xdata uint16_t IO_clock;
extern __xdata uint8_t  IO_seenP1, IO_seenP3;
void    IO_tick(void);

// Waits up to timeoutMs for one of the allowed pins to go low, then for it to come back
// up (50 ms steady). Returns the pin, CHK_NONE on timeout; IO_falls = falls in the press.
// (Results go through xdata globals: the chip's internal RAM is too small for them.)
extern __xdata uint8_t IO_falls;
uint8_t IO_waitPress(uint16_t timeoutMs, uint8_t allowP1, uint8_t allowP3);

// Waits up to timeoutMs for the pins IO_knobX and IO_knobY (CHK_NONE: the first two of
// the allowed pins that change) to move, then records them until 400 ms without a change,
// into IO_knobStates from index `from` (that index gets the rest state). Returns the
// index after the last state, 0 on timeout or when only one pin moved.
#define IO_KNOB_STATES 40
extern __xdata uint8_t IO_knobX, IO_knobY;
extern __xdata uint8_t IO_knobStates[IO_KNOB_STATES];
uint8_t IO_recordKnob(uint16_t timeoutMs, uint8_t allowP1, uint8_t allowP3, uint8_t from);

// LEDs: led 0..3 in a colour, the others off; LED_ALL for all of them
#define LED_ALL      0xFF
void    LED_only(uint8_t led, uint8_t r, uint8_t g, uint8_t b);
