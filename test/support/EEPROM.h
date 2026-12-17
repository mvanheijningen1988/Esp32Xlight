#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <map>
#include <string>
#include <vector>

extern std::map<std::string, std::vector<uint8_t>> fakeEeprom;
extern bool fakeEepromBeginOk;
extern bool fakeEepromCommitOk;

class EEPROMClass {
 public:
  explicit EEPROMClass(const char* name) : name_(name) {}
  bool begin(size_t size) {
    if (!fakeEepromBeginOk) return false;
    auto& contents = fakeEeprom[name_];
    if (contents.empty()) contents.assign(size, 0xff);
    contents.resize(size, 0xff);
    buffer_ = contents;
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
    fakeEeprom[name_] = buffer_;
    return true;
  }

 private:
  std::string name_;
  std::vector<uint8_t> buffer_;
};
