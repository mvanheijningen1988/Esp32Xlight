#pragma once

#include <Adafruit_NeoPixel.h>
#include <stdint.h>

namespace config {
// Pas dit aantal aan het aantal afzonderlijk bestuurbare pixels aan.
constexpr uint16_t pixelCount = 50;
constexpr uint8_t dataPin = 4;

// WS2811-pixels verschillen in fysieke kleurvolgorde; probeer NEO_RGB
// als rood en groen verwisseld zijn. DDP-data blijft altijd RGB.
constexpr neoPixelType pixelType = NEO_GRB + NEO_KHZ800;
}

static_assert(config::pixelCount > 0 && config::pixelCount <= 21845,
              "Kies 1 t/m 21845 RGB-pixels.");
