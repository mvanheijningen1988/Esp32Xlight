#include "pixel_output.h"

#include <Arduino.h>

#include "logger.h"

PixelOutput::PixelOutput()
    : pixels_(config::pixelCount, config::dataPin, config::pixelType) {}

bool PixelOutput::begin() {
  pixels_.begin();
  if (pixels_.getPixels() == nullptr) {
    logger.log(LogLevel::Error, "Onvoldoende geheugen voor de pixels.");
    return false;
  }
  pixels_.clear();
  pixels_.show();
  return true;
}

uint8_t* PixelOutput::frame() {
  return frame_;
}

size_t PixelOutput::frameSize() const {
  return sizeof(frame_);
}

void PixelOutput::showFrame() {
  for (uint16_t i = 0; i < config::pixelCount; ++i) {
    const size_t offset = static_cast<size_t>(i) * 3;
    pixels_.setPixelColor(i, frame_[offset], frame_[offset + 1], frame_[offset + 2]);
  }
  pixels_.show();
}

void PixelOutput::showOtaProgress(uint16_t completed) {
  for (uint16_t i = 0; i < config::pixelCount; ++i) {
    pixels_.setPixelColor(i, 0, i < completed ? config::otaProgressGreen : 0, 0);
  }
  pixels_.show();
}
