// ===================================================================================
// Mythic Keys: player number, keys per seat, colours, USB strings (CH552)
// ===================================================================================

#include "ch554.h"
#include "usb.h"
#include "mythic.h"
#include "usb_conkbd.h"

// -----------------------------------------------------------------------------------
// Data-Flash (after ch55xduino's eeprom.c): byte n is at DATA_FLASH_ADDR + 2n.
// -----------------------------------------------------------------------------------
uint8_t MK_flashRead(uint8_t addr) {
  ROM_ADDR_H = DATA_FLASH_ADDR >> 8;
  ROM_ADDR_L = addr << 1;
  ROM_CTRL   = ROM_CMD_READ;
  return ROM_DATA_L;
}

void MK_flashWrite(uint8_t addr, uint8_t value) {
  __bit ea = EA;
  EA = 0;                                     // no interrupt inside the safe-mode sequences
  SAFE_MOD = 0x55;
  SAFE_MOD = 0xAA;
  GLOBAL_CFG |= bDATA_WE;                     // allow Data-Flash writes
  SAFE_MOD = 0x00;
  ROM_ADDR_H = DATA_FLASH_ADDR >> 8;
  ROM_ADDR_L = addr << 1;
  ROM_DATA_L = value;
  if(ROM_STATUS & bROM_ADDR_OK) ROM_CTRL = ROM_CMD_WRITE;
  SAFE_MOD = 0x55;
  SAFE_MOD = 0xAA;
  GLOBAL_CFG &= ~bDATA_WE;                    // protect it again
  SAFE_MOD = 0x00;
  EA = ea;
}

uint8_t MK_player(void) {
  uint8_t p;
  if(MK_flashRead(MK_FLASH_VERSION) != MK_FORMAT) return 0;  // blank or another layout
  p = MK_flashRead(MK_FLASH_PLAYER);
  return p > 7 ? 0 : p;
}

void MK_savePlayer(uint8_t player) {
  MK_flashWrite(MK_FLASH_PLAYER, player & 7);
  MK_flashWrite(MK_FLASH_VERSION, MK_FORMAT);
}

// -----------------------------------------------------------------------------------
// Key map (mythic-tools-specs, physical controller): knob right = life +1, knob left =
// life -1, key 1 = end of turn, key 2 = to define, key 3 = numpad 1..5 (the player number,
// readable on a computer), knob press = Enter (next turn). Only keys that sit at the same
// place on QWERTY and AZERTY.
// -----------------------------------------------------------------------------------
__code uint8_t MK_SEAT_KEYS[MK_SEATS][6] = {
  // key 1, key 2, key 3,         knob press,     cw,  ccw
  {  'd',   'e',   KBD_KEY_KP_1, KBD_KEY_RETURN, 'b', 'c' },  // player 1
  {  'h',   'i',   KBD_KEY_KP_2, KBD_KEY_RETURN, 'f', 'g' },  // player 2
  {  'l',   'n',   KBD_KEY_KP_3, KBD_KEY_RETURN, 'j', 'k' },  // player 3
  {  'r',   's',   KBD_KEY_KP_4, KBD_KEY_RETURN, 'o', 'p' },  // player 4
  {  'v',   'x',   KBD_KEY_KP_5, KBD_KEY_RETURN, 't', 'u' },  // player 5
};

uint8_t MK_key(uint8_t player, uint8_t control) {
  if(player >= 1 && player <= MK_SEATS) return MK_SEAT_KEYS[player - 1][control];
  return 0;                                   // KBD_type(0) sends nothing
}

// -----------------------------------------------------------------------------------
// Colours, kept dim: up to 15 LEDs share the phone's power through the hub.
// 0 orange (not set), 1 red, 2 green, 3 blue, 4 yellow, 5 purple, 6 cyan, 7 white.
// -----------------------------------------------------------------------------------
__code uint8_t MK_COLOURS[8][3] = {
  { 32, 10,  0 }, { 40,  0,  0 }, {  0, 40,  0 }, {  0,  0, 40 },
  { 32, 24,  0 }, { 28,  0, 32 }, {  0, 28, 32 }, { 24, 24, 24 },
};

uint8_t MK_red(uint8_t n)   { return MK_COLOURS[n & 7][0]; }
uint8_t MK_green(uint8_t n) { return MK_COLOURS[n & 7][1]; }
uint8_t MK_blue(uint8_t n)  { return MK_COLOURS[n & 7][2]; }

// -----------------------------------------------------------------------------------
// USB strings, UTF-16LE: [length, type 3, char, 0, char, 0, ...]
// -----------------------------------------------------------------------------------
__code char MK_PRODUCT[] = "Mythic Keys";
__code char MK_HEX[] = "0123456789ABCDEF";

static uint8_t put(__xdata uint8_t* buf, uint8_t len, char c) {
  buf[len] = c;
  buf[len + 1] = 0;
  return len + 2;
}

uint8_t MK_stringDescr(uint8_t index, __xdata uint8_t* buf) {
  uint8_t len = 2;
  uint8_t i, b;
  if(index == 2) {                            // product: "Mythic Keys P3"
    for(i = 0; MK_PRODUCT[i]; i++) len = put(buf, len, MK_PRODUCT[i]);
    b = MK_player();
    if(b >= 1 && b <= MK_SEATS) {
      len = put(buf, len, ' ');
      len = put(buf, len, 'P');
      len = put(buf, len, '0' + b);
    }
  }
  else {                                      // serial: "MK-" + chip ID, 8 hex digits
    len = put(buf, len, 'M');
    len = put(buf, len, 'K');
    len = put(buf, len, '-');
    for(i = 0; i < 4; i++) {                  // 0x3FFF down to 0x3FFC, high byte first
      b = *(__code uint8_t*)(ROM_CHIP_ID_LO + 3 - i);
      len = put(buf, len, MK_HEX[b >> 4]);
      len = put(buf, len, MK_HEX[b & 15]);
    }
  }
  buf[0] = len;
  buf[1] = USB_DESCR_TYP_STRING;
  return len;
}
