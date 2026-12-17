#include <Arduino.h>
#include <HWCDC.h>
#include <WiFi.h>
#include <esp_system.h>
#include <string.h>
#include <strings.h>

#include "ddp_receiver.h"
#include "logger.h"
#include "network_settings.h"
#include "ota_service.h"
#include "pixel_output.h"
#include "secrets.h"
#include "settings_commands.h"
#include "web_config.h"

#ifndef OTA_PASSWORD
#define OTA_PASSWORD ""
#endif

namespace {
class SerialConsole : public Stream {
 public:
  int available() override { return Serial.available(); }
  int read() override { return Serial.read(); }
  int peek() override { return Serial.peek(); }
  void flush() override { Serial.flush(); USBSerial.flush(); }
  size_t write(uint8_t value) override { return write(&value, 1); }
  size_t write(const uint8_t* data, size_t size) override {
    const size_t uart = Serial.write(data, size);
    const size_t usb = USBSerial.write(data, size);
    return uart > usb ? uart : usb;
  }

};

SerialConsole serialConsole;
}

Logger logger(serialConsole, config::logLevel);

namespace {
Logger usbLogger(USBSerial, config::logLevel);
PixelOutput pixels;
DdpReceiver ddpReceiver(pixels);
OtaService otaService(pixels);
SettingsStore settingsStore;
NetworkSettingsStore networkStore;
WebConfig webConfig(settingsStore, networkStore);
bool configured = false;
bool connected = false;
bool pixelsReady = false;
bool recoveryActive = false;
unsigned long lastWifiReport = 0;
unsigned long wifiStarted = 0;
unsigned long lastRecoveryAttempt = 0;

static_assert(sizeof(WIFI_SSID) <= sizeof(NetworkSettings::ssid), "Wifi-naam in secrets.h is te lang.");
static_assert(sizeof(WIFI_PASSWORD) <= sizeof(NetworkSettings::wifiPassword), "Wifi-wachtwoord in secrets.h is te lang.");
static_assert(sizeof(OTA_PASSWORD) <= sizeof(NetworkSettings::otaPassword), "OTA-wachtwoord in secrets.h is te lang.");

NetworkSettings networkDefaults() {
  NetworkSettings result{};
  memcpy(result.ssid, WIFI_SSID, sizeof(WIFI_SSID));
  memcpy(result.wifiPassword, WIFI_PASSWORD, sizeof(WIFI_PASSWORD));
  memcpy(result.otaPassword, OTA_PASSWORD, sizeof(OTA_PASSWORD));
  uint8_t randomBytes[8];
  esp_fill_random(randomBytes, sizeof(randomBytes));
  for (size_t i = 0; i < sizeof(randomBytes); ++i) {
    snprintf(result.recoveryPassword + i * 2, 3, "%02x", static_cast<unsigned>(randomBytes[i]));
  }
  return result;
}

void startRecovery() {
  lastRecoveryAttempt = millis();
  if (!WiFi.mode(WIFI_AP_STA)) {
    logger.log(LogLevel::Error, "Wifi-herstelmodus instellen mislukt.");
    return;
  }
  char name[32];
  snprintf(name, sizeof(name), "ESP32Xlight-%06X",
           static_cast<unsigned>(ESP.getEfuseMac() & 0xFFFFFF));
  if (!WiFi.softAP(name, networkStore.current().recoveryPassword)) {
    logger.log(LogLevel::Error, "Wifi-herstelnetwerk starten mislukt; opnieuw proberen.");
    return;
  }
  recoveryActive = true;
  serialConsole.printf("Herstelnetwerk: %s\nHerstelwachtwoord: %s\nConfiguratie: http://%s/\n",
                       name, networkStore.current().recoveryPassword, WiFi.softAPIP().toString().c_str());
}

bool handleCommand(const char* command, Stream& serial) {
  if (strcasecmp(command, "config network-reset") == 0) {
    if (!networkStore.save(networkDefaults())) {
      serial.println("Netwerkinstellingen herstellen mislukt.");
      return true;
    }
    serial.println("Netwerkinstellingen hersteld naar secrets.h; ESP32 herstart.");
    serial.flush();
    ESP.restart();
    return true;
  }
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
  USBSerial.begin(115200);
  logger.setCommandHandler(handleCommand);
  usbLogger.setCommandHandler(handleCommand);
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
  usbLogger.setLevel(settings.logLevel);
  pixelsReady = pixels.begin(settings);
  if (!pixelsReady) {
    logger.log(LogLevel::Error, "Pixeluitvoer niet beschikbaar; configuratie blijft bereikbaar.");
  }
  WiFi.setHostname(settings.wifiHostname);
  if (!WiFi.mode(WIFI_STA)) {
    logger.log(LogLevel::Error, "Wifi initialiseren mislukt.");
    return;
  }
  const NetworkLoad networkLoad = networkStore.begin(networkDefaults());
  if (networkLoad == NetworkLoad::ioError || networkLoad == NetworkLoad::corrupt ||
      networkLoad == NetworkLoad::invalidDefaults) {
    logger.log(LogLevel::Error, "Netwerkinstellingen laden mislukt; controleer EEPROM en secrets.h.");
    return;
  }
  const NetworkSettings& network = networkStore.current();
  configured = true;
  otaService.configure(network.otaPassword);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  wifiStarted = millis();
  lastRecoveryAttempt = wifiStarted - 10000;
  if (network.ssid[0]) {
    WiFi.begin(network.ssid, network.wifiPassword);
    logger.log(LogLevel::Info, "Wifi verbinden...");
  }
  webConfig.begin();
}

void loop() {
  const LogLevel previousLevel = logger.level();
  logger.handleInput();
  if (logger.level() != previousLevel) usbLogger.setLevel(logger.level());
  const LogLevel previousUsbLevel = usbLogger.level();
  usbLogger.handleInput();
  if (usbLogger.level() != previousUsbLevel) logger.setLevel(usbLogger.level());
  if (!configured) {
    delay(100);
    return;
  }

  webConfig.handle();
  if (WiFi.status() != WL_CONNECTED) {
    if (connected) {
      ddpReceiver.onDisconnected();
      connected = false;
      otaService.onDisconnected();
      logger.log(LogLevel::Warning, "Wifi verbroken; opnieuw verbinden...");
      wifiStarted = millis();
    }
    if (!recoveryActive && (!networkStore.current().ssid[0] || millis() - wifiStarted >= 30000) &&
        millis() - lastRecoveryAttempt >= 10000) startRecovery();
    if (millis() - lastWifiReport >= 15000) {
      logger.log(LogLevel::Warning, "Nog geen wifi; controleer netwerk en instellingen.");
      lastWifiReport = millis();
    }
    delay(100);
    return;
  }

  if (!connected) {
    connected = true;
    if (recoveryActive) {
      if (WiFi.softAPdisconnect(true)) {
        recoveryActive = false;
      } else {
        logger.log(LogLevel::Error, "Wifi-herstelnetwerk uitschakelen mislukt.");
      }
    }
    if (pixelsReady) ddpReceiver.onConnected();
    if (logger.enabled(LogLevel::Info)) {
      logger.log(LogLevel::Info, "IP-adres: %s", WiFi.localIP().toString().c_str());
    }
    otaService.onConnected();
  }

  otaService.handle();
  if (pixelsReady) ddpReceiver.handle();
  delay(1);
}
