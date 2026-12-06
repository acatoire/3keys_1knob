// ===================================================================================
// Project:   Mythic Keys, firmware for the 3 keys + knob pads of the Mythic Tools
//            physical controller (CH552G)
// Based on:  biemster/3keys_1knob, itself on wagiminator's MacroPad Mini v1.1 (2023)
// License:   http://creativecommons.org/licenses/by-sa/3.0/
// Design:    MYTHIC-KEYS.md
// ===================================================================================
//
// Start-up, read once (the first that matches wins):
// - keys 1 + 2 + 3 held: player number mode (0..7 on the 3 LEDs, knob press saves)
// - knob held:           layer mode (layer 1..3 for mode 0, knob press saves)
// - key 1 held:          bootloader, LEDs white (flash a new firmware over USB)
// - any time, Caps Lock pressed 3 times on the computer: bootloader too (no button needed)
// - nothing:             normal. The LEDs play a chaser, then show the player number for
//                        10 s, steady, in its colour. Keys work during the sequence.
//
// What the keys send depends on the player number (src/mythic.h): 1..5 the Mythic
// Tools key map, 0 the keys ch57x-keyboard-tool uploaded (vendor protocol, on a second
// USB interface copied from the vendor firmware), 6 the keys set with isp55e0, 7 the event
// screens (arrows, Page Up / Page Down, Enter, F5). The USB product string carries the
// player number ("Mythic Keys P3", "Mythic Keys Screen"), the serial number comes from
// the chip ID.
//
// Compilation: CH552, 16 MHz internal clock, SDCC. See MYTHIC-KEYS.md.
// ===================================================================================

#include <config.h>
#include <system.h>
#include <delay.h>
#include <neo.h>
#include <usb_conkbd.h>
#include <usb_handler.h>
#include <mythic.h>
#include <boot.h>
#include <caps.h>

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

// All three LEDs white: the bootloader is next
void LED_white(void) {
  uint8_t i;
  for(i = 0; i < 3; i++) LED_set(i, 60, 60, 60);
  LED_show();
}

// Saved: two green blinks, then restart (the host reads the USB strings again)
void savedAndRestart(void) {
  uint8_t i;
  for(i = 0; i < 2; i++) {
    LED_off(); LED_show(); DLY_ms(150);
    LED_set(0, 0, 40, 0); LED_set(1, 0, 40, 0); LED_set(2, 0, 40, 0); LED_show(); DLY_ms(150);
  }
  LED_off(); LED_show();
  RST_now();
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
      savedAndRestart();
    }
    swLast = !PIN_read(PIN_ENC_SW);

    if(t & 0x40) LED_bits(value, 128);      // blink about 1.5 times a second
    else LED_off();
    LED_show();
    t++;
    DLY_ms(5);
  }
}

// ===================================================================================
// Layer mode: knob held at start-up
// ===================================================================================
// Key n picks layer n, the knob steps through 1..3, the knob press (after releasing it)
// saves and restarts. The layer's LED blinks white while not saved. Layers only change
// what mode 0 sends (the keys ch57x-keyboard-tool uploaded for that layer).
void layerMode(void) {
  uint8_t value = MK_layer();
  uint8_t keys = KEY_BITS();
  uint8_t now, pressed, i, t = 0;
  __bit swLast = !PIN_read(PIN_ENC_SW);     // held to get here: not a press
  int8_t step;

  encLastA = PIN_read(PIN_ENC_A);
  while(1) {
    now = KEY_BITS();
    pressed = now & ~keys;
    keys = now;
    for(i = 0; i < 3; i++) {
      if(pressed & (1 << i)) value = i + 1;
    }
    step = ENC_read();
    if(step > 0) value = value >= MK_LAYERS ? 1 : value + 1;
    else if(step < 0) value = value <= 1 ? MK_LAYERS : value - 1;

    if(!PIN_read(PIN_ENC_SW) && !swLast) {  // knob press: save
      MK_saveLayer(value);
      savedAndRestart();
    }
    swLast = !PIN_read(PIN_ENC_SW);

    LED_off();
    if(t & 0x40) LED_number(value - 1, 7, 128);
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
  uint8_t player, layer, keys, now, pressed, i, len, blink = 0;
  __bit programmed;
  __idata uint8_t flash[3];                 // key press flash, per LED
  uint16_t tick = 0;
  uint16_t clock = 0;                       // milliseconds, wraps (Caps Lock taps)
  __bit swLast;
  int8_t step;

  CLK_config();                             // 16 MHz first: the LED timing needs it
  BOOT_checkRequest();                      // Caps Lock x 3 before the restart: bootloader
  DLY_ms(5);
  NEO_init();
  LED_off(); LED_show();
  MK_init();                                // first start after the vendor firmware: clear

  keys = KEY_BITS();
  if(keys == 7) playerMode();               // never returns (restarts)
  if(!PIN_read(PIN_ENC_SW)) layerMode();    // never returns (restarts)
  if(keys & 1) {                            // key 1: bootloader
    LED_white();
    BOOT_now();
  }

  for(i = 0; i < 3; i++) flash[i] = 0;
  player = MK_player();
  layer = MK_layer();
  programmed = player != MK_PLAYER_VENDOR || MK_programmed(layer);
  MK_stringsInit();                         // USB product and serial strings, before USB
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
        MK_send(player, layer, MK_KEY1 + i);
      }
    }

    // Knob press and turn
    if(!PIN_read(PIN_ENC_SW) && !swLast) MK_send(player, layer, MK_KNOB_SW);
    swLast = !PIN_read(PIN_ENC_SW);
    step = ENC_read();
    if(step > 0) MK_send(player, layer, MK_KNOB_CW);
    else if(step < 0) MK_send(player, layer, MK_KNOB_CCW);

    // ch57x-keyboard-tool writing to the config interface: save, flash the LEDs. Mode 0
    // reads its keys from Data-Flash at each press, so they work at once.
    len = HID_EP2_waiting();
    if(len) {
      MK_vendorMessage(EP2_buffer, len);
      HID_EP2_next();
      for(i = 0; i < 3; i++) flash[i] = 128;
      if(player == MK_PLAYER_VENDOR) programmed = MK_programmed(layer);
    }

    // LEDs: start-up chaser, then the player number, then dark; a pressed key flashes
    // in the player's colour and fades. Mode 0 without keys blinks orange for as long
    // as nothing is uploaded: a pad that sends nothing must not look dead.
    if(tick < CHASER_TICKS) {
      LED_off();
      LED_number((tick / 20) % 3, 7, 128);  // white dot running over the 3 LEDs
    }
    else if(!programmed) LED_bits(0, (blink & 0x40) ? 128 : 0);
    else if(tick < CHASER_TICKS + SHOW_TICKS) LED_bits(player, 128);  // steady: the saved setting
    else LED_off();
    blink++;
    for(i = 0; i < 3; i++) {
      if(flash[i]) {
        LED_number(i, player, flash[i]);
        flash[i] -= flash[i] > 4 ? 4 : flash[i];
      }
    }
    LED_show();

    // Caps Lock pressed 3 times on the computer: restart into the bootloader
    if(CAPS_tapped(KBD_getState(), clock)) {
      LED_white();
      BOOT_restartInto();
    }

    if(tick < CHASER_TICKS + SHOW_TICKS) tick++;
    clock += 5;
    DLY_ms(5);
    WDT_reset();
  }
}
