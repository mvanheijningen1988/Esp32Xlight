#include <assert.h>
#include <string.h>

#include "ddp_receiver.h"
#include "logger.h"

FakeUdp fakeUdp;
Stream serial;
Logger logger(serial, LogLevel::Warning);
unsigned long millis() { return 5000; }

unsigned shownFrames = 0;
PixelOutput::PixelOutput() = default;
uint8_t* PixelOutput::frame() { return frame_; }
size_t PixelOutput::frameSize() const { return sizeof(frame_); }
void PixelOutput::showFrame() { ++shownFrames; }

int main() {
  PixelOutput pixels;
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
  assert(shownFrames == 0);

  fakeUdp.sent = false;
  const uint8_t frame[] = {0x41, 0, 0, 1, 0, 0, 0, 0, 0, 3, 10, 20, 30};
  fakeUdp.incoming.assign(frame, frame + sizeof(frame));
  receiver.handle();
  assert(!fakeUdp.sent && shownFrames == 1);
  assert(memcmp(pixels.frame(), frame + ddp::headerSize, 3) == 0);
}
