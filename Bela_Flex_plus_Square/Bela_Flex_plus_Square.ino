#include <Adafruit_TinyUSB.h>
#include <Wire.h>
#include <Trill.h>
#include <MIDI.h>
#include "types.h"
#include <Adafruit_LEDBackpack.h>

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
const unsigned long DISPLAY_IDLE_MS = 5000; // dim after this long untouched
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
  }
}

TrillChannel channels[MAX_CHANNELS];
int activeChannels = 0;
SquareChannel square;

bool setupChannel(TrillChannel &ch, uint8_t address) {
  if (ch.trill.setup(Trill::TRILL_FLEX, address) != 0) return false;
  ch.trill.setMode(Trill::CENTROID);
  delay(100);
  ch.trill.setPrescaler(4);
  delay(200);
  ch.trill.updateBaseline();
  delay(200);
  return true;
}

bool setupSquare(SquareChannel &sq, uint8_t address) {
  if (sq.trill.setup(Trill::TRILL_SQUARE, address) != 0) return false;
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
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) return addr;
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

  pinMode(13, OUTPUT);
  Wire.begin();

  hasLeft  = dispLeft.begin(DISPLAY_LEFT_ADDR, &Wire);
  hasRight = dispRight.begin(DISPLAY_RIGHT_ADDR, &Wire);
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

    Wire.beginTransmission(scan);
    if (Wire.endTransmission() != 0) continue;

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

  digitalWrite(13, anyTouch ? HIGH : LOW);
  updateDisplays();
  delay(20);
  MIDI.read();
}