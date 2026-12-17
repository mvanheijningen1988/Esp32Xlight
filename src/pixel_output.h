#pragma once

#include <driver/rmt.h>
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
  bool transmit();
  void stop();
  struct Output {
    uint16_t count = 0;
    size_t offset = 0;
    rmt_channel_t channel = RMT_CHANNEL_0;
  };
  Output outputs_[maxOutputs];
  size_t outputCount_ = 0;
  size_t installedCount_ = 0;
  uint8_t* frame_ = nullptr;
  uint8_t* wire_ = nullptr;
  uint16_t pixelCount_ = 0;
  uint8_t otaProgressGreen_ = 0;
  neoPixelType pixelType_ = 0;
  bool ready_ = false;
};
