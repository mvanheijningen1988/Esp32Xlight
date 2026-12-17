#include "logger.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

namespace {
const char* levelName(LogLevel level) {
  switch (level) {
    case LogLevel::Trace: return "TRACE";
    case LogLevel::Debug: return "DEBUG";
    case LogLevel::Info: return "INFO";
    case LogLevel::Warning: return "WARNING";
    case LogLevel::Error: return "ERROR";
  }
  return "UNKNOWN";
}
}

Logger::Logger(Stream& serial, LogLevel defaultLevel)
    : serial_(serial), level_(defaultLevel) {}

bool Logger::enabled(LogLevel level) const {
  return level >= level_;
}

void Logger::log(LogLevel level, const char* format, ...) {
  if (!enabled(level)) {
    return;
  }

  char message[192];
  va_list args;
  va_start(args, format);
  const int length = vsnprintf(message, sizeof(message), format, args);
  va_end(args);
  if (length < 0) {
    serial_.println("[ERROR] Logbericht formatteren mislukt.");
    return;
  }
  serial_.printf("[%lu ms] [%s] %s", millis(), levelName(level), message);
  if (static_cast<size_t>(length) >= sizeof(message)) {
    serial_.print(" [afgekapt]");
  }
  serial_.println();
}

void Logger::handleInput() {
  // Beperk het werk per loop zodat seriële input DDP en OTA niet blokkeert.
  for (size_t i = 0; i < 32 && serial_.available() > 0; ++i) {
    const int value = serial_.read();
    if (value < 0) {
      break;
    }
    if (value == '\r' || value == '\n') {
      if (commandOverflow_) {
        serial_.println("Commando te lang.");
      } else if (commandLength_ > 0) {
        command_[commandLength_] = '\0';
        handleCommand();
      }
      commandLength_ = 0;
      commandOverflow_ = false;
    } else if (!commandOverflow_) {
      if (commandLength_ >= sizeof(command_) - 1 || value < 32 || value > 126) {
        commandOverflow_ = true;
      } else {
        command_[commandLength_++] = static_cast<char>(value);
      }
    }
  }
}

void Logger::handleCommand() {
  if (strcasecmp(command_, "log") == 0) {
    serial_.printf("Logniveau: %s\n", levelName(level_));
    return;
  }

  if (strcasecmp(command_, "log trace") == 0) {
    level_ = LogLevel::Trace;
  } else if (strcasecmp(command_, "log debug") == 0) {
    level_ = LogLevel::Debug;
  } else if (strcasecmp(command_, "log info") == 0) {
    level_ = LogLevel::Info;
  } else if (strcasecmp(command_, "log warning") == 0) {
    level_ = LogLevel::Warning;
  } else if (strcasecmp(command_, "log error") == 0) {
    level_ = LogLevel::Error;
  } else if (commandHandler_ && commandHandler_(command_, serial_)) {
    return;
  } else {
    serial_.println("Onbekend commando. Gebruik: log <trace|debug|info|warning|error>");
    return;
  }
  serial_.printf("Logniveau: %s (tijdelijk)\n", levelName(level_));
}
