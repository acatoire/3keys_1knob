# Hardware check firmware

A small firmware flashed **first** on a new pad. It assumes nothing about the wiring: it finds which
pins the keys, the knob and the LEDs are on, by asking you to press them, and types what it finds
into a text editor, as a keyboard. At the end it types a prompt to paste into Claude Code, to update
this project with the pad's wiring. Then it hands over to the bootloader, so Mythic Keys is flashed
**without the wire to ground**.

Status: built and unit tested, not yet flashed on a pad.

## Why

- **Our pins come from upstream**, checked on a photo, never measured. A variant board with other
  pins would make Mythic Keys send the wrong keys, or none, with nothing to tell why.
- **The smaller pads of the [roadmap](roadmap.md)** (3 keys, 2 keys) have unknown wiring: this is
  the tool that finds it.
- **The ground wire is the hard part of flashing.** Needed once, for this firmware; never again after.

## The flow

1. **Flash it**, the one time with pin 3 (P1.5) to ground (see
   [development.md](development.md#the-first-flash-leaving-the-original-firmware)). The release holds
   `mythic-keys-check-<version>.bin`; or `make check` builds `build/check.bin`.
2. **Open a plain text editor** on the computer (TextEdit in plain text mode, Notepad, gedit), not a
   phone notes app: autocorrect would change the text. Then plug the pad in. The LEDs breathe white:
   it waits.
3. **Press any key of the pad.** It types two lines, in English:

   | Computer in | Line 1, coded for QWERTY | Line 2, coded for AZERTY |
   |---|---|---|
   | QWERTY | `Keyboard is QWERTY  press a pad key to start` ✅ | `Keyboqrd is QWERTY  szitch to US AZERTY  then press q pqd key` |
   | AZERTY | `Keyboqrd is AZERTY  press q pqd key to stqrt` | `Keyboard is AZERTY  switch to US QWERTY  then press a pad key` ✅ |

   Follow the line **without typos**. Both lines only use letters and spaces, which sit at the same
   place on PC and Mac AZERTY. And the layout name is right in both, since the codes that write
   "QWERTY" on a QWERTY write "AZERTY" on an AZERTY. From here on everything is typed for a US
   layout.
4. **Keys and knob.** It asks, one at a time: the leftmost key, the middle key, the rightmost key,
   the knob press, one detent clockwise, one detent counter-clockwise. A control that does not exist
   (a 2-key pad, no knob): wait 10 s, it moves on.
5. **LEDs.** It lights one LED and asks for the key under it, for LED 1, 2, 3, then a possible 4th
   (wait if nothing lit). The first one is red: press the leftmost key if it is red, the rightmost
   if it is green (some LED chips swap red and green).
6. **The report.** It types the pad's profile and a prompt for Claude Code (below). Copy it and paste
   it into Claude Code, in this repository.
7. **Reflash.** Press Caps Lock 3 times quickly on the computer, or hold any pad key 3 s: the LEDs
   go white, the pad is in its bootloader. `make flash` installs Mythic Keys.

A short press on any key, after the report, types the report again.

## What it checks, and how

| What | How | What it cannot see |
|---|---|---|
| Key and knob pins | Every free pin is an input with a pull-up (P1.0-P1.7, P3.0-P3.3, P3.5). The first pin that goes low when asked is that control. Pins already low at start are listed, never used | A pin wired to the wrong key is found, a dead switch is not told apart from a missing one |
| Knob decoding | During each detent it records the two pins' states. It names A and B the way Mythic Keys decodes (B high when A falls = clockwise) and counts A's falls per detent: 1 is right, 0 or 2 means the decoding must change | |
| Bounce | Edges per press, the highest per control | |
| LEDs | You press the key under each lit LED: LED order, LED count, red/green order | Whether an LED is dim or a colour is off: watch them |
| Chip | Its ID (the USB serial, `MK-…`) | |
| USB | If it types, the USB link works | Power through a hub with 5 pads: see the [test plan](../test-plan/README.md) |

Safety: the check firmware drives only the LED pin (P3.4) and never the others, so a wrong wiring
guess cannot short anything. It never writes the data flash: whatever the original firmware left
there stays until Mythic Keys starts.

## The prompt

Typed in one block, for example on our board:

```text
Mythic Keys hardware check v2.0.0, pad MK-1234ABCD
Board: 3 keys + knob
Key 1 (left) = P1.1, key 2 = P1.7, key 3 (right) = P1.6, knob press = P3.3
Knob: A = P3.1, B = P3.0, 1 fall of A per detent
LEDs: 3 on P3.4, LED 1 under key 1, LED 2 under key 2, LED 3 under key 3, red and green right
Low at start: none. Other pins that changed: none
Bounce, edges per press: key 1 2, key 2 1, key 3 1, knob press 3
Prompt for Claude Code, in the 3keys_1knob repository:
Compare this profile with src/config.h and src/3keys_1knob.c. If they match, record it in
the test plan results. If not, add this board to the firmware, update MYTHIC-KEYS.md section
The pad, and record it in the test plan results.
```

- Only facts the pad saw, or that you confirmed with a key press. The board name comes from what
  was found (3 keys + knob, 3 keys, 2 keys).
- Typing it takes about 15 s (one key every 20 ms). No brackets or quotes, which editors like to
  complete on their own.

## Leaving for the bootloader without the wire

Two ways in, in both firmwares (check and Mythic Keys):

- **Caps Lock 3 times within about 1.5 s**, on the computer. The computer sends its keyboard LED
  state to every keyboard plugged in, so it works without a single working button, without a tool
  and without sudo. The pad notes it, restarts itself and enters the bootloader on the way up
  (jumping straight from a running USB connection is less safe).
- **A key held**: in Mythic Keys, key 1 at plug-in, as before. In the check firmware, any key it
  found, held 3 s after the report: it cannot know which key is "key 1" before the check.

The first LED report a computer sends (at plug-in) only sets the starting state: it does not count
as a press. Caps Lock pressed 3 times by chance while typing would also send the pad to its
bootloader; unplugging and plugging it in again brings it back.

## Build and files

| File | What |
|---|---|
| `src/check/check.c` | The firmware: pins, LEDs, the flow |
| `src/check/check_logic.c` | Pure logic, unit tested: AZERTY coding, pin names, knob analysis, the report |
| `src/caps.c` | Caps Lock × 3 detection, shared with Mythic Keys, unit tested |
| `tests/test_check.c`, `tests/test_caps.c` | Their unit tests, run by `make test` |

`make check` builds `build/check.bin` from `src/check/` and the shared USB code of `src/`. The
product name is `Mythic Keys Check`, with the same IDs as Mythic Keys.

## Later

- **Keep the profile in the data flash**, and let Mythic Keys read its pins from it: one Mythic Keys
  binary for every board variant. A pin chosen at run time is slower to read on this chip, but the
  pad has time to spare.
- **Guide the LED colours further**: brightness, a colour-blind friendly check.
