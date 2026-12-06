// ===================================================================================
// Mythic Keys: what the pad keeps and what its keys send, without hardware access
// ===================================================================================
//
// Only MK_flashRead / MK_flashUpdate / MK_flashWrite and the KBD_ / CON_ senders are
// called, so tests/ builds this file on the computer with stand-ins for them, and feeds
// it the messages ch57x-keyboard-tool really sends.

#include "mythic.h"
#include "usb_conkbd.h"

// -----------------------------------------------------------------------------------
// Data-Flash: format, player number, layer
// -----------------------------------------------------------------------------------
void MK_init(void) {
  uint8_t i;
  if(MK_flashRead(MK_FLASH_VERSION) == MK_FORMAT) return;
  for(i = 0; i < MK_FLASH_END; i++) MK_flashUpdate(i, 0);  // no keys, player 0, no bindings
  MK_flashUpdate(MK_FLASH_LAYER, 1);
  MK_flashUpdate(MK_FLASH_VERSION, MK_FORMAT);
}

uint8_t MK_player(void) {
  uint8_t p;
  if(MK_flashRead(MK_FLASH_VERSION) != MK_FORMAT) return 0;  // MK_init not run yet
  p = MK_flashRead(MK_FLASH_PLAYER);
  return p > 7 ? 0 : p;
}

void MK_savePlayer(uint8_t player) {
  MK_flashUpdate(MK_FLASH_PLAYER, player & 7);
}

uint8_t MK_layer(void) {
  uint8_t l = MK_flashRead(MK_FLASH_LAYER);
  return (l >= 1 && l <= MK_LAYERS) ? l : 1;
}

void MK_saveLayer(uint8_t layer) {
  MK_flashUpdate(MK_FLASH_LAYER, layer);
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

// Mode 7, event screens: the knob steps through the screens, the buttons do it too for
// whoever prefers them, key 3 reloads. Knob and buttons send different keys, so a page
// can tell them apart; Page Up / Page Down are also what presentation remotes send, so the
// pad drives slides as well. All of them sit at the same place on QWERTY and AZERTY.
__code uint8_t MK_SCREEN_KEYS[6] = {
  // key 1,         key 2,             key 3,       knob press,     cw,                  ccw
  KBD_KEY_PAGE_UP, KBD_KEY_PAGE_DOWN, KBD_KEY_F5, KBD_KEY_RETURN, KBD_KEY_RIGHT_ARROW, KBD_KEY_LEFT_ARROW
};

void MK_send(uint8_t player, uint8_t layer, uint8_t control) {
  uint8_t s, type;
  if(player >= 1 && player <= MK_SEATS) KBD_type(MK_SEAT_KEYS[player - 1][control]);
  else if(player == MK_PLAYER_SCREEN) KBD_type(MK_SCREEN_KEYS[control]);
  else if(player == MK_PLAYER_ISP) KBD_type(MK_flashRead(MK_FLASH_KEYS + control));  // 0 = nothing
  else if(player == MK_PLAYER_VENDOR) {
    s = MK_slot(layer, control);
    type = MK_flashRead(s);
    if(type == MK_BIND_KEY) KBD_typeCode(MK_flashRead(s + 1), MK_flashRead(s + 2));
    else if(type == MK_BIND_MEDIA) CON_type(MK_flashRead(s + 1) | ((uint16_t)MK_flashRead(s + 2) << 8));
  }
}

// -----------------------------------------------------------------------------------
// Mode 0: the vendor's protocol (k8890)
// -----------------------------------------------------------------------------------
//
// Messages are 64 bytes; the first byte, 0x03, is the config interface's report ID.
//   03 fe <layer> 01 01                       start of a binding (ignored)
//   03 <key> <layer<<4 | 1> <n> <i> <mod> <code>  keyboard: item i of n, i = 0 is empty
//   03 <key> <layer<<4 | 2> <low> <high>       media key (consumer usage)
//   03 <key> <layer<<4 | 3> ...                mouse (not supported: the key sends nothing)
//   03 aa aa                                   end of a binding (ignored)
//   03 a1 01 / 03 b0 18 <mode> / 03 aa a1      LED mode (ignored for now)
// Layers are numbered from 1. Key ids: button n = n + 1, knob 0 = 13 ccw, 14 press,
// 15 cw. A keyboard sequence keeps only its first key (no room for 5 per control).

static uint8_t controlOf(uint8_t id) {
  switch(id) {
    case 1:  return MK_KEY1;
    case 2:  return MK_KEY2;
    case 3:  return MK_KEY3;
    case 13: return MK_KNOB_CCW;
    case 14: return MK_KNOB_SW;
    case 15: return MK_KNOB_CW;
  }
  return 0xFF;                                // start, end, LED, or a key the pad lacks
}

uint8_t MK_slot(uint8_t layer, uint8_t control) {
  return MK_FLASH_BINDINGS + ((layer - 1) * MK_CONTROLS + control) * 3;
}

void MK_setBinding(uint8_t layer, uint8_t control, uint8_t type, uint8_t a, uint8_t b) {
  uint8_t s = MK_slot(layer, control);
  MK_flashUpdate(s + 1, a);
  MK_flashUpdate(s + 2, b);
  MK_flashUpdate(s, type);                    // type last: its bytes are in place first
}

uint8_t MK_programmed(uint8_t layer) {
  uint8_t c;
  for(c = 0; c < MK_CONTROLS; c++) {
    if(MK_flashRead(MK_slot(layer, c)) != MK_BIND_NONE) return 1;
  }
  return 0;
}

void MK_vendorMessage(__xdata const uint8_t* msg, uint8_t len) {
  uint8_t control, layer, kind;
  if(len < 7 || msg[0] != 0x03) return;
  control = controlOf(msg[1]);
  if(control == 0xFF) return;
  layer = msg[2] >> 4;
  kind  = msg[2] & 0x0F;
  if(layer < 1 || layer > MK_LAYERS) return;  // the tool allows 16 layers, the pad keeps 3

  if(kind == 1) {
    if(msg[4] == 1) MK_setBinding(layer, control, MK_BIND_KEY, msg[5], msg[6]);
    else if(msg[4] == 0 && msg[3] == 0) MK_setBinding(layer, control, MK_BIND_NONE, 0, 0);
  }
  else if(kind == 2) MK_setBinding(layer, control, MK_BIND_MEDIA, msg[3], msg[4]);
  else MK_setBinding(layer, control, MK_BIND_NONE, 0, 0);
}
