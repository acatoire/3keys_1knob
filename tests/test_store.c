// Host tests for src/mk_store.c: Data-Flash format, modes 0 / 1-5 / 6 / 7, layers,
// and the vendor protocol decoder fed with the messages ch57x-keyboard-tool really sends
// (tests/k8890-messages.txt, printed by the tool's own Keyboard8890::bind_key / set_led).
// Expected key codes come from the USB HID usage tables, not from those messages.
//
// Run: tests/run.sh

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mythic.h"
#include "usb_conkbd.h"

// ---- stand-ins for the hardware -----------------------------------------------------
static uint8_t flash[128];
static int writes;

uint8_t MK_flashRead(uint8_t addr) { return flash[addr & 127]; }
void MK_flashWrite(uint8_t addr, uint8_t value) { flash[addr & 127] = value; writes++; }
void MK_flashUpdate(uint8_t addr, uint8_t value) {
  if(MK_flashRead(addr) != value) MK_flashWrite(addr, value);
}

enum { SENT_NONE, SENT_TYPE, SENT_CODE, SENT_MEDIA };
static int sentKind, sentCount;
static unsigned sentA, sentB;
void KBD_type(uint8_t key) { sentKind = SENT_TYPE; sentA = key; sentB = 0; sentCount++; }
void KBD_typeCode(uint8_t mod, uint8_t code) { sentKind = SENT_CODE; sentA = mod; sentB = code; sentCount++; }
void CON_type(uint16_t key) { sentKind = SENT_MEDIA; sentA = key; sentB = 0; sentCount++; }
static void sentReset(void) { sentKind = SENT_NONE; sentA = sentB = 0; sentCount = 0; }

// ---- checks ------------------------------------------------------------------------
static int failures, checks;
#define CHECK(cond, ...) do { checks++; if(!(cond)) { failures++; \
  printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while(0)

// ---- the tool's messages -----------------------------------------------------------
static const char* messagesPath;

// Feeds every message of one CASE of the capture file to MK_vendorMessage, 64 bytes each
static void feed(const char* name) {
  FILE* f = fopen(messagesPath, "r");
  char line[256];
  int inCase = 0, found = 0;
  if(!f) { printf("cannot open %s\n", messagesPath); exit(2); }
  while(fgets(line, sizeof line, f)) {
    line[strcspn(line, "\n")] = 0;
    if(!strncmp(line, "CASE ", 5)) { inCase = !strcmp(line + 5, name); found |= inCase; continue; }
    if(inCase && !strncmp(line, "MSG ", 4)) {
      uint8_t msg[64] = {0};
      int n = 0; char* p = line + 4;
      while(*p && n < 64) { msg[n++] = (uint8_t)strtoul(p, &p, 16); while(*p == ' ') p++; }
      MK_vendorMessage(msg, 64);
    }
  }
  fclose(f);
  if(!found) { printf("no CASE %s in %s\n", name, messagesPath); exit(2); }
}

static void expectBinding(uint8_t layer, uint8_t control, uint8_t type, uint8_t a, uint8_t b,
                          const char* what) {
  uint8_t s = MK_slot(layer, control);
  CHECK(flash[s] == type && flash[s + 1] == a && flash[s + 2] == b,
        "%s: layer %d control %d = %02x %02x %02x, expected %02x %02x %02x", what, layer,
        control, flash[s], flash[s + 1], flash[s + 2], type, a, b);
}

// A pad that ran the vendor firmware: Data-Flash full of unknown bytes
static void vendorLeftovers(void) {
  int i;
  for(i = 0; i < 128; i++) flash[i] = (uint8_t)(0x5A ^ (i * 37));
  flash[MK_FLASH_VERSION] = 0x00;
}

// HID usage codes (USB HID Usage Tables, keyboard page 0x07)
#define HID_A 0x04
#define HID_B 0x05
#define HID_C 0x06
#define HID_D 0x07
#define HID_E 0x08
#define HID_F 0x09
#define HID_G 0x0A
#define HID_H 0x0B
#define HID_I 0x0C
#define HID_J 0x0D
#define HID_K 0x0E
#define HID_L 0x0F
#define HID_M 0x10
#define HID_N 0x11
#define HID_O 0x12
#define HID_P 0x13
#define HID_Q 0x14
#define HID_R 0x15
#define HID_S 0x16
#define HID_T 0x17
#define HID_U 0x18
#define HID_V 0x19
#define HID_W 0x1A
#define HID_X 0x1B
#define HID_Z 0x1D
#define HID_ENTER 0x28
#define HID_KP1 0x59
#define HID_KP3 0x5B
#define HID_CTRL 0x01                       // modifier bits: left ctrl, left shift
#define HID_SHIFT 0x02
#define CONSUMER_VOLUME_UP 0x00E9
#define CONSUMER_CALCULATOR 0x0192          // above 0xFF: needs both bytes

// The HID usage KBD_type(key) puts in the report, by the rules of src/usb_conkbd.c for the
// keys the built-in maps use: a lower-case letter is its usage (a = 0x04), a KBD_KEY_* code
// is the usage + 136. Anything else: 0.
static unsigned usageOfTyped(unsigned key) {
  if(key >= 136) return key - 136;
  if(key >= 'a' && key <= 'z') return key - 'a' + HID_A;
  return 0;
}

int main(int argc, char** argv) {
  int i, before;
  uint8_t keep[128];
  messagesPath = argc > 1 ? argv[1] : "tests/k8890-messages.txt";

  // --- layout -------------------------------------------------------------------------
  CHECK(MK_slot(1, MK_KEY1) == 16 && MK_slot(3, MK_KNOB_CCW) == 16 + 17 * 3, "binding slots");
  CHECK(MK_FLASH_END <= 128, "bindings fit the 128-byte Data-Flash");
  {                                         // red if a numpad code is wrong
    const uint8_t numpad[5] = {KBD_KEY_KP_1, KBD_KEY_KP_2, KBD_KEY_KP_3, KBD_KEY_KP_4, KBD_KEY_KP_5};
    for(i = 0; i < 5; i++)
      CHECK((uint8_t)(numpad[i] - 136) == HID_KP1 + i, "numpad %d = HID 0x%02x", i + 1, HID_KP1 + i);
  }

  // --- first start after the vendor firmware: cleared ---------------------------------
  vendorLeftovers();
  flash[MK_FLASH_PLAYER] = 3;
  CHECK(MK_player() == 0, "no marker: player 0 whatever byte 6 holds");
  memcpy(keep, flash, 128);
  MK_init();
  for(i = 0; i < MK_FLASH_END; i++) {
    uint8_t expected = i == MK_FLASH_LAYER ? 1 : i == MK_FLASH_VERSION ? MK_FORMAT : 0;
    CHECK(flash[i] == expected, "after MK_init, byte %d = %02x, expected %02x", i, flash[i], expected);
  }
  for(i = MK_FLASH_END; i < 128; i++) CHECK(flash[i] == keep[i], "byte %d past the layout untouched", i);
  CHECK(MK_player() == 0 && MK_layer() == 1, "player 0, layer 1");
  for(i = 1; i <= MK_LAYERS; i++) CHECK(!MK_programmed(i), "layer %d not programmed", i);

  // Formatted once: isp55e0's keys written afterwards are kept by the next starts
  flash[MK_FLASH_KEYS] = 'q';
  MK_init();
  CHECK(flash[MK_FLASH_KEYS] == 'q', "MK_init leaves a formatted Data-Flash alone");
  flash[MK_FLASH_KEYS] = 0;

  // --- player number and layer ---------------------------------------------------------
  MK_savePlayer(5);  CHECK(MK_player() == 5, "player 5 saved");
  MK_savePlayer(6);  CHECK(MK_player() == 6, "player 6 saved");
  flash[MK_FLASH_PLAYER] = 200; CHECK(MK_player() == 0, "player out of range reads 0");
  MK_saveLayer(3);   CHECK(MK_layer() == 3, "layer 3 saved");
  flash[MK_FLASH_LAYER] = 0;    CHECK(MK_layer() == 1, "layer 0 reads 1");
  flash[MK_FLASH_LAYER] = 9;    CHECK(MK_layer() == 1, "layer 9 reads 1");
  MK_savePlayer(0); MK_saveLayer(1);

  // --- mode 0: the tool's messages ------------------------------------------------------
  memcpy(keep, flash, 16);
  feed("p3 key1 l");       expectBinding(1, MK_KEY1, MK_BIND_KEY, 0, HID_L, "key 1 = l");
  feed("p3 key2 n");       expectBinding(1, MK_KEY2, MK_BIND_KEY, 0, HID_N, "key 2 = n");
  feed("p3 key3 numpad3"); expectBinding(1, MK_KEY3, MK_BIND_KEY, 0, HID_KP3, "key 3 = numpad 3");
  feed("p3 ccw k");        expectBinding(1, MK_KNOB_CCW, MK_BIND_KEY, 0, HID_K, "knob ccw = k");
  feed("p3 press enter");  expectBinding(1, MK_KNOB_SW, MK_BIND_KEY, 0, HID_ENTER, "knob press = enter");
  feed("p3 cw j");         expectBinding(1, MK_KNOB_CW, MK_BIND_KEY, 0, HID_J, "knob cw = j");
  CHECK(MK_programmed(1) && !MK_programmed(2) && !MK_programmed(3), "only layer 1 programmed");

  feed("layer2 key1 ctrl-a");   expectBinding(2, MK_KEY1, MK_BIND_KEY, HID_CTRL, HID_A, "layer 2 ctrl-a");
  feed("layer3 key2 volumeup"); expectBinding(3, MK_KEY2, MK_BIND_MEDIA, CONSUMER_VOLUME_UP & 0xFF,
                                              CONSUMER_VOLUME_UP >> 8, "layer 3 volume up");
  expectBinding(1, MK_KEY1, MK_BIND_KEY, 0, HID_L, "layer 1 key 1 still l");
  CHECK(MK_programmed(2) && MK_programmed(3), "layers 2 and 3 programmed");
  feed("layer2 key3 calculator");                 // red if the high byte is lost
  expectBinding(2, MK_KEY3, MK_BIND_MEDIA, CONSUMER_CALCULATOR & 0xFF, CONSUMER_CALCULATOR >> 8,
                "layer 2 calculator");

  feed("layer1 key3 sequence a,b"); expectBinding(1, MK_KEY3, MK_BIND_KEY, 0, HID_A, "sequence keeps its first key");
  feed("layer1 key3 shift-f");      expectBinding(1, MK_KEY3, MK_BIND_KEY, HID_SHIFT, HID_F, "shift-f");
  feed("layer1 key1 mouse click");  expectBinding(1, MK_KEY1, MK_BIND_NONE, 0, 0, "mouse: the key sends nothing");

  before = writes;
  feed("layer4 key1 x (out of range)");
  CHECK(writes == before, "layer 4 writes nothing (%d writes)", writes - before);
  feed("led 2");
  CHECK(writes == before, "LED command writes nothing (%d writes)", writes - before);
  {                                         // short or foreign messages write nothing
    uint8_t shortMsg[3] = {0x03, 0x01, 0x11}, other[64] = {0x02, 0x01, 0x11, 0x01, 0x01, 0x00, 0x04};
    MK_vendorMessage(shortMsg, 3); MK_vendorMessage(other, 64);
    CHECK(writes == before, "short message or another report ID writes nothing");
  }
  {                                         // a 4th button (key id 4): the pad has 3. Red if
    uint8_t button4[64] = {0x03, 0x04, 0x11, 0x01, 0x01, 0x00, HID_A};  // unknown ids are not
    MK_vendorMessage(button4, 64);          // filtered: the slot of control 0xFF is byte 13
    CHECK(writes == before, "key id 4 writes nothing (%d writes)", writes - before);
  }
  CHECK(!memcmp(keep, flash, 16), "bytes 0..15 (mode 6 keys, player, layer, marker) untouched");

  // --- what each mode sends ------------------------------------------------------------
  {                                         // players 1..5: every control of every seat, as
    static const uint8_t seat[MK_SEATS][MK_CONTROLS] = {  // HID usages, in the order of MK_KEY1..
      // key 1, key 2, key 3,       knob press, cw,    ccw       (docs/quick-guide.md)
      { HID_D, HID_E, HID_KP1,     HID_ENTER,  HID_B, HID_C },
      { HID_H, HID_I, HID_KP1 + 1, HID_ENTER,  HID_F, HID_G },
      { HID_L, HID_N, HID_KP1 + 2, HID_ENTER,  HID_J, HID_K },
      { HID_R, HID_S, HID_KP1 + 3, HID_ENTER,  HID_O, HID_P },
      { HID_V, HID_X, HID_KP1 + 4, HID_ENTER,  HID_T, HID_U },
    };
    static const uint8_t moves[] = { HID_A, HID_Q, HID_Z, HID_W, HID_M };  // QWERTY != AZERTY
    for(int p = 1; p <= MK_SEATS; p++) {
      for(int c = 0; c < MK_CONTROLS; c++) {
        unsigned usage;
        sentReset(); MK_send(p, 1, c);
        usage = usageOfTyped(sentA);
        CHECK(sentCount == 1 && sentKind == SENT_TYPE && usage == seat[p - 1][c],
              "player %d control %d sends usage 0x%02X, expected 0x%02X", p, c, usage, seat[p - 1][c]);
        for(unsigned m = 0; m < sizeof moves; m++)
          CHECK(usage != moves[m], "player %d control %d: usage 0x%02X moves on AZERTY", p, c, usage);
        sentReset(); MK_send(p, 3, c);
        CHECK(usageOfTyped(sentA) == seat[p - 1][c], "player %d control %d ignores the layer", p, c);
      }
    }
  }
  sentReset(); MK_send(3, 1, MK_KEY3);
  CHECK(sentKind == SENT_TYPE && sentA == KBD_KEY_KP_3, "player 3 key 3 = numpad 3");
  sentReset(); MK_send(3, 1, MK_KNOB_SW);
  CHECK(sentKind == SENT_TYPE && sentA == KBD_KEY_RETURN, "player 3 knob press = Enter");
  sentReset(); MK_send(1, 1, MK_KNOB_CW);
  CHECK(sentKind == SENT_TYPE && sentA == 'b', "player 1 knob cw = b");

  flash[MK_FLASH_KEYS + MK_KEY1] = 'q';     // as isp55e0 would have written
  flash[MK_FLASH_KEYS + MK_KNOB_CCW] = KBD_KEY_F13;
  sentReset(); MK_send(6, 1, MK_KEY1);
  CHECK(sentKind == SENT_TYPE && sentA == 'q', "player 6 key 1 = byte 0");
  sentReset(); MK_send(6, 1, MK_KNOB_CCW);
  CHECK(sentKind == SENT_TYPE && sentA == KBD_KEY_F13, "player 6 knob ccw = byte 5");
  sentReset(); MK_send(6, 1, MK_KEY2);
  CHECK(sentKind == SENT_TYPE && sentA == 0, "player 6 unset key = KBD_type(0), which sends nothing");

  sentReset(); MK_send(0, 1, MK_KEY2);
  CHECK(sentKind == SENT_CODE && sentA == 0 && sentB == HID_N, "player 0 layer 1 key 2 = n");
  sentReset(); MK_send(0, 1, MK_KEY3);
  CHECK(sentKind == SENT_CODE && sentA == HID_SHIFT && sentB == HID_F, "player 0 layer 1 key 3 = shift-f");
  sentReset(); MK_send(0, 2, MK_KEY1);
  CHECK(sentKind == SENT_CODE && sentA == HID_CTRL && sentB == HID_A, "player 0 layer 2 key 1 = ctrl-a");
  sentReset(); MK_send(0, 3, MK_KEY2);
  CHECK(sentKind == SENT_MEDIA && sentA == CONSUMER_VOLUME_UP, "player 0 layer 3 key 2 = volume up");
  sentReset(); MK_send(0, 2, MK_KEY3);
  CHECK(sentKind == SENT_MEDIA && sentA == CONSUMER_CALCULATOR, "player 0 layer 2 key 3 = calculator (sent 0x%04X)", sentA);
  sentReset(); MK_send(0, 1, MK_KEY1);
  CHECK(sentCount == 0, "player 0 unbound key sends nothing");
  sentReset(); MK_send(0, 2, MK_KEY2);
  CHECK(sentCount == 0, "player 0 layer 2 key 2 (never bound) sends nothing");
  {                                         // mode 7, event screens. Expected values are HID
    struct { uint8_t control; uint8_t usage; const char* name; } screen[] = {  // usages (+136)
      { MK_KEY1,     0x4B, "key 1 = Page Up" },
      { MK_KEY2,     0x4E, "key 2 = Page Down" },
      { MK_KEY3,     0x3E, "key 3 = F5" },
      { MK_KNOB_SW,  0x28, "knob press = Enter" },
      { MK_KNOB_CW,  0x4F, "knob cw = Right arrow" },
      { MK_KNOB_CCW, 0x50, "knob ccw = Left arrow" },
    };
    for(int i = 0; i < 6; i++) {
      sentReset(); MK_send(7, 1, screen[i].control);
      CHECK(sentCount == 1 && sentKind == SENT_TYPE && sentA == screen[i].usage + 136u,
            "player 7 %s (sent 0x%02X)", screen[i].name, sentA);
      sentReset(); MK_send(7, 3, screen[i].control);
      CHECK(sentA == screen[i].usage + 136u, "player 7 ignores the layer: %s", screen[i].name);
    }
  }

  printf("%d checks, %d failed\n", checks, failures);
  return failures ? 1 : 0;
}
