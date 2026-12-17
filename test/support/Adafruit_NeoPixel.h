#pragma once

#include <stdint.h>
#include <vector>

using neoPixelType = uint16_t;
constexpr neoPixelType NEO_RGB = 6;
constexpr neoPixelType NEO_RBG = 9;
constexpr neoPixelType NEO_GRB = 82;
constexpr neoPixelType NEO_GBR = 145;
constexpr neoPixelType NEO_BRG = 88;
constexpr neoPixelType NEO_BGR = 164;
constexpr neoPixelType NEO_KHZ800 = 0;
constexpr neoPixelType NEO_KHZ400 = 0x100;

struct FakeNeoPixel {
  neoPixelType type = 0;
  uint16_t count = 0;
  int16_t pin = -1;
  bool started = false;
  bool allocationFails = false;
  unsigned shows = 0;
  uint8_t allocated = 0;
  std::vector<uint32_t> colors;
};

extern FakeNeoPixel fakeNeoPixel;

class Adafruit_NeoPixel {
 public:
  void updateType(neoPixelType type) { fakeNeoPixel.type = type; }
  void updateLength(uint16_t count) {
    fakeNeoPixel.count = count;
    fakeNeoPixel.colors.assign(count, 0);
  }
  uint8_t* getPixels() {
    return fakeNeoPixel.allocationFails ? nullptr : &fakeNeoPixel.allocated;
  }
  void setPin(int16_t pin) { fakeNeoPixel.pin = pin; }
  void begin() { fakeNeoPixel.started = true; }
  void clear() { fakeNeoPixel.colors.assign(fakeNeoPixel.count, 0); }
  void show() { ++fakeNeoPixel.shows; }
  void setPixelColor(uint16_t i, uint8_t r, uint8_t g, uint8_t b) {
    fakeNeoPixel.colors[i] = (static_cast<uint32_t>(r) << 16) |
                             (static_cast<uint32_t>(g) << 8) | b;
  }
};
