#include "settings.h"

#include <string.h>
#include <strings.h>

namespace {
struct PixelTypeEntry {
  const char* name;
  neoPixelType type;
};

const PixelTypeEntry pixelTypes[] = {
    {"RGB-800", NEO_RGB + NEO_KHZ800}, {"RBG-800", NEO_RBG + NEO_KHZ800},
    {"GRB-800", NEO_GRB + NEO_KHZ800}, {"GBR-800", NEO_GBR + NEO_KHZ800},
    {"BRG-800", NEO_BRG + NEO_KHZ800}, {"BGR-800", NEO_BGR + NEO_KHZ800},
    {"RGB-400", NEO_RGB + NEO_KHZ400}, {"RBG-400", NEO_RBG + NEO_KHZ400},
    {"GRB-400", NEO_GRB + NEO_KHZ400}, {"GBR-400", NEO_GBR + NEO_KHZ400},
    {"BRG-400", NEO_BRG + NEO_KHZ400}, {"BGR-400", NEO_BGR + NEO_KHZ400},
};

struct __attribute__((packed)) Record {
  uint32_t magic;
  uint8_t version;
  char hostname[32];
  uint16_t pixelCount;
  uint8_t dataPin;
  uint16_t pixelType;
  uint8_t otaProgressGreen;
  uint8_t logLevel;
  uint32_t checksum;
};

constexpr uint32_t magic = 0x584c4346;
constexpr uint8_t version = 1;
static_assert(sizeof(Record) == 48, "Unexpected settings record size");

uint32_t checksum(const Record& record) {
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&record);
  uint32_t hash = 2166136261UL;
  for (size_t i = 0; i < offsetof(Record, checksum); ++i) {
    hash = (hash ^ bytes[i]) * 16777619UL;
  }
  return hash;
}

bool validHostname(const char* hostname) {
  const size_t length = strnlen(hostname, sizeof(Settings::wifiHostname));
  if (length == 0 || length == sizeof(Settings::wifiHostname)) return false;
  for (size_t i = 0; i < length; ++i) {
    const char c = hostname[i];
    const bool alphaNumeric = (c >= 'a' && c <= 'z') ||
                              (c >= 'A' && c <= 'Z') ||
                              (c >= '0' && c <= '9');
    if (!alphaNumeric && (c != '-' || i == 0 || i == length - 1)) return false;
  }
  return true;
}

bool number(const char* text, unsigned long max, unsigned long& result) {
  if (!*text) return false;
  unsigned long value = 0;
  for (; *text; ++text) {
    if (*text < '0' || *text > '9') return false;
    const unsigned digit = static_cast<unsigned>(*text - '0');
    if (value > (max - digit) / 10) return false;
    value = value * 10 + digit;
  }
  result = value;
  return true;
}
}

Settings defaultSettings() {
  Settings settings{};
  memcpy(settings.wifiHostname, config::wifiHostname, sizeof(config::wifiHostname));
  settings.pixelCount = config::pixelCount;
  settings.dataPin = config::dataPin;
  settings.pixelType = config::pixelType;
  settings.otaProgressGreen = config::otaProgressGreen;
  settings.logLevel = config::logLevel;
  return settings;
}

const char* pixelTypeName(neoPixelType type) {
  for (const auto& entry : pixelTypes) {
    if (entry.type == type) return entry.name;
  }
  return nullptr;
}

const char* settingLogLevelName(LogLevel level) {
  switch (level) {
    case LogLevel::Trace: return "TRACE";
    case LogLevel::Debug: return "DEBUG";
    case LogLevel::Info: return "INFO";
    case LogLevel::Warning: return "WARNING";
    case LogLevel::Error: return "ERROR";
  }
  return nullptr;
}

bool validSettings(const Settings& settings) {
  return validHostname(settings.wifiHostname) &&
         settings.pixelCount >= 1 && settings.pixelCount <= 21845 &&
         (settings.dataPin <= 21 || (settings.dataPin >= 26 && settings.dataPin <= 48)) &&
         pixelTypeName(settings.pixelType) != nullptr &&
         settingLogLevelName(settings.logLevel) != nullptr;
}

bool setSetting(Settings& settings, const char* name, const char* value) {
  Settings candidate = settings;
  unsigned long parsed;
  if (strcasecmp(name, "wifiHostname") == 0) {
    const size_t length = strlen(value);
    if (length >= sizeof(candidate.wifiHostname)) return false;
    memcpy(candidate.wifiHostname, value, length + 1);
  } else if (strcasecmp(name, "pixelCount") == 0) {
    if (!number(value, 21845, parsed)) return false;
    candidate.pixelCount = static_cast<uint16_t>(parsed);
  } else if (strcasecmp(name, "dataPin") == 0) {
    if (!number(value, 48, parsed)) return false;
    candidate.dataPin = static_cast<uint8_t>(parsed);
  } else if (strcasecmp(name, "otaProgressGreen") == 0) {
    if (!number(value, 255, parsed)) return false;
    candidate.otaProgressGreen = static_cast<uint8_t>(parsed);
  } else if (strcasecmp(name, "pixelType") == 0) {
    bool found = false;
    for (const auto& entry : pixelTypes) {
      if (strcasecmp(value, entry.name) == 0) {
        candidate.pixelType = entry.type;
        found = true;
        break;
      }
    }
    if (!found) return false;
  } else if (strcasecmp(name, "logLevel") == 0) {
    bool found = false;
    for (unsigned i = 0; i <= static_cast<unsigned>(LogLevel::Error); ++i) {
      const auto level = static_cast<LogLevel>(i);
      if (strcasecmp(value, settingLogLevelName(level)) == 0) {
        candidate.logLevel = level;
        found = true;
        break;
      }
    }
    if (!found) return false;
  } else {
    return false;
  }
  if (!validSettings(candidate)) return false;
  settings = candidate;
  return true;
}

SettingsLoad SettingsStore::begin() {
  ready_ = false;
  opened_ = eeprom_.begin(sizeof(Record));
  if (!opened_) return SettingsLoad::ioError;

  Record record{};
  eeprom_.get(0, record);
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&record);
  bool empty = true;
  for (size_t i = 0; i < sizeof(record); ++i) {
    if (bytes[i] != 0xff) { empty = false; break; }
  }
  if (empty) {
    const Settings defaults = defaultSettings();
    if (!validSettings(defaults)) return SettingsLoad::invalidDefaults;
    return save(defaults) ? SettingsLoad::initialized : SettingsLoad::ioError;
  }
  if (record.magic != magic || record.version != version || record.checksum != checksum(record)) {
    return SettingsLoad::corrupt;
  }
  Settings loaded{};
  memcpy(loaded.wifiHostname, record.hostname, sizeof(loaded.wifiHostname));
  loaded.pixelCount = record.pixelCount;
  loaded.dataPin = record.dataPin;
  loaded.pixelType = record.pixelType;
  loaded.otaProgressGreen = record.otaProgressGreen;
  loaded.logLevel = static_cast<LogLevel>(record.logLevel);
  if (!validSettings(loaded)) return SettingsLoad::corrupt;
  current_ = loaded;
  ready_ = true;
  return SettingsLoad::loaded;
}

bool SettingsStore::save(const Settings& settings) {
  if (!opened_ || !validSettings(settings)) return false;
  Record record{};
  record.magic = magic;
  record.version = version;
  memcpy(record.hostname, settings.wifiHostname, sizeof(record.hostname));
  record.pixelCount = settings.pixelCount;
  record.dataPin = settings.dataPin;
  record.pixelType = settings.pixelType;
  record.otaProgressGreen = settings.otaProgressGreen;
  record.logLevel = static_cast<uint8_t>(settings.logLevel);
  record.checksum = checksum(record);
  eeprom_.put(0, record);
  if (!eeprom_.commit()) return false;
  current_ = settings;
  ready_ = true;
  return true;
}
