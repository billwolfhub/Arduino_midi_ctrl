# FlexSlider hardware build: QT Py RP2040 + STEMMA QT hub

The standard build is an Adafruit QT Py RP2040 plugged into an Adafruit 5-port
STEMMA QT hub, with 3x Trill Flex and 1x Trill Square on the other ports.
No soldering and no pull-up resistors are needed on this build.

Current sketch: `../Bela_Flex_plus_Square_QTPY_RP2040/Bela_Flex_plus_Square_QTPY_RP2040.ino`
(with its `types.h`).

Items marked VERIFY were not confirmed on the bench.

## Parts
| Qty | Part | Notes |
|-----|------|-------|
| 1 | Adafruit QT Py RP2040 (product 4900) | Has the STEMMA QT socket |
| 1 | Adafruit 5-port STEMMA QT hub (product 5625) | Passive; 5 ports, so QT Py + 4 sensors fills it |
| 3 | Bela Trill Flex | I2C 0x48, 0x49, 0x4A |
| 1 | Bela Trill Square | I2C 0x28 |
| 5 | STEMMA QT (JST-SH) cables | Short ones. Use bare-wire cables if a Trill board has pin headers instead of a STEMMA QT socket (VERIFY) |
| 1 | USB cable (data-capable) | Board enumerates as a USB MIDI device named "FlexSlider" |

Optional: two Adafruit 14-segment backpacks (I2C 0x70 and 0x71). The hub is
already full, so these need a second hub or a different arrangement.

## Wiring
1. QT Py STEMMA QT socket -> any hub port.
2. Flex x3 and Square -> the other four hub ports. Port order does not matter.

The QT Py's STEMMA QT socket is the board's `Wire1` bus (GPIO22 = SDA,
GPIO23 = SCL). The sketch uses `Wire1`, so no pin wiring is needed.

### Pull-ups
The QT Py's STEMMA socket evidently has I2C pull-ups: a QT Py built with no
added resistors works. The pull-up resistance was not measured on this board
(VERIFY if it matters). The hub and the Trill boards have none.
Do NOT add a second pair of pull-ups on this build.

### Optional displays
Backpacks use the same I2C bus. Power: try the STEMMA cable alone first (3.3V,
dimmer). For full brightness, run a wire from the QT Py **5V** pad to the
backpack **VCC** pin and keep the cable for SDA, SCL and GND. Never put 5V on
VI2C or on the Trill boards' 3.3V lines. Check your backpack's labels (VERIFY).

## Arduino IDE setup
- Board: **Adafruit QT Py RP2040**.
- Tools > USB Stack: **Adafruit TinyUSB**.
- Libraries: Adafruit TinyUSB, Trill (Bela), MIDI Library (FortySevenEffects),
  Adafruit NeoPixel, Adafruit LED Backpack (and its GFX and BusIO dependencies).
- Upload: choose the **UF2 Board** port. If no port appears, hold **BOOT**
  while plugging in; an RPI-RP2 drive should appear.

## MIDI mapping (as in the sketch)
All on MIDI channel 1.

| Sensor | Address | CC |
|--------|---------|----|
| Flex 1 | 0x48 | 21 |
| Flex 2 | 0x49 | 19 |
| Flex 3 | 0x4A | 22 |
| Square X | 0x28 | 15 |
| Square Y | 0x28 | 14 |

Extra Flex sensors found at 0x4B-0x4F are auto-assigned CC 20, 21, ... starting
at `AUTO_CC_START`. The Y value was once described as CC11 in a commit message;
the code uses CC14.

## NeoPixel status
The onboard NeoPixel (GPIO12, power pin GPIO11) is the only indicator; the
board has no plain LED.

| State | Color |
|-------|-------|
| Starting up | dim blue |
| Idle, all 3 Flex and the Square found | dim green |
| Idle, one or more sensors missing | dim red |
| Any sensor touched | brighter blue |

Red is normal when testing with fewer than all four sensors attached.

## Bring-up checklist
1. Upload `QTPY_RP2040_midi_test` first if you want to confirm USB MIDI alone.
   It should appear as "FlexSlider" in MIDI Monitor and send CC20.
2. Upload the full sketch, wait 10+ seconds, then touch a sensor and watch
   MIDI Monitor for CCs.
3. Nothing detected: reseat the JST-SH plugs, then check the ground wire and
   continuity. A bad ground connection once made the hub's power LED drop out
   and every sensor invisible.
4. Flex ribbon must go in the right way up; upside down, every channel reads 4095.

## Legacy builds
Frozen copies of the sketch for older boards, kept only for rebuilds:

- `../Bela_Flex_plus_Square/` : Trinket M0 (SDA = Pin 0, SCL = Pin 2, needs a
  4.7k pull-up pair, pin-13 LED). Use USB Stack = TinyUSB, board Adafruit Trinket M0.
- `../Bela_Flex_plus_Square_RP2040_Zero/` : Waveshare RP2040-Zero (SDA = pad 4,
  SCL = pad 5, needs a 4.7k pull-up pair to 3V3, NeoPixel on GPIO16). Select the
  board "Waveshare RP2040 Zero", not "RP2040 PiZero".

Changes are made in the QT Py sketch only and are not carried to these copies.
