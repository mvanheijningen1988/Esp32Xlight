#include "settings_commands.h"

#include <string.h>
#include <strings.h>

SettingsCommandResult handleSettingsCommand(const char* command, Stream& serial,
                                            SettingsStore& store) {
  char buffer[96];
  if (strlen(command) >= sizeof(buffer)) return SettingsCommandResult::ignored;
  strcpy(buffer, command);
  char* context = nullptr;
  const char* root = strtok_r(buffer, " ", &context);
  if (!root || strcasecmp(root, "config") != 0) return SettingsCommandResult::ignored;
  const char* action = strtok_r(nullptr, " ", &context);
  if (action && strcasecmp(action, "show") == 0 && !strtok_r(nullptr, " ", &context)) {
    if (!store.ready()) {
      serial.println("Geen geldige configuratie geladen. Gebruik config reset.");
    } else {
      const Settings& s = store.current();
      serial.printf("wifiHostname: %s\npixelType: %s\notaProgressGreen: %u\nlogLevel: %s\n",
                    s.wifiHostname, pixelTypeName(s.pixelType),
                    static_cast<unsigned>(s.otaProgressGreen), settingLogLevelName(s.logLevel));
      unsigned startChannel = 1;
      for (size_t i = 0; i < maxOutputs; ++i) {
        if (s.outputs[i].pixelCount) {
          const unsigned channels = static_cast<unsigned>(s.outputs[i].pixelCount) * 3;
          serial.printf("output%u: GPIO%u, %u pixels, DDP-kanalen %u-%u\n", static_cast<unsigned>(i + 1),
                        static_cast<unsigned>(s.outputs[i].dataPin),
                        static_cast<unsigned>(s.outputs[i].pixelCount),
                        startChannel, startChannel + channels - 1);
          startChannel += channels;
        } else {
          serial.printf("output%u: off\n", static_cast<unsigned>(i + 1));
        }
      }
    }
    return SettingsCommandResult::handled;
  }

  Settings candidate{};
  if (action && strcasecmp(action, "reset") == 0 && !strtok_r(nullptr, " ", &context)) {
    candidate = defaultSettings();
  } else if (action && strcasecmp(action, "set") == 0) {
    const char* name = strtok_r(nullptr, " ", &context);
    const char* value = strtok_r(nullptr, " ", &context);
    if (!store.ready()) {
      serial.println("Geen geldige configuratie geladen. Gebruik config reset.");
      return SettingsCommandResult::handled;
    }
    candidate = store.current();
    if (!name || !value || strtok_r(nullptr, " ", &context) ||
        !setSetting(candidate, name, value)) {
      serial.println("Ongeldige instelling of waarde. Zie config help.");
      return SettingsCommandResult::handled;
    }
  } else {
    serial.println("Gebruik: config show | config set <instelling> <waarde> | config reset");
    serial.println("config network-reset: herstel wifi en OTA naar secrets.h.");
    serial.println("Instellingen: wifiHostname, output1-4, pixelType, otaProgressGreen, logLevel");
    serial.println("Uitgang: config set output2 5,100 of config set output2 off");
    serial.println("pixelCount en dataPin wijzigen uitgang 1.");
    serial.println("pixelType: RGB/RBG/GRB/GBR/BRG/BGR gevolgd door -800 of -400");
    return SettingsCommandResult::handled;
  }
  if (!store.save(candidate)) {
    serial.println("Configuratie niet opgeslagen; controleer instellingen en EEPROM.");
    return SettingsCommandResult::handled;
  }
  serial.println("Configuratie opgeslagen; ESP32 herstart.");
  return SettingsCommandResult::restart;
}
