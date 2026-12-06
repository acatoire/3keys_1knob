// Host tests for the hardware check's pure logic: src/check/check_logic.c and
// check_report.c. The keyboard (CHK_putc) types into a buffer here.
//
// Run: tests/run.sh

#include <stdio.h>
#include <string.h>
#include "check_logic.h"

static int failures, checks;
#define CHECK(cond, ...) do { checks++; if(!(cond)) { failures++; \
  printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while(0)

static char out[4096];
static size_t outLen;
void CHK_putc(char c) { if(outLen < sizeof(out) - 1) { out[outLen++] = c; out[outLen] = 0; } }
static void reset(void) { outLen = 0; out[0] = 0; }

// -----------------------------------------------------------------------------------
// What a computer shows for a US key code, set to US or to AZERTY (PC). Written from the
// AZERTY layout itself, not from CHK_azerty: the AZERTY character under each US key.
// -----------------------------------------------------------------------------------
static char onUs(char c) { return c; }

static char onAzerty(char c) {
  static const char* us  = "qQaAwWzZ;:!@#$%^&*()";
  static const char* fr  = "aAqQzZwWmM1234567890";
  const char* at = strchr(us, c);
  if(c && at) return fr[at - us];
  if(c >= '0' && c <= '9') return "\xe0&\xe9\"'(-\xe8_\xe7"[c - '0'];  // à & é " ' ( - è _ ç
  return c;                                 // the other letters and space do not move
}

static void show(const char* typed, char (*host)(char), char* shown) {
  while(*typed) *shown++ = host(*typed++);
  *shown = 0;
}

static void azertyCoded(const char* s, char* typed) {
  while(*s) *typed++ = CHK_azerty(*s++);
  *typed = 0;
}

static void testLayoutLines(void) {
  char typed[128], shown[128];

  // The QWERTY line is typed as is: right on US, garbled on AZERTY
  show(CHK_LINE_QWERTY, onUs, shown);
  CHECK(!strcmp(shown, CHK_LINE_QWERTY), "QWERTY line on US: %s", shown);
  show(CHK_LINE_QWERTY, onAzerty, shown);
  CHECK(!strcmp(shown, "Keyboqrd is AZERTY  press q pqd key to stqrt"),
        "QWERTY line on AZERTY reads garbled: %s", shown);

  // The AZERTY line is coded: right on AZERTY, garbled on US. Red if a swap is missing.
  azertyCoded(CHK_LINE_AZERTY, typed);
  show(typed, onAzerty, shown);
  CHECK(!strcmp(shown, CHK_LINE_AZERTY), "AZERTY line on AZERTY: %s", shown);
  show(typed, onUs, shown);
  CHECK(!strcmp(shown, "Keyboqrd is QWERTY  szitch to US AZERTY  then press q pqd key"),
        "AZERTY line on US reads garbled: %s", shown);
}

static void testAzerty(void) {
  const char* all = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";
  char shown[2];
  shown[1] = 0;
  for(const char* c = all; *c; c++) {     // every letter, digit and space round-trips
    shown[0] = onAzerty(CHK_azerty(*c));
    CHECK(shown[0] == *c, "AZERTY: %c shows as %c", *c, shown[0]);
  }
}

// -----------------------------------------------------------------------------------
// Knob. States: bit 0 pin x, bit 1 pin y, 1 = high. Mythic Keys reads B when A falls.
// -----------------------------------------------------------------------------------
static void testKnob(void) {
  uint8_t plus, minus;

  // Full cycle per detent, x = A, clockwise: B high when A falls (x falls at 3->2)
  // 11 -> 10 (x falls, y high) -> 00 -> 01 -> 11 : rest 3 each detent
  const uint8_t xA[] = { 3, 2, 0, 1, 3, 2, 0, 1, 3 };
  CHECK(CHK_knobPick(xA, 9) == 0, "x is A");
  CHK_knobCount(xA, 9, 0, &plus, &minus);
  CHECK(plus == 2 && minus == 0, "2 detents: +2, got +%d -%d", plus, minus);
  // Red if the pick ignores minus: read with y as A it gives one fall each way
  CHK_knobCount(xA, 9, 1, &plus, &minus);
  CHECK(minus > 0, "with y as A it does not decode clockwise");

  // The same knob with its pins the other way round: y is A
  const uint8_t yA[] = { 3, 1, 0, 2, 3, 1, 0, 2, 3 };
  CHECK(CHK_knobPick(yA, 9) == 1, "y is A");

  // Counter-clockwise on the first knob: A falls with B low
  const uint8_t ccw[] = { 3, 1, 0, 2, 3, 1, 0, 2, 3 };
  CHK_knobCount(ccw, 9, 0, &plus, &minus);
  CHECK(plus == 0 && minus == 2, "counter-clockwise: -2, got +%d -%d", plus, minus);

  // Half a cycle per detent: rest 3, then 0, then 3. A falls once in 2 detents
  const uint8_t half[] = { 3, 2, 0, 1, 3 };
  CHECK(CHK_knobPick(half, 5) == 0, "half-cycle knob: x is A");
  CHK_knobCount(half, 5, 0, &plus, &minus);
  CHECK(plus == 1 && minus == 0, "half-cycle: 1 fall in 2 detents, got +%d", plus);

  // Bounce on A while B is high: falls each count. Not decodable when mixed.
  const uint8_t mixed[] = { 3, 2, 0, 1, 3, 1, 0, 2, 3 };
  CHECK(CHK_knobPick(mixed, 9) == CHK_NONE, "one way then the other: not decodable");

  CHK_knobCount(xA, 0, 0, &plus, &minus);
  CHECK(plus == 0 && minus == 0, "no states: nothing");
}

// -----------------------------------------------------------------------------------
// Typing helpers
// -----------------------------------------------------------------------------------
static void testPut(void) {
  reset(); CHK_putPin(CHK_PIN(1, 1));  CHECK(!strcmp(out, "P1.1"), "pin P1.1: %s", out);
  reset(); CHK_putPin(CHK_PIN(3, 5));  CHECK(!strcmp(out, "P3.5"), "pin P3.5: %s", out);
  reset(); CHK_putPin(CHK_NONE);       CHECK(!strcmp(out, "none"), "no pin: %s", out);
  reset(); CHK_putNumber(0);           CHECK(!strcmp(out, "0"), "0: %s", out);
  reset(); CHK_putNumber(7);           CHECK(!strcmp(out, "7"), "7: %s", out);
  reset(); CHK_putNumber(40);          CHECK(!strcmp(out, "40"), "40: %s", out);
  reset(); CHK_putNumber(205);         CHECK(!strcmp(out, "205"), "205: %s", out);
  reset(); CHK_putHex(0x0A);           CHECK(!strcmp(out, "0A"), "hex 0A: %s", out);
  reset(); CHK_putHex(0xF3);           CHECK(!strcmp(out, "F3"), "hex F3: %s", out);
}

// -----------------------------------------------------------------------------------
// The report
// -----------------------------------------------------------------------------------
static int has(const char* s) { return strstr(out, s) != NULL; }

static void noBrackets(const char* what) {
  CHECK(!strpbrk(out, "()[]{}\"'`\t<>"), "%s: no bracket, quote or tab: %s", what, out);
}

static void testReport(void) {
  CHK_profile p;

  // Our pad: 3 keys + knob, as in src/config.h
  CHK_clear(&p);
  p.pin[CHK_KEY1] = CHK_PIN(1, 1); p.pin[CHK_KEY2] = CHK_PIN(1, 7);
  p.pin[CHK_KEY3] = CHK_PIN(1, 6); p.pin[CHK_KNOB_SW] = CHK_PIN(3, 3);
  p.bounce[0] = 1; p.bounce[1] = 2; p.bounce[2] = 1; p.bounce[3] = 1;
  p.knobA = CHK_PIN(3, 1); p.knobB = CHK_PIN(3, 0); p.knobFalls = 2; p.knobCcw = 1;
  p.ledKey[0] = CHK_KEY1; p.ledKey[1] = CHK_KEY2; p.ledKey[2] = CHK_KEY3;
  p.redFirst = 1;
  p.otherP1 = 0x20;
  p.chipId[0] = 0x12; p.chipId[1] = 0x34; p.chipId[2] = 0xAB; p.chipId[3] = 0x0F;
  reset(); CHK_report(&p, "v2.0.0");
  CHECK(has("Mythic Keys hardware check v2.0.0, pad MK-1234AB0F\n"), "header: %s", out);
  CHECK(has("Board: 3 keys + knob\n"), "board");
  CHECK(has("Key 1 left = P1.1, key 2 = P1.7, key 3 right = P1.6, knob press = P3.3\n"), "controls");
  CHECK(has("Knob: A = P3.1, B = P3.0, A falls 2 times in 2 detents, Mythic Keys needs 2, "
            "counter-clockwise decodes right\n"), "knob");
  CHECK(!has("half a cycle"), "not a half-cycle knob");
  CHECK(has("LEDs: 3 on P3.4, LED 1 under key 1, LED 2 under key 2, LED 3 under key 3, "
            "red and green right\n"), "LEDs");
  CHECK(has("Low at start: none. Other pins that went low: P1.5.\n"), "pins");
  CHECK(has("Bounce, falls per press: key 1 1, key 2 2, key 3 1, knob press 1\n"), "bounce");
  CHECK(has("Prompt for Claude Code"), "prompt");
  CHECK(has("src/config.h"), "prompt names the config");
  noBrackets("3 keys + knob");

  // A 2-key pad without knob, half-cycle never seen, green first, a 4th LED elsewhere
  CHK_clear(&p);
  p.pin[CHK_KEY1] = CHK_PIN(1, 4); p.pin[CHK_KEY3] = CHK_PIN(1, 5);
  p.ledKey[0] = CHK_KEY3; p.ledKey[3] = CHK_OTHER;
  p.redFirst = 0;
  p.lowP3 = 0x04; p.lowP1 = 0x01;
  reset(); CHK_report(&p, "dev");
  CHECK(has("Board: 2 keys\n"), "2 keys, no knob: %s", out);
  CHECK(has("key 2 = none"), "no middle key");
  CHECK(has("Knob: no turn decoded\n"), "no knob");
  CHECK(has("LEDs: 2 on P3.4, LED 1 under key 3, LED 4 under another key, red and green swapped\n"),
        "LEDs swapped");
  CHECK(has("Low at start: P1.0, P3.2."), "low at start, P1 before P3");
  noBrackets("2 keys");

  // Knob only, half-cycle detents, counter-clockwise not decoded
  CHK_clear(&p);
  p.pin[CHK_KNOB_SW] = CHK_PIN(3, 3);
  p.knobA = CHK_PIN(3, 0); p.knobB = CHK_PIN(3, 1); p.knobFalls = 1; p.knobHalf = 1;
  reset(); CHK_report(&p, "dev");
  CHECK(has("Board: knob only\n"), "knob only");
  CHECK(has("A falls 1 times in 2 detents, Mythic Keys needs 2, a detent is half a cycle, "
            "counter-clockwise does not decode as -1\n"), "half-cycle knob: %s", out);
  CHECK(has("colour order not answered"), "no colour answer");

  // Nothing at all, and a single key
  CHK_clear(&p);
  reset(); CHK_report(&p, "dev");
  CHECK(has("Board: no key found\n"), "nothing found");
  CHECK(has("Bounce, falls per press: nothing pressed\n"), "nothing pressed");
  CHECK(has("LEDs: 0 on P3.4"), "no LED");
  noBrackets("empty");
  p.pin[CHK_KEY2] = CHK_PIN(1, 7);
  reset(); CHK_report(&p, "dev");
  CHECK(has("Board: 1 key\n"), "1 key");
}

int main(void) {
  testLayoutLines();
  testAzerty();
  testKnob();
  testPut();
  testReport();
  printf("%d checks, %d failed\n", checks, failures);
  return failures ? 1 : 0;
}
