// Host tests for src/caps.c: Caps Lock pressed 3 times, the way into the bootloader.
// The host sends its keyboard LEDs as a byte: bit 0 Num Lock, bit 1 Caps Lock (USB HID
// LED usage page, LEDs 1 and 2).
//
// Run: tests/run.sh

#include <stdio.h>
#include "caps.h"

static int failures, checks;
#define CHECK(cond, ...) do { checks++; if(!(cond)) { failures++; \
  printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while(0)

#define CAPS 0x02
#define NUM  0x01

// One Caps Lock press = the LED flips. Returns what CAPS_tapped said for that flip.
static uint8_t leds;
static uint8_t press(uint16_t t) {
  leds ^= CAPS;
  return CAPS_tapped(leds, t);
}

int main(void) {
  uint16_t t = 1000;

  // The first report is the starting state, even with Caps Lock on: not a press.
  // Red if the first report counts as a press: the 2nd press below would fire.
  leds = CAPS;
  CHECK(CAPS_tapped(leds, t) == 0, "first report (Caps Lock on) is not a press");
  CHECK(CAPS_tapped(leds, t + 10) == 0, "same state again: nothing");

  // Three presses within 1.5 s: fires on the third, not before
  CHECK(press(t += 200) == 0, "press 1");
  CHECK(press(t += 200) == 0, "press 2");
  CHECK(press(t += 200) == 1, "press 3 fires");

  // Then a new series starts from zero. Red if the count is not reset after firing.
  CHECK(press(t += 200) == 0, "after firing: press 1 of a new series");
  CHECK(press(t += 200) == 0, "press 2");
  CHECK(press(t += 200) == 1, "press 3 fires again");

  // Too slow: the third press comes 1.6 s after the first. Red if the window is ignored.
  t += 5000;
  CHECK(press(t) == 0, "slow series, press 1");
  CHECK(press(t + 800) == 0, "slow series, press 2");
  CHECK(press(t + 1600) == 0, "slow series, press 3 is outside 1.5 s: no");
  // ...and that late press starts a series of its own
  CHECK(press(t + 1700) == 0, "press 2 of the series started by the late press");
  CHECK(press(t + 1800) == 1, "press 3 of it fires");

  // Exactly at the edge: 1.5 s from first to third still counts
  t += 5000;
  press(t); press(t + 700);
  CHECK(press(t + CAPS_WINDOW) == 1, "third press at exactly 1.5 s fires");

  // Num Lock changes alone are not Caps Lock presses. Red if any LED bit counts: from
  // Caps Lock off, so that "any LED on" changes with each Num Lock change.
  t += 5000;
  if(leds & CAPS) { press(t); t += 5000; }
  CHECK(CAPS_tapped(leds ^ NUM, t) == 0, "Num Lock on");
  CHECK(CAPS_tapped(leds, t + 100) == 0, "Num Lock off");
  CHECK(CAPS_tapped(leds ^ NUM, t + 200) == 0, "Num Lock on again: three LED changes, no fire");

  // The millisecond clock wraps at 65536: a series across the wrap still counts
  t = 65000;
  press(t);
  press((uint16_t)(t + 400));
  CHECK(press((uint16_t)(t + 800)) == 1, "series across the clock wrap fires");

  printf("%d checks, %d failed\n", checks, failures);
  return failures ? 1 : 0;
}
