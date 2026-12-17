#pragma once

#include "pixel_output.h"

class OtaService {
 public:
  explicit OtaService(PixelOutput& output);

  void configure(const char* password);
  void onConnected();
  void onDisconnected();
  void handle();

 private:
  PixelOutput& output_;
  bool enabled_ = false;
  bool updating_ = false;
  uint16_t lastProgressPixels_ = 0;
  unsigned long lastAttempt_ = 0;
  unsigned long lastProgressUpdate_ = 0;
};
