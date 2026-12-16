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
}
