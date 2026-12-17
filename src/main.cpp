#include <Arduino.h>
#include <WiFi.h>

#include "ddp_receiver.h"
#include "logger.h"
#include "ota_service.h"
#include "pixel_output.h"
#include "secrets.h"
#include "settings_commands.h"

#ifndef OTA_PASSWORD
#define OTA_PASSWORD ""
#endif

Logger logger(Serial, config::logLevel);

namespace {
PixelOutput pixels;
DdpReceiver ddpReceiver(pixels);
OtaService otaService(pixels);
SettingsStore settingsStore;
bool configured = false;
bool connected = false;
unsigned long lastWifiReport = 0;

bool handleCommand(const char* command, Stream& serial) {
  const SettingsCommandResult result = handleSettingsCommand(command, serial, settingsStore);
  if (result == SettingsCommandResult::restart) {
    serial.flush();
    ESP.restart();
  }
  return result != SettingsCommandResult::ignored;
}
}

void setup() {
  Serial.begin(115200);
  logger.setCommandHandler(handleCommand);
  const SettingsLoad load = settingsStore.begin();
  if (load == SettingsLoad::ioError) {
    logger.log(LogLevel::Error, "EEPROM openen of initialiseren mislukt; herstart na controle.");
    return;
  }
  if (load == SettingsLoad::corrupt) {
    logger.log(LogLevel::Error, "Ongeldige EEPROM-configuratie; gebruik config reset.");
    return;
  }
  if (load == SettingsLoad::invalidDefaults) {
    logger.log(LogLevel::Error, "Ongeldige standaardconfiguratie in include/config.h.");
    return;
  }
  const Settings& settings = settingsStore.current();
  logger.setLevel(settings.logLevel);
  if (!pixels.begin(settings)) {
    return;
  }
  if (WIFI_SSID[0] == '\0') {
    logger.log(LogLevel::Error, "Maak include/secrets.h met de wifi-gegevens.");
    return;
  }
  configured = true;
  otaService.configure(OTA_PASSWORD);
  WiFi.setHostname(settings.wifiHostname);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  logger.log(LogLevel::Info, "Wifi verbinden...");
}

void loop() {
  logger.handleInput();
  if (!configured) {
    delay(100);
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
