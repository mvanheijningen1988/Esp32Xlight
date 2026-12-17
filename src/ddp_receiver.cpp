#include "ddp_receiver.h"

#include <Arduino.h>

#include "logger.h"

DdpReceiver::DdpReceiver(PixelOutput& output) : output_(output) {}

void DdpReceiver::onConnected() {
  lastAttempt_ = millis() - 5000;
}

void DdpReceiver::onDisconnected() {
  udp_.stop();
  listening_ = false;
  pendingFrame_ = false;
}

void DdpReceiver::handle() {
  if (!listening_ && millis() - lastAttempt_ >= 5000) {
    lastAttempt_ = millis();
    if (udp_.begin(ddp::port)) {
      listening_ = true;
      logger.log(LogLevel::Info, "DDP luistert op UDP-poort 4048.");
    } else {
      logger.log(LogLevel::Error, "DDP-poort openen mislukt; over 5 seconden opnieuw.");
    }
  }

  if (listening_) {
    receivePacket();
  }
  if (rejectedPackets_ && millis() - lastReport_ >= 5000) {
    logger.log(LogLevel::Warning, "Ongeldige of niet-ondersteunde DDP-pakketten: %lu",
               static_cast<unsigned long>(rejectedPackets_));
    rejectedPackets_ = 0;
    lastReport_ = millis();
  }
}

void DdpReceiver::receivePacket() {
  // Eén pakket per loop houdt OTA ook bij veel DDP-verkeer bereikbaar.
  const int packetSize = udp_.parsePacket();
  if (packetSize <= 0) {
    return;
  }
  logger.log(LogLevel::Trace, "DDP-pakket ontvangen: %d bytes.", packetSize);
  if (static_cast<size_t>(packetSize) > sizeof(packet_)) {
    ++rejectedPackets_;
    udp_.flush();
    return;
  }

  const int received = udp_.read(packet_, packetSize);
  if (received != packetSize) {
    ++rejectedPackets_;
    return;
  }

  const ddp::Result result =
      ddp::applyPacket(packet_, received, output_.frame(), output_.frameSize());
  if (result == ddp::Result::updated) {
    pendingFrame_ = true;
  } else if (result == ddp::Result::push) {
    output_.showFrame();
    pendingFrame_ = false;
  } else if (result == ddp::Result::sync) {
    if (pendingFrame_) {
      output_.showFrame();
      pendingFrame_ = false;
    }
  } else if (result == ddp::Result::statusQuery || result == ddp::Result::configQuery) {
    const size_t replySize = ddp::makeDiscoveryReply(result, output_.pixelCount(),
                                                     packet_, sizeof(packet_));
    if (replySize == 0 || !udp_.beginPacket(udp_.remoteIP(), udp_.remotePort())) {
      logger.log(LogLevel::Error, "DDP-discoveryantwoord voorbereiden mislukt.");
      return;
    }
    if (udp_.write(packet_, replySize) != replySize || !udp_.endPacket()) {
      logger.log(LogLevel::Error, "DDP-discoveryantwoord verzenden mislukt.");
    }
  } else if (result == ddp::Result::invalid) {
    ++rejectedPackets_;
  }
}
