#pragma once

#include <EEPROM.h>

struct NetworkSettings {
  char ssid[33];
  char wifiPassword[64];
  char otaPassword[65];
  char recoveryPassword[65];
};

bool validNetworkSettings(const NetworkSettings& settings, bool requireSsid);

enum class NetworkLoad { loaded, initialized, corrupt, ioError, invalidDefaults };

class NetworkSettingsStore {
 public:
  NetworkLoad begin(const NetworkSettings& defaults);
  bool save(const NetworkSettings& settings);
  const NetworkSettings& current() const { return current_; }
  bool ready() const { return ready_; }

 private:
  EEPROMClass eeprom_{"xlightnet"};
  NetworkSettings current_{};
  bool opened_ = false;
  bool ready_ = false;
};
