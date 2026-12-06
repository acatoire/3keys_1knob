// ===================================================================================
// Caps Lock pressed 3 times (see caps.h)
// ===================================================================================

#include "caps.h"

#define CAPS_UNKNOWN  0xFF

static __xdata uint8_t  capsLast = CAPS_UNKNOWN;  // Caps Lock bit at the last call
static __xdata uint8_t  capsCount;                // presses in the current series
static __xdata uint16_t capsFirst;                // when the series started

uint8_t CAPS_tapped(uint8_t leds, uint16_t nowMs) {
  uint8_t caps = (leds >> 1) & 1;
  if(capsLast == CAPS_UNKNOWN) {            // first report: the starting state
    capsLast = caps;
    return 0;
  }
  if(caps == capsLast) return 0;
  capsLast = caps;
  if(capsCount == 0 || (uint16_t)(nowMs - capsFirst) > CAPS_WINDOW) {
    capsCount = 0;                          // too late: this press starts a new series
    capsFirst = nowMs;
  }
  if(++capsCount < CAPS_TAPS) return 0;
  capsCount = 0;
  return 1;
}
