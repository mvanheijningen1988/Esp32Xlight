#include "pixel_output.h"

#include <Arduino.h>
#include <new>

#include "logger.h"

PixelOutput::~PixelOutput() {
  delete[] frame_;
}

bool PixelOutput::begin(const Settings& settings) {
  pixelCount_ = settings.pixelCount;
  otaProgressGreen_ = settings.otaProgressGreen;
  frame_ = new (std::nothrow) uint8_t[static_cast<size_t>(pixelCount_) * 3]();
  pixels_.updateType(settings.pixelType);
  pixels_.updateLength(pixelCount_);
  if (pixels_.getPixels() == nullptr) {
    logger.log(LogLevel::Error, "Onvoldoende geheugen voor de pixels.");
    return false;
  }
  if (frame_ == nullptr) {
    logger.log(LogLevel::Error, "Onvoldoende geheugen voor de DDP-buffer.");
    return false;
  }
  pixels_.setPin(settings.dataPin);
  pixels_.begin();
  pixels_.clear();
  pixels_.show();
  return true;
}

uint8_t* PixelOutput::frame() {
  return frame_;
}

size_t PixelOutput::frameSize() const {
  return static_cast<size_t>(pixelCount_) * 3;
}

void PixelOutput::showFrame() {
  for (uint16_t i = 0; i < pixelCount_; ++i) {
    const size_t offset = static_cast<size_t>(i) * 3;
    pixels_.setPixelColor(i, frame_[offset], frame_[offset + 1], frame_[offset + 2]);
  }
  pixels_.show();
}

void PixelOutput::showOtaProgress(uint16_t completed) {
  for (uint16_t i = 0; i < pixelCount_; ++i) {
    pixels_.setPixelColor(i, 0, i < completed ? otaProgressGreen_ : 0, 0);
  }
  pixels_.show();
}
