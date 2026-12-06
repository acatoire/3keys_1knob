# Future of the project

Ideas, not commitments. Each needs the hardware in hand before any code: the first step is always to
open it and read what is inside.

## Next: on the pad we have

- **First flash and checks on a spare pad**: knob direction, LED order, chip ID, the upload from
  `ch57x-keyboard-tool` without sudo, Windows. The [hardware check](hardware-check.md) finds the
  wiring on its own; see [development.md](development.md).
- **LEDs driven by the game**: the app tells each pad what to show (whose turn it is, a player out),
  through a HID output report.

## Smaller pads: 3 keys, and 2 keys, without a knob

<p>
  <img src="images/pad-3keys.jpg" width="220" alt="3 keys, no knob">
  <img src="images/pad-2keys.jpg" width="220" alt="2 keys">
</p>

The same AliExpress listing sells the pad in three versions, black or white:
[2 keys, 3 keys, 3 keys + knob](https://fr.aliexpress.com/item/1005007956595041.html). The smaller
ones cost less and take less room on the table.

What to find out first, on each:

- **The chip.** If it is a CH552 too, most of this firmware carries over. Another chip (a CH57x,
  a CH551 with less memory) means a port, or no support.
- **The USB ID** on the original firmware (`ch57x-keyboard-tool list`), and whether
  `ch57x-keyboard-tool` already programs it.
- **The pins** of the keys and the LEDs, and **the way into the bootloader** for the first flash.

How the firmware could support them:

- **One build per board**: `make BOARD=3k1k`, `BOARD=3k`, `BOARD=2k`, each with its own pin file.
  Detecting the board at run time is not reliable (a missing knob looks like a knob never turned).
- **Each USB name says the board**, so the app knows what it is talking to.
- **A key map without a knob.** To decide with the app; one way to start:

  | Board | Life −1 | Life +1 | Next turn | Player's number |
  |---|---|---|---|---|
  | 3 keys + knob | knob left | knob right | knob press | key 3 |
  | 3 keys | key 1 | key 3 | key 2 | key 2 held |
  | 2 keys | key 1 | key 2 | both together | both held |

- **The start-up modes** use the knob today (player number, layer). Without one: hold a key at
  start-up to enter the mode, short press to count, long press to save.
- **Mode 0 and the layers** depend on whether the original firmware of these pads speaks the same
  protocol.

## The single big button

A one-key pad with one big button
([AliExpress](https://fr.aliexpress.com/item/1005007216047082.html)). We have one: it shows up as
`514c:8850`, and `ch57x-keyboard-tool` programs it (its `ch57x-3` model), with sudo on macOS.

- **As it is, no flashing**: upload one key per player with `ch57x-keyboard-tool`. Enough for a
  single action (next turn, or "I pass").
- **With this firmware**: only if its chip turns out to be a CH552 and its bootloader is reachable.
  Its USB ID is not the 3-key pad's, so it may be another chip: open it first.
- **A fun use at the table**: a shared "next turn" button in the middle, or one per player for a
  timed turn.

## Bluetooth buttons

<p>
  <img src="images/bluetooth-remote.jpg" width="220" alt="Round Bluetooth remote, 5 buttons">
  <img src="images/bluetooth-remote-phone.jpg" width="220" alt="The remote held next to a phone">
</p>

Small round Bluetooth remotes sold for car steering wheels
([example](https://fr.aliexpress.com/item/4000071578194.html), about 8 €, coin battery): 5 buttons
(volume up and down, previous, next, play), no wire, no hub.

These cannot run this firmware: their chip is a closed Bluetooth chip with no known way to flash it.
The work would be **in the app**, not here:

- **They are Bluetooth keyboards** that send media keys. The phone pairs with several at once.
- **The app tells them apart** by device (on Android, each one is a separate input device), and
  learns their keys: press each button once, the app records what it sends, then assigns a player to
  that remote.
- **The phone wants those keys too**: volume keys change the volume, play/pause goes to the music
  player. Android lets the app in front keep them; iOS hardly gives media keys to an app. To try on
  both before committing.
- **No LEDs, no player number on the remote**: the app holds who is who, and has to be redone if
  remotes are mixed up.

What to find out first: what each button really sends (on a computer, a key tester), whether two
identical remotes show up as two devices, how long the battery lasts, and the lag.
