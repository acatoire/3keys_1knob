// ===================================================================================
// Hardware check: pins, LEDs and the clock (see check_io.h)
// ===================================================================================

#include <config.h>
#include <system.h>
#include <delay.h>
#include <neo.h>
#include <usb_conkbd.h>
#include <boot.h>
#include <caps.h>
#include "check_logic.h"
#include "check_io.h"

__xdata uint16_t IO_clock;
__xdata uint8_t  IO_seenP1, IO_seenP3;

// -----------------------------------------------------------------------------------
// Pins
// -----------------------------------------------------------------------------------
void IO_init(void) {
  P1_MOD_OC |= IO_MASK_P1;                  // open drain + pull-up, latch high: an input
  P1_DIR_PU |= IO_MASK_P1;
  P1        |= IO_MASK_P1;
  P3_MOD_OC |= IO_MASK_P3;
  P3_DIR_PU |= IO_MASK_P3;
  P3        |= IO_MASK_P3;
}

uint8_t IO_lowP1(void) { return ~P1 & IO_MASK_P1; }
uint8_t IO_lowP3(void) { return ~P3 & IO_MASK_P3; }

uint8_t IO_isLow(uint8_t pin) {
  uint8_t mask = 1 << (pin & 15);
  return (pin >> 4) == 1 ? (IO_lowP1() & mask) != 0 : (IO_lowP3() & mask) != 0;
}

// The lowest pin of the masks
static uint8_t firstPin(uint8_t maskP1, uint8_t maskP3) {
  uint8_t bit;
  for(bit = 0; bit < 8; bit++) {
    if(maskP1 & (1 << bit)) return CHK_PIN(1, bit);
  }
  for(bit = 0; bit < 8; bit++) {
    if(maskP3 & (1 << bit)) return CHK_PIN(3, bit);
  }
  return CHK_NONE;
}

// -----------------------------------------------------------------------------------
// The clock, Caps Lock, and every pin seen low
// -----------------------------------------------------------------------------------
void IO_tick(void) {
  DLY_ms(1);
  IO_clock++;
  IO_seenP1 |= IO_lowP1();
  IO_seenP3 |= IO_lowP3();
  if(CAPS_tapped(KBD_getState(), IO_clock)) {
    LED_only(LED_ALL, 60, 60, 60);
    BOOT_restartInto();
  }
}

// -----------------------------------------------------------------------------------
// A press
// -----------------------------------------------------------------------------------
__xdata uint8_t IO_falls;

uint8_t IO_waitPress(uint16_t timeoutMs, uint8_t allowP1, uint8_t allowP3) {
  __xdata uint8_t pin, low, wasLow = 1, steady = 0;
  __xdata uint16_t waited = 0;
  IO_falls = 0;
  while(1) {                                // a pin goes low
    pin = firstPin(IO_lowP1() & allowP1, IO_lowP3() & allowP3);
    if(pin != CHK_NONE) break;
    if(timeoutMs && ++waited >= timeoutMs) return CHK_NONE;
    IO_tick();
  }
  IO_falls = 1;
  while(steady < 50) {                      // then up again, 50 ms steady
    IO_tick();
    low = IO_isLow(pin);
    if(low && !wasLow && IO_falls < 255) IO_falls++;
    steady = low ? 0 : steady + 1;
    wasLow = low;
  }
  return pin;
}

// -----------------------------------------------------------------------------------
// The knob
// -----------------------------------------------------------------------------------
__xdata uint8_t IO_knobX, IO_knobY;
__xdata uint8_t IO_knobStates[IO_KNOB_STATES];
static __xdata uint8_t rawP1[IO_KNOB_STATES], rawP3[IO_KNOB_STATES];   // pins low

static uint8_t lowIn(uint8_t pin, uint8_t i) {
  uint8_t mask = 1 << (pin & 15);
  return (pin >> 4) == 1 ? (rawP1[i] & mask) != 0 : (rawP3[i] & mask) != 0;
}

static void addPin(uint8_t pin, __xdata uint8_t* maskP1, __xdata uint8_t* maskP3) {
  if((pin >> 4) == 1) *maskP1 |= 1 << (pin & 15);
  else *maskP3 |= 1 << (pin & 15);
}

uint8_t IO_recordKnob(uint16_t timeoutMs, uint8_t allowP1, uint8_t allowP3, uint8_t from) {
  __xdata uint8_t n = from + 1, i, p1, p3, chP1, chP3, pin, aP1 = allowP1, aP3 = allowP3;
  __xdata uint16_t waited = 0, quiet = 0;
  if(IO_knobX != CHK_NONE) {                // known pins: only they count
    aP1 = aP3 = 0;
    addPin(IO_knobX, &aP1, &aP3);
    addPin(IO_knobY, &aP1, &aP3);
  }
  rawP1[from] = IO_lowP1() & aP1;           // the rest state
  rawP3[from] = IO_lowP3() & aP3;
  while(1) {
    IO_tick();
    p1 = IO_lowP1() & aP1;
    p3 = IO_lowP3() & aP3;
    if(p1 != rawP1[n - 1] || p3 != rawP3[n - 1]) {
      if(n < IO_KNOB_STATES) {
        rawP1[n] = p1;
        rawP3[n] = p3;
        n++;
      }
      quiet = 0;
    }
    else if(n > from + 1) {
      if(++quiet >= 400) break;             // turned, then still
    }
    else if(timeoutMs && ++waited >= timeoutMs) return 0;
  }
  if(IO_knobX == CHK_NONE) {                // the first two pins that changed
    for(i = from + 1; i < n && IO_knobY == CHK_NONE; i++) {
      chP1 = rawP1[i] ^ rawP1[i - 1];
      chP3 = rawP3[i] ^ rawP3[i - 1];
      while(IO_knobY == CHK_NONE && (pin = firstPin(chP1, chP3)) != CHK_NONE) {
        if(IO_knobX == CHK_NONE) IO_knobX = pin;
        else if(pin != IO_knobX) IO_knobY = pin;
        if((pin >> 4) == 1) chP1 &= ~(1 << (pin & 15));
        else chP3 &= ~(1 << (pin & 15));
      }
    }
    if(IO_knobY == CHK_NONE) {              // one pin only: not a knob
      IO_knobX = CHK_NONE;
      return 0;
    }
  }
  for(i = from; i < n; i++) {               // 2-bit states, 1 = high
    IO_knobStates[i] = (lowIn(IO_knobX, i) ? 0 : 1) | (lowIn(IO_knobY, i) ? 0 : 2);
  }
  return n;
}

// -----------------------------------------------------------------------------------
// LEDs
// -----------------------------------------------------------------------------------
void LED_only(uint8_t led, uint8_t r, uint8_t g, uint8_t b) {
  uint8_t i;
  EA = 0;                                   // WS2812 timing: no interrupt while sending
  for(i = 0; i < 4; i++) {
    if(led == LED_ALL || led == i) NEO_writeColor(r, g, b);
    else NEO_writeColor(0, 0, 0);
  }
  EA = 1;
}
