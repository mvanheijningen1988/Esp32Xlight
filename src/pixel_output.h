#pragma once

#include <Adafruit_NeoPixel.h>
#include <stddef.h>
#include <stdint.h>

#include "config.h"

class PixelOutput {
 public:
  PixelOutput();

  bool begin();
  uint8_t* frame();
  size_t frameSize() const;
  void showFrame();
  void showOtaProgress(uint16_t completed);

 private:
  Adafruit_NeoPixel pixels_;
  uint8_t frame_[static_cast<size_t>(config::pixelCount) * 3] = {};
};
