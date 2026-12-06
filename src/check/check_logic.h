// ===================================================================================
// Hardware check: what it found, and the pure logic around it (docs/hardware-check.md)
// ===================================================================================
//
// No hardware access here: tests/test_check.c builds check_logic.c and check_report.c
// on the computer.

#pragma once
#include <stdint.h>

// A pin: its port (1 or 3) in the high nibble, its bit in the low one. 0x11 = P1.1
#define CHK_PIN(port, bit)  (((port) << 4) | (bit))
#define CHK_NONE            0xFF      // not found, or no answer
#define CHK_OTHER           0xFE      // an answer, but not one of the expected keys

// The controls asked for, in this order
#define CHK_KEY1            0         // leftmost key
#define CHK_KEY2            1
#define CHK_KEY3            2         // rightmost key
#define CHK_KNOB_SW         3         // knob press
#define CHK_CONTROLS        4
#define CHK_LEDS            4         // LEDs asked for: 3, and a 4th to find out

typedef struct {
  uint8_t pin[CHK_CONTROLS];          // pin of each control, CHK_NONE when absent
  uint8_t bounce[CHK_CONTROLS];       // most falls seen in one press
  uint8_t knobA, knobB;               // CHK_NONE: no knob turn seen
  uint8_t knobFalls;                  // falls of A over the 2 clockwise detents (2 = right)
  uint8_t knobHalf;                   // 1: a detent is half a cycle (rest state changes)
  uint8_t knobCcw;                    // 1: the 2 counter-clockwise detents decode as -1
  uint8_t ledKey[CHK_LEDS];           // control under LED n, CHK_NONE nothing lit
  uint8_t redFirst;                   // 1 red, 0 green, CHK_NONE no answer
  uint8_t lowP1, lowP3;               // pins already low at start (bits)
  uint8_t otherP1, otherP3;           // pins that went low but are none of the above
  uint8_t chipId[4];                  // high byte first
} CHK_profile;

void CHK_clear(CHK_profile* p);

// Typing. CHK_putc is the firmware's keyboard (or the tests' buffer).
void CHK_putc(char c);
void CHK_puts(const char* s);
void CHK_putPin(uint8_t pin);         // "P1.1", or "none"
void CHK_putNumber(uint8_t n);
void CHK_putHex(uint8_t b);

// The two layout lines typed first, each coded for its layout: the one without typos tells
// the tester what to do. Letters and spaces only, the same on PC and Mac AZERTY.
#define CHK_LINE_QWERTY  "Keyboard is QWERTY  press a pad key to start"
#define CHK_LINE_AZERTY  "Keyboard is AZERTY  switch to US QWERTY  then press a pad key"

// What to give KBD_type (which codes for a US layout) so that a computer set to AZERTY
// shows c. Letters, digits and spaces only: punctuation differs between PC and Mac AZERTY.
char CHK_azerty(char c);

// The knob. states[] holds the two knob pins at rest, then after each change, while it is
// turned (two detents, to see a pad whose detent is half a cycle): bit 0 = pin x,
// bit 1 = pin y, 1 = high.
// CHK_knobCount: what Mythic Keys decodes from it (B read when A falls: high = +1).
void CHK_knobCount(const uint8_t* states, uint8_t n, uint8_t aIsY, uint8_t* plus, uint8_t* minus);
// CHK_knobPick, from clockwise detents: 0 when x is A, 1 when y is A, CHK_NONE when
// neither pin decodes it as clockwise.
uint8_t CHK_knobPick(const uint8_t* states, uint8_t n);

// The pad's profile and the prompt for Claude Code, typed in one go
void CHK_report(const CHK_profile* p, const char* version);
