// Minimal bring-up test for QT Py RP2040: USB MIDI only, no sensors.
// Tools > Board = Adafruit QT Py RP2040, USB Stack = Adafruit TinyUSB.
// Expect a MIDI device "FlexSlider" sending CC 20 ramping 0-127 twice a second.
#include <Adafruit_TinyUSB.h>
#include <MIDI.h>

Adafruit_USBD_MIDI usb_midi;
MIDI_CREATE_INSTANCE(Adafruit_USBD_MIDI, usb_midi, MIDI);

void setup() {
  TinyUSBDevice.setProductDescriptor("FlexSlider");
  usb_midi.begin();
  MIDI.begin(MIDI_CHANNEL_OMNI);
  while (!TinyUSBDevice.mounted()) delay(1);
}

void loop() {
  static uint8_t v = 0;
  MIDI.sendControlChange(20, v, 1);
  v = (v + 8) & 127;
  delay(500);
}
