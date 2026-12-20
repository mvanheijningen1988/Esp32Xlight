#include "ddp_receiver.h"

#include <Arduino.h>

#include "logger.h"

namespace {
const char* resultName(ddp::Result result) {
  switch (result) {
    case ddp::Result::invalid: return "ongeldig";
    case ddp::Result::updated: return "write";
    case ddp::Result::push: return "push";
    case ddp::Result::sync: return "sync";
    case ddp::Result::configQuery: return "config-query";
    case ddp::Result::statusQuery: return "status-query";
  }
  return "onbekend";
}
}

DdpReceiver::DdpReceiver(PixelOutput& output) : output_(output) {}

void DdpReceiver::onConnected() {
  // Laat de eerstvolgende handle()-aanroep direct proberen poort 4048 te openen.
  lastAttempt_ = millis() - 5000;
}

void DdpReceiver::onDisconnected() {
  // Sluit de UDP-socket en vergeet een wachtende sync. De bestaande
  // framebuffer en laatst getoonde kleuren worden hierbij niet gewist.
  udp_.stop();
  listening_ = false;
  pendingFrame_ = false;
}

void DdpReceiver::handle() {
  // Open de DDP-poort na wifi-verbinding en probeer bij een fout elke 5 s
  // opnieuw. De verstreken tijd wordt ook bij millis()-overloop bepaald.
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
  // Beperk logverkeer bij een stroom ongeldige of niet-ondersteunde pakketten.
  if (rejectedPackets_ && millis() - lastReport_ >= 5000) {
    logger.log(LogLevel::Warning, "Ongeldige of niet-ondersteunde DDP-pakketten: %lu",
               static_cast<unsigned long>(rejectedPackets_));
    rejectedPackets_ = 0;
    lastReport_ = millis();
  }
}

void DdpReceiver::receivePacket() {
  // parsePacket geeft de grootte van het volgende UDP-datagram, inclusief
  // DDP-header. Eén pakket per loop houdt OTA ook bij veel verkeer bereikbaar.
  const int packetSize = udp_.parsePacket();
  if (packetSize <= 0) {
    return;
  }
  // De maximale grootte is 10 headerbytes + 1440 databytes. Gooi een te
  // groot datagram weg in plaats van buiten packet_ te schrijven.
  if (static_cast<size_t>(packetSize) > sizeof(packet_)) {
    logger.log(LogLevel::Debug, "DDP afgewezen: pakket te groot (%d bytes).", packetSize);
    ++rejectedPackets_;
    udp_.flush();
    return;
  }

  // Lees het hele datagram; een onvolledige read kan niet veilig worden
  // gedecodeerd, ook niet als de DDP-header een andere lengte vermeldt.
  const int received = udp_.read(packet_, packetSize);
  if (received != packetSize) {
    logger.log(LogLevel::Debug, "DDP afgewezen: onvolledig ontvangen (%d/%d bytes).", received, packetSize);
    ++rejectedPackets_;
    return;
  }

  // De decoder controleert de DDP-header en kopieert pixeldata vanaf byte 10
  // naar output_.frame(), op de offset uit bytes 4-7. De RGB-framebuffer is
  // gedeeld door alle actieve uitgangen en blijft tussen pakketten bestaan.
  const ddp::Result result =
      ddp::applyPacket(packet_, received, output_.frame(), output_.frameSize());
  if (logger.enabled(LogLevel::Debug)) {
    if (received >= static_cast<int>(ddp::headerSize)) {
      const uint32_t offset = (static_cast<uint32_t>(packet_[4]) << 24) |
                              (static_cast<uint32_t>(packet_[5]) << 16) |
                              (static_cast<uint32_t>(packet_[6]) << 8) | packet_[7];
      const unsigned length = (static_cast<unsigned>(packet_[8]) << 8) | packet_[9];
      logger.log(LogLevel::Debug, "DDP %s: %d bytes, flags=0x%02X, type=0x%02X, ID=%u, offset=%lu, lengte=%u.",
                 resultName(result), received, static_cast<unsigned>(packet_[0]),
                 static_cast<unsigned>(packet_[2]), static_cast<unsigned>(packet_[3]),
                 static_cast<unsigned long>(offset), length);
    } else {
      logger.log(LogLevel::Debug, "DDP ongeldig: header te kort (%d bytes).", received);
    }
  }
  if (result == ddp::Result::updated) {
    // Write zonder push: bewaar de data en wacht op een volgende push/sync.
    // Dit bevestigt niet dat alle delen van een frame zijn aangekomen.
    pendingFrame_ = true;
  } else if (result == ddp::Result::push) {
    // Gewone DDP-push, met of zonder data: toon de huidige buffer meteen.
    // PixelOutput vertaalt de RGB-volgorde naar de ingestelde ledvolgorde
    // en verdeelt de buffer over de geconfigureerde fysieke uitgangen.
    output_.showFrame();
    pendingFrame_ = false;
  } else if (result == ddp::Result::sync) {
    // Het aparte xLights-syncpakket bevat geen pixels. Toon alleen wanneer
    // er sinds de vorige weergave een write zonder push is ontvangen.
    if (pendingFrame_) {
      output_.showFrame();
      pendingFrame_ = false;
    }
  } else if (result == ddp::Result::statusQuery || result == ddp::Result::configQuery) {
    // Discovery vraagt status (ID 251) of configuratie (ID 250). Hergebruik
    // packet_ voor een DDP-reply met JSON en stuur die naar het IP-adres en
    // de bronpoort van de vrager. pixelCount() is het totaal over uitgangen.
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
    // Een afgewezen header of lengte wijzigt de framebuffer niet.
    ++rejectedPackets_;
  }
}
