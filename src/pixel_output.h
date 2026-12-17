#pragma once

#include <Adafruit_NeoPixel.h>
#include <stddef.h>
#include <stdint.h>

#include "config.h"
#include "settings.h"

class PixelOutput {
 public:
  PixelOutput() = default;
  ~PixelOutput();
  PixelOutput(const PixelOutput&) = delete;
  PixelOutput& operator=(const PixelOutput&) = delete;

  bool begin(const Settings& settings);
  uint8_t* frame();
  size_t frameSize() const;
  uint16_t pixelCount() const { return pixelCount_; }
  void showFrame();
  void showOtaProgress(uint16_t completed);

 private:
  Adafruit_NeoPixel pixels_;
  uint8_t* frame_ = nullptr;
  uint16_t pixelCount_ = 0;
  uint8_t otaProgressGreen_ = 0;
};
