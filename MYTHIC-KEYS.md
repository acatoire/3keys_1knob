# Mythic Keys firmware: design notes

A fork of [biemster/3keys_1knob](https://github.com/biemster/3keys_1knob) (itself built on
[wagiminator](https://github.com/wagiminator)'s CH552 code, CC BY-SA 3.0) for the physical
controller of the Mythic Tools life counter: one 3 keys + knob pad per player, all on one USB hub
plugged into the phone. Ticket: SM-2302. Nothing here is built yet.

## The pad

AliExpress "3 keys + 1 knob", WCH CH552, USB ID `1189:8890` on the vendor firmware.
Pins from upstream (to check on our board before flashing, a variant exists):

| Part | Pin |
|---|---|
| Key 1, 2, 3 | P1.1, P1.7, P1.6 |
| Knob A, B, press | P3.0, P3.1, P3.3 |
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
(`ROM_CHIP_ID_LO` / `_HI` at `0x3FFC` / `0x3FFE`, in `include/ch554.h`). The USB serial string is
built from it at start-up (`MK-1A2B3C4D`), so every pad is told apart without a register, and a
pad keeps its serial whatever it is set to. Today `SERIAL_STR` is a fixed string in `config.h`.

**Player number: chosen on the pad, stored in data flash.** It says which seat the pad is for
(1 to 5; 0 = not set). It is what decides the pad's keys: one binary for every pad, and the pad
sends its seat's letters from the key map (player 3: J K L, N, F3; knob press Enter). No key
config per pad, no register at flash time: set the number on the pad, done. It also goes in the
USB product string (`Mythic Keys P3`), so the computer tools and the app can show it.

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

The 3-key combo is tested before key 1 alone, since it contains key 1.

### Start-up LED sequence

Every start plays a sequence, so anyone at the table sees which pad is whose, and in which mode it
started:

1. **Chaser** (about 1 s): the LEDs light one after the other. The pad is alive.
2. **Player number, 10 s, steady:** the 3 LEDs show the number in binary, **in the colour of that
   number**, lit without blinking: steady means "this is the saved setting". Then the LEDs go back
   to their game behaviour.

A special mode (player number, layer) plays the chaser, then goes straight into its own display:
no 10 s of the player number. That is how you see a pad did not start normally. The bootloader
keeps upstream's all-white.

**Colour per number** (binary + colour, so it reads either way):

| Number | LEDs (1 2 3) | Colour |
|---|---|---|
| 0 (not set) | ○ ○ ○ | all three blink orange |
| 1 | ● ○ ○ | red |
| 2 | ○ ● ○ | green |
| 3 | ● ● ○ | blue |
| 4 | ○ ○ ● | yellow |
| 5 | ● ○ ● | purple |
| 6 | ○ ● ● | cyan (spare) |
| 7 | ● ● ● | white (spare) |

To align with the player colours of the app's game screen if it has fixed ones.

### Player number mode

- The 3 LEDs are the 3 bits of the number: LED 1 = 1, LED 2 = 2, LED 3 = 4 (lit = 1), in the
  colour of the current number (table above), so the colour changes as the bits change.
- The lit LEDs **blink** while the value is not saved, the opposite of the steady 10 s at start-up:
  blinking = being edited, steady = saved. (Number 0, all off, shows as one dim blink of all
  three so the mode stays visible.)
- Each key toggles its LED. Values 0 to 7: 1 to 5 are the players, 6 and 7 spare.
- Knob press saves to data flash, the LEDs blink green twice, the pad restarts (the USB
  descriptors are only read at enumeration, so the phone sees the new product string).
- Turning the knob also steps the value up and down, as a second way in.
- Unplugging without the knob press changes nothing.

Binary alone is not obvious to read for everyone; the colour per number makes it readable at a
glance.

### Layer mode

- Turn the knob to pick the layer, the LEDs show it: layer 1 = LED 1, layer 2 = LED 2,
  layer 3 = LED 3 (or a colour per layer).
- Knob press saves and restarts, as above.
- Only at start-up: no layer switch can happen by mistake during a game (see SM-2303 on the vendor
  firmware, where we don't know how layers switch).
- What a layer does is open: another key set (another game or app), a "commander damage" knob,
  or LED behaviour only. To decide with the app side; the keys must stay among those that do not
  move between QWERTY and AZERTY.

## LED modes wanted

From SM-2302: active player (all green), turn passed (green chaser to the left), key lights while
pressed, memo (press on, press off), disco, player dead (red, or a red flat line), end of game
(winner chaser, losers blink red). Key and memo work on the pad alone. The others follow the
game, so the phone must send them: a second HID interface with an output report, the keyboard
interface staying a keyboard. That is the biggest change (`usb_descr.c`, `usb_handler.c`).

## Data flash layout (proposed)

| Byte | Content |
|---|---|
| 0-5 | Upstream: key 1, 2, 3, knob press, knob cw, knob ccw (kept for compatibility) |
| 6 | Player number (0 = not set) |
| 7 | Layer (1-3) |
| 8 | Format version |

## Build and flash (macOS)

Set up once (done on Axel's Mac, 2026-12-05):

```bash
brew install sdcc libusb binutils     # binutils: macOS has no GNU objcopy
python3 -m venv .venv && .venv/bin/pip install pyusb
```

Build (upstream's code builds with SDCC 4.6.0; the `.bin` differs from upstream's prebuilt one by
a few bytes, a newer compiler):

```bash
make bin OBJCOPY=/opt/homebrew/opt/binutils/bin/objcopy
```

Flash, with the pad in bootloader mode (P1.5 to GND the first time, then key 1 held):

```bash
make flash OBJCOPY=/opt/homebrew/opt/binutils/bin/objcopy WCHISP=".venv/bin/python tools/chprog.py"
```

Flashing is not tried yet. Whether macOS needs sudo for the bootloader (`4348:55e0`) is not known.
The vendor firmware cannot be read back: a flashed pad does not go back.

## First steps

1. On a spare pad: open it, compare the board with the pin table, flash upstream's `.bin` as is,
   check keys, knob and LEDs on the app's test page (Settings > Game > USB keyboard).
2. Serial from the chip ID.
3. Player number mode and the key map per seat.
4. Layer mode.
5. LED modes on the pad (key, memo), then the output report for the game-driven ones.
