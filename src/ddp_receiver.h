#pragma once

#include <WiFiUdp.h>

#include "ddp.h"
#include "pixel_output.h"

class DdpReceiver {
 public:
  explicit DdpReceiver(PixelOutput& output);

  void onConnected();
  void onDisconnected();
  void handle();

 private:
  void receivePacket();

  PixelOutput& output_;
  WiFiUDP udp_;
  uint8_t packet_[ddp::maxPacketSize];
  bool listening_ = false;
  bool pendingFrame_ = false;
  uint32_t rejectedPackets_ = 0;
  unsigned long lastReport_ = 0;
  unsigned long lastAttempt_ = 0;
};
