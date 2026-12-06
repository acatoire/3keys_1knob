# Credits and hardware

## Thanks

Mythic Keys stands on the work of people who shared theirs. Thank you.

| Project | What it gave us |
|---|---|
| [biemster/3keys_1knob](https://github.com/biemster/3keys_1knob) ([Hackaday](https://hackaday.io/project/189914)) | The firmware this repository is forked from: the pins of this pad, the keys in data flash, the way into the bootloader |
| [Stefan Wagner (wagiminator)](https://github.com/wagiminator) | The CH552 code under it all, from his [MacroPad Mini](https://github.com/wagiminator/CH552-Macropad-Mini): USB stack, HID keyboard, NeoPixel driver, and `chprog.py`, the flashing tool |
| [DeqingSun/ch55xduino](https://github.com/DeqingSun/ch55xduino) | How to read and write the CH552's data flash |
| [kriomant/ch57x-keyboard-tool](https://github.com/kriomant/ch57x-keyboard-tool) | The original pad's protocol, which number 0 speaks, so the tool works unchanged. Our additions are in [acatoire/ch57x-keyboard-tool](https://github.com/acatoire/ch57x-keyboard-tool) |
| [frank-zago/isp55e0](https://github.com/frank-zago/isp55e0) | Reading and writing the data flash from a computer (number 6) |
| [SDCC](https://sdcc.sourceforge.net/) | The compiler |
| [WCH](https://www.wch-ic.com/) | The CH552 and its headers |

The firmware keeps upstream's license, [CC BY-SA 3.0](http://creativecommons.org/licenses/by-sa/3.0/):
share it and change it, with credit, under the same license. `tools/chprog.py` is MIT.

## Hardware

<img src="images/pad-3keys-knob.jpg" width="200" align="right" alt="The 3 keys + 1 knob pad">

What we bought for the Mythic Tools table. Any equivalent works: what matters for the pad is the
chip and the USB ID.

| Part | What to look for | Where we bought it |
|---|---|---|
| Macro pad, 3 keys + 1 knob, RGB | **WCH CH552G** chip, USB ID `1189:8890` on its original firmware (check with `ch57x-keyboard-tool list` before flashing) | [AliExpress](https://fr.aliexpress.com/item/1005007956595041.html), version "3 Key Knob" |
| USB-C OTG hub, 5 ports or more | Ideally a USB-C power input that also charges the phone | TODO: Amazon link |
| USB cables, pad to hub | Usually come with the pads; check the length | — |

The same listing sells 2-key and 3-key versions without a knob: not supported yet, see
[Future of the project](roadmap.md). Variants of this pad exist with other chips or other pins.
Before the first flash, open it and check the chip is a CH552G and the board matches the pins in
[MYTHIC-KEYS.md](../MYTHIC-KEYS.md#the-pad).

Product photos in `docs/images/` come from the AliExpress listings linked here.
