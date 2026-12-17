#include <assert.h>
#include <string.h>
#include <vector>

#include "settings_commands.h"

std::vector<uint8_t> fakeEeprom;
bool fakeEepromBeginOk = true;
bool fakeEepromCommitOk = true;
unsigned long millis() { return 100; }
SettingsStore* commandStore = nullptr;
bool restartedByCommand = false;

bool handleCommand(const char* command, Stream& serial) {
  const SettingsCommandResult result = handleSettingsCommand(command, serial, *commandStore);
  restartedByCommand = result == SettingsCommandResult::restart;
  return result != SettingsCommandResult::ignored;
}

int main() {
  SettingsStore first;
  assert(first.begin() == SettingsLoad::initialized);
  assert(first.ready());
  assert(first.current().pixelCount == config::pixelCount);
  const std::vector<uint8_t> initial = fakeEeprom;

  Settings candidate = first.current();
  assert(setSetting(candidate, "wifiHostname", "Garden-ESP"));
  assert(setSetting(candidate, "pixelCount", "21845"));
  assert(setSetting(candidate, "dataPin", "4"));
  assert(setSetting(candidate, "pixelType", "RGB-400"));
  assert(setSetting(candidate, "otaProgressGreen", "255"));
  assert(setSetting(candidate, "logLevel", "debug"));
  assert(first.save(candidate));

  SettingsStore restarted;
  assert(restarted.begin() == SettingsLoad::loaded);
  assert(strcmp(restarted.current().wifiHostname, "Garden-ESP") == 0);
  assert(restarted.current().pixelCount == 21845);
  assert(restarted.current().dataPin == 4);
  assert(restarted.current().pixelType == NEO_RGB + NEO_KHZ400);
  assert(restarted.current().otaProgressGreen == 255);
  assert(restarted.current().logLevel == LogLevel::Debug);

  assert(!setSetting(candidate, "pixelCount", "0"));
  assert(!setSetting(candidate, "pixelCount", "21846"));
  assert(!setSetting(candidate, "pixelCount", "999999999999999999999999"));
  assert(!setSetting(candidate, "dataPin", "22"));
  assert(!setSetting(candidate, "dataPin", "-1"));
  assert(!setSetting(candidate, "wifiHostname", "-invalid"));
  assert(!setSetting(candidate, "wifiHostname", "trailing-"));
  assert(!setSetting(candidate, "wifiHostname", "name.with.dot"));
  assert(!setSetting(candidate, "pixelType", "RGBW-800"));
  assert(!setSetting(candidate, "otaProgressGreen", "256"));
  assert(!setSetting(candidate, "logLevel", "invalid"));
  assert(candidate.pixelCount == 21845);
  assert(strcmp(candidate.wifiHostname, "Garden-ESP") == 0);

  Stream serial;
  assert(handleSettingsCommand("config show", serial, restarted) == SettingsCommandResult::handled);
  assert(serial.output.find("wifiHostname: Garden-ESP") != std::string::npos);
  assert(serial.output.find("pixelCount: 21845") != std::string::npos);
  serial.output.clear();
  assert(handleSettingsCommand("config set pixelCount 5", serial, restarted) ==
         SettingsCommandResult::restart);
  SettingsStore afterCommand;
  assert(afterCommand.begin() == SettingsLoad::loaded);
  assert(afterCommand.current().pixelCount == 5);
  assert(handleSettingsCommand("config set pixelCount 0", serial, afterCommand) ==
         SettingsCommandResult::handled);
  assert(afterCommand.current().pixelCount == 5);
  assert(handleSettingsCommand("config set pixelCount 6 extra", serial, afterCommand) ==
         SettingsCommandResult::handled);
  assert(handleSettingsCommand("unknown", serial, afterCommand) == SettingsCommandResult::ignored);
  commandStore = &afterCommand;
  Logger logger(serial, LogLevel::Warning);
  logger.setCommandHandler(handleCommand);
  serial.input = "CONFIG SET wifiHostname My-ESP32\r\n";
  while (serial.available()) logger.handleInput();
  assert(restartedByCommand);
  SettingsStore afterSerial;
  assert(afterSerial.begin() == SettingsLoad::loaded);
  assert(strcmp(afterSerial.current().wifiHostname, "My-ESP32") == 0);

  fakeEepromCommitOk = false;
  assert(handleSettingsCommand("config set pixelCount 6", serial, afterSerial) ==
         SettingsCommandResult::handled);
  assert(afterSerial.current().pixelCount == 5);
  fakeEepromCommitOk = true;
  SettingsStore afterFailure;
  assert(afterFailure.begin() == SettingsLoad::loaded);
  assert(afterFailure.current().pixelCount == 5);
  assert(strcmp(afterFailure.current().wifiHostname, "My-ESP32") == 0);

  fakeEeprom[10] ^= 1;
  SettingsStore corrupt;
  assert(corrupt.begin() == SettingsLoad::corrupt);
  assert(!corrupt.ready());
  assert(handleSettingsCommand("config set pixelCount 10", serial, corrupt) ==
         SettingsCommandResult::handled);
  assert(handleSettingsCommand("config reset", serial, corrupt) == SettingsCommandResult::restart);
  assert(fakeEeprom == initial);

  fakeEepromBeginOk = false;
  SettingsStore unavailable;
  assert(unavailable.begin() == SettingsLoad::ioError);
  assert(handleSettingsCommand("config reset", serial, unavailable) == SettingsCommandResult::handled);
  fakeEepromBeginOk = true;
  fakeEeprom.clear();
  fakeEepromCommitOk = false;
  SettingsStore firstWriteFailure;
  assert(firstWriteFailure.begin() == SettingsLoad::ioError);
  assert(!firstWriteFailure.ready());
}
