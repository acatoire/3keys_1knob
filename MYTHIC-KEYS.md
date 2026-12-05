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
sends its seat's keys from the key map (player 3: J K L, N, numpad 3; knob press Enter). Not set
(0) or 6-7: the pad sends nothing, and its LEDs blink orange at start-up. No key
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
sudo. To be programmable like the vendor's pad without sudo, copy the vendor's layout: a separate
config interface with OUT `0x02`, and the keyboard's LED endpoint elsewhere.

## Modes 0 and 6 (decided 2026-12-05, not built)

- **0: like the vendor.** The pad keeps the vendor's USB ID and copies its USB layout, config
  interface included, so `ch57x-keyboard-tool` programs it as a `ch57x-2`, without sudo on macOS.
  The pad decodes the tool's messages (`03 fe` start, `03 <key> <layer|kind> …`, `03 aa aa` end)
  and keeps the keys in Data-Flash: one key with its modifiers, or a media key, per control,
  3 layers (the tool's 5-key sequences do not fit in 128 bytes). Until the tool has sent keys,
  the pad sends nothing and blinks orange.
- **6: like upstream.** Keys from Data-Flash bytes 0-5, set with `isp55e0` in bootloader mode.
  Bytes 0-5 are cleared at the first save of the player number, so the vendor's leftovers never
  become keys: set number 6 first, then run `isp55e0`.

## Data flash layout (proposed)

| Byte | Content |
|---|---|
| 0-5 | Upstream: key 1, 2, 3, knob press, knob cw, knob ccw (not read any more) |
| 6 | Player number (0 = not set) |
| 7 | Layer (1-3) |
| 8 | Format marker `0x4D` ('M'): without it the player number reads as 0 |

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

## Audit of upstream (2026-12-05)

Read before changing anything: `3keys_1knob.c` and `include/` (USB handler, HID, keyboard,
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
  configuration, and a report waiting more than about 40 ms is dropped.
- **Bootloader LEDs before the clock is set.** Upstream lit the LEDs in white before
  `CLK_config()`, at the default 6 MHz, while the NeoPixel timing is written for 16 MHz: the
  colour was not reliable. Fixed: clock first.
- **Keys from Data-Flash as left by the vendor.** On a pad flashed over the vendor firmware, bytes
  0-5 hold whatever the vendor left: random keys. Our firmware no longer reads them.
- Not changed: the keyboard interface says "boot keyboard" while its reports carry a report ID
  (fine for phones and computers in report mode, wrong for a BIOS); the same VID/PID as the vendor
  firmware (`1189:8890`), so `ch57x-keyboard-tool` still lists the pad as a `ch57x-2` and its
  uploads do nothing; the knob decoding (B on the falling edge of A) counts one step per detent
  on upstream's encoder, to check on ours.

## Status of this branch

Built, not flashed: nothing is tried on a pad yet. Done: serial from the chip ID, product string
with the player number, player number mode (3 keys at start-up), keys per seat, start-up chaser
and 10 s of the player number, key press flash in the player's colour. Not done: layer mode, LED
modes driven by the game. To check on a pad: the chip ID read (`0x3FFC`), the knob direction,
the LED order (LED 1 under key 1?), the timings (a loop is about 5 ms).

## First steps

1. On a spare pad: open it, compare the board with the pin table, flash upstream's `.bin` as is,
   check keys, knob and LEDs on the app's test page (Settings > Game > USB keyboard).
2. Serial from the chip ID.
3. Player number mode and the key map per seat.
4. Layer mode.
5. LED modes on the pad (key, memo), then the output report for the game-driven ones.
