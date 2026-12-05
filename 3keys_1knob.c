// ===================================================================================
// Project:   Mythic Keys, firmware for the 3 keys + knob pads of the Mythic Tools
//            physical controller (CH552G)
// Based on:  biemster/3keys_1knob, itself on wagiminator's MacroPad Mini v1.1 (2023)
// License:   http://creativecommons.org/licenses/by-sa/3.0/
// Design:    MYTHIC-KEYS.md
// ===================================================================================
//
// Start-up, read once (the first that matches wins):
// - keys 1 + 2 + 3 held: player number mode (set 1..5 on the 3 LEDs, knob press saves)
// - key 1 held:          bootloader, LEDs white (flash a new firmware over USB)
// - nothing:             normal. The LEDs play a chaser, then show the player number for
//                        10 s, steady, in its colour. Keys work during the sequence.
//
// The pad sends its player's keys from the Mythic Tools key map (include/mythic.c). The
// USB product string carries the player number ("Mythic Keys P3"), the serial number
// comes from the chip ID.
//
// Compilation: CH552, 16 MHz internal clock, SDCC. See MYTHIC-KEYS.md.
// ===================================================================================

#include <config.h>
#include <system.h>
#include <delay.h>
#include <neo.h>
#include <usb_conkbd.h>
#include <mythic.h>

void USB_interrupt(void);
void USB_ISR(void) __interrupt(INT_NO_USB) {
  USB_interrupt();
}

// ===================================================================================
// LEDs: one colour per LED, written in one go
// ===================================================================================
__idata uint8_t ledR[3], ledG[3], ledB[3];

void LED_show(void) {
  uint8_t i;
  EA = 0;                                   // WS2812 timing: no interrupt while sending
  for(i = 0; i < 3; i++) NEO_writeColor(ledR[i], ledG[i], ledB[i]);
  EA = 1;
}

void LED_set(uint8_t i, uint8_t r, uint8_t g, uint8_t b) {
  ledR[i] = r; ledG[i] = g; ledB[i] = b;
}

// LED i in the colour of number n, at level/128 of its brightness (level 0..128)
void LED_number(uint8_t i, uint8_t n, uint8_t level) {
  LED_set(i, ((uint16_t)MK_red(n) * level) >> 7, ((uint16_t)MK_green(n) * level) >> 7,
          ((uint16_t)MK_blue(n) * level) >> 7);
}

void LED_off(void) {
  uint8_t i;
  for(i = 0; i < 3; i++) LED_set(i, 0, 0, 0);
}

// The number as 3 bits (LED 1 = 1, LED 2 = 2, LED 3 = 4), in its colour.
// 0 shows on all three, dimmer, so the display never looks dead.
void LED_bits(uint8_t n, uint8_t level) {
  uint8_t i;
  for(i = 0; i < 3; i++) {
    if(n == 0) LED_number(i, 0, level >> 2);
    else if(n & (1 << i)) LED_number(i, n, level);
    else LED_set(i, 0, 0, 0);
  }
}

// ===================================================================================
// Inputs: 3 keys, knob switch, knob turn
// ===================================================================================
#define KEY_BITS() ((!PIN_read(PIN_KEY1)) | ((!PIN_read(PIN_KEY2)) << 1) | ((!PIN_read(PIN_KEY3)) << 2))

__bit encLastA;

// +1 clockwise, -1 counter-clockwise, 0 no step. Upstream's decoding (B on the falling
// edge of A), without its busy wait: a knob left between two detents with A low used to
// hold the loop until the watchdog reset the pad.
int8_t ENC_read(void) {
  __bit a = PIN_read(PIN_ENC_A);
  int8_t step = 0;
  if(encLastA && !a) step = PIN_read(PIN_ENC_B) ? 1 : -1;
  encLastA = a;
  return step;
}

// ===================================================================================
// Player number mode: 3 keys held at start-up
// ===================================================================================
// Each key flips its bit, the knob steps the number, the knob press saves and restarts
// the pad (the host reads the USB strings again). The lit LEDs blink while the number
// is not saved, unlike the steady display at start-up. Unplugging saves nothing.
void playerMode(void) {
  uint8_t value = MK_player();
  uint8_t keys = KEY_BITS();                // held to get here: no flip on release
  uint8_t now, pressed, t = 0;
  __bit swLast = !PIN_read(PIN_ENC_SW);
  int8_t step;

  encLastA = PIN_read(PIN_ENC_A);
  while(1) {
    now = KEY_BITS();
    pressed = now & ~keys;                  // keys that went down
    keys = now;
    value ^= pressed;                       // bit 0..2 = key 1..3
    step = ENC_read();
    if(step) value = (value + step) & 7;

    if(!PIN_read(PIN_ENC_SW) && !swLast) {  // knob press: save
      MK_savePlayer(value);
      for(t = 0; t < 2; t++) {              // two green blinks: saved
        LED_off(); LED_show(); DLY_ms(150);
        LED_set(0, 0, 40, 0); LED_set(1, 0, 40, 0); LED_set(2, 0, 40, 0); LED_show(); DLY_ms(150);
      }
      LED_off(); LED_show();
      RST_now();
    }
    swLast = !PIN_read(PIN_ENC_SW);

    if(t & 0x40) LED_bits(value, 128);      // blink about 3 times a second
    else LED_off();
    LED_show();
    t++;
    DLY_ms(5);
  }
}

// ===================================================================================
// Main
// ===================================================================================
#define CHASER_TICKS   180                  // about 1 s of chaser
#define SHOW_TICKS     1800                 // then about 10 s of the player number

void main(void) {
  uint8_t player, keys, now, pressed, i;
  __idata uint8_t flash[3];                 // key press flash, per LED
  uint16_t tick = 0;
  __bit swLast;
  int8_t step;

  CLK_config();                             // 16 MHz first: the LED timing needs it
  DLY_ms(5);
  NEO_init();
  LED_off(); LED_show();

  keys = KEY_BITS();
  if(keys == 7) playerMode();               // never returns (restarts)
  if(keys & 1) {                            // key 1: bootloader
    for(i = 0; i < 3; i++) LED_set(i, 60, 60, 60);
    LED_show();
    BOOT_now();
  }

  for(i = 0; i < 3; i++) flash[i] = 0;
  player = MK_player();
  KBD_init();
  WDT_start();                              // about 1 s at 16 MHz: fed every loop
  swLast = !PIN_read(PIN_ENC_SW);           // held at start-up: not a press
  encLastA = PIN_read(PIN_ENC_A);

  while(1) {
    // Keys
    now = KEY_BITS();
    pressed = now & ~keys;
    keys = now;
    for(i = 0; i < 3; i++) {
      if(pressed & (1 << i)) {
        flash[i] = 128;
        KBD_type(MK_key(player, MK_KEY1 + i));
      }
    }

    // Knob press and turn
    if(!PIN_read(PIN_ENC_SW) && !swLast) KBD_type(MK_key(player, MK_KNOB_SW));
    swLast = !PIN_read(PIN_ENC_SW);
    step = ENC_read();
    if(step > 0) KBD_type(MK_key(player, MK_KNOB_CW));
    else if(step < 0) KBD_type(MK_key(player, MK_KNOB_CCW));

    // LEDs: start-up chaser, then the player number, then dark; a pressed key flashes
    // in the player's colour and fades.
    if(tick < CHASER_TICKS) {
      LED_off();
      LED_number((tick / 20) % 3, 7, 128);  // white dot running over the 3 LEDs
    }
    else if(tick < CHASER_TICKS + SHOW_TICKS) {
      if(player == 0) LED_bits(0, (tick & 0x40) ? 128 : 0);  // not set: blinks orange
      else LED_bits(player, 128);           // steady: the saved setting
    }
    else LED_off();
    for(i = 0; i < 3; i++) {
      if(flash[i]) {
        LED_number(i, player, flash[i]);
        flash[i] -= flash[i] > 4 ? 4 : flash[i];
      }
    }
    LED_show();

    if(tick < CHASER_TICKS + SHOW_TICKS) tick++;
    DLY_ms(5);
    WDT_reset();
  }
}
