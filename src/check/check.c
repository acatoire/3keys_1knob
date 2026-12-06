// ===================================================================================
// Project:   Mythic Keys hardware check: flashed first on a new pad, it finds the
//            wiring of the keys, the knob and the LEDs, types it as a keyboard with a
//            prompt for Claude Code, then hands over to the bootloader.
// Design:    docs/hardware-check.md
// ===================================================================================
//
// Files: check.c the flow, check_io.c pins / LEDs / clock, check_logic.c and
// check_report.c the pure logic (unit tested), ../boot.c and ../caps.c the ways into the
// bootloader shared with Mythic Keys.

#include <config.h>
#include <system.h>
#include <delay.h>
#include <neo.h>
#include <usb_conkbd.h>
#include <usb_handler.h>
#include <boot.h>
#include <mythic.h>
#include "check_logic.h"
#include "check_io.h"

#ifndef CHK_VERSION
#define CHK_VERSION "dev"
#endif

void USB_interrupt(void);
void USB_ISR(void) __interrupt(INT_NO_USB) {
  USB_interrupt();
}

extern uint8_t UsbConfig;

#define ASK_MS       10000                  // a control that does not answer: absent

__xdata CHK_profile prof;

// -----------------------------------------------------------------------------------
// Typing
// -----------------------------------------------------------------------------------
void CHK_putc(char c) {
  KBD_type(c);
}

static void typeAzerty(const char* s) {
  while(*s) KBD_type(CHK_azerty(*s++));
}

// -----------------------------------------------------------------------------------
// Steps. Locals live in xdata: the chip's internal RAM is too small for them.
// -----------------------------------------------------------------------------------
// Pins a key may be on: not low at start, not taken yet
static __xdata uint8_t freeP1, freeP3;

static void take(uint8_t pin) {
  if(pin == CHK_NONE) return;
  if((pin >> 4) == 1) freeP1 &= ~(1 << (pin & 15));
  else freeP3 &= ~(1 << (pin & 15));
}

// Waits for any free pin, LEDs breathing white
static void waitAnyKey(void) {
  __xdata uint8_t level = 0, up = 1;
  while(!(IO_lowP1() & freeP1) && !(IO_lowP3() & freeP3)) {
    if(!(IO_clock & 15)) {
      level = up ? level + 1 : level - 1;
      if(level == 30 || level == 0) up = !up;
      LED_only(LED_ALL, level, level, level);
    }
    IO_tick();
  }
  LED_only(LED_ALL, 0, 0, 0);
  IO_waitPress(0, freeP1, freeP3);
}

static void askControl(uint8_t control, const char* question) {
  __xdata uint8_t pin;
  CHK_puts(question);
  pin = IO_waitPress(ASK_MS, freeP1, freeP3);
  prof.pin[control] = pin;
  prof.bounce[control] = pin == CHK_NONE ? 0 : IO_falls;
  take(pin);
  CHK_puts(": ");
  CHK_putPin(pin);
  CHK_putc('\n');
}

// Two detents one way, into IO_knobStates; returns how many states. knobHalf: the first
// detent did not come back to its rest state.
static __xdata uint8_t knobHalf;

static uint8_t turnKnob(const char* question) {
  __xdata uint8_t n, n2;
  CHK_puts(question);
  n = IO_recordKnob(ASK_MS, freeP1 | prof.lowP1, freeP3 | prof.lowP3, 0);  // may rest low
  if(!n) {
    CHK_puts(": nothing\n");
    return 0;
  }
  knobHalf = IO_knobStates[n - 1] != IO_knobStates[0];
  CHK_puts(", once more");
  n2 = IO_recordKnob(ASK_MS, 0, 0, n - 1);  // starts on the first one's last state
  CHK_puts(n2 ? ": done\n" : ": nothing\n");
  return n2 ? n2 : n;
}

static void askKnob(void) {
  __xdata uint8_t n, a, plus, minus;
  IO_knobX = IO_knobY = CHK_NONE;
  n = turnKnob("Turn the knob one detent clockwise");
  if(!n) return;
  a = CHK_knobPick(IO_knobStates, n);
  prof.knobA = a == 1 ? IO_knobY : IO_knobX;  // not decodable (CHK_NONE): as found
  prof.knobB = a == 1 ? IO_knobX : IO_knobY;
  CHK_knobCount(IO_knobStates, n, a == 1, &plus, &minus);
  prof.knobFalls = plus + minus;
  prof.knobHalf = knobHalf;
  take(IO_knobX);
  take(IO_knobY);
  n = turnKnob("Turn the knob one detent counter-clockwise");
  CHK_knobCount(IO_knobStates, n, a == 1, &plus, &minus);
  prof.knobCcw = a != CHK_NONE && minus && !plus;
}

// The control on this pin
static uint8_t controlOf(uint8_t pin) {
  __xdata uint8_t i;
  if(pin == CHK_NONE) return CHK_NONE;
  for(i = 0; i < CHK_CONTROLS; i++) {
    if(prof.pin[i] == pin) return i;
  }
  return CHK_OTHER;
}

static void askLeds(void) {
  __xdata uint8_t i, pin, keyP1 = 0, keyP3 = 0;
  for(i = 0; i < CHK_CONTROLS; i++) {       // answers come from the controls found
    pin = prof.pin[i];
    if(pin == CHK_NONE) continue;
    if((pin >> 4) == 1) keyP1 |= 1 << (pin & 15);
    else keyP3 |= 1 << (pin & 15);
  }
  LED_only(0, 40, 0, 0);
  CHK_puts("One LED is lit. Press the leftmost key if it is red, the rightmost if it is green");
  i = controlOf(IO_waitPress(ASK_MS, keyP1, keyP3));
  prof.redFirst = i == CHK_KEY1 ? 1 : i == CHK_KEY3 ? 0 : CHK_NONE;
  CHK_puts(prof.redFirst == 1 ? ": red\n" : prof.redFirst == 0 ? ": green\n" : ": no answer\n");
  for(i = 0; i < CHK_LEDS; i++) {
    LED_only(i, 30, 30, 30);
    CHK_puts("LED ");
    CHK_putNumber(i + 1);
    CHK_puts(": press the key under the lit LED, or wait if none is lit");
    pin = IO_waitPress(ASK_MS, keyP1, keyP3);
    prof.ledKey[i] = controlOf(pin);
    CHK_puts(pin == CHK_NONE ? ": none\n" : ": done\n");
  }
  LED_only(LED_ALL, 0, 0, 0);
}

// After the report: a short press types it again, 3 s held enters the bootloader
static void afterReport(void) {
  __xdata uint8_t i, pin;
  __xdata uint16_t held;
  while(1) {
    for(i = 0; i < CHK_CONTROLS; i++) {
      pin = prof.pin[i];
      if(pin == CHK_NONE || !IO_isLow(pin)) continue;
      for(held = 0; IO_isLow(pin) && held < 3000; held++) IO_tick();
      if(held >= 3000) {
        LED_only(LED_ALL, 60, 60, 60);
        BOOT_restartInto();
      }
      for(held = 0; held < 50; held++) IO_tick();   // released: let it settle
      CHK_report(&prof, CHK_VERSION);
    }
    IO_tick();
  }
}

// -----------------------------------------------------------------------------------
// Main
// -----------------------------------------------------------------------------------
void main(void) {
  __xdata uint8_t i;

  CLK_config();
  BOOT_checkRequest();                      // Caps Lock x 3 before the restart: bootloader
  DLY_ms(5);
  NEO_init();
  LED_only(LED_ALL, 0, 0, 0);
  IO_init();
  CHK_clear(&prof);
  for(i = 0; i < 4; i++) prof.chipId[i] = *(__code uint8_t*)(ROM_CHIP_ID_LO + 3 - i);
  DLY_ms(50);                               // pull-ups settle
  prof.lowP1 = IO_lowP1();                  // low at start: listed, never asked for
  prof.lowP3 = IO_lowP3();
  freeP1 = IO_MASK_P1 & ~prof.lowP1;
  freeP3 = IO_MASK_P3 & ~prof.lowP3;
  MK_stringsInit();                         // USB product and serial strings, before USB
  KBD_init();
  while(!UsbConfig) IO_tick();              // a host
  while(IO_clock < 2000) IO_tick();         // and time for it to settle

  // The text editor is open: any key starts. Then the layout, in both codings
  waitAnyKey();
  CHK_puts("\n" CHK_LINE_QWERTY "\n");
  typeAzerty(CHK_LINE_AZERTY "\n");
  waitAnyKey();

  CHK_puts("\nMythic Keys hardware check " CHK_VERSION ". Answer each question on the pad.\n");
  askControl(CHK_KEY1, "Press the leftmost key");
  askControl(CHK_KEY2, "Press the middle key, or wait if there is none");
  askControl(CHK_KEY3, "Press the rightmost key");
  askControl(CHK_KNOB_SW, "Press the knob, or wait if there is none");
  askKnob();
  askLeds();
  prof.otherP1 = IO_seenP1 & freeP1;        // went low, never claimed
  prof.otherP3 = IO_seenP3 & freeP3;
  CHK_report(&prof, CHK_VERSION);
  CHK_puts("Short press on a key: this report again. Hold a key 3 s, or Caps Lock 3 times: "
           "bootloader, to flash Mythic Keys.\n");
  afterReport();
}
