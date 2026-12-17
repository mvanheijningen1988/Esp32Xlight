#pragma once

#include "../support/Arduino.h"
#include <string>

#define F(value) value

class String {
 public:
  String() = default;
  String(const char* value) : value_(value) {}
  String(unsigned value) : value_(std::to_string(value)) {}
  size_t length() const { return value_.length(); }
  const char* c_str() const { return value_.c_str(); }
  bool reserve(size_t size) { value_.reserve(size); return true; }
  String& operator+=(const String& value) { value_ += value.value_; return *this; }
  String& operator+=(const char* value) { value_ += value; return *this; }
  String& operator+=(char value) { value_ += value; return *this; }
  bool operator==(const char* value) const { return value_ == value; }
  bool operator!=(const char* value) const { return value_ != value; }
  bool operator!=(const String& value) const { return value_ != value.value_; }
  friend String operator+(const String& left, const String& right) {
    String result = left; result += right; return result;
  }
  friend String operator+(const String& left, const char* right) {
    String result = left; result += right; return result;
  }
  friend String operator+(const char* left, const String& right) {
    String result(left); result += right; return result;
  }

 private:
  std::string value_;
};

struct FakeEsp {
  bool restarted = false;
  void restart() { restarted = true; }
};
extern FakeEsp ESP;
