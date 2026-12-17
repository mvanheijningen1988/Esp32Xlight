#pragma once

#include <stdarg.h>
#include <stdio.h>
#include <string>

unsigned long millis();
inline void delayMicroseconds(unsigned) {}

class Stream {
 public:
  std::string input;
  std::string output;

  int available() { return static_cast<int>(input.size()); }
  int read() {
    if (input.empty()) return -1;
    const unsigned char value = input[0];
    input.erase(0, 1);
    return value;
  }
  void print(const char* text) { output += text; }
  void println(const char* text = "") { output += std::string(text) + "\n"; }
  void printf(const char* format, ...) {
    char buffer[512];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    output += buffer;
  }
};
