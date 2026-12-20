#pragma once

#include <WebServer.h>

#include "network_settings.h"
#include "settings.h"

class WebConfig {
 public:
  WebConfig(SettingsStore& settings, NetworkSettingsStore& network);
  void begin();
  void handle();

 private:
  void show();
  void showLogs();
  void showLogScript();
  void saveSettings();
  void saveNetwork();
  void resetSettings();
  bool checkRequest();
  void saved();

  WebServer server_{80};
  SettingsStore& settings_;
  NetworkSettingsStore& network_;
  String token_;
  bool restartPending_ = false;
  unsigned long restartAt_ = 0;
};
