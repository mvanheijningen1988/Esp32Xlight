#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Deze protocoldecoder kent geen netwerk- of ledhardware. Andere protocollen
// kunnen later dezelfde RGB-buffer vullen en bij een volledig frame tonen.
namespace ddp {
constexpr size_t headerSize = 10;
constexpr size_t maxDataSize = 1440;
constexpr size_t maxPacketSize = headerSize + maxDataSize;
constexpr uint16_t port = 4048;

enum class Result { invalid, updated, push };

inline Result applyPacket(const uint8_t* packet, size_t packetSize,
                          uint8_t* frame, size_t frameSize) {
  if (packetSize < headerSize || packetSize > maxPacketSize) {
    return Result::invalid;
  }

  const uint8_t flags = packet[0];
  // Versie 1, uitsluitend gewone writes; timecode en beheer worden niet ondersteund.
  if ((flags & 0xFE) != 0x40 ||
      (packet[2] != 0 && packet[2] != 0x0B) ||
      (packet[3] != 1 && packet[3] != 255)) {
    return Result::invalid;
  }

  const uint32_t offset = (static_cast<uint32_t>(packet[4]) << 24) |
                          (static_cast<uint32_t>(packet[5]) << 16) |
                          (static_cast<uint32_t>(packet[6]) << 8) | packet[7];
  const size_t length = (static_cast<size_t>(packet[8]) << 8) | packet[9];
  if (length != packetSize - headerSize) {
    return Result::invalid;
  }

  // Offsets zijn bytes, niet pixels; ook een pakketgrens midden in RGB mag.
  if (offset < frameSize) {
    const size_t available = frameSize - offset;
    const size_t copyLength = length < available ? length : available;
    memcpy(frame + offset, packet + headerSize, copyLength);
  }
  return (flags & 0x01) ? Result::push : Result::updated;
}
}
