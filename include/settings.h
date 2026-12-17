#pragma once

#include <EEPROM.h>
#include "config.h"

constexpr size_t maxOutputs = 4;

struct OutputSettings {
  uint16_t pixelCount;
  uint8_t dataPin;
};

struct Settings {
  char wifiHostname[32];
  OutputSettings outputs[maxOutputs];
  neoPixelType pixelType;
  uint8_t otaProgressGreen;
  LogLevel logLevel;
};

Settings defaultSettings();
bool validSettings(const Settings& settings);
bool setSetting(Settings& settings, const char* name, const char* value);
struct SettingUpdate {
  const char* name;
  const char* value;
};
bool setSettings(Settings& settings, const SettingUpdate* updates, size_t count);
const char* pixelTypeName(neoPixelType type);
const char* settingLogLevelName(LogLevel level);

enum class SettingsLoad { loaded, initialized, corrupt, invalidDefaults, ioError };

class SettingsStore {
 public:
  SettingsLoad begin();
  bool save(const Settings& settings);
  const Settings& current() const { return current_; }
  bool ready() const { return ready_; }

 private:
  EEPROMClass eeprom_{"xlightcfg2"};
  EEPROMClass legacy_{"xlightcfg"};
  Settings current_{};
  bool opened_ = false;
  bool ready_ = false;
};
