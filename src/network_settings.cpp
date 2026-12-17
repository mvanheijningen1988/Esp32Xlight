#include "network_settings.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace {
struct __attribute__((packed)) Record {
  uint32_t magic;
  uint8_t version;
  NetworkSettings settings;
  uint32_t checksum;
};

constexpr uint32_t magic = 0x584c4e54;
constexpr uint8_t version = 1;

uint32_t checksum(const void* data, size_t size) {
  const auto* bytes = static_cast<const uint8_t*>(data);
  uint32_t hash = 2166136261UL;
  for (size_t i = 0; i < size; ++i) hash = (hash ^ bytes[i]) * 16777619UL;
  return hash;
}

bool emptyRecord(const Record& record) {
  const auto* bytes = reinterpret_cast<const uint8_t*>(&record);
  for (size_t i = 0; i < sizeof(record); ++i) {
    if (bytes[i] != 0xff) return false;
  }
  return true;
}
}

bool validNetworkSettings(const NetworkSettings& settings, bool requireSsid) {
  const size_t ssid = strnlen(settings.ssid, sizeof(settings.ssid));
  const size_t wifi = strnlen(settings.wifiPassword, sizeof(settings.wifiPassword));
  const size_t ota = strnlen(settings.otaPassword, sizeof(settings.otaPassword));
  const size_t recovery = strnlen(settings.recoveryPassword, sizeof(settings.recoveryPassword));
  return ssid < sizeof(settings.ssid) && (!requireSsid || ssid > 0) &&
         wifi < sizeof(settings.wifiPassword) && (!requireSsid || wifi == 0 || wifi >= 8) &&
         ota < sizeof(settings.otaPassword) && (!requireSsid || ota == 0 || ota >= 12) &&
         recovery <= 63 && recovery >= 12;
}

NetworkLoad NetworkSettingsStore::begin(const NetworkSettings& defaults) {
  ready_ = false;
  opened_ = eeprom_.begin(sizeof(Record));
  if (!opened_) return NetworkLoad::ioError;
  Record record{};
  eeprom_.get(0, record);
  if (emptyRecord(record)) {
    if (!validNetworkSettings(defaults, false)) return NetworkLoad::invalidDefaults;
    return save(defaults) ? NetworkLoad::initialized : NetworkLoad::ioError;
  }
  if (record.magic != magic || record.version != version ||
      record.checksum != checksum(&record, offsetof(Record, checksum)) ||
      !validNetworkSettings(record.settings, false)) return NetworkLoad::corrupt;
  current_ = record.settings;
  ready_ = true;
  return NetworkLoad::loaded;
}

bool NetworkSettingsStore::save(const NetworkSettings& settings) {
  if (!opened_ || !validNetworkSettings(settings, false)) return false;
  Record record{};
  record.magic = magic;
  record.version = version;
  record.settings = settings;
  record.checksum = checksum(&record, offsetof(Record, checksum));
  eeprom_.put(0, record);
  if (!eeprom_.commit()) return false;
  current_ = settings;
  ready_ = true;
  return true;
}
