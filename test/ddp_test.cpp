#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "ddp.h"

int main() {
  uint8_t frame[6] = {};
  uint8_t first[] = {0x40, 0, 0x0B, 1, 0, 0, 0, 0, 0, 4, 1, 2, 3, 4};
  uint8_t last[] = {0x41, 0, 0, 1, 0, 0, 0, 4, 0, 3, 5, 6, 7};
  assert(ddp::applyPacket(first, sizeof(first), frame, sizeof(frame)) == ddp::Result::updated);
  assert(ddp::applyPacket(last, sizeof(last), frame, sizeof(frame)) == ddp::Result::push);
  const uint8_t expected[] = {1, 2, 3, 4, 5, 6};
  assert(memcmp(frame, expected, sizeof(frame)) == 0);

  // Een losse push mag ook zonder data worden verzonden naar alle displays.
  uint8_t push[] = {0x41, 0, 0, 255, 0, 0, 0, 0, 0, 0};
  assert(ddp::applyPacket(push, sizeof(push), frame, sizeof(frame)) == ddp::Result::push);
  uint8_t outside[] = {0x41, 0, 0, 1, 0xFF, 0xFF, 0xFF, 0xFF, 0, 1, 9};
  assert(ddp::applyPacket(outside, sizeof(outside), frame, sizeof(frame)) == ddp::Result::push);

  uint8_t sync[] = {0x41, 0, 0x80, 1, 0, 0, 0, 0, 0, 0};
  assert(ddp::applyPacket(sync, sizeof(sync), frame, sizeof(frame)) == ddp::Result::sync);
  sync[0] = 0x40;
  assert(ddp::applyPacket(sync, sizeof(sync), frame, sizeof(frame)) == ddp::Result::invalid);
  sync[0] = 0x41;
  sync[3] = 255;
  assert(ddp::applyPacket(sync, sizeof(sync), frame, sizeof(frame)) == ddp::Result::invalid);
  sync[3] = 1;
  sync[7] = 1;
  assert(ddp::applyPacket(sync, sizeof(sync), frame, sizeof(frame)) == ddp::Result::invalid);
  sync[7] = 0;
  sync[9] = 1;
  assert(ddp::applyPacket(sync, sizeof(sync), frame, sizeof(frame)) == ddp::Result::invalid);
  sync[9] = 0;
  assert(ddp::applyPacket(sync, sizeof(sync) - 1, frame, sizeof(frame)) == ddp::Result::invalid);
  const uint8_t syncWithPayload[] = {0x41, 0, 0x80, 1, 0, 0, 0, 0, 0, 1, 9};
  assert(ddp::applyPacket(syncWithPayload, sizeof(syncWithPayload), frame, sizeof(frame)) == ddp::Result::invalid);
  assert(memcmp(frame, expected, sizeof(frame)) == 0);

  // Ongeldige pakketten mogen de bestaande framebuffer niet veranderen.
  first[9] = 5;
  assert(ddp::applyPacket(first, sizeof(first), frame, sizeof(frame)) == ddp::Result::invalid);
  first[9] = 4;
  first[0] = 0x51;  // Timecode wordt niet ondersteund.
  assert(ddp::applyPacket(first, sizeof(first), frame, sizeof(frame)) == ddp::Result::invalid);
  first[0] = 0x41;
  first[2] = 0x1B;  // RGBW wordt niet ondersteund.
  assert(ddp::applyPacket(first, sizeof(first), frame, sizeof(frame)) == ddp::Result::invalid);
  first[2] = 0;
  first[3] = 250;  // Configuratie is geen pixeldata.
  assert(ddp::applyPacket(first, sizeof(first), frame, sizeof(frame)) == ddp::Result::invalid);
  assert(ddp::applyPacket(first, 9, frame, sizeof(frame)) == ddp::Result::invalid);
  assert(memcmp(frame, expected, sizeof(frame)) == 0);

  uint8_t query[] = {0x42, 0, 0, ddp::statusId, 0, 0, 0, 0, 0, 0};
  uint8_t reply[256] = {};
  const ddp::Result status = ddp::applyPacket(query, sizeof(query), frame, sizeof(frame));
  assert(status == ddp::Result::statusQuery);
  const size_t statusSize = ddp::makeDiscoveryReply(status, 1, reply, sizeof(reply));
  const char statusJson[] = "{\"status\":{\"man\":\"Esp32Xlight\",\"mod\":\"ESP32-S3\",\"ver\":\"1\"}}";
  const uint8_t statusHeader[] = {0x45, 0, 0, ddp::statusId, 0, 0, 0, 0, 0, sizeof(statusJson) - 1};
  assert(statusSize == ddp::headerSize + sizeof(statusJson) - 1);
  assert(memcmp(reply, statusHeader, sizeof(statusHeader)) == 0);
  assert(memcmp(reply + ddp::headerSize, statusJson, sizeof(statusJson) - 1) == 0);

  query[3] = ddp::configId;
  const ddp::Result config = ddp::applyPacket(query, sizeof(query), frame, sizeof(frame));
  assert(config == ddp::Result::configQuery);
  const size_t configSize = ddp::makeDiscoveryReply(config, 21845, reply, sizeof(reply));
  const char configJson[] = "{\"config\":{\"ports\":[{\"port\":1,\"ts\":\"0\",\"l\":\"21845\",\"ss\":\"0\"}]}}";
  const uint8_t configHeader[] = {0x45, 0, 0, ddp::configId, 0, 0, 0, 0, 0, sizeof(configJson) - 1};
  assert(configSize == ddp::headerSize + sizeof(configJson) - 1);
  assert(memcmp(reply, configHeader, sizeof(configHeader)) == 0);
  assert(memcmp(reply + ddp::headerSize, configJson, sizeof(configJson) - 1) == 0);
  const size_t onePixelSize = ddp::makeDiscoveryReply(config, 1, reply, sizeof(reply));
  const char onePixelJson[] = "{\"config\":{\"ports\":[{\"port\":1,\"ts\":\"0\",\"l\":\"1\",\"ss\":\"0\"}]}}";
  assert(onePixelSize == ddp::headerSize + sizeof(onePixelJson) - 1);
  assert(memcmp(reply + ddp::headerSize, onePixelJson, sizeof(onePixelJson) - 1) == 0);
  assert(ddp::makeDiscoveryReply(config, 1, reply, ddp::headerSize) == 0);
  assert(ddp::makeDiscoveryReply(config, 1, reply, ddp::headerSize + 2) == 0);
  assert(ddp::makeDiscoveryReply(ddp::Result::push, 1, reply, sizeof(reply)) == 0);

  query[7] = 1;
  assert(ddp::applyPacket(query, sizeof(query), frame, sizeof(frame)) == ddp::Result::invalid);
  query[7] = 0;
  query[9] = 1;
  assert(ddp::applyPacket(query, sizeof(query), frame, sizeof(frame)) == ddp::Result::invalid);
  query[9] = 0;
  assert(ddp::applyPacket(query, sizeof(query) - 1, frame, sizeof(frame)) == ddp::Result::invalid);
  query[0] = 0x46;
  assert(ddp::applyPacket(query, sizeof(query), frame, sizeof(frame)) == ddp::Result::invalid);
  query[0] = 0x42;
  query[3] = 1;
  assert(ddp::applyPacket(query, sizeof(query), frame, sizeof(frame)) == ddp::Result::invalid);
  assert(memcmp(frame, expected, sizeof(frame)) == 0);
}
