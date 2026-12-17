#pragma once

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

enum class LogLevel : uint8_t { Trace, Debug, Info, Warning, Error };

class Logger {
 public:
  Logger(Stream& serial, LogLevel defaultLevel);

  bool enabled(LogLevel level) const;
  void log(LogLevel level, const char* format, ...)
      __attribute__((format(printf, 3, 4)));
  void handleInput();

 private:
  void handleCommand();

  Stream& serial_;
  LogLevel level_;
  char command_[32] = {};
  size_t commandLength_ = 0;
  bool commandOverflow_ = false;
};

extern Logger logger;
