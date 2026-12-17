#pragma once

#include <stdint.h>

namespace ota {
inline uint16_t completedPixels(uint32_t progress, uint32_t total, uint16_t count) {
  if (total == 0) {
    return 0;
  }
  if (progress >= total) {
    return count;
  }
  return static_cast<uint16_t>((static_cast<uint64_t>(progress) * count) / total);
}
}
