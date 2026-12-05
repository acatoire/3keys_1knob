// ===================================================================================
// Mythic Keys: player number, keys per seat, colours, USB strings (CH552)
// ===================================================================================
//
// The player number (1 to 5, 0 = not set) lives in the chip's Data-Flash (128 bytes
// inside the CH552, used as an EEPROM). It picks the keys the pad sends, from the
// Mythic Tools key map. The USB serial number comes from the chip's factory ID, so
// every pad is unique without being set.

#pragma once
#include <stdint.h>

#define MK_SEATS            5         // players 1..5
#define MK_FLASH_PLAYER     6         // Data-Flash byte: player number
#define MK_FLASH_VERSION    8         // Data-Flash byte: format version
#define MK_FORMAT           0x4D      // 'M': a vendor's leftover byte is unlikely to match

// Data-Flash, byte addresses 0..127
uint8_t MK_flashRead(uint8_t addr);
void    MK_flashWrite(uint8_t addr, uint8_t value);

// Player number saved on the pad: 0 when not set or not valid
uint8_t MK_player(void);
void    MK_savePlayer(uint8_t player);

// The 6 keys of the pad, in upstream's order: key 1, key 2, key 3, knob press,
// knob clockwise, knob counter-clockwise. Seats 1..5 use the key map; any other number
// sends nothing (0 = not set: the vendor firmware left unknown bytes in Data-Flash).
uint8_t MK_key(uint8_t player, uint8_t control);
#define MK_KEY1     0
#define MK_KEY2     1
#define MK_KEY3     2
#define MK_KNOB_SW  3
#define MK_KNOB_CW  4
#define MK_KNOB_CCW 5

// Colour of a number 0..7 (0 = not set): red, green, blue components
uint8_t MK_red(uint8_t n);
uint8_t MK_green(uint8_t n);
uint8_t MK_blue(uint8_t n);

// USB string descriptors 2 (product, with the player number) and 3 (serial, from the
// chip ID), written into buf; returns the descriptor's length in bytes.
uint8_t MK_stringDescr(uint8_t index, __xdata uint8_t* buf);
