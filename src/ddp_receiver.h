#pragma once

#include <WiFiUdp.h>

#include "ddp.h"
#include "pixel_output.h"

// Verbindt de netwerklaag met de DDP-decoder en de pixeluitvoer.
// Het UDP-pakket wordt tijdelijk in packet_ gelezen; de RGB-data komt via
// ddp::applyPacket in de framebuffer van output_. Een push of xLights-sync
// bepaalt vervolgens wanneer die buffer naar de uitgangen wordt gestuurd.
class DdpReceiver {
 public:
  explicit DdpReceiver(PixelOutput& output);

  // De aanroeper meldt wifi-verbindingen en roept handle() aan in de loop.
  void onConnected();
  void onDisconnected();
  void handle();

 private:
  void receivePacket();

  PixelOutput& output_;  // Eigenaar van de framebuffer en de led-uitvoer.
  WiFiUDP udp_;
  // Ruimte voor één DDP-header en maximaal één pakket aan pixeldata.
  uint8_t packet_[ddp::maxPacketSize];
  bool listening_ = false;
  // Er is sinds de vorige push/sync een write zonder push geaccepteerd.
  bool pendingFrame_ = false;
  // Afgewezen pakketten worden verzameld en periodiek in één melding gelogd.
  uint32_t rejectedPackets_ = 0;
  unsigned long lastReport_ = 0;
  unsigned long lastAttempt_ = 0;
};
