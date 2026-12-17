#pragma once

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

enum class LogLevel : uint8_t { Trace, Debug, Info, Warning, Error };

class Logger {
 public:
  Logger(Stream& serial, LogLevel defaultLevel);

  bool enabled(LogLevel level) const;
  LogLevel level() const { return level_; }
  void setLevel(LogLevel level) { level_ = level; }
  void setCommandHandler(bool (*handler)(const char*, Stream&)) { commandHandler_ = handler; }
  void log(LogLevel level, const char* format, ...)
      __attribute__((format(printf, 3, 4)));
  void handleInput();

 private:
  void handleCommand();

  Stream& serial_;
  LogLevel level_;
  char command_[96] = {};
  size_t commandLength_ = 0;
  bool commandOverflow_ = false;
  bool (*commandHandler_)(const char*, Stream&) = nullptr;
};

extern Logger logger;
