#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Deze protocoldecoder kent geen netwerk- of ledhardware. Andere protocollen
// kunnen later dezelfde RGB-buffer vullen en bij een volledig frame tonen.
namespace ddp {
constexpr size_t headerSize = 10;
constexpr size_t maxDataSize = 1440;
constexpr size_t maxPacketSize = headerSize + maxDataSize;
constexpr uint16_t port = 4048;
constexpr uint8_t configId = 250;
constexpr uint8_t statusId = 251;
constexpr uint8_t xlightsSyncType = 0x80;

enum class Result { invalid, updated, push, sync, configQuery, statusQuery };

inline Result applyPacket(const uint8_t* packet, size_t packetSize,
                          uint8_t* frame, size_t frameSize) {
  if (packetSize < headerSize || packetSize > maxPacketSize) {
    return Result::invalid;
  }

  const uint8_t flags = packet[0];
  if ((flags & 0xFE) == 0x42) {
    if (packetSize != headerSize || packet[2] != 0 ||
        packet[4] != 0 || packet[5] != 0 || packet[6] != 0 || packet[7] != 0 ||
        packet[8] != 0 || packet[9] != 0) {
      return Result::invalid;
    }
    if (packet[3] == configId) return Result::configQuery;
    if (packet[3] == statusId) return Result::statusQuery;
    return Result::invalid;
  }
  // xLights gebruikt een lege DDP-push met eigen datatype als synchronisatie.
  if (packet[2] == xlightsSyncType) {
    if (flags != 0x41 || packet[3] != 1 || packetSize != headerSize ||
        packet[4] != 0 || packet[5] != 0 || packet[6] != 0 || packet[7] != 0 ||
        packet[8] != 0 || packet[9] != 0) return Result::invalid;
    return Result::sync;
  }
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

inline size_t makeDiscoveryReply(Result query, uint16_t pixelCount,
                                 uint8_t* output, size_t capacity) {
  if (capacity <= headerSize ||
      (query != Result::statusQuery && query != Result::configQuery)) {
    return 0;
  }

  char* payload = reinterpret_cast<char*>(output + headerSize);
  const size_t payloadCapacity = capacity - headerSize;
  int length;
  if (query == Result::statusQuery) {
    length = snprintf(payload, payloadCapacity,
                      "{\"status\":{\"man\":\"Esp32Xlight\",\"mod\":\"ESP32-S3\",\"ver\":\"1\"}}");
  } else {
    // xLights leest ts en l als strings; ts=0 betekent één streng.
    length = snprintf(payload, payloadCapacity,
                      "{\"config\":{\"ports\":[{\"port\":1,\"ts\":\"0\",\"l\":\"%u\",\"ss\":\"0\"}]}}",
                      static_cast<unsigned>(pixelCount));
  }
  if (length < 0 || static_cast<size_t>(length) >= payloadCapacity) {
    return 0;
  }

  memset(output, 0, headerSize);
  output[0] = 0x45;  // Version 1, reply, push.
  output[3] = query == Result::statusQuery ? statusId : configId;
  output[8] = static_cast<uint8_t>(length >> 8);
  output[9] = static_cast<uint8_t>(length);
  return headerSize + static_cast<size_t>(length);
}
}
