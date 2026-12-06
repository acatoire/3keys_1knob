# Mythic Keys

[![CI](https://github.com/acatoire/3keys_1knob/actions/workflows/ci.yml/badge.svg)](https://github.com/acatoire/3keys_1knob/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/acatoire/3keys_1knob?include_prereleases)](https://github.com/acatoire/3keys_1knob/releases)
![Chip](https://img.shields.io/badge/chip-WCH%20CH552G-blue)
![Toolchain](https://img.shields.io/badge/toolchain-SDCC-orange)
![USB](https://img.shields.io/badge/USB-HID%20keyboard-informational)
![No driver](https://img.shields.io/badge/driver-none%20needed-success)
[![License](https://img.shields.io/badge/license-CC%20BY--SA%203.0-lightgrey)](http://creativecommons.org/licenses/by-sa/3.0/)
[![Fork of](https://img.shields.io/badge/fork%20of-biemster%2F3keys__1knob-black?logo=github)](https://github.com/biemster/3keys_1knob)

<p align="center">
  <img src="docs/images/pad-3keys-knob-colours.jpg" width="360" alt="The 3 keys + 1 knob macro pad, black and white">
</p>

Open firmware for the cheap **3 keys + 1 knob** USB macro pads (CH552G). One pad per player at
the table, for the [Mythic Tools](https://mythic.tools) life counter, and still a normal macro
pad for everything else.

- **One firmware for every pad.** The player number is chosen on the pad itself, no computer.
- **Each pad is unique over USB.** Serial number from the chip ID; the name shows the player
  (`Mythic Keys P3`).
- **Same keys on QWERTY and AZERTY.**
- **Still programmable like the original pad**, with
  [`ch57x-keyboard-tool`](https://github.com/kriomant/ch57x-keyboard-tool), no sudo.

| Player number | What the pad sends |
|---|---|
| 1 to 5 | The Mythic Tools key map for that seat |
| 0 | The keys uploaded with `ch57x-keyboard-tool`, 3 layers |
| 6 | The keys set with `isp55e0` (upstream's way) |
| 7 | Event screens: next / previous screen, reload |

**Download** the firmware from the [releases](https://github.com/acatoire/3keys_1knob/releases),
then follow the [first flash](docs/development.md#the-first-flash-leaving-the-original-firmware).
On a new pad, flash the [hardware check](docs/hardware-check.md) first: it finds the wiring, types
it into a text editor, and the next flash needs no wire (Caps Lock pressed 3 times).

## Docs

- [Quick guide](docs/quick-guide.md): set up and use a pad in five minutes.
- [Flashing and development](docs/development.md): the first flash, building, testing.
- [Hardware check](docs/hardware-check.md): the small firmware that checks a new pad's wiring.
- [Test plan](test-plan/README.md): checking every function on a real pad, before a release.
- [Credits and hardware](docs/credits.md): the projects this is built on, and the parts to buy.
- [Future of the project](docs/roadmap.md): smaller pads, the single button, Bluetooth buttons.
- [Design notes](MYTHIC-KEYS.md): why it works this way, the USB layout, the audit of upstream.

> **Status:** built and unit tested, not yet flashed on a pad.
