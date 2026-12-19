// QT Py RP2040 version: uses the STEMMA QT port (Wire1, GPIO22 SDA / GPIO23 SCL).
// Build with Tools > USB Stack = Adafruit TinyUSB.
#include <Adafruit_TinyUSB.h>
#include <Wire.h>
#include <Trill.h>
#include <MIDI.h>
#include "types.h"
#include <Adafruit_LEDBackpack.h>
#include <Adafruit_NeoPixel.h>

// Onboard NeoPixel status: dim green = all sensors found, dim red = one or more missing,
// blue = touch. Kept dim; the NeoPixel is very bright at full power.
Adafruit_NeoPixel pixel(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);
bool allSensorsFound = false;

void setPixel(uint8_t r, uint8_t g, uint8_t b) {
  pixel.setPixelColor(0, pixel.Color(r, g, b));
  pixel.show();
}

Adafruit_USBD_MIDI usb_midi;
MIDI_CREATE_INSTANCE(Adafruit_USBD_MIDI, usb_midi, MIDI);

const unsigned long doubleTapWindow  = 400;
const unsigned long minTapDuration   = 20;
const unsigned long maxTapDuration   = 300;

const int AUTO_CC_START = 20;

const ChannelConfig CHANNEL_CONFIGS[] = {
  { 0x48, 21, false },
  { 0x49, 19, false },
  { 0x4A, 22, false },
};

const int NUM_CONFIGURED = sizeof(CHANNEL_CONFIGS) / sizeof(CHANNEL_CONFIGS[0]);
const int MAX_CHANNELS   = 8;

const SquareConfig SQUARE_CONFIG = { 0x28, 15, 14 };

// ---- 14-segment displays (optional, same I2C bus as the Trills) ----
// Left display at 0x70 (no jumpers), right display at 0x71 (A0 bridged).
// Wiring: SDA/SCL/GND shared with the Trills, VI2C -> 3.3V, VCC -> 5V (USB pin).
const uint8_t  DISPLAY_LEFT_ADDR   = 0x70;
const uint8_t  DISPLAY_RIGHT_ADDR  = 0x71;
const uint8_t  DISPLAY_BRIGHT      = 10;    // 0..15 while in use
const uint8_t  DISPLAY_DIM         = 1;     // 0..15 when idle
const unsigned long DISPLAY_IDLE_MS = 3000; // dim after this long untouched

// At rest the displays switch to an "alien script": mirror-symmetric glyphs
// that slowly mutate and blink out. Any touch brings back the slider/value.
const bool     IDLE_GLYPHS          = true;  // false: just dim the last value
const unsigned long GLYPH_CHATTER_MS = 700;  // how often a glyph changes at rest
const unsigned long DISPLAY_MS      = 40;   // max ~25 updates per second

Adafruit_AlphaNum4 dispLeft, dispRight;
bool hasLeft = false, hasRight = false;

char pendingLeft[5]  = "    ";
char pendingRight[5] = "    ";
bool displayPending  = false;
char pendingOne[5]   = "    ";   // compact text for a single display
bool pendingOneDot   = false;    // decimal point after the first digit
unsigned long lastActivityMs = 0;

// Queue text for the displays (drawn from loop(), rate limited).
void showText(const char* left, const char* right) {
  snprintf(pendingLeft,  sizeof(pendingLeft),  "%-4.4s", left);
  snprintf(pendingRight, sizeof(pendingRight), "%-4.4s", right);
  displayPending = true;
  lastActivityMs = millis();
}

// Compact text for when only one display is fitted, e.g. "1.127" or "1. 87"
void showOne(const char* t, bool dot) {
  snprintf(pendingOne, sizeof(pendingOne), "%-4.4s", t);
  pendingOneDot = dot;
}

// Label + number, right-aligned value: e.g. "SL1 " / "  87"
void showValue(const char* label, int value) {
  char num[6];
  snprintf(num, sizeof(num), "%4d", value);
  showText(label, num);
}

void writeDisplay(Adafruit_AlphaNum4 &d, const char* t, bool dotAfterFirst) {
  for (int i = 0; i < 4; i++) d.writeDigitAscii(i, t[i] ? t[i] : ' ', dotAfterFirst && i == 0);
  d.writeDisplay();
}

// ---- Alien script (shown at rest) ----
// Segment bits: A0 B1 C2 D3 E4 F5 G1 6 G2 7 H8 J9 K10 L11 M12 N13.
// Glyphs are left/right mirror-symmetric, which makes them read like writing.
const uint16_t SEG_A = 1 << 0, SEG_D = 1 << 3, SEG_J = 1 << 9, SEG_M = 1 << 12;
const uint16_t MIRROR_L[] = { 1 << 5, 1 << 4, 1 << 6, 1 << 8,  1 << 11 };  // F  E  G1 H  L
const uint16_t MIRROR_R[] = { 1 << 1, 1 << 2, 1 << 7, 1 << 10, 1 << 13 };  // B  C  G2 K  N

uint32_t hash32(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352dUL; x ^= x >> 15; x *= 0x846ca68bUL; x ^= x >> 16;
  return x;
}

uint16_t alienGlyph(uint32_t seed) {
  for (uint32_t salt = 0; salt < 64; salt++) {
    uint32_t h = hash32(seed * 2654435761UL + salt * 97UL + 12345UL);
    uint16_t g = 0;
    for (int i = 0; i < 5; i++)
      if (h & (1UL << i)) g |= MIRROR_L[i] | MIRROR_R[i];
    if (h & (1UL << 5)) g |= SEG_A;
    if (h & (1UL << 6)) g |= SEG_D;
    if (h & (1UL << 7)) g |= SEG_J;
    if (h & (1UL << 8)) g |= SEG_M;
    int bits = 0;
    for (uint16_t t = g; t; t >>= 1) bits += t & 1;
    if (bits >= 4 && bits <= 9) return g;   // legible: not too sparse, not a block
  }
  return SEG_A | SEG_D | SEG_J | SEG_M;
}

uint16_t glyphLine[8];

void drawGlyphs() {
  if (hasLeft && hasRight) {
    for (int i = 0; i < 4; i++) dispLeft.writeDigitRaw(i, glyphLine[i]);
    for (int i = 0; i < 4; i++) dispRight.writeDigitRaw(i, glyphLine[4 + i]);
    dispLeft.writeDisplay();
    dispRight.writeDisplay();
  } else {
    Adafruit_AlphaNum4 &d = hasLeft ? dispLeft : dispRight;
    for (int i = 0; i < 4; i++) d.writeDigitRaw(i, glyphLine[i]);
    d.writeDisplay();
  }
}

void updateDisplays() {
  static unsigned long lastDraw = 0;
  static bool dimmed = false;
  if (!hasLeft && !hasRight) return;
  unsigned long now = millis();

  if (displayPending && now - lastDraw >= DISPLAY_MS) {
    lastDraw = now;
    displayPending = false;
    if (dimmed) {
      if (hasLeft)  dispLeft.setBrightness(DISPLAY_BRIGHT);
      if (hasRight) dispRight.setBrightness(DISPLAY_BRIGHT);
      dimmed = false;
    }
    if (hasLeft && hasRight) {
      writeDisplay(dispLeft, pendingLeft, false);
      writeDisplay(dispRight, pendingRight, false);
    } else {
      // one display: compact form, e.g. "1.127" (slider 1, value 127)
      writeDisplay(hasLeft ? dispLeft : dispRight, pendingOne, pendingOneDot);
    }
  }

  if (!dimmed && now - lastActivityMs > DISPLAY_IDLE_MS) {
    if (hasLeft)  dispLeft.setBrightness(DISPLAY_DIM);
    if (hasRight) dispRight.setBrightness(DISPLAY_DIM);
    dimmed = true;
    if (IDLE_GLYPHS) {
      uint32_t seed = hash32(micros());
      for (int i = 0; i < 8; i++) glyphLine[i] = alienGlyph(seed + i);
      drawGlyphs();
    }
  }

  // at rest: now and then one glyph mutates, or blinks out
  static unsigned long lastChatter = 0;
  if (IDLE_GLYPHS && dimmed && !displayPending && now - lastChatter > GLYPH_CHATTER_MS) {
    lastChatter = now;
    uint32_t r = hash32(now ^ micros());
    int width = (hasLeft && hasRight) ? 8 : 4;
    int pos = r % width;
    glyphLine[pos] = ((r >> 8) % 3 == 0) ? 0 : alienGlyph(r >> 4);
    drawGlyphs();
  }
}

TrillChannel channels[MAX_CHANNELS];
int activeChannels = 0;
SquareChannel square;

bool setupChannel(TrillChannel &ch, uint8_t address) {
  if (ch.trill.setup(Trill::TRILL_FLEX, address, &Wire1) != 0) return false;
  ch.trill.setMode(Trill::CENTROID);
  delay(100);
  ch.trill.setPrescaler(4);
  delay(200);
  ch.trill.updateBaseline();
  delay(200);
  return true;
}

bool setupSquare(SquareChannel &sq, uint8_t address) {
  if (sq.trill.setup(Trill::TRILL_SQUARE, address, &Wire1) != 0) return false;
  sq.trill.setMode(Trill::CENTROID);
  delay(100);
  sq.trill.setPrescaler(4);
  delay(200);
  sq.trill.updateBaseline();
  delay(200);
  return true;
}

uint8_t scanForTrill(uint8_t* claimed, int numClaimed) {
  for (uint8_t addr = 0x48; addr <= 0x4F; addr++) {
    bool skip = false;
    for (int i = 0; i < numClaimed; i++) {
      if (claimed[i] == addr) { skip = true; break; }
    }
    if (skip) continue;
    Wire1.beginTransmission(addr);
    if (Wire1.endTransmission() == 0) return addr;
  }
  return 0;
}

void sendCC(int cc, int value) {
  MIDI.sendControlChange(cc, value, 1);
}

void processChannel(TrillChannel &ch, int index) {
  char label[5];
  snprintf(label, sizeof(label), "SL%d", index + 1);
  ch.trill.read();
  bool touching      = ch.trill.getNumTouches() > 0;
  unsigned long now  = millis();

  if (touching && !ch.wasTouching) {
    ch.touchStartTime = now;
    // wake the displays on touch, even before the value changes
    int v = ch.lastVal < 0 ? 0 : ch.lastVal;
    if (ch.muted) showText(label, "MUTE"); else showValue(label, v);
    { char o[6]; snprintf(o, sizeof(o), "%d%3d", (index + 1) % 10, v); showOne(o, true); }
  }

  if (!touching && ch.wasTouching) {
    unsigned long touchDuration = now - ch.touchStartTime;
    bool isTap = (touchDuration >= minTapDuration && touchDuration <= maxTapDuration);

    if (isTap && ch.doubleTapMute) {
      if (now - ch.lastTapTime < doubleTapWindow) {
        ch.muted = !ch.muted;
        if (ch.muted) {
          ch.savedVal = ch.lastVal;
          sendCC(ch.midiCC, 0);
          showText(label, "MUTE");
          { char o[6]; snprintf(o, sizeof(o), "%dMUT", (index + 1) % 10); showOne(o, true); }
        } else {
          sendCC(ch.midiCC, ch.savedVal);
          ch.lastVal = ch.savedVal;
          showValue(label, ch.savedVal);
          { char o[6]; snprintf(o, sizeof(o), "%d%3d", (index + 1) % 10, ch.savedVal); showOne(o, true); }
        }
      }
      ch.lastTapTime = now;
    }
  }

  ch.wasTouching = touching;

  if (touching && !ch.muted) {
    int location = ch.trill.touchLocation(0);
    int val = constrain(map(location, 0, 3712, 0, 127), 0, 127);
    if (abs(val - ch.lastVal) > 1) {
      sendCC(ch.midiCC, val);
      ch.lastVal = val;
      showValue(label, val);
      { char o[6]; snprintf(o, sizeof(o), "%d%3d", (index + 1) % 10, val); showOne(o, true); }
    }
  }
}

void processSquare(SquareChannel &sq) {
  sq.trill.read();
  if (sq.trill.getNumTouches() == 0) return;

  int rawX = sq.trill.touchHorizontalLocation(0);
  int rawY = sq.trill.touchLocation(0);

  int x = constrain(map(rawX, 0, 1792, 0, 127), 0, 127);
  int y = constrain(map(rawY, 0, 1792, 0, 127), 0, 127);

  bool changed = false, changedX = false;
  if (abs(x - sq.lastX) > 1) {
    sendCC(sq.ccX, x);
    sq.lastX = x;
    changed = changedX = true;
  }
  if (abs(y - sq.lastY) > 1) {
    sendCC(sq.ccY, y);
    sq.lastY = y;
    changed = true;
  }
  if (changed) {
    // square shows both axes: "X 64" / "Y 12"
    char l[6], r[6];
    snprintf(l, sizeof(l), "X%3d", sq.lastX < 0 ? 0 : sq.lastX);
    snprintf(r, sizeof(r), "Y%3d", sq.lastY < 0 ? 0 : sq.lastY);
    showText(l, r);
    showOne(changedX ? l : r, false);   // one display: whichever axis moved
  }
}

void setup() {
  TinyUSBDevice.setProductDescriptor("FlexSlider");
  usb_midi.begin();
  MIDI.begin(MIDI_CHANNEL_OMNI);

  while (!USBDevice.mounted()) delay(1);

  pinMode(NEOPIXEL_POWER, OUTPUT);
  digitalWrite(NEOPIXEL_POWER, HIGH);
  pixel.begin();
  pixel.setBrightness(255);
  setPixel(0, 0, 16);   // blue-ish while initializing

  Wire1.begin();

  hasLeft  = dispLeft.begin(DISPLAY_LEFT_ADDR, &Wire1);
  hasRight = dispRight.begin(DISPLAY_RIGHT_ADDR, &Wire1);
  if (hasLeft)  { dispLeft.setBrightness(DISPLAY_BRIGHT);  writeDisplay(dispLeft,  "INIT", false); }
  if (hasRight) { dispRight.setBrightness(DISPLAY_BRIGHT); writeDisplay(dispRight, "....", false); }

  uint8_t claimedAddresses[MAX_CHANNELS] = {};
  int numClaimed = 0;

  for (int i = 0; i < NUM_CONFIGURED; i++) {
    uint8_t addr = CHANNEL_CONFIGS[i].address;
    claimedAddresses[numClaimed++] = addr;

    channels[activeChannels].midiCC        = CHANNEL_CONFIGS[i].midiCC;
    channels[activeChannels].doubleTapMute = CHANNEL_CONFIGS[i].doubleTapMute;

    if (!setupChannel(channels[activeChannels], addr)) {
      uint8_t found = scanForTrill(claimedAddresses, numClaimed - 1);
      if (found != 0) {
        claimedAddresses[numClaimed - 1] = found;
        if (setupChannel(channels[activeChannels], found)) {
          channels[activeChannels].midiCC        = 7;
          channels[activeChannels].doubleTapMute = false;
        } else {
          continue;
        }
      } else {
        continue;
      }
    }

    delay(2000);
    channels[activeChannels].trill.updateBaseline();
    activeChannels++;
  }

  int autoCC = AUTO_CC_START;

  for (uint8_t scan = 0x48; scan <= 0x4F && activeChannels < MAX_CHANNELS; scan++) {
    bool skip = false;
    for (int c = 0; c < numClaimed; c++) {
      if (claimedAddresses[c] == scan) { skip = true; break; }
    }
    if (skip) continue;

    Wire1.beginTransmission(scan);
    if (Wire1.endTransmission() != 0) continue;

    channels[activeChannels].midiCC        = autoCC++;
    channels[activeChannels].doubleTapMute = false;

    if (setupChannel(channels[activeChannels], scan)) {
      claimedAddresses[numClaimed++] = scan;
      delay(2000);
      channels[activeChannels].trill.updateBaseline();
      activeChannels++;
    }
  }

  square.ccX = SQUARE_CONFIG.ccX;
  square.ccY = SQUARE_CONFIG.ccY;
  if (setupSquare(square, SQUARE_CONFIG.address)) {
    delay(2000);
    square.trill.updateBaseline();
    square.active = true;
  }

  allSensorsFound = (activeChannels >= NUM_CONFIGURED) && square.active;

  // startup report: e.g. "3FLX" / "SQR " so you can see every sensor was found
  char found[6];
  snprintf(found, sizeof(found), "%dFLX", activeChannels);
  showText(found, square.active ? "SQR " : "NOSQ");
  { char o[6]; snprintf(o, sizeof(o), "%dF%s", activeChannels, square.active ? " S" : "  "); showOne(o, false); }
}

void loop() {
  bool anyTouch = false;

  for (int i = 0; i < activeChannels; i++) {
    processChannel(channels[i], i);
    if (channels[i].trill.getNumTouches() > 0) anyTouch = true;
  }

  if (square.active) {
    processSquare(square);
    if (square.trill.getNumTouches() > 0) anyTouch = true;
  }

  if (anyTouch)             setPixel(0, 0, 60);
  else if (allSensorsFound) setPixel(0, 6, 0);
  else                      setPixel(8, 0, 0);

  updateDisplays();
  delay(20);
  MIDI.read();
}