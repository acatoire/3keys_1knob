// ===================================================================================
// Mythic Keys: player number, keys per seat, colours, USB strings (CH552)
// ===================================================================================

#include "ch554.h"
#include "usb.h"
#include "mythic.h"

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

void MK_flashUpdate(uint8_t addr, uint8_t value) {
  if(MK_flashRead(addr) != value) MK_flashWrite(addr, value);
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
__code char MK_SCREEN[] = " Screen";
#ifdef MK_CHECK
__code char MK_CHECK_NAME[] = " Check";
#endif
__code char MK_HEX[] = "0123456789ABCDEF";

// Built once by MK_stringsInit, before USB starts. The USB interrupt only copies them:
// it must not call into this file (Data-Flash registers and SDCC's overlaid parameters
// are shared with the main loop).
__xdata uint8_t MK_productDescr[MK_PRODUCT_DESCR_SIZE];
__xdata uint8_t MK_serialDescr[MK_SERIAL_DESCR_SIZE];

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
    #ifdef MK_CHECK                           // the hardware check firmware
    for(i = 0; MK_CHECK_NAME[i]; i++) len = put(buf, len, MK_CHECK_NAME[i]);
    #else
    b = MK_player();
    if(b >= 1 && b <= MK_SEATS) {
      len = put(buf, len, ' ');
      len = put(buf, len, 'P');
      len = put(buf, len, '0' + b);
    }
    else if(b == MK_PLAYER_SCREEN) {          // "Mythic Keys Screen"
      for(i = 0; MK_SCREEN[i]; i++) len = put(buf, len, MK_SCREEN[i]);
    }
    #endif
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

void MK_stringsInit(void) {
  MK_stringDescr(2, MK_productDescr);
  MK_stringDescr(3, MK_serialDescr);
}
