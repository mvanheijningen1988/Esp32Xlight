#include <assert.h>
#include <string.h>

#include "ddp_receiver.h"
#include "logger.h"

FakeUdp fakeUdp;
FakeRmt fakeRmt;
Stream serial;
Logger logger(serial, LogLevel::Warning);
unsigned long millis() { return 5000; }

unsigned shownFrames = 0;
PixelOutput::~PixelOutput() { delete[] frame_; }
bool PixelOutput::begin(const Settings& settings) {
  pixelCount_ = settings.outputs[0].pixelCount;
  frame_ = new uint8_t[frameSize()]();
  return true;
}
uint8_t* PixelOutput::frame() { return frame_; }
size_t PixelOutput::frameSize() const { return static_cast<size_t>(pixelCount_) * 3; }
void PixelOutput::showFrame() { ++shownFrames; }

int main() {
  PixelOutput pixels;
  Settings settings{};
  settings.outputs[0].pixelCount = 5;
  assert(pixels.begin(settings));
  DdpReceiver receiver(pixels);
  receiver.onConnected();

  const uint8_t statusQuery[] = {0x42, 0, 0, ddp::statusId, 0, 0, 0, 0, 0, 0};
  fakeUdp.incoming.assign(statusQuery, statusQuery + sizeof(statusQuery));
  fakeUdp.sourceIp = 0x01020304;
  fakeUdp.sourcePort = 54321;
  receiver.handle();
  assert(fakeUdp.sent);
  assert(fakeUdp.destinationIp == fakeUdp.sourceIp);
  assert(fakeUdp.destinationPort == fakeUdp.sourcePort);
  assert(fakeUdp.outgoing.size() > ddp::headerSize);
  assert(fakeUdp.outgoing[0] == 0x45 && fakeUdp.outgoing[3] == ddp::statusId);
  assert(shownFrames == 0);

  fakeUdp.sent = false;
  const uint8_t configQuery[] = {0x42, 0, 0, ddp::configId, 0, 0, 0, 0, 0, 0};
  fakeUdp.incoming.assign(configQuery, configQuery + sizeof(configQuery));
  receiver.handle();
  assert(fakeUdp.sent && fakeUdp.outgoing[3] == ddp::configId);
  const std::string response(fakeUdp.outgoing.begin() + ddp::headerSize, fakeUdp.outgoing.end());
  assert(response.find("\"l\":\"5\"") != std::string::npos);
  assert(shownFrames == 0);

  fakeUdp.sent = false;
  const uint8_t frame[] = {0x41, 0, 0, 1, 0, 0, 0, 0, 0, 3, 10, 20, 30};
  fakeUdp.incoming.assign(frame, frame + sizeof(frame));
  receiver.handle();
  assert(!fakeUdp.sent && shownFrames == 1);
  assert(memcmp(pixels.frame(), frame + ddp::headerSize, 3) == 0);

  const uint8_t part1[] = {0x40, 1, 0, 1, 0, 0, 0, 0, 0, 3, 40, 50, 60};
  const uint8_t part2[] = {0x40, 2, 0, 1, 0, 0, 0, 3, 0, 3, 70, 80, 90};
  const uint8_t sync[] = {0x41, 0, 0x80, 1, 0, 0, 0, 0, 0, 0};
  fakeUdp.incoming.assign(part1, part1 + sizeof(part1));
  receiver.handle();
  fakeUdp.incoming.assign(part2, part2 + sizeof(part2));
  receiver.handle();
  assert(shownFrames == 1);

  const uint8_t invalidSync[] = {0x40, 0, 0x80, 1, 0, 0, 0, 0, 0, 0};
  fakeUdp.incoming.assign(invalidSync, invalidSync + sizeof(invalidSync));
  receiver.handle();
  assert(shownFrames == 1);
  fakeUdp.incoming.assign(sync, sync + sizeof(sync));
  receiver.handle();
  assert(shownFrames == 2);
  const uint8_t expected[] = {40, 50, 60, 70, 80, 90};
  assert(memcmp(pixels.frame(), expected, sizeof(expected)) == 0);
  fakeUdp.incoming.assign(sync, sync + sizeof(sync));
  receiver.handle();
  assert(shownFrames == 2);

  fakeUdp.incoming.assign(part1, part1 + sizeof(part1));
  receiver.handle();
  fakeUdp.incoming.assign(frame, frame + sizeof(frame));
  receiver.handle();
  assert(shownFrames == 3);
  fakeUdp.incoming.assign(sync, sync + sizeof(sync));
  receiver.handle();
  assert(shownFrames == 3);

  fakeUdp.incoming.assign(part1, part1 + sizeof(part1));
  receiver.handle();
  receiver.onDisconnected();
  receiver.onConnected();
  fakeUdp.incoming.assign(sync, sync + sizeof(sync));
  receiver.handle();
  assert(shownFrames == 3);

  logger.setLevel(LogLevel::Debug);
  serial.output.clear();
  fakeUdp.incoming.assign(part2, part2 + sizeof(part2));
  receiver.handle();
  assert(serial.output.find("DDP write: 13 bytes") != std::string::npos);
  assert(serial.output.find("offset=3, lengte=3") != std::string::npos);
  fakeUdp.incoming.assign(sync, sync + sizeof(sync));
  receiver.handle();
  assert(serial.output.find("DDP sync: 10 bytes") != std::string::npos);
  assert(shownFrames == 4);
}
