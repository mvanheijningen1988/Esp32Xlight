#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <vector>

struct FakeUdp {
  std::vector<uint8_t> incoming;
  std::vector<uint8_t> outgoing;
  uint32_t sourceIp = 0;
  uint16_t sourcePort = 0;
  uint32_t destinationIp = 0;
  uint16_t destinationPort = 0;
  bool sent = false;
};

extern FakeUdp fakeUdp;

class WiFiUDP {
 public:
  int begin(uint16_t) { return 1; }
  void stop() {}
  int parsePacket() { return static_cast<int>(fakeUdp.incoming.size()); }
  int read(uint8_t* buffer, size_t length) {
    memcpy(buffer, fakeUdp.incoming.data(), length);
    fakeUdp.incoming.clear();
    return static_cast<int>(length);
  }
  void flush() { fakeUdp.incoming.clear(); }
  uint32_t remoteIP() { return fakeUdp.sourceIp; }
  uint16_t remotePort() { return fakeUdp.sourcePort; }
  int beginPacket(uint32_t ip, uint16_t port) {
    fakeUdp.destinationIp = ip;
    fakeUdp.destinationPort = port;
    fakeUdp.outgoing.clear();
    return 1;
  }
  size_t write(const uint8_t* data, size_t length) {
    fakeUdp.outgoing.assign(data, data + length);
    return length;
  }
  int endPacket() { fakeUdp.sent = true; return 1; }
};
