## Session 2 — Teensy 4.0 Port
**Date:** April 2026

### Goal
Port the volume controller to a Teensy 4.0 to free up the Bluefruit for 
other projects, and replace the light sensor with a Spectra Symbol linear 
softpot ribbon sensor.

### Hardware
- Teensy 4.0
- Spectra Symbol 10k linear softpot ribbon sensor
- 1k pull-down resistor

### Key Differences from Bluefruit Version
- No libraries needed — `usbMIDI` is built into Teensyduino
- USB Type must be set to **MIDI** in Arduino IDE Tools menu
- Analog range is 0–1023 (10-bit)
- Softpot wiper connects to A0 (physical pin 14)

### Wiring
- Softpot high end → 3.3V
- Softpot low end → GND
- Softpot wiper → A0 (pin 14)
- 1k pull-down resistor between A0 and GND

### Key Challenges
- Initial attempts used 5k pull-down causing softpot to float around 590 when untouched
- Resistor was briefly shorting against an adjacent pin causing bad readings
- 1k pull-down resolved floating — untouched value dropped to ~2
- Softpot still noisy and mechanically inconsistent — rotary pot on order

### Measured Values (with 1k pull-down)
- Untouched: ~2
- Low end: ~19
- High end: ~800

### Final Sketch
- 32-sample averaging for noise reduction
- Dead zone below 15 raw to ignore untouched state
- Jump threshold of 100 to ignore finger release snap
- `map(raw, 19, 800, 0, 127)` tuned to actual measured range
- `constrain(0, 127)` to prevent out of range values

### Pending
- Replace softpot with rotary potentiometer for cleaner stable readings
- Add tactile momentary button to gate MIDI transmission
- Retune map() range once rotary pot is connected
- Remove dead zone logic if rotary pot reads cleanly at rest

---

## Session 3 — Rotary Potentiometer
**Date:** April 2026

### Goal
Replace the Spectra Symbol softpot with a quality 10k rotary potentiometer
for cleaner, more stable readings.

### Hardware
- Teensy 4.0
- 10k rotary potentiometer
- No pull-down

---

## Session 4 — Adafruit Trinket M0
**Date:** April 2026

### Goal
Port the volume controller to an Adafruit Trinket M0 (SAMD21) as a smaller,
cheaper alternative to the Teensy 4.0, and add a toggle mute button.

### Hardware
- Adafruit Trinket M0 (SAMD21)
- 10k rotary potentiometer
- Toggle switch (wire to GND for testing)

### Key Differences from Teensy Version
- Requires TinyUSB + FortySevenEffects MIDI library stack (same as Bluefruit)
- USB Stack must be set to TinyUSB in Arduino IDE Tools menu
- No pull-down resistor needed for pot

### Wiring
| Component | Trinket M0 Pin |
|-----------|----------------|
| Pot left leg | GND |
| Pot right leg | 3.3V |
| Pot wiper | Pin 3 (A1) |
| Mute switch | Pin 0 ↔ GND |

### Known Issues
- Pin 2 (A0) appears damaged on this board — use Pin 3 (A1) instead
- TinyUSB library controls the onboard NeoPixel for USB status and cannot be easily overridden
- Red LED on pin 13 used for mute indicator instead

### Measured Values
- Fully clockwise: ~0
- Fully counterclockwise: ~1020
- Center: ~488

### Final Sketch Behavior
- Pot on pin 3 sends CC 7 on MIDI channel 1
- Toggle switch on pin 0 toggles mute (sends CC 7 value 0)
- Red LED on pin 13 ligh


---

## Session 5 — ANO Rotary Encoder
**Date:** April 2026

### Goal
Replace the rotary potentiometer with an Adafruit ANO Rotary Navigator encoder
for a more compact control surface with built-in buttons.

### Hardware
- Adafruit Trinket M0 (SAMD21)
- Adafruit ANO Rotary Navigator encoder with breakout board
- No pull-down resistors needed

### Wiring
| ANO Pin | Trinket M0 Pin |
|---------|----------------|
| ENCA | Pin 1 |
| ENCB | Pin 2 |
| COMA | GND |
| SW1 (mute button) | Pin 4 |
| COMB | GND |

### Key Differences from Pot Version
- Encoder sends relative increments rather than absolute position
- Volume tracked in software starting at 64 (midpoint)
- No calibration needed
- ANO connects directly to digital pins — no I2C/seesaw library needed
- Pin 2 has damaged analog function but works fine for digital I2C

### Final Sketch Behavior
- Encoder increments/decrements volume by 10 per detent
- Volume constrained to 0-127
- SW1 on pin 4 toggles mute
- Mute sends CC 7 value 0, unmute restores last volume
- Red LED on pin 13 lights when muted
- Encoder read without interrupts for cleaner response
- 2ms loop delay for responsiveness

### Key Challenges
- Interrupt-based encoder reading was erratic — switched to polling in loop
- Debounce tuning needed to balance responsiveness and accuracy
- SW1 wiring error initially — confirmed pin 4 works correctly
- TinyUSB still controls NeoPixel — unresolved, left as is

### Pending
- Consider adding remaining ANO buttons (SW2-SW4) for additional functions
- Mount in enclosure
- Investigate NeoPixel control conflict with TinyUSB


---

## Session 6 — ANO Rotary Encoder
**Date:** April 2026

### Goal
Replace the rotary potentiometer with an Adafruit ANO Rotary Navigator encoder
for a more compact control surface with built-in buttons.

### Hardware
- Adafruit Trinket M0 (SAMD21)
- Adafruit ANO Rotary Navigator encoder with breakout board

### Wiring
| ANO Pin | Trinket M0 Pin |
|---------|----------------|
| ENCA | Pin 1 |
| ENCB | Pin 2 |
| COMA | GND |
| SW1 (mute button) | Pin 4 |
| COMB | GND |

### Key Notes
- ANO connects directly to digital pins — no I2C or special library needed
- Encoder read by polling in loop rather than interrupts — more stable
- Volume tracked in software starting at 64 (midpoint)
- Step size of 10 per detent gives good range coverage
- Pin 2 has damaged analog function but works fine for digital
- TinyUSB still controls onboard NeoPixel — unresolved

### Final Sketch Behavior
- Encoder increments/decrements volume by 10 per detent
- Volume constrained to 0-127
- SW1 on pin 4 toggles mute
- Mute sends CC 7 value 0, unmute restores last volume
- Red LED on pin 13 lights when muted
- 2ms loop delay for responsiveness

### Pending
- Consider adding remaining ANO buttons for additional functions
- Mount in enclosure

---

---

## Session 7 — Bela Trill Flex
**Date:** April 2026

### Goal
Use a Bela Trill Flex capacitive touch sensor as a slider input for
volume control on Teensy 4.0.

### Hardware
- Bela Trill Flex Rev C2 with breakout board
- Teensy 4.0
- QWIIC/Stemma QT cable

### Wiring (Teensy 4.0)
| Trill Breakout | Teensy 4.0 Pin |
|----------------|----------------|
| SDA | Pin 18 (A4) |
| SCL | Pin 19 (A5) |
| VCC | 3.3V |
| GND | GND |

### Key Challenges
- Trinket M0 I2C did not detect the Trill at all — switched to Teensy 4.0
- All channels reading 4095 initially — ribbon cable was inserted upside down
- CENTROID mode returned no touches — fix from Bela forum required
  setPrescaler() with delays before and after, plus double updateBaseline()
  to prevent pad oversaturation

### Fix
```cpp
trill.setMode(Trill::CENTROID);
delay(100);
trill.setPrescaler(4);
delay(200);
trill.updateBaseline();
delay(200);
delay(2000);
trill.updateBaseline();
```

### Measured Values
- Low end: 0
- High end: 3712
- Center: ~1638

### Final Sketch Behavior
- Trill Flex slider sends CC 7 on MIDI channel 1
- Only sends when touch is detected (finger on sensor)
- Releases cleanly when finger lifted
- `map(location, 0, 3712, 0, 127)` tuned to actual range
- Noise threshold of 1 to prevent jitter
- Very smooth and responsive

### Libraries
- Trill by Bela
- usbMIDI built into Teensyduino

### Pending
- Add mute button
- Mount in enclosure
- Consider adding LED indicator

### Trinket M0 Compatibility Test
- Attempted to use Trill Flex with Trinket M0 after success with Teensy 4.0
- I2C scanner found no devices at any address
- Confirmed Trinket M0 I2C is incompatible with Trill Flex
- Trinket M0 I2C works for other devices but not the Trill Flex
- Trill Flex requires Teensy 4.0 or similar board with robust I2C implementation
- Trinket M0 remains the preferred board for pot and encoder versions

---

## Session 8 — Trill Flex Double Tap Mute
**Date:** April 2026

### Goal
Add double tap gesture to toggle mute on the Trill Flex + Teensy 4.0 version,
eliminating the need for a separate mute button.

### Hardware
- Teensy 4.0
- Bela Trill Flex Rev C2

### Feature
- Single slide: controls volume (CC 7)
- Double tap: toggles mute
- Mute sends CC 7 value 0
- Unmute restores volume to pre-mute level

### Key Implementation Details
- `savedVal` stores volume before muting so it can be restored on unmute
- `touchStartTime` tracks how long finger is on sensor to distinguish tap from slide
- `lastTapTime` tracks time between taps to detect double tap window

### Tunable Parameters
| Parameter | Value | Description |
|-----------|-------|-------------|
| doubleTapWindow | 400ms | Time allowed between two taps |
| minTapDuration | 20ms | Minimum touch time to count as tap |
| maxTapDuration | 300ms | Maximum touch time before considered a slide |

### Notes
- Volume restored correctly on unmute using savedVal
- Gesture feels natural and doesn't interfere with normal sliding

---

## Session 9 — Multi-Sensor Flex Slider (FlexSlider)
**Date:** May 2026

### Goal
Refactor the Trill Flex sketch to support multiple sensors (up to 8) in a
clean, extensible way, and add a 3rd sensor with per-channel double tap mute.

### Hardware
- Adafruit Trinket M0 (SAMD21)
- 3× Bela Trill Flex sensors
- I2C addresses: 0x48, 0x49, 0x4A

### Key Refactor
Replaced named `ch1`/`ch2` globals with a `CHANNEL_CONFIGS[]` table and
`channels[]` array. Adding more sensors now requires only adding a row to
the config table — no other code changes needed.

```cpp
struct ChannelConfig {
  uint8_t address;
  int midiCC;
  bool doubleTapMute;
};

const ChannelConfig CHANNEL_CONFIGS[] = {
  { 0x48,  7, true  },  // sensor 1 — volume, double tap mutes
  { 0x49, 11, false },  // sensor 2 — expression
  { 0x4A, 12, false },  // sensor 3
};
```

### Per-Channel Double Tap Mute
Moved `DOUBLE_TAP_MUTE` from a global constant into `ChannelConfig` and
`TrillChannel` so each sensor can independently enable or disable the
double tap mute gesture.

### Key Challenges
- Trinket M0 USB Serial enumeration conflicts with MIDI Monitor app holding
  the port — must quit MIDI Monitor before uploading or opening Serial Monitor
- Trinket M0 requires TinyUSB initialized (`while (!USBDevice.mounted())`)
  before Serial works reliably
- Double-tap reset required to enter bootloader mode for uploads

### Wiring (Trinket M0)
| Trill Breakout | Trinket M0 Pin |
|----------------|----------------|
| SDA | Pin 0 |
| SCL | Pin 2 |
| VCC | 3.3V |
| GND | GND |

### Final Sketch
- Saved as `FlexSlider.ino` (not yet in repo — pending move)
- LED on pin 13 lights when any sensor is touched
- Each sensor independently sends its assigned CC on MIDI channel 1

### Pending
- Move FlexSlider.ino into its own repo or subdirectory
- Confirm I2C address of 3rd sensor (expected 0x4A)
- Consider web-based config UI (deferred — current config table sufficient)

---

## Session 10 — Auto-Discovery and Address Fallback (FlexSlider)
**Date:** June 2026

### Goal
Debug a non-working FlexSlider, fix a silent failure bug in sensor initialization,
and add auto-discovery so any connected Trill Flex sensors are detected and
assigned CCs at startup without requiring code changes.

### Debugging
- Device was appearing in MIDI Monitor as "Trinket M0" and sending MIDI-CI
  SysEx handshake (TinyUSB stack, not user code) but no CC data
- Root cause: board was physically unseated and inserted incorrectly in breadboard
- Secondary issue found in code: `setupChannel()` was `void` and silently ignored
  sensor initialization failures — if a Trill sensor was missing or at the wrong
  address, the channel would stay unconfigured and `getNumTouches()` would always
  return 0 with no indication of the problem

### I2C Wiring Reference (Trinket M0)
| Signal | Trinket M0 Pin |
|--------|----------------|
| SDA    | Pin 0          |
| SCL    | Pin 2          |
| VCC    | 3.3V           |
| GND    | GND            |

- Pull-ups: one pair of 4.7kΩ resistors (SDA→3.3V, SCL→3.3V) shared across all sensors
- Trill Flex boards do not have onboard pull-ups

### Address Fallback Fix
`setupChannel()` changed from `void` to `bool`. On failure, the setup loop
now scans I2C addresses 0x48–0x4F for any unclaimed Trill Flex sensor and
assigns it to CC 7 (Volume) as a visible fallback in MIDI Monitor.

### Auto-Discovery (Phase 2)
After initializing all explicitly configured sensors, a discovery pass scans
remaining unclaimed I2C addresses and assigns them CCs starting at `AUTO_CC_START`
(default: 20), incrementing for each additional sensor found. Supports up to 8
sensors total (all valid Trill Flex addresses).

```cpp
const int AUTO_CC_START = 20;  // first CC assigned to auto-discovered sensors
const int MAX_CHANNELS  = 8;   // max Trill Flex addresses (0x48–0x4F)
```

- `activeChannels` replaces compile-time `NUM_CHANNELS` in the main loop
- Plug in any combination of sensors — configured ones get their assigned CCs,
  extras get CC 20, 21, 22... in address order
- No recompile needed when adding sensors

### Pending
- Proper configuration for sensors beyond the 3 in CHANNEL_CONFIGS
  (currently get auto-assigned temporary CCs)
- Consider persisting config (EEPROM or host-side tool) so auto-discovered
  sensors retain their assignments across power cycles

---

## Session 11 — Trill Square 2D Sensor Addition
**Date:** June 2026

### Goal
Add support for a Bela Trill Square 2D capacitive touch sensor alongside
the existing three Trill Flex sensors, sending independent MIDI CCs for
X and Y axes.

### Hardware
- Adafruit Trinket M0 (SAMD21)
- 3× Bela Trill Flex sensors (0x48, 0x49, 0x4A)
- 1× Bela Trill Square sensor (default address 0x28)

### No Address Conflict
Trill Flex uses I2C range 0x48–0x4F; Trill Square uses 0x28–0x2F.
The Square can coexist on the same I2C bus with no conflicts.

### MIDI Mapping
| Sensor | Axis | CC |
|--------|------|----|
| Trill Square | Y (vertical) | CC 11 (Expression) |
| Trill Square | X (horizontal) | CC 12 |

### Implementation
- Added `SquareConfig` and `SquareChannel` structs separate from Flex system
- `setupSquare()` uses `Trill::TRILL_SQUARE` type
- `processSquare()` reads both axes:
  - `touchHorizontalLocation(0)` → X → CC 12
  - `touchLocation(0)` → Y → CC 11
  - Raw range 0–1792 for both axes on Trill Square
- `square.active` flag prevents crash if Square is not connected
- Phase 3 added to setup() to initialize Square independently of Flex discovery

### Pending
- Evaluate using X axis to scale/modulate Y CC value rather than sending
  a separate CC (deferred — needs more thought on interaction model)
- Consider adding double-tap mute to Square

---

## Session 12 — Bela_Flex_plus_Square Recovery, USB Fix, and CC Confirmation
**Date:** June 2026

### Goal
Recover a missing sketch, fix an unreliable USB startup bug, and confirm
CC assignments for all sensors.

### File Recovery
`Bela_Flex_plus_Square.ino` was accidentally deleted by commit `f4f218e`
("Fix folder structure: remove doubled .ino nesting") — the doubled `.ino.ino`
file was removed but the correctly-named replacement was never saved.
Recovered from git history at commit `44512be`.

### CC Assignment Update (Bela_Multi_flex)
Updated `CHANNEL_CONFIGS` in `Bela_Multi_flex.ino`:
- Sensor 1: CC 13 → CC 11 (Expression)
- Sensor 2: CC 11 → CC 64 (Sustain)

### USB Enumeration Race Fix (Bela_Flex_plus_Square)
**Problem:** `while (!USBDevice.mounted())` was at the end of `setup()`, after
~8+ seconds of sensor initialization (multiple `delay(2000)` calls). On many
hosts the USB device times out waiting to enumerate before the board gets there.

**Fix:** Moved the USB mount wait to immediately after `MIDI.begin()`, before
`Wire.begin()` and all sensor init. The host now sees the USB MIDI device within
milliseconds of power-up, before any I2C work begins.

```cpp
usb_midi.begin();
MIDI.begin(MIDI_CHANNEL_OMNI);
while (!USBDevice.mounted()) delay(1);  // ← enumerate USB before sensor init
Wire.begin();
// ... sensor setup follows
```

### Confirmed MIDI Mapping
| Sensor | Axis | CC | MIDI Monitor Name |
|--------|------|----|-------------------|
| Trill Square | X (horizontal) | CC 15 | "Controller 15" |
| Trill Square | Y (vertical) | CC 14 | "Controller 14" |
| Trill Flex 0x48 | position | CC 21 | "Controller 21" |
| Trill Flex 0x49 | position | CC 64 | "Damper Pedal (Sustain)" |
| Trill Flex 0x4A | position | CC 22 | "Controller 22" |

### Notes
- Trill Square address 0x28 confirmed no conflict with Flex range 0x48–0x4F
- `square.active` flag working — Square initializes cleanly in Phase 3 of setup
- Repo saved to `Bela_Flex_plus_Square/Bela_Flex_plus_Square.ino`

---

## Session 13 — NeoPixel Light Animations via USB MIDI
**Date:** September 2026

### Goal
Drive Circuit Playground Bluefruit NeoPixel animations from Trinket sensor
touches, using USB MIDI instead of a direct UART link between the boards.

### Approach
Earlier sessions attempted a UART link from Trinket Pin 4 (PA06/SERCOM1)
to Bluefruit A6 (Serial1 RX). After resolving SERCOM handler conflicts and
confirming GPIO on Pin 4 works at 3.3V, the UART approach was abandoned in
favor of USB MIDI — simpler, no wiring between boards, and more reliable.

### Architecture
- **Trinket** sends USB MIDI CCs as "FlexSlider" (unchanged)
- **MidiPipe** (Mac) routes FlexSlider output → Bluefruit MIDI input
- **Bluefruit** receives USB MIDI CCs via TinyUSB, drives NeoPixels

### Bluefruit Firmware Changes
Replaced `MIDI_CREATE_CUSTOM_INSTANCE(HardwareSerial, Serial1, ...)` with
TinyUSB MIDI, matching the Trinket pattern:

```cpp
#include <Adafruit_TinyUSB.h>
Adafruit_USBD_MIDI usb_midi;
MIDI_CREATE_INSTANCE(Adafruit_USBD_MIDI, usb_midi, MIDI);
```

`usb_midi.begin()` called in `setup()` before `while (!USBDevice.mounted())`.

### NeoPixel Animation
Each CC channel (21, 22, 64) has an assigned hue center. On CC receive:
- Hue shifts based on CC value relative to center
- Spin speed scales with CC value
- Comet trail effect fades over 1500ms after last event

### Trinket Cleanup
Removed all UART/SERCOM1 debug code:
- `wiring_private.h` include removed
- `Uart Serial2` and `SERCOM1_Handler` removed
- GPIO blink test removed from `setup()`
- `Serial2.begin()` / `pinPeripheral()` calls removed
- `Serial2.write()` calls removed from `sendCC()` and `loop()`

### Key Debugging Notes
- Constant 4.86V reading on Pin 4 was the adjacent VUSB pad, not Pin 4
- Pin 4 GPIO confirmed working at 3.31V once correct pad was probed
- UART signal never reached Bluefruit despite correct SERCOM1 mux logic —
  root cause not fully isolated; USB MIDI route chosen instead

### Wiring
No inter-board wiring needed. Both boards connect independently via USB to Mac.

### Pending
- MidiPipe pipe must be manually configured after each reboot — consider
  automating with a saved pipe file
- Evaluate BLE MIDI as an alternative to remove the Mac routing dependency



---

## Session 14 — QT Py RP2040 Standard Build, Waveshare Variant, Hardware Guide
**Date:** December 19, 2026

### Goal
Rebuild the FlexSlider controller smaller, using a STEMMA QT hub instead of a
Trinket plus hand-wired pull-up resistors, and pick a standard board.

### Decisions
- **Standard board: Adafruit QT Py RP2040** (product 4900) plugged into an Adafruit
  5-port STEMMA QT hub (product 5625). The QT Py's STEMMA socket evidently has
  I2C pull-ups (a build with no added resistors works), so nothing is soldered.
- The Trinket and Waveshare sketches are frozen legacy copies. All new work goes
  in the QT Py sketch. Merging the variants with `#ifdef` was considered and
  rejected as not worth the risk for a few boards.
- Wireless MIDI on an ESP32-S3 QT Py was considered and dropped: the controller
  needs USB for power anyway, so the cable stays.

### Sketches added (one folder per board)
- `Bela_Flex_plus_Square_QTPY_RP2040/` — STEMMA QT port is `Wire1` (GPIO22 SDA /
  GPIO23 SCL). NeoPixel on GPIO12 with power pin GPIO11 replaces the pin-13 LED.
- `Bela_Flex_plus_Square_RP2040_Zero/` — Waveshare RP2040-Zero. `Wire` on GP4
  (SDA) / GP5 (SCL), NeoPixel on GP16, no power pin.
- `QTPY_RP2040_midi_test/` — minimal USB MIDI bring-up sketch (CC20 ramp).
- Each board sketch carries its own copy of `types.h`.

### NeoPixel status (QT Py and Waveshare)
Dim blue while starting, dim green when all 3 Flex and the Square are found, dim
red if any are missing, brighter blue on touch. Red is normal with fewer than all
four sensors attached.

### Findings
- **I2C pins corrected:** the Trinket M0 default is SDA = Pin 0, SCL = Pin 2
  (confirmed in the Adafruit SAMD board package). Session 10's "Pin 4 / Pin 3"
  was wrong and has been fixed.
- **Waveshare RP2040-Zero has no pull-ups.** Measured about 4.9 MΩ from 3V3 to
  the I2C pads, meaning open. It needs an external 4.7k pair (pad 4 and pad 5 to 3V3).
- **IDE settings that bit us:** USB Stack must be Adafruit TinyUSB (the default
  Pico SDK gives a "TinyUSB is not selected" error); upload to the UF2 Board
  port, holding BOOT if none appears; choose "Waveshare RP2040 Zero", not "RP2040
  PiZero", or `PIN_NEOPIXEL` is undeclared.
- **Debugging a dead hub:** a hub power LED that blinked and dropped out, with
  no sensors detected, was a bad ground connection. Fixing one wire cleared it.
- The QT Py sketch run on the Waveshare failed because it used `Wire1` (wrong pins).

### Pending
- Square Y CC: the code uses CC14, an older commit message said CC11. Decide.
- Flex CCs in code are 21, 19, 22; earlier notes listed 11, 64, 12.
- Waveshare: Flex sensors and displays not yet tested (only a single Square).
- The two 14-segment displays need a second hub; the 5-port hub is full.
- Pull-up resistance on the QT Py STEMMA socket was never measured.
- `HARDWARE.md` documents the QT Py build and lists the legacy builds.
