# Test plan

How to check every function of the firmware on a real pad. Run it on each new release before
tagging it, and on the first pad of each new batch.

The unit tests (`make test`, also run by CI on every pull request) cover the logic: what each player
number sends, the data flash format, the layers, the decoding of the original pad's protocol. They
cannot see the USB link, the LEDs, the knob or the timings: that is what this plan is for. The
**Unit** column says when a test also has an automated check, so a failure there points at the
hardware side.

## What you need

- A pad flashed with the release under test (see [Flashing and development](../docs/development.md)).
- A computer, with a key event viewer: any web page that prints the key and code of each key press
  (search "keycode viewer"). On macOS also `system_profiler SPUSBDataType`; on Linux `lsusb -v`.
- [`ch57x-keyboard-tool`](https://github.com/kriomant/ch57x-keyboard-tool) (number 0), and
  [`isp55e0`](https://github.com/frank-zago/isp55e0) (number 6).
- For the table tests: an Android phone with Mythic Tools, a USB-C OTG hub, up to 5 pads.

Write the results in the [results table](#results) at the end: one copy per pad and release.

Conventions: "plug in" always means from unplugged. "Key 1" is the key the firmware reads on P1.1;
the first test finds out which one it is on the board.

## 1. Flashing and bootloader

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| F1 | First flash | Original firmware: pin 3 (P1.5) to ground, plug in, `make flash` | `chprog` says the bytes are written and verified; the pad restarts | |
| F2 | Leftovers cleared | First start after F1 | Chaser, then all three LEDs **blink dim orange** (number 0, no keys). No key is sent by any control | yes |
| F3 | Bootloader from the keys | Hold key 1, plug in | All three LEDs steady white; the computer sees `4348:55e0`, no keyboard | |
| F4 | Bootloader with another key | Hold keys 1 + 2, plug in | Bootloader too (any combination with key 1, except all three keys or the knob) | |
| F5 | Reflash keeps the settings | Number 3 saved; F3, `make flash` again | Starts as number 3 (blue). If not, write it in the results: the docs say it is kept | |
| F6 | Leaving the bootloader | In bootloader, unplug and plug in | Normal start | |
| F7 | Bootloader from Caps Lock | Mythic Keys running, press Caps Lock 3 times within 1.5 s on the computer's own keyboard. On macOS, Windows and Linux | LEDs white, the computer sees `4348:55e0`. Twice slowly (more than 1.5 s): nothing | yes |
| F8 | Caps Lock used normally | Type with Caps Lock on and off, press it twice | The pad keeps working, no bootloader | yes |

## 1b. Hardware check firmware

See [docs/hardware-check.md](../docs/hardware-check.md). Open a text editor before plugging in.

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| H1 | Flash and name | `make flash-check`, plug in | The computer sees a keyboard named `Mythic Keys Check`; LEDs breathe white | |
| H2 | Layout lines | Press any key | Two lines: on a US layout the first reads right, on AZERTY the second does | yes |
| H3 | Questions | Answer each question on the pad | Each answer shows its pin; a missing key, after 10 s, shows `none` | |
| H4 | Knob | Turn as asked, both ways | `A falls 2 times in 2 detents`, counter-clockwise `decodes right` on our pad | yes |
| H5 | LEDs | Answer the LED questions | `LEDs: 3 on P3.4`, each under its key, colour order answered | |
| H6 | Report and prompt | End of the questions | The report and the prompt for Claude Code, no stray bracket or quote added by the editor | yes |
| H7 | Report again | Short press on a key | The report is typed again | |
| H8 | Bootloader, no wire | Hold a key 3 s; on another try, Caps Lock 3 times | LEDs white, `4348:55e0`; `make flash` then installs Mythic Keys | |
| H9 | Profile matches | Paste the prompt into Claude Code | It compares with `src/config.h` and records the result | |

## 2. USB identity

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| U1 | IDs | Plug in, read the USB tree | Vendor `1189`, product `8890`, manufacturer `wagiminator`, device version 1.00 | |
| U2 | Name per player | Numbers 0, 3, 7 in turn | `Mythic Keys`, `Mythic Keys P3`, `Mythic Keys Screen` | |
| U3 | Serial from the chip | Read the serial on 2 pads | `MK-` + 8 hex digits, different on each pad, the same after a replug | |
| U4 | Two interfaces | Read the USB tree | Interface 0: keyboard (boot keyboard, endpoint IN). Interface 1: HID, endpoint OUT 64 bytes | |
| U5 | No driver | Plug into macOS, Windows, Linux, Android | Seen as a keyboard everywhere, no prompt, no driver install | |

## 3. Start-up display

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| S1 | Chaser | Plug in | A white dot runs over the 3 LEDs for about 1 s | |
| S2 | Player number | After S1, numbers 1 to 7 in turn | 10 s steady, in binary (LED 1 = 1, LED 2 = 2, LED 3 = 4), colours: 1 red, 2 green, 3 blue, 4 yellow, 5 purple, 6 cyan, 7 white. Then dark | |
| S3 | Number 0 | Number 0, with and without uploaded keys on the layer | All three dim orange. Without keys: blinking, and still blinking after the 10 s. With keys: steady for 10 s, then dark | yes |
| S4 | LED order | Number 1 | Only the LED of key 1 lights. Note which physical key that is | |
| S5 | Keys during the display | Press keys during S1 and S2 | They are sent at once | |
| S6 | Key flash | Press each key, number 3 | Its LED flashes blue and fades within about a quarter of a second | |

## 4. Player number mode

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| P1 | Enter | Hold keys 1 + 2 + 3, plug in, release | No chaser; the current number blinks, about 1.5 times a second | |
| P2 | Keys flip bits | Press key 1, then key 3 | LED 1 toggles, then LED 3; the colour follows the number | |
| P3 | Knob counts | Turn one detent each way, then past 7 | +1 / −1, 7 wraps to 0 and 0 to 7 | |
| P4 | Save | Press the knob | Two green blinks, restart, the new number shows steady | |
| P5 | Unplug saves nothing | Change the number, unplug, plug in | The old number | |
| P6 | Name follows | After P4, read the USB tree | The product name shows the new number (U2) | |

## 5. Layer mode (number 0)

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| L1 | Enter | Hold the knob pressed, plug in, release | The LED of the current layer blinks white | |
| L2 | Keys pick the layer | Press key 2, then key 3 | LED 2 blinks, then LED 3 | |
| L3 | Knob steps | Turn past 3, and back past 1 | 3 wraps to 1, 1 to 3 | |
| L4 | Save | Release the knob, press it | Two green blinks, restart | |
| L5 | The layer is used | Keys uploaded differently on layers 1 and 2 (J2); switch with L1-L4 | Each layer sends its own keys | yes |
| L6 | Other numbers ignore it | Number 3, layer 2 saved | Number 3 sends its usual keys | yes |

## 6. Knob

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| K1 | Direction | Number 1, turn clockwise one detent | `b` (life +1); counter-clockwise: `c` | yes |
| K2 | One step per detent | Turn 10 detents slowly | Exactly 10 keys | |
| K3 | Fast turn | Turn fast, 20 detents | 20 keys, none lost, none doubled. Note how many if not | |
| K4 | Left between detents | Leave the knob half-way between two detents for 5 s, press a key | The key is sent, the pad does not restart (no chaser) | |
| K5 | Press | Press and release the knob | One Enter, not two | |

## 7. Players 1 to 5: the Mythic Tools key map

For each player number, on the key event viewer, then on the phone (Mythic Tools, Settings > Game >
USB keyboard):

| ID | Player | Knob right | Knob left | Key 1 | Key 2 | Key 3 | Knob press | Unit |
|---|---|---|---|---|---|---|---|---|
| M1 | 1 | `b` | `c` | `d` | `e` | numpad `1` | Enter | yes |
| M2 | 2 | `f` | `g` | `h` | `i` | numpad `2` | Enter | yes |
| M3 | 3 | `j` | `k` | `l` | `n` | numpad `3` | Enter | yes |
| M4 | 4 | `o` | `p` | `r` | `s` | numpad `4` | Enter | yes |
| M5 | 5 | `t` | `u` | `v` | `x` | numpad `5` | Enter | yes |

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| M6 | AZERTY | Computer set to a French AZERTY layout, M1 | Same letters as on QWERTY | |
| M7 | Num Lock | Windows or Linux, Num Lock off, key 3 | A navigation key (End, Down…): expected, documented. Phone: the digit | |
| M8 | Keys are released | Hold a key 2 s | One letter, no repeat | |

## 8. Number 7: event screens

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| E1 | Keys | Number 7, each control on the key event viewer | Knob right / left: Right / Left arrow. Key 1 / 2: Page Up / Page Down. Key 3: F5. Knob press: Enter | yes |
| E2 | Slides | A slide deck in presentation mode | Knob and keys 1-2 change slides | |
| E3 | Browser | A web page open, key 3 | The page reloads (Chrome, Edge, Firefox on Windows or Linux) | |
| E4 | Layers ignored | Number 7, layer 3 saved | Same keys as E1 | yes |

## 9. Number 0: keys from ch57x-keyboard-tool

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| J1 | Upload without sudo | Number 0, `ch57x-keyboard-tool upload <file>` as a normal user (macOS) | No permission error. The LEDs flash orange at each message | |
| J2 | Works at once | After J1, press the keys | The uploaded keys, without a restart | yes |
| J3 | Modifier | Bind a key to `ctrl-a` | Ctrl+A (selects all) | yes |
| J4 | Media key | Bind a key to volume up | The volume goes up, once per press | yes |
| J5 | Media key above 0xFF | Bind a key to the calculator | The calculator opens once; no other key stays held after | yes |
| J6 | Mouse binding | Bind a key to a mouse action | The key sends nothing (not supported) | yes |
| J7 | Sequence | Bind a key to a 3-key sequence | Only the first key is sent (documented limit) | yes |
| J8 | Layers | Upload layers 1, 2, 3; a layer 4 | Layers 1-3 kept (L5); layer 4 changes nothing | yes |
| J9 | Kept | Unplug, plug in | The uploaded keys are still there | |
| J10 | LED command | `ch57x-keyboard-tool led 1` | Nothing breaks; the LEDs are not changed (ignored for now) | yes |

## 10. Number 6: keys from isp55e0

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| I1 | Write | Bootloader, `isp55e0 --data-dump`, set byte 0 to `q` (0x71) and byte 5 to F13 (0xF0), `--data-flash` | `isp55e0` reports the write; bytes 6-8 unchanged | |
| I2 | Keys | Number 6 | Key 1 sends `q`, knob left F13, controls left at 0 send nothing | yes |

## 11. At the table and robustness

| ID | Test | Steps | Expected | Unit |
|---|---|---|---|---|
| T1 | Five pads on one hub | 5 pads, numbers 1-5, hub on the phone | All start, colours right, the app tells them apart | |
| T2 | Power | T1 for 30 min, LEDs flashing | No restart, no lost pad, the phone charges if the hub has a power input | |
| T3 | Host asleep | Plugged into a computer, put it to sleep, press keys and turn the knob, wake it | The pad works again without a replug; it never froze; no key repeats at wake-up | |
| T4 | Charger only | Plug into a USB charger (no host) for 1 min, then into a computer | Starts normally | |
| T5 | Windows | Plug into Windows, press Caps Lock on another keyboard | No error in the Device Manager, the pad keeps working | |
| T6 | Latency | Press keys quickly on the phone | Each press lands, no visible lag | |

## Results

Copy this table for each pad and release.

| Release | Pad serial | Board / chip | Computer and OS | Phone | Date | Tester |
|---|---|---|---|---|---|---|
| | | | | | | |

| ID | Pass / fail | Note |
|---|---|---|
| F1 | | |
| … | | |

A failure gets an issue with the test ID, what was seen, and the release. When it is a logic error
(the **Unit** column says yes), add the missing case to the matching test in `tests/` first
(`test_store.c`, `test_caps.c` or `test_check.c`) and watch it fail.
