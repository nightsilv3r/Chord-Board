# ChordBoard

A modern mechanical USB reinterpretation of Douglas Engelbart's 1968 five-button chorded keyset.

![ChordBoard](Images/chordboard.jpeg)

## Background

In his 1968 *"Mother of All Demos,"* Douglas Engelbart introduced the computer mouse alongside a second, largely forgotten input device: a [five-button keyset](https://de.wikipedia.org/wiki/Akkordtastatur) for typing without ever letting go of the mouse. Rather than prioritizing instant intuitiveness, it relied on learning button combinations — reflecting Engelbart's belief that ease of first use shouldn't be the only measure of interface design:

> *"If ease of use was the only valid criterion, people would stick to tricycles and never try bicycles."*

**ChordBoard** brings this concept back as a compact USB HID mechanical keyboard. Five mechanical switches let your fingers rest naturally to form chords, two additional action buttons add modifiers and mode switching, and an RGB LED shows the active mode.

<p align="center">
  <img src="Images/macropad_typing.gif" alt="Typing on ChordBoard" width="48%" />
  <img src="Images/macropad_led.gif" alt="Mode LED indicator" width="48%" />
</p>

## Fingering Chart

Learning to type with chords feels much like learning fingerings on a musical instrument. This chart maps the 5-key binary combinations to characters:

![Fingering Chart](Images/fingering-chart.png)

## How It Works

Press any combination of the **5 chord keys (`B1`–`B5`)** and release them to type a character (binary values `1, 2, 4, 8, 16` → 31 combinations per mode).

### Action Buttons
- **Act 1 (Pin 7):**
  - **1× tap:** Shift (one-shot for the next chord)
  - **2× tap (hold):** Backspace (auto-repeats while held)
  - **3× tap:** Cancel Shift
- **Act 2 (Pin 8):** Cycle through input modes

### Mode LED
| LED Color | Mode | Output |
| :--- | :--- | :--- |
| 🔴 **Red** | Letters | `a–z`, Space, `.`, `,`, `\|`, Enter |
| 🔵 **Blue** | Numbers & Symbols | `0–9` and special characters |
| 🟢 **Green** | Shortcuts | Copy, Paste, Cut, Undo, Redo, Select All, Save, Find, Close/New Tab |
| ⚪ **White** | Shift armed | Next chord is sent with `Shift` |

## Quick Build & Setup Guide

### 1. 3D Print the Enclosure
Print the case files from [`Printing Files/`](Printing%20Files/):
- `keypad.stl` — main body
- `deckel2.3mf` — cover/lid

### 2. Wire the Hardware
Designed for a native-USB Arduino board (e.g. **Arduino Pro Micro / ATmega32U4**). All buttons connect between their pin and `GND` (internal pull-ups enabled):

| Component | Arduino Pin |
| :--- | :--- |
| Chord keys `B1` / `B2` / `B3` / `B4` / `B5` | `3` / `2` / `6` / `4` / `5` |
| `Act 1` (Shift / Backspace) | `7` |
| `Act 2` (Cycle Mode) | `8` |
| RGB LED (`R` / `G` / `B`) | `15` / `14` / `16` |

### 3. Flash the Firmware
1. Open [`ChordBoard-Arduino/ChordBoard-Arduino.ino`](ChordBoard-Arduino/ChordBoard-Arduino.ino) in the Arduino IDE.
2. Select your ATmega32U4 board (e.g. **Arduino Leonardo** or **SparkFun Pro Micro**) and port.
3. Upload the sketch and plug it in — it registers directly as a standard USB keyboard.

> **Note:** The default keymap is configured for a **German (QWERTZ)** OS keyboard layout. If you use a common-anode RGB LED, set `isCommonAnode = true` in the sketch.
