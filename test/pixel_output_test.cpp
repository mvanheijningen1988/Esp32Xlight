#include <assert.h>

#include "pixel_output.h"

FakeNeoPixel fakeNeoPixel;
Stream serial;
Logger logger(serial, LogLevel::Warning);
unsigned long millis() { return 100; }

int main() {
  Settings settings{};
  settings.pixelCount = 3;
  settings.dataPin = 5;
  settings.pixelType = NEO_BRG + NEO_KHZ400;
  settings.otaProgressGreen = 42;
  PixelOutput pixels;
  assert(pixels.begin(settings));
  assert(fakeNeoPixel.started && fakeNeoPixel.pin == 5 && fakeNeoPixel.count == 3);
  assert(fakeNeoPixel.type == NEO_BRG + NEO_KHZ400);
  assert(pixels.pixelCount() == 3 && pixels.frameSize() == 9);
  pixels.frame()[0] = 10;
  pixels.frame()[1] = 20;
  pixels.frame()[2] = 30;
  pixels.frame()[6] = 40;
  pixels.showFrame();
  assert(fakeNeoPixel.colors[0] == 0x0a141e);
  assert(fakeNeoPixel.colors[2] == 0x280000);
  pixels.showOtaProgress(2);
  assert(fakeNeoPixel.colors[0] == 0x002a00);
  assert(fakeNeoPixel.colors[1] == 0x002a00);
  assert(fakeNeoPixel.colors[2] == 0);
}
