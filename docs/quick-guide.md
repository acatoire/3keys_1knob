# Quick guide

<img src="images/pad-3keys-knob.jpg" width="220" align="right" alt="The 3 keys + 1 knob pad">

For a pad that already runs Mythic Keys. To flash one, see [Flashing and development](development.md).

## 1. Plug it in

Plug the pad into the phone (through a USB hub when there are several pads) or into a computer.
No driver, no app: it is a USB keyboard.

At every start the LEDs show who the pad is:

1. **A white light runs over the 3 LEDs** for about 1 second: the pad is alive.
2. **The player number shows for 10 seconds**, steady, in its colour (table below). Then the LEDs go
   dark (number 0 without keys keeps blinking orange until keys are uploaded).

The keys work during the whole sequence. Each key press flashes its LED in the player's colour.

| Number | LEDs (1 2 3) | Colour |
|---|---|---|
| 0 | ○ ○ ○ dim, all three | orange: **blinking** for as long as no key is uploaded, steady after |
| 1 | ● ○ ○ | red |
| 2 | ○ ● ○ | green |
| 3 | ● ● ○ | blue |
| 4 | ○ ○ ● | yellow |
| 5 | ● ○ ● | purple |
| 6 | ○ ● ● | cyan |
| 7 | ● ● ● | white |

The number is in binary: LED 1 counts 1, LED 2 counts 2, LED 3 counts 4.

## 2. Choose the player number

1. Unplug the pad.
2. **Hold keys 1, 2 and 3**, plug the pad in, release the keys. The LEDs blink: you are editing.
3. Each key turns its LED on or off; turning the knob counts up or down. Pick a number from 0 to 7.
4. **Press the knob** to save. The LEDs blink green twice and the pad restarts with its new number.

Unplugging before pressing the knob saves nothing.

## 3. What the keys do

### Players 1 to 5: the Mythic Tools life counter

| Control | Action in the app | Player 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|---|
| Knob right | life +1 | `b` | `f` | `j` | `o` | `t` |
| Knob left | life −1 | `c` | `g` | `k` | `p` | `u` |
| Key 1 | end of turn | `d` | `h` | `l` | `r` | `v` |
| Key 2 | to be defined | `e` | `i` | `n` | `s` | `x` |
| Key 3 | the player's number | numpad `1` | numpad `2` | numpad `3` | numpad `4` | numpad `5` |
| Knob press | next turn | Enter | Enter | Enter | Enter | Enter |

In the Mythic Tools app, check the keys on Settings > Game > USB keyboard.

On a Windows or Linux computer with Num Lock off, key 3 sends a navigation key instead of the
number. Phones are not affected.

### 7: event screens

| Control | Key | Use |
|---|---|---|
| Knob right / left | Right / Left arrow | next / previous screen |
| Key 1 / key 2 | Page Up / Page Down | previous / next screen, also works as a slide remote |
| Key 3 | F5 | reload the page |
| Knob press | Enter | open or confirm |

### 0: your own keys, like the original pad

Upload any keys with [`ch57x-keyboard-tool`](https://github.com/kriomant/ch57x-keyboard-tool),
as you would on the pad's original firmware. No sudo needed:

```bash
ch57x-keyboard-tool upload your-config.yaml
```

The LEDs flash at each message received. The keys work at once, no restart.

The pad keeps 3 layers. To choose the one in use:

1. Unplug the pad, **hold the knob pressed**, plug it in, release it.
2. Press key 1, 2 or 3 for layer 1, 2 or 3 (or turn the knob). The layer's LED blinks white.
3. **Press the knob** to save. Two green blinks, restart.

A new pad starts on number 0 with no keys: it sends nothing and blinks orange until you upload.

### 6: keys written with isp55e0

Upstream's way, for those who already use it: the first 6 bytes of the chip's data flash are the
keys (key 1, 2, 3, knob press, knob right, knob left). See
[Flashing and development](development.md#mode-6-keys-with-isp55e0).

## If something is off

| You see | Why | What to do |
|---|---|---|
| Orange blinking at start | Number 0 and nothing uploaded on this layer | Upload keys, or choose another number |
| The pad sends nothing | Number 0 without keys, or a layer without keys | Same as above, or check the layer |
| Number appears as an arrow key on a computer | Num Lock is off | Turn Num Lock on |
| All 3 LEDs white and steady, keys dead | Bootloader: key 1 held while plugging in, or Caps Lock pressed 3 times quickly | Unplug and plug it in again |
