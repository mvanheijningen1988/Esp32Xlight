#pragma once

#include <Adafruit_NeoPixel.h>
#include <stdint.h>

#include "logger.h"

namespace config {
// Unieke apparaatnaam voor de router (1-31 letters, cijfers of koppeltekens).
constexpr char wifiHostname[] = "esp32-xlight";

// Pas dit aantal aan het aantal afzonderlijk bestuurbare pixels aan.
constexpr uint16_t pixelCount = 400;
constexpr uint8_t dataPin = 4;

// WS2811-pixels verschillen in fysieke kleurvolgorde; probeer NEO_RGB
// als rood en groen verwisseld zijn. DDP-data blijft altijd RGB.
constexpr neoPixelType pixelType = NEO_GRB + NEO_KHZ800;

// Groene OTA-voortgangsbalk, met lage helderheid (0-255).
constexpr uint8_t otaProgressGreen = 24;

// Minimale ernst bij opstarten: Trace, Debug, Info, Warning of Error.
constexpr LogLevel logLevel = LogLevel::Warning;
}

static_assert(sizeof(config::wifiHostname) > 1 && sizeof(config::wifiHostname) <= 32,
              "Kies een wifi-hostname van 1 t/m 31 tekens.");
static_assert(config::pixelCount > 0 && config::pixelCount <= 21845,
              "Kies 1 t/m 21845 RGB-pixels.");
