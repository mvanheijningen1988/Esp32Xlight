#include <assert.h>
#include <stdint.h>

#include "ota_progress.h"

int main() {
  assert(ota::completedPixels(0, 100, 50) == 0);
  assert(ota::completedPixels(1, 100, 50) == 0);
  assert(ota::completedPixels(50, 100, 50) == 25);
  assert(ota::completedPixels(99, 100, 1) == 0);
  assert(ota::completedPixels(100, 100, 50) == 50);
  assert(ota::completedPixels(101, 100, 50) == 50);
  assert(ota::completedPixels(1, 0, 50) == 0);
  assert(ota::completedPixels(UINT32_MAX - 1, UINT32_MAX, 21845) == 21844);
}
