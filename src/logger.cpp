#include "logger.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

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
  for (size_t i = 0; i < sizeof(command_) && serial_.available() > 0; ++i) {
    const int value = serial_.read();
    if (value < 0) {
      break;
    }
    if (value == '\r' || value == '\n') {
      if (commandOverflow_) {
        serial_.println("Commando te lang. Gebruik: log <trace|debug|info|warning|error>");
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
        // Commando's zijn hoofdletterongevoelig; log geen ingevoerde tekst.
        command_[commandLength_++] =
            value >= 'A' && value <= 'Z' ? value + ('a' - 'A') : value;
      }
    }
  }
}

void Logger::handleCommand() {
  if (strcmp(command_, "log") == 0) {
    serial_.printf("Logniveau: %s\n", levelName(level_));
    return;
  }

  if (strcmp(command_, "log trace") == 0) {
    level_ = LogLevel::Trace;
  } else if (strcmp(command_, "log debug") == 0) {
    level_ = LogLevel::Debug;
  } else if (strcmp(command_, "log info") == 0) {
    level_ = LogLevel::Info;
  } else if (strcmp(command_, "log warning") == 0) {
    level_ = LogLevel::Warning;
  } else if (strcmp(command_, "log error") == 0) {
    level_ = LogLevel::Error;
  } else {
    serial_.println("Onbekend commando. Gebruik: log <trace|debug|info|warning|error>");
    return;
  }
  serial_.printf("Logniveau: %s (tijdelijk)\n", levelName(level_));
}
