#include <assert.h>
#include <string.h>
#include <vector>

#include "settings_commands.h"

std::map<std::string, std::vector<uint8_t>> fakeEeprom;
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
  assert(first.current().outputs[0].pixelCount == config::pixelCount);
  const std::vector<uint8_t> initial = fakeEeprom["xlightcfg2"];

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
  assert(restarted.current().outputs[0].pixelCount == 21845);
  assert(restarted.current().outputs[0].dataPin == 4);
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
  assert(candidate.outputs[0].pixelCount == 21845);
  assert(strcmp(candidate.wifiHostname, "Garden-ESP") == 0);

  Settings multi = defaultSettings();
  assert(setSetting(multi, "output2", "5,100"));
  assert(setSetting(multi, "output3", "6,200"));
  assert(setSetting(multi, "output4", "7,300"));
  assert(!setSetting(multi, "output4", "5,300"));
  const SettingUpdate swapPins[] = {{"output2", "7,100"}, {"output4", "5,300"}};
  assert(setSettings(multi, swapPins, 2));
  assert(multi.outputs[1].dataPin == 7 && multi.outputs[3].dataPin == 5);
  const SettingUpdate invalidBatch[] = {{"output2", "6,100"}, {"output4", "6,300"}};
  assert(!setSettings(multi, invalidBatch, 2));
  assert(multi.outputs[1].dataPin == 7 && multi.outputs[3].dataPin == 5);
  const SettingUpdate swapBack[] = {{"output2", "5,100"}, {"output4", "7,300"}};
  assert(setSettings(multi, swapBack, 2));
  assert(!setSetting(multi, "output4", "7,21845"));
  assert(!setSetting(multi, "output4", "7,0"));
  assert(setSetting(multi, "output3", "off"));
  assert(multi.outputs[2].pixelCount == 0);
  assert(first.save(multi));
  SettingsStore multiReloaded;
  assert(multiReloaded.begin() == SettingsLoad::loaded);
  assert(multiReloaded.current().outputs[1].dataPin == 5);
  assert(multiReloaded.current().outputs[1].pixelCount == 100);
  assert(multiReloaded.current().outputs[2].pixelCount == 0);
  assert(multiReloaded.current().outputs[3].pixelCount == 300);
  Stream multiSerial;
  assert(handleSettingsCommand("config show", multiSerial, multiReloaded) == SettingsCommandResult::handled);
  const unsigned port2Start = config::pixelCount * 3 + 1;
  assert(multiSerial.output.find("DDP-kanalen " + std::to_string(port2Start) + "-" +
                                 std::to_string(port2Start + 299)) != std::string::npos);
  assert(first.save(candidate));

  Stream serial;
  assert(handleSettingsCommand("config show", serial, restarted) == SettingsCommandResult::handled);
  assert(serial.output.find("wifiHostname: Garden-ESP") != std::string::npos);
  assert(serial.output.find("21845 pixels") != std::string::npos);
  serial.output.clear();
  assert(handleSettingsCommand("config set pixelCount 5", serial, restarted) ==
         SettingsCommandResult::restart);
  SettingsStore afterCommand;
  assert(afterCommand.begin() == SettingsLoad::loaded);
  assert(afterCommand.current().outputs[0].pixelCount == 5);
  assert(handleSettingsCommand("config set pixelCount 0", serial, afterCommand) ==
         SettingsCommandResult::handled);
  assert(afterCommand.current().outputs[0].pixelCount == 5);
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
  assert(afterSerial.current().outputs[0].pixelCount == 5);
  fakeEepromCommitOk = true;
  SettingsStore afterFailure;
  assert(afterFailure.begin() == SettingsLoad::loaded);
  assert(afterFailure.current().outputs[0].pixelCount == 5);
  assert(strcmp(afterFailure.current().wifiHostname, "My-ESP32") == 0);

  fakeEeprom["xlightcfg2"][10] ^= 1;
  SettingsStore corrupt;
  assert(corrupt.begin() == SettingsLoad::corrupt);
  assert(!corrupt.ready());
  assert(handleSettingsCommand("config set pixelCount 10", serial, corrupt) ==
         SettingsCommandResult::handled);
  assert(handleSettingsCommand("config reset", serial, corrupt) == SettingsCommandResult::restart);
  assert(fakeEeprom["xlightcfg2"] == initial);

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

  fakeEepromCommitOk = true;
  fakeEeprom.clear();
  std::vector<uint8_t>& legacy = fakeEeprom["xlightcfg"];
  legacy.assign(48, 0);
  legacy[0] = 0x46; legacy[1] = 0x43; legacy[2] = 0x4c; legacy[3] = 0x58;
  legacy[4] = 1;
  memcpy(&legacy[5], "Legacy-ESP", 11);
  legacy[37] = 0x2c; legacy[38] = 0x01;
  legacy[39] = 4;
  legacy[40] = NEO_GRB;
  legacy[42] = 24;
  legacy[43] = static_cast<uint8_t>(LogLevel::Warning);
  uint32_t hash = 2166136261UL;
  for (size_t i = 0; i < 44; ++i) hash = (hash ^ legacy[i]) * 16777619UL;
  for (size_t i = 0; i < 4; ++i) legacy[44 + i] = (hash >> (8 * i)) & 0xff;
  const std::vector<uint8_t> originalLegacy = legacy;
  SettingsStore migrated;
  assert(migrated.begin() == SettingsLoad::initialized);
  assert(strcmp(migrated.current().wifiHostname, "Legacy-ESP") == 0);
  assert(migrated.current().outputs[0].pixelCount == 300);
  assert(migrated.current().outputs[0].dataPin == 4);
  assert(migrated.current().outputs[1].pixelCount == 0);
  assert(fakeEeprom["xlightcfg"] == originalLegacy);
  fakeEeprom["xlightcfg2"].clear();
  fakeEeprom["xlightcfg"][10] ^= 1;
  SettingsStore corruptLegacy;
  assert(corruptLegacy.begin() == SettingsLoad::corrupt);
  assert(!corruptLegacy.ready());
}
