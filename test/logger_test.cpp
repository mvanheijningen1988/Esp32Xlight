#include <assert.h>
#include <string>

#include "logger.h"

unsigned long millis() { return 1234; }

static void receive(Logger& logger, Stream& stream, const std::string& input) {
  stream.input += input;
  while (stream.available()) {
    logger.handleInput();
  }
}

int main() {
  Stream serial;
  Logger logger(serial, LogLevel::Warning);
  logger.log(LogLevel::Info, "Verbinding");
  assert(serial.output.empty());
  logger.log(LogLevel::Warning, "Waarschuwing %d", 3);
  assert(serial.output == "[1234 ms] [WARNING] Waarschuwing 3\n");
  serial.output.clear();

  receive(logger, serial, "LOG debug");
  assert(serial.output.empty());
  receive(logger, serial, "\r\nlog\n");
  assert(serial.output.find("[DEBUG] Serieel commando: log debug") != std::string::npos);
  assert(serial.output.find("[DEBUG] Serieel commando: log\n") != std::string::npos);
  assert(serial.output.find("Logniveau: DEBUG (tijdelijk)") != std::string::npos);
  assert(serial.output.find("Logniveau: DEBUG\n") != std::string::npos);
  serial.output.clear();
  logger.log(LogLevel::Trace, "Verborgen");
  logger.log(LogLevel::Debug, "Getoond");
  assert(serial.output == "[1234 ms] [DEBUG] Getoond\n");

  serial.output.clear();
  receive(logger, serial, "config set output2 5,123\n");
  receive(logger, serial, "config set wifiPassword secret-value\n");
  receive(logger, serial, "other secret-value\n");
  assert(serial.output.find("config set output2 (waarde verborgen)") != std::string::npos);
  assert(serial.output.find("Onbekend serieel commando (inhoud verborgen)") != std::string::npos);
  assert(serial.output.find("5,123") == std::string::npos);
  assert(serial.output.find("secret-value") == std::string::npos);
  for (size_t i = 0; i < logHistory.size(); ++i) {
    assert(std::string(logHistory.line(i)).find("secret-value") == std::string::npos);
  }
  serial.output.clear();
  receive(logger, serial, "log trace\n");
  logger.log(LogLevel::Trace, "Pakket");
  assert(serial.output.find("[TRACE] Pakket") != std::string::npos);
  receive(logger, serial, "log error\n");
  assert(!logger.enabled(LogLevel::Warning));
  assert(logger.enabled(LogLevel::Error));

  serial.output.clear();
  receive(logger, serial, "log geheim\n");
  assert(serial.output.find("Onbekend commando") != std::string::npos);
  assert(serial.output.find("geheim") == std::string::npos);
  serial.output.clear();
  receive(logger, serial, std::string(100, 'x') + "log info\nlog\n");
  assert(serial.output.find("Commando te lang") != std::string::npos);
  assert(serial.output.find("Logniveau: ERROR\n") != std::string::npos);
  assert(!logger.enabled(LogLevel::Info));

  serial.output.clear();
  logger.log(LogLevel::Error, "%s", std::string(220, 'x').c_str());
  assert(serial.output.find("[afgekapt]") != std::string::npos);
  Logger afterRestart(serial, LogLevel::Warning);
  assert(!afterRestart.enabled(LogLevel::Info));
  assert(afterRestart.enabled(LogLevel::Warning));

  for (unsigned i = 0; i < 40; ++i) {
    logger.log(LogLevel::Error, "regel %u", i);
  }
  assert(logHistory.size() == LogHistory::capacity);
  assert(std::string(logHistory.line(0)).find("regel 8") != std::string::npos);
  assert(std::string(logHistory.line(logHistory.size() - 1)).find("regel 39") != std::string::npos);
}
