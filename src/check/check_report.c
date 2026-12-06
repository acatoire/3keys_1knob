// ===================================================================================
// Hardware check: the report and the prompt for Claude Code (see check_logic.h)
// ===================================================================================
//
// Only facts the pad saw or the tester confirmed with a key. No brackets, quotes or tabs:
// text editors complete or indent them on their own.

#include "check_logic.h"

static const char* const NAMES[CHK_CONTROLS] = { "key 1", "key 2", "key 3", "knob press" };

static uint8_t keysFound(const CHK_profile* p) {
  uint8_t i, n = 0;
  for(i = CHK_KEY1; i <= CHK_KEY3; i++) {
    if(p->pin[i] != CHK_NONE) n++;
  }
  return n;
}

// The pins of a mask, "P1.4, P3.2", or "none"
static void putMask(uint8_t port, uint8_t mask, uint8_t* first) {
  uint8_t bit;
  for(bit = 0; bit < 8; bit++) {
    if(!(mask & (1 << bit))) continue;
    if(!*first) CHK_puts(", ");
    *first = 0;
    CHK_putPin(CHK_PIN(port, bit));
  }
}

static void putPins(uint8_t maskP1, uint8_t maskP3) {
  uint8_t first = 1;
  putMask(1, maskP1, &first);
  putMask(3, maskP3, &first);
  if(first) CHK_puts("none");
}

static void putBoard(const CHK_profile* p) {
  uint8_t keys = keysFound(p);
  uint8_t knob = p->pin[CHK_KNOB_SW] != CHK_NONE || p->knobA != CHK_NONE;
  CHK_puts("Board: ");
  if(keys) {
    CHK_putNumber(keys);
    CHK_puts(keys == 1 ? " key" : " keys");
    if(knob) CHK_puts(" + knob");
  }
  else CHK_puts(knob ? "knob only" : "no key found");
  CHK_putc('\n');
}

static void putControls(const CHK_profile* p) {
  uint8_t i;
  for(i = 0; i < CHK_CONTROLS; i++) {
    CHK_puts(i == 0 ? "Key 1 left" : NAMES[i]);
    if(i == CHK_KEY3) CHK_puts(" right");
    CHK_puts(" = ");
    CHK_putPin(p->pin[i]);
    CHK_puts(i < CHK_CONTROLS - 1 ? ", " : "\n");
  }
}

static void putKnob(const CHK_profile* p) {
  CHK_puts("Knob: ");
  if(p->knobA == CHK_NONE) {
    CHK_puts("no turn decoded\n");
    return;
  }
  CHK_puts("A = ");
  CHK_putPin(p->knobA);
  CHK_puts(", B = ");
  CHK_putPin(p->knobB);
  CHK_puts(", A falls ");
  CHK_putNumber(p->knobFalls);
  CHK_puts(" times in 2 detents, Mythic Keys needs 2");
  if(p->knobHalf) CHK_puts(", a detent is half a cycle");
  CHK_puts(p->knobCcw ? ", counter-clockwise decodes right\n"
                      : ", counter-clockwise does not decode as -1\n");
}

static void putLeds(const CHK_profile* p) {
  uint8_t i, n = 0;
  for(i = 0; i < CHK_LEDS; i++) {
    if(p->ledKey[i] != CHK_NONE) n++;
  }
  CHK_puts("LEDs: ");
  CHK_putNumber(n);
  CHK_puts(" on P3.4");
  for(i = 0; i < CHK_LEDS; i++) {
    if(p->ledKey[i] == CHK_NONE) continue;
    CHK_puts(", LED ");
    CHK_putNumber(i + 1);
    CHK_puts(" under ");
    CHK_puts(p->ledKey[i] < CHK_CONTROLS ? NAMES[p->ledKey[i]] : "another key");
  }
  if(p->redFirst == 1) CHK_puts(", red and green right\n");
  else if(p->redFirst == 0) CHK_puts(", red and green swapped\n");
  else CHK_puts(", colour order not answered\n");
}

static void putBounce(const CHK_profile* p) {
  uint8_t i, first = 1;
  CHK_puts("Bounce, falls per press: ");
  for(i = 0; i < CHK_CONTROLS; i++) {
    if(p->pin[i] == CHK_NONE) continue;
    if(!first) CHK_puts(", ");
    first = 0;
    CHK_puts(NAMES[i]);
    CHK_putc(' ');
    CHK_putNumber(p->bounce[i]);
  }
  if(first) CHK_puts("nothing pressed");
  CHK_putc('\n');
}

void CHK_report(const CHK_profile* p, const char* version) {
  uint8_t i;
  CHK_puts("\nMythic Keys hardware check ");
  CHK_puts(version);
  CHK_puts(", pad MK-");
  for(i = 0; i < 4; i++) CHK_putHex(p->chipId[i]);
  CHK_putc('\n');
  putBoard(p);
  putControls(p);
  putKnob(p);
  putLeds(p);
  CHK_puts("Low at start: ");
  putPins(p->lowP1, p->lowP3);
  CHK_puts(". Other pins that went low: ");
  putPins(p->otherP1, p->otherP3);
  CHK_puts(".\n");
  putBounce(p);
  CHK_puts("Prompt for Claude Code, in the 3keys_1knob repository:\n"
           "Compare this profile with src/config.h and src/3keys_1knob.c. If they match, record it in\n"
           "the test plan results. If not, add this board to the firmware, update MYTHIC-KEYS.md section\n"
           "The pad, and record it in the test plan results.\n");
}
