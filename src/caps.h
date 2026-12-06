// ===================================================================================
// Caps Lock pressed 3 times: the way into the bootloader that needs no working button
// ===================================================================================
//
// The computer sends its keyboard LED state to every keyboard plugged in (KBD_getState).
// Pure logic, no hardware access: unit tested on the computer (tests/test_caps.c).

#pragma once
#include <stdint.h>

#define CAPS_TAPS     3       // Caps Lock presses
#define CAPS_WINDOW   1500    // within this many milliseconds

// Called with the host's LED byte (bit 1 = Caps Lock) and a millisecond clock, as often as
// wanted: only changes count. Returns 1 when the last press of the series lands. The first
// call only takes the starting state: the LEDs the host sends at plug-in are not a press.
uint8_t CAPS_tapped(uint8_t leds, uint16_t nowMs);
