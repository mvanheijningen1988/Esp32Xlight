#include <Arduino.h>
#include <WiFi.h>

#include "ddp_receiver.h"
#include "logger.h"
#include "ota_service.h"
#include "pixel_output.h"
#include "secrets.h"

#ifndef OTA_PASSWORD
#define OTA_PASSWORD ""
#endif

Logger logger(Serial, config::logLevel);

namespace {
PixelOutput pixels;
DdpReceiver ddpReceiver(pixels);
OtaService otaService(pixels);
bool configured = false;
bool connected = false;
unsigned long lastWifiReport = 0;

bool validHostname(const char* hostname) {
  for (size_t i = 0; hostname[i] != '\0'; ++i) {
    const char c = hostname[i];
    const bool alphanumeric = (c >= 'a' && c <= 'z') ||
                              (c >= 'A' && c <= 'Z') ||
                              (c >= '0' && c <= '9');
    if (!alphanumeric && (c != '-' || i == 0 || hostname[i + 1] == '\0')) {
      return false;
    }
  }
  return true;
}
}

void setup() {
  Serial.begin(115200);
  if (!pixels.begin()) {
    return;
  }
  if (WIFI_SSID[0] == '\0') {
    logger.log(LogLevel::Error, "Maak include/secrets.h met de wifi-gegevens.");
    return;
  }
  if (!validHostname(config::wifiHostname)) {
    logger.log(LogLevel::Error, "Ongeldige wifi-hostname in include/config.h.");
    return;
  }

  configured = true;
  otaService.configure(OTA_PASSWORD);
  WiFi.setHostname(config::wifiHostname);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  logger.log(LogLevel::Info, "Wifi verbinden...");
}

void loop() {
  logger.handleInput();
  if (!configured) {
    delay(1000);
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    if (connected) {
      ddpReceiver.onDisconnected();
      connected = false;
      otaService.onDisconnected();
      logger.log(LogLevel::Warning, "Wifi verbroken; opnieuw verbinden...");
    }
    if (millis() - lastWifiReport >= 15000) {
      logger.log(LogLevel::Warning, "Nog geen wifi; controleer netwerk en instellingen.");
      lastWifiReport = millis();
    }
    delay(100);
    return;
  }

  if (!connected) {
    connected = true;
    ddpReceiver.onConnected();
    if (logger.enabled(LogLevel::Info)) {
      logger.log(LogLevel::Info, "IP-adres: %s", WiFi.localIP().toString().c_str());
    }
    otaService.onConnected();
  }

  otaService.handle();
  ddpReceiver.handle();
  delay(1);
}
