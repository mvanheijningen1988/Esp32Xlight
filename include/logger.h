#pragma once

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

enum class LogLevel : uint8_t { Trace, Debug, Info, Warning, Error };

class LogHistory {
 public:
  static constexpr size_t capacity = 32;
  void append(const char* line);
  size_t size() const { return count_; }
  const char* line(size_t index) const;

 private:
  static constexpr size_t lineSize = 256;
  char lines_[capacity][lineSize]{};
  size_t next_ = 0;
  size_t count_ = 0;
};

extern LogHistory logHistory;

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
  void logCommand();

  Stream& serial_;
  LogLevel level_;
  char command_[96] = {};
  size_t commandLength_ = 0;
  bool commandOverflow_ = false;
  bool (*commandHandler_)(const char*, Stream&) = nullptr;
};

extern Logger logger;
