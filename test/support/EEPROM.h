#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <vector>

extern std::vector<uint8_t> fakeEeprom;
extern bool fakeEepromBeginOk;
extern bool fakeEepromCommitOk;

class EEPROMClass {
 public:
  explicit EEPROMClass(const char*) {}
  bool begin(size_t size) {
    if (!fakeEepromBeginOk) return false;
    if (fakeEeprom.empty()) fakeEeprom.assign(size, 0xff);
    buffer_ = fakeEeprom;
    return true;
  }
  template <typename T> void get(int address, T& value) {
    memcpy(&value, buffer_.data() + address, sizeof(T));
  }
  template <typename T> void put(int address, const T& value) {
    memcpy(buffer_.data() + address, &value, sizeof(T));
  }
  bool commit() {
    if (!fakeEepromCommitOk) return false;
    fakeEeprom = buffer_;
    return true;
  }

 private:
  std::vector<uint8_t> buffer_;
};
