# Mythic Keys firmware: design notes

A fork of [biemster/3keys_1knob](https://github.com/biemster/3keys_1knob) (itself built on
[wagiminator](https://github.com/wagiminator)'s CH552 code, CC BY-SA 3.0) for the physical
controller of the Mythic Tools life counter: one 3 keys + knob pad per player, all on one USB hub
plugged into the phone. Ticket: SM-2302. Built and tested on the computer, not flashed on a pad yet.

## The pad

AliExpress "3 keys + 1 knob", WCH CH552, USB ID `1189:8890` on the vendor firmware.
Pins from upstream (to check on our board before flashing, a variant exists):

| Part | Pin |
|---|---|
| Key 1, 2, 3 | P1.1, P1.7, P1.6 |
| Knob A, B, press | P3.1, P3.0, P3.3 (`config.h`) |
| 3 RGB LEDs (WS2812), one per key | P3.4 |
| Bootloader on the vendor firmware | P1.5 (chip pin 3) to GND (chip pin 14) while plugging in |

Our board (photo 2026-12-05): the chip is a **CH552G**, SOP-16.

![The CH552G on our pad](docs/board-ch552g.png)

The marking looks upside down on this photo: if so, pin 1 is top right, pin 3 (P1.5) is the third
from the right on the top row, pin 14 (GND) the third from the right on the bottom row. Find the
pin-1 dot before wiring. Use a thin wire, not a screwdriver (pins 2 and 4 are next to pin 3); the
USB connector's metal shield is also ground. CH552G pins, counted from the pin-1
dot: 1 P3.2, 2 P1.4, **3 P1.5**, 4 P1.6, 5 P1.7, 6 RST, 7 P3.1, 8 P3.0, 9 P1.1, 10 P3.3, 11 P3.4,
12 P3.6 (D+), 13 P3.7 (D−), **14 GND**, 15 VCC, 16 V33. Upstream's pins all match this package
(keys on 9, 5, 4; knob on 8, 7, 10; LEDs on 11). To check against the datasheet before the first
wire.

## Identity: two separate things

**Serial number: unique, automatic, never set by hand.** The CH552 has a factory chip ID in ROM
(`ROM_CHIP_ID_LO` / `_HI` at `0x3FFC` / `0x3FFE`, in `src/ch554.h`). The USB serial string is
built from it at start-up (`MK-1A2B3C4D`), so every pad is told apart without a register, and a
pad keeps its serial whatever it is set to. (`PRODUCT_STR` and `SERIAL_STR` in `config.h` are
upstream's fixed strings, no longer sent.)

**Player number: chosen on the pad, stored in data flash.** It says which seat the pad is for
(1 to 5). It is what decides the pad's keys: one binary for every pad, and the pad sends its
seat's keys from the key map (player 3: J K L, N, numpad 3; knob press Enter). No key config per
pad, no register at flash time: set the number on the pad, done. It also goes in the USB product
string (`Mythic Keys P3`), so the computer tools and the app can show it.

The other numbers are for other uses of the same pad (see "Modes 0 and 6"):

| Number | Keys |
|---|---|
| 1 to 5 | The Mythic Tools key map, one seat each |
| 0 | Like the vendor: the keys `ch57x-keyboard-tool` uploaded, per layer. A freshly flashed pad is here, sends nothing and blinks orange until the tool has sent keys |
| 6 | Like upstream: the keys set with `isp55e0` |
| 7 | Event screens: the knob and keys 1-2 change screen, key 3 reloads (see "Mode 7") |

### Mode 7: event screens

For the screens shown at an event: one pad changes screen without a mouse. The keys are built
into the firmware, like players 1 to 5, and the USB product string is `Mythic Keys Screen`.

| Control | Key | Without changing the page | What the page can do with it |
|---|---|---|---|
| Knob clockwise / counter-clockwise | Right / Left arrow | next / previous slide in slide tools | next / previous screen |
| Key 1 / key 2 | Page Up / Page Down | what presentation remotes send (PowerPoint, Keynote, Google Slides, PDF readers) | previous / next screen, or a bigger jump |
| Knob press | Enter | clicks what has the focus | opens or confirms the screen shown |
| Key 3 | F5 | reloads the page in Chrome, Edge and Firefox on Windows and Linux | catch F5 and reload only the data |

- The knob and the buttons send different keys on purpose: a page can treat them alike today and
  apart later, without flashing the pads again.
- Every key sits at the same place on QWERTY and AZERTY.
- A real reload leaves the browser's fullscreen (Fullscreen API); kiosk mode is not affected.
  Safari does not reload on F5. In both cases the page should catch F5 itself.
- Layers do not change mode 7.

Why not a register at flash time: it needs a computer and a list kept in sync with the pads, and
reassigning a pad at the table means reflashing. The chip ID gives uniqueness for free; the seat
is a choice, so it belongs to the pad's user.

## Start-up modes

Read once at power-up, in this order (the first that matches wins):

| Held while plugging in | Mode |
|---|---|
| Keys 1 + 2 + 3 | **Player number** |
| Knob pressed | **Layer** |
| Key 1 alone | **Bootloader** (upstream, kept: flashing without opening the case) |
| Nothing | Normal |

And at any time, **Caps Lock pressed 3 times within 1.5 s** on the computer: the LEDs go white and
the pad restarts into the bootloader (`src/caps.c`, `src/boot.c`, shared with the
[hardware check](docs/hardware-check.md)). A software reset keeps one byte (`RESET_KEEP`): the
firmware sets it, restarts, and jumps to the bootloader before USB starts, so the computer sees a
clean unplug.

The 3-key combo is tested before key 1 alone, since it contains key 1.

### Start-up LED sequence

Every start plays a sequence, so anyone at the table sees which pad is whose, and in which mode it
started:

1. **Chaser** (about 1 s): the LEDs light one after the other. The pad is alive.
2. **Player number, 10 s, steady:** the 3 LEDs show the number in binary, **in the colour of that
   number**, lit without blinking: steady means "this is the saved setting". Then the LEDs go back
   to their game behaviour.

A special mode (player number, layer) skips the sequence and goes straight into its own blinking
display. That is how you see a pad did not start normally. The bootloader
keeps upstream's all-white.

**Colour per number** (binary + colour, so it reads either way):

| Number | LEDs (1 2 3) | Colour |
|---|---|---|
| 0 (vendor mode) | ○ ○ ○ | all three dim orange: blinking while no key is uploaded for the layer, steady after |
| 1 | ● ○ ○ | red |
| 2 | ○ ● ○ | green |
| 3 | ● ● ○ | blue |
| 4 | ○ ○ ● | yellow |
| 5 | ● ○ ● | purple |
| 6 | ○ ● ● | cyan (isp55e0 keys) |
| 7 | ● ● ● | white (event screens) |

To align with the player colours of the app's game screen if it has fixed ones.

### Player number mode

- The 3 LEDs are the 3 bits of the number: LED 1 = 1, LED 2 = 2, LED 3 = 4 (lit = 1), in the
  colour of the current number (table above), so the colour changes as the bits change.
- The lit LEDs **blink** while the value is not saved, the opposite of the steady 10 s at start-up:
  blinking = being edited, steady = saved. (Number 0, all off, shows as one dim blink of all
  three so the mode stays visible.)
- Each key toggles its LED. Values 0 to 7: 1 to 5 are the players, 0 vendor mode, 6 isp55e0
  keys, 7 event screens.
- Knob press saves to data flash, the LEDs blink green twice, the pad restarts (the USB
  descriptors are only read at enumeration, so the phone sees the new product string).
- Turning the knob also steps the value up and down, as a second way in.
- Unplugging without the knob press changes nothing.

Binary alone is not obvious to read for everyone; the colour per number makes it readable at a
glance.

### Layer mode

Built. Hold the knob pressed while plugging in:

- Key 1, 2 or 3 picks layer 1, 2 or 3; turning the knob steps through them. The layer's LED
  blinks white (layer 1 = LED 1, …) while not saved.
- Release the knob, then press it: saved, two green blinks, the pad restarts.
- Only at start-up: no layer switch can happen by mistake during a game (see SM-2303 on the vendor
  firmware, where we don't know how layers switch).
- Today a layer only changes what mode 0 sends: the keys `ch57x-keyboard-tool` uploaded for that
  layer (its `layers:` list, first 3 entries). Modes 1-5 and 6 ignore it. What a layer could do in
  the game (another key set, a "commander damage" knob) is still open, with the same AZERTY rule.

## LED modes wanted

From SM-2302: active player (all green), turn passed (green chaser to the left), key lights while
pressed, memo (press on, press off), disco, player dead (red, or a red flat line), end of game
(winner chaser, losers blink red). Key and memo work on the pad alone. The others follow the
game, so the phone must send them: a second HID interface with an output report, the keyboard
interface staying a keyboard. That is the biggest change (`usb_descr.c`, `usb_handler.c`).

## Key 3: the numpad

Key 3 sends the player's number on the numpad (player 3: numpad 3), so a computer shows which pad
typed. The numpad does not depend on the keyboard layout (QWERTY, AZERTY). The Android app matches
the physical key (scan code), so it reads numpad 3 whatever Num Lock is. On a Windows or Linux
computer with Num Lock off, the numpad sends End, Down, Page Down, Left and nothing for 5: the
digit only shows with Num Lock on (the computer's setting, not the pad's). macOS has no Num Lock.

## The vendor's USB layout (read 2026-12-05)

A pad on the vendor firmware has 4 HID interfaces: 0 boot keyboard (IN `0x81`, 64 bytes), 1 the
config interface (OUT `0x02`, 64 bytes, no IN), 2 (IN `0x83`, 4 bytes, media keys probably), 3 boot
mouse (IN `0x82`, 4 bytes). `ch57x-keyboard-tool` looks for an interrupt endpoint `0x02` and writes
its 64-byte messages there; on macOS it needs no sudo because that interface is not the keyboard.
Upstream's firmware has one interface, a keyboard whose OUT endpoint `0x02` carries the Num Lock /
Caps Lock LEDs: the tool would find it, but macOS holds the keyboard, so the upload would need
sudo. This branch copies the vendor's config interface instead (see "Modes 0 and 6"). Its HID
report descriptor, read from the pad: vendor usage page `0xFF00`, report ID 3, 64-byte input and
output reports; macOS lets any program open it, unlike the keyboard, mouse and media interfaces
(access denied without root).

## Modes 0 and 6 (built 2026-12-05, not flashed)

- **0: like the vendor.** The pad keeps the vendor's USB ID and copies its USB layout, config
  interface included, so `ch57x-keyboard-tool` programs it as a `ch57x-2`, without sudo on macOS.
  The pad decodes the tool's messages (`03 fe` start, `03 <key> <layer|kind> …`, `03 aa aa` end)
  and keeps the keys in Data-Flash: one key with its modifiers, or a media key, per control,
  3 layers. Limits: a sequence of keys keeps its first key (5 keys per control do not fit in 128
  bytes), a mouse action makes the key send nothing, layers beyond 3 and the LED command are
  ignored (the LEDs flash on each message received, as a sign of life). The keys work as soon as
  they arrive, no restart. Until the tool has sent keys, the pad sends nothing and blinks orange.
  The tool can write to the pad in any mode; only mode 0 uses what it wrote.
- **6: like upstream.** Keys from Data-Flash bytes 0-5, set with `isp55e0` in bootloader mode
  (key 1 held while plugging in): ASCII characters or the `KBD_KEY_…` codes of
  `src/usb_conkbd.h`, 0 = nothing, in the order key 1, key 2, key 3, knob press, knob
  clockwise, knob counter-clockwise.

**Vendor leftovers.** A pad that ran the vendor firmware keeps its Data-Flash when flashed. At its
first start on our firmware (no `0x4D` marker), the pad clears bytes 0-69 (player 0, layer 1, no
keys, no bindings) and writes the marker; later starts leave everything alone. So the vendor's
bytes never become keys, in any mode. The only order to respect: start the pad once on our
firmware before running `isp55e0` (flashing then unplugging does it).

**USB layout.** Interface 0 is the keyboard (keys and media keys, IN `0x81`), interface 1 the
vendor's config interface copied byte for byte (vendor usage page `0xFF00`, report ID 3, OUT `0x02`,
64 bytes). The keyboard has no OUT endpoint any more, but keeps its LED output report (Num Lock,
Caps Lock…): the host sends it with `SET_REPORT` on the control endpoint, and the pad reads the
Caps Lock bit, the way into the bootloader without a wire (Caps Lock pressed 3 times within
1.5 s, `src/caps.c`; see [docs/hardware-check.md](docs/hardware-check.md)). While a message is being saved, the
config endpoint answers NAK, so the tool waits instead of overwriting it. The product and serial
strings are built once at start-up into XRAM; the USB interrupt only copies them (it must not call
the Data-Flash code the main loop also runs).

## Data flash layout

| Byte | Content |
|---|---|
| 0-5 | Mode 6 keys (upstream's layout, `isp55e0`): key 1, 2, 3, knob press, knob cw, knob ccw |
| 6 | Player number, 0-7 |
| 7 | Layer, 1-3 |
| 8 | Format marker `0x4D` ('M'): without it the pad clears 0-69 at start-up |
| 9-15 | Free |
| 16-69 | Mode 0 keys: 3 layers × 6 controls × 3 bytes (type 0 none / 1 key / 2 media, then modifiers + HID key code, or the media code low + high) |
| 70-127 | Free (not cleared) |

## Build and flash (macOS)

Set up once (done on Axel's Mac, 2026-12-05):

```bash
brew install sdcc libusb binutils     # binutils: macOS has no GNU objcopy
python3 -m venv .venv && .venv/bin/pip install pyusb
```

Build (upstream's code builds with SDCC 4.6.0; the `.bin` differs from upstream's prebuilt one by
a few bytes, a newer compiler):

```bash
make bin      # writes build/3keys_1knob.bin; finds Homebrew's objcopy by itself
```

Flash, with the pad in bootloader mode (P1.5 to GND the first time, then key 1 held):

```bash
make flash    # uses .venv/bin/python when it exists
```

Flashing is not tried yet. Whether macOS needs sudo for the bootloader (`4348:55e0`) is not known.
The vendor firmware cannot be read back: a flashed pad does not go back.

## Audit of upstream (2026-12-05)

Read before changing anything: `src/3keys_1knob.c` and the rest of `src/` (USB handler, HID, keyboard,
NeoPixel, system). Found, and fixed in this branch unless said:

- **Knob busy wait.** `while(!PIN_read(PIN_ENC_A));` waited for the next detent without feeding
  the watchdog (about 1 s at 16 MHz): a knob left between two detents with A low froze the keys,
  then reset the pad. Fixed: edge detection, no wait.
- **A release report every loop.** With the knob still, the loop sent `KBD_releaseAll()` every
  5 ms, so the pad talked to the host non-stop and the loop ran at the host's polling pace. Fixed:
  reports only on a key event.
- **`USB_EP0_copyDescr(0)` copies 256 bytes.** Its loop counts with `djnz`; a descriptor transfer
  ending on a full 64-byte packet calls it with 0 and writes past `EP0_buffer` (over the endpoint
  buffers). Latent with upstream's descriptors. Fixed: no copy for 0.
- **`HID_sendReport` waits forever** when the host does not poll (not configured yet, or
  suspended): the pad hangs until the watchdog resets it. Fixed: nothing sent before
  configuration; after one wait of 65536 loop turns (some 100 ms, to measure on a pad) the host
  counts as away, and each new report replaces the unread one without waiting, until the host
  reads again. Replacing, not dropping: a dropped release would leave the press waiting in the
  endpoint, a stuck key when the host wakes up.
- **Bootloader LEDs before the clock is set.** Upstream lit the LEDs in white before
  `CLK_config()`, at the default 6 MHz, while the NeoPixel timing is written for 16 MHz: the
  colour was not reliable. Fixed: clock first.
- **Keys from Data-Flash as left by the vendor.** On a pad flashed over the vendor firmware, bytes
  0-5 hold whatever the vendor left: random keys. Fixed: cleared at the first start (see "Vendor
  leftovers").
- **A media key above 0xFF never released.** `CON_press` / `CON_release` tested
  `CON_report[i] == key & 0xFF`, which C reads as `(CON_report[i] == key) & 0xFF`: for a key
  above 0xFF (calculator `0x192`) the release never matched and the key stayed pressed. Fixed with
  parentheses; mode 0 can send such keys.
- Not changed: the keyboard interface says "boot keyboard" while its reports carry a report ID
  (fine for phones and computers in report mode, wrong for a BIOS); the pad now accepts the HID
  class requests `SET_REPORT` (the keyboard LEDs, for Caps Lock 3 times), `SET_IDLE` and
  `SET_PROTOCOL`, to check on Windows;
  the knob decoding (B on the falling edge of A) counts one step per detent on upstream's encoder,
  to check on ours. The VID/PID stays the vendor's (`1189:8890`) on purpose: it is how
  `ch57x-keyboard-tool` finds the pad for mode 0.

## Status of this branch

Built, not flashed: nothing is tried on a pad yet. Done: serial from the chip ID, product string
with the player number, player number mode (3 keys at start-up), keys per seat (numpad on key 3),
start-up chaser and 10 s of the player number, key press flash in the player's colour, mode 0
(vendor protocol on a copied config interface), mode 6 (isp55e0 keys), layer mode (knob at
start-up), clearing of the vendor's leftovers. Not done: LED modes driven by the game. To check on
a pad: the chip ID read (`0x3FFC`), the knob direction, the LED order (LED 1 under key 1?), the
timings (a loop is about 5 ms), an upload from `ch57x-keyboard-tool` without sudo on macOS, the
Data-Flash write time during an upload.

## Tests (on the computer)

```bash
tests/run.sh
```

Builds `src/mk_store.c` (Data-Flash format, modes, layers, the vendor protocol decoder: no
hardware access) with stand-ins for the flash and the key senders, and runs `tests/test_store.c`.
The messages it feeds are the ones `ch57x-keyboard-tool` really sends, printed by the tool's own
`bind_key` / `set_led` into `tests/k8890-messages.txt`; the expected key codes come from the USB HID
tables, not from those messages. Each check was seen red against a precise defect (wrong item,
swapped bytes, wrong knob id, 4 layers, format at every start, wrong mode 6 byte, wrong numpad
code, mouse leaving the old key, overlapping slots, unknown ids not filtered, a swapped or
AZERTY-moving key in a seat, a media key losing its high byte). Not covered: the USB
code and the main loop, which need a pad.

## First steps

1. On a spare pad: open it, compare the board with the pin table, flash upstream's `.bin` as is,
   check keys, knob and LEDs on the app's test page (Settings > Game > USB keyboard).
2. Flash this branch: serial from the chip ID, the orange blink of mode 0.
3. Player number mode and the key map per seat; mode 6 with `isp55e0`.
4. Mode 0: upload a config with `ch57x-keyboard-tool` (player 3's keys, as in
   `tests/k8890-messages.txt`), no sudo; then layer mode.
5. LED modes on the pad (key, memo), then the output report for the game-driven ones.
