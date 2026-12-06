# Flashing and development

## Tools, once

macOS:

```bash
brew install sdcc libusb binutils     # binutils: macOS has no GNU objcopy
python3 -m venv .venv && .venv/bin/pip install pyusb
```

Linux (Debian, Ubuntu):

```bash
sudo apt install sdcc binutils python3-usb
```

On Linux, flashing needs access to the bootloader's USB device (`4348:55e0`): run the flash with
`sudo`, or add a udev rule for it.

## Get the firmware

- **Download it**: each [release](https://github.com/acatoire/3keys_1knob/releases) holds the
  `.bin` built by CI from its tag, with its SHA-256 sum. `v1.0.0` is upstream's firmware as forked;
  Mythic Keys starts at `v2.0.0`.
- **Or build it**: `make bin` writes `build/3keys_1knob.bin` (about 6 KB of the 14 KB the
  bootloader leaves), `make check` the [hardware check](hardware-check.md) `build/check.bin`
  (about 12 KB), `make all` both. The `warning 356` lines come from upstream's code and are harmless. On macOS
  the Makefile finds Homebrew's `objcopy` by itself.

The firmware is not committed: CI keeps the one it builds with each run, and a tag publishes it.

## Releasing

```bash
git tag v2.0.0 && git push origin v2.0.0      # v2.1.0-rc1: published as a pre-release
```

[`release.yml`](../.github/workflows/release.yml) runs the tests, builds from the tag and publishes
the release with the `.bin`, the `.hex`, the hardware check's `.bin` and their SHA-256 sums. Tag `main`, after the pull request
is merged and the [test plan](../test-plan/README.md) has passed on a pad.

## The first flash: leaving the original firmware

The original firmware has no way into the bootloader from the keys: the chip has to be started with
one pin tied to ground, once. After that, key 1 is enough.

> **A flashed pad cannot go back.** The original firmware cannot be read out of the chip, so there
> is no copy to put back. Try it on a spare pad first.

1. Open the pad and find the chip, a **CH552G** with 16 pins.
2. Find the pin-1 dot on the chip. Pins count from it anticlockwise: **pin 3 is P1.5**, **pin 14
   is GND**. The USB connector's metal shield is also ground.

   ![The CH552G on the pad](board-ch552g.png)

3. With a thin wire (not a screwdriver: pins 2 and 4 are right next to pin 3), **connect pin 3 to
   ground**, then plug the pad into the computer. Remove the wire.
4. The chip is now in its bootloader (USB ID `4348:55e0`). On a pad never checked before, flash
   the [hardware check](hardware-check.md) first: it finds the keys, the knob and the LEDs, types
   what it found into a text editor, and leads back to the bootloader without the wire (Caps Lock
   pressed 3 times, or a key held 3 s). Then Mythic Keys:

   ```bash
   make flash-check    # the hardware check, then follow docs/hardware-check.md
   make flash          # Mythic Keys. macOS (uses .venv/bin/python when it exists)
   sudo make flash     # Linux
   ```

   With a downloaded release instead: `python3 tools/chprog.py mythic-keys-check-v2.0.0.bin`, then
   `python3 tools/chprog.py mythic-keys-v2.0.0.bin`.

5. The pad restarts on Mythic Keys: a white light runs, then all three LEDs blink dim orange
   (number 0, no keys yet). See the [quick guide](quick-guide.md) to pick a player number.

The first start clears the bytes the original firmware left in the data flash, so they never turn
into random keys.

## The next flashes

**Press Caps Lock 3 times within 1.5 s** on the computer the pad is plugged into (any keyboard),
or **hold key 1 while plugging the pad in**: the 3 LEDs go white, the pad is in its bootloader.
Then `make flash` as above. Caps Lock works because the computer sends its Caps Lock state to every
keyboard; to confirm on macOS, Windows and Linux (test plan F7). The player number, the layer and the uploaded keys should be kept: the
flash tool writes the code, not the data flash (to confirm on the first reflash).

## Tests

```bash
tests/run.sh
```

Builds the pure code for the computer, with stand-ins for the hardware, and runs three programs:

- `tests/test_store.c` on `src/mk_store.c`: the data flash format, what each player number sends,
  the layers, and the decoder of the original pad's protocol, fed with the exact messages
  `ch57x-keyboard-tool` sends (`tests/k8890-messages.txt`). Expected key codes come from the USB
  HID tables, never from the code under test.
- `tests/test_caps.c` on `src/caps.c`: Caps Lock pressed 3 times, the way into the bootloader.
- `tests/test_check.c` on the hardware check's logic (`src/check/check_logic.c`,
  `check_report.c`): the AZERTY coding read back through an AZERTY table of its own, the two
  layout lines, the knob decoding, the report.

Not covered by tests: the USB code, the LEDs and the main loop. Those are checked on a pad, with
the [test plan](../test-plan/README.md).

House rule: a test counts once it has been **seen red** against the defect it guards. Put the
defect back on purpose (a swapped key, a wrong byte), check the test fails, restore.

## CI

Every pull request runs [`.github/workflows/ci.yml`](../.github/workflows/ci.yml): the tests, the
firmware build with SDCC, and a report comment on the pull request (edited at each push, so there
is always one, the latest). The built `.bin` and `.hex` are kept in the run's artifacts. The same report
locally, after running the steps by hand:

```bash
mkdir -p build/ci
tests/run.sh > build/ci/tests.log 2>&1; echo $? > build/ci/tests.exit
make all > build/ci/build.log 2>&1; echo $? > build/ci/build.exit
python3 tools/ci_report.py
```

## Where things are

| File | What it holds |
|---|---|
| `src/3keys_1knob.c` | Start-up modes, main loop, LEDs, knob decoding |
| `src/mk_store.c` | What each key sends per player number, data flash format, original-pad protocol. No hardware access: unit tested |
| `src/mythic.c`, `mythic.h` | Data flash access, colours, USB strings, the data flash layout |
| `src/usb_descr.c` | USB descriptors: the keyboard interface, and the config interface copied from the original firmware |
| `src/usb_conkbd.c` | Keyboard and media key reports |
| `src/config.h` | Pins |
| `tests/` | Unit tests and the captured messages |
| `build/` | Everything built (not committed): `3keys_1knob.bin`, `.hex`, objects in `build/obj/` |
| `tools/chprog.py` | Flashing tool |
| `MYTHIC-KEYS.md` | Design notes: USB layout, data flash layout, audit of upstream |

To change the keys of a seat: `MK_SEAT_KEYS` in `src/mk_store.c`. Event screens:
`MK_SCREEN_KEYS`. A key is an ASCII character, or a `KBD_KEY_*` code from `src/usb_conkbd.h`.
Use only keys that sit at the same place on QWERTY and AZERTY.

Watch out: `usb_conkbd.c`, `usb_conkbd.h`, `usb_hid.c` and `usb_hid.h` use Windows line endings
(CRLF). Keep them: an editor or script that rewrites them as LF turns a 3-line change into a whole-file diff.

## Mode 6: keys with isp55e0

Player number 6 sends the first 6 bytes of the data flash, as upstream did: key 1, key 2, key 3,
knob press, knob right, knob left. With the pad in its bootloader (key 1 held while plugging in)
and [`isp55e0`](https://github.com/frank-zago/isp55e0):

```bash
isp55e0 --data-dump flashdata.bin
# edit bytes 0..5: an ASCII character, or a KBD_KEY_* code (src/usb_conkbd.h); 0 = nothing
isp55e0 --data-flash flashdata.bin
```

Leave the other bytes as they are: byte 6 is the player number, 7 the layer, 8 a format marker, and
16 onwards the keys uploaded for number 0. Start the pad once on Mythic Keys before using
`isp55e0`: that first start is what clears the original firmware's leftovers.
