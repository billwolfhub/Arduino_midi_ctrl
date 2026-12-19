# Bela_Flex_plus_Square: compact hardware build (STEMMA QT hub version)

Goal: smallest possible build. Trinket M0 + one pair of I2C pull-ups + Adafruit
5-port STEMMA QT hub fanning out to 3x Trill Flex and 1x Trill Square.
Compiled from sessions.md and the sketch. Items marked VERIFY were not recorded
precisely, so check them on the bench.

## Parts
| Qty | Part | Notes |
|-----|------|-------|
| 1 | Adafruit Trinket M0 | Runs the existing sketch unchanged |
| 1 | Adafruit 5-port STEMMA QT hub | 5 ports = Trinket + 4 sensors, no spare |
| 2 | 4.7k resistors, 0603 or 0805 | The ONLY pull-ups on the bus (SDA->3V, SCL->3V) |
| 1 | STEMMA QT / Qwiic cable with bare-wire end (JST-SH 4-pin) | Trinket-to-hub link, soldered to the Trinket |
| 4 | Short STEMMA QT cables (50-100mm) | One per sensor; use 4-pin JST-SH to JST-SH if the sensor has a connector, otherwise a bare-wire end |
| 3 | Bela Trill Flex | I2C 0x48, 0x49, 0x4A |
| 1 | Bela Trill Square | I2C 0x28 |

## Pull-ups: important
The Trill boards have no pull-ups. Fit exactly one pair, 4.7k, to the whole bus.
VERIFY the hub has no pull-ups of its own (Adafruit's hub is a passive fan-out as far
as I know). If it does, skip or raise the resistors so the parallel value stays
roughly 2k-10k.

Place the resistors at the Trinket end, soldered across the bare wires of the
pigtail: SDA wire to 3V and SCL wire to 3V.

## Wiring
STEMMA QT pigtail colors: black=GND, red=3.3V, blue=SDA, yellow=SCL.

| Cable wire | Trinket M0 pad | Extra |
|------------|----------------|-------|
| Red (3V) | 3V | one resistor leg each from SDA and SCL joins here |
| Black (GND) | GND | |
| Blue (SDA) | Pin 0 | 4.7k to 3V |
| Yellow (SCL) | Pin 2 | 4.7k to 3V |

**Pins (confirmed):** SDA = Pin 0 (D0), SCL = Pin 2 (D2). Verified in the installed Adafruit SAMD
board package (`variants/trinket_m0/variant.h`: PIN_WIRE_SDA=0, PIN_WIRE_SCL=2); the sketch uses plain
`Wire.begin()`. Session 10's "Pin 4 / Pin 3" does not match the board definition.

Hub ports: Trinket pigtail -> any port; Flex x3 and Square -> the remaining four.
Sensor order on the hub does not matter, addresses come from the sensors.

## Making it small
- Stick the Trinket to the back of the hub with double-sided tape or foam, so the
  pigtail is only a couple of centimetres long.
- Use the shortest cables that reach the sensors.
- Put the pull-up resistors and any exposed joints under heat-shrink.
- Only one USB cable leaves the assembly.

## Sensor notes
- Flex ribbon must go in the right way up. Upside down, every channel reads 4095.
- The Flex Rev C2 and Square may have pin headers instead of STEMMA QT connectors.
  VERIFY. If they do, use bare-wire cables, since Trill boards have no pull-ups of their own.
- CCs: 0x48 -> CC11, 0x49 -> CC64, 0x4A -> CC12; Square X=CC15, Y=CC14 per the code.
  The earlier commit message says Y=CC11; choose before flashing.
- Onboard LED on pin 13 lights while any sensor is touched.

## Arduino IDE setup
- Board: Adafruit Trinket M0, Tools > USB Stack = TinyUSB.
- Libraries: Adafruit TinyUSB, Trill (Bela), MIDI Library (FortySevenEffects).
- Double-tap reset for the bootloader. Quit MIDI Monitor before uploading.

## Bring-up checklist
1. Wire the Trinket, pull-ups and hub with ONE Flex attached; run an I2C scanner (expect 0x48).
2. Flash the sketch; the board should show as "FlexSlider" in MIDI Monitor within seconds.
3. Add the remaining Flex sensors and the Square one at a time.
4. If nothing is detected: check the board is seated, then the pull-ups, then the ribbon orientation.
5. Sensor init takes 10+ seconds after USB mounts, so wait before judging.

## Not recorded
Enclosure, mounting, Flex layout and ribbon lengths.
