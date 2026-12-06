// ===================================================================================
// Mythic Keys: player number, keys per mode, layers, colours, USB strings (CH552)
// ===================================================================================
//
// Everything the pad keeps lives in the chip's Data-Flash (128 bytes inside the CH552,
// used as an EEPROM). The player number picks what the keys send:
//   1..5  the Mythic Tools key map, one seat each (keys built into the firmware)
//   0     like the vendor: the keys ch57x-keyboard-tool uploaded, per layer
//   6     like upstream: the keys in bytes 0..5, set with isp55e0
//   7     event screens: arrows, Page Up / Page Down, Enter, F5 (built into the firmware)
// The USB serial number comes from the chip's factory ID, so every pad is unique.

#pragma once
#include <stdint.h>

// Data-Flash layout (byte addresses)
#define MK_FLASH_KEYS       0         // 0..5: mode 6 keys (upstream's layout, isp55e0)
#define MK_FLASH_PLAYER     6         // player number, 0..7
#define MK_FLASH_LAYER      7         // layer 1..3, for mode 0
#define MK_FLASH_VERSION    8         // format marker
#define MK_FLASH_BINDINGS   16        // mode 0 keys: 3 layers x 6 controls x 3 bytes
#define MK_FLASH_END        (MK_FLASH_BINDINGS + MK_LAYERS * MK_CONTROLS * 3)
#define MK_FORMAT           0x4D      // 'M': a vendor's leftover byte is unlikely to match

#define MK_SEATS            5         // players 1..5
#define MK_PLAYER_VENDOR    0         // keys from ch57x-keyboard-tool
#define MK_PLAYER_ISP       6         // keys from isp55e0
#define MK_PLAYER_SCREEN    7         // event screens
#define MK_LAYERS           3
#define MK_CONTROLS         6

// The 6 controls, in upstream's order (also the order of bytes 0..5)
#define MK_KEY1     0
#define MK_KEY2     1
#define MK_KEY3     2
#define MK_KNOB_SW  3
#define MK_KNOB_CW  4
#define MK_KNOB_CCW 5

// A mode 0 binding: type, then two bytes
#define MK_BIND_NONE        0         // sends nothing
#define MK_BIND_KEY         1         // HID modifiers, HID key code
#define MK_BIND_MEDIA       2         // consumer usage, low byte, high byte

// Data-Flash, byte addresses 0..127
uint8_t MK_flashRead(uint8_t addr);
void    MK_flashWrite(uint8_t addr, uint8_t value);
void    MK_flashUpdate(uint8_t addr, uint8_t value);   // writes only when it changes

// At power-up: a Data-Flash without our marker (a pad that ran the vendor firmware) is
// cleared, so the vendor's leftovers never become keys, a player number or a binding.
void    MK_init(void);

uint8_t MK_player(void);                // 0..7
void    MK_savePlayer(uint8_t player);
uint8_t MK_layer(void);                 // 1..3
void    MK_saveLayer(uint8_t layer);

// Mode 0 bindings
uint8_t MK_slot(uint8_t layer, uint8_t control);       // Data-Flash address of a binding
void    MK_setBinding(uint8_t layer, uint8_t control, uint8_t type, uint8_t a, uint8_t b);
uint8_t MK_programmed(uint8_t layer);   // 1 when the layer has at least one binding
// One 64-byte message of ch57x-keyboard-tool (vendor protocol, k8890), from the config
// interface: key bindings are saved, the rest (start, end, LED) is ignored.
void    MK_vendorMessage(__xdata const uint8_t* msg, uint8_t len);

// Sends what a control is set to, for this player number and layer
void    MK_send(uint8_t player, uint8_t layer, uint8_t control);

// Colour of a number 0..7 (0 = not set): red, green, blue components
uint8_t MK_red(uint8_t n);
uint8_t MK_green(uint8_t n);
uint8_t MK_blue(uint8_t n);

// USB string descriptors 2 (product, with the player number) and 3 (serial, from the
// chip ID), written into buf; returns the descriptor's length in bytes. Main loop only.
uint8_t MK_stringDescr(uint8_t index, __xdata uint8_t* buf);

// Both descriptors, built once at start-up (call before KBD_init). The USB interrupt
// copies them from here and calls nothing else of this file.
#define MK_PRODUCT_DESCR_SIZE 40        // "Mythic Keys Screen": 2 + 2 x 18 = 38
#define MK_SERIAL_DESCR_SIZE  24        // "MK-" + 8 hex digits: 2 + 2 x 11 = 24
extern __xdata uint8_t MK_productDescr[MK_PRODUCT_DESCR_SIZE];
extern __xdata uint8_t MK_serialDescr[MK_SERIAL_DESCR_SIZE];
void    MK_stringsInit(void);
