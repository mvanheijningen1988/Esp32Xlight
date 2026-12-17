#include <assert.h>
#include <vector>

#include "ddp.h"
#include "pixel_output.h"

FakeRmt fakeRmt;
std::map<std::string, std::vector<uint8_t>> fakeEeprom;
bool fakeEepromBeginOk = true;
bool fakeEepromCommitOk = true;
Stream serial;
Logger logger(serial, LogLevel::Warning);
unsigned long millis() { return 100; }

int main() {
  Settings settings = defaultSettings();
  settings.outputs[0] = {2, 4};
  settings.outputs[1] = {1, 5};
  settings.outputs[2] = {1, 6};
  settings.outputs[3] = {2, 7};
  settings.pixelType = NEO_GRB + NEO_KHZ800;
  settings.otaProgressGreen = 42;
  PixelOutput pixels;
  assert(pixels.begin(settings));
  assert((fakeRmt.pins == std::vector<int>{4, 5, 6, 7}));
  assert(pixels.pixelCount() == 6 && pixels.frameSize() == 18);
  assert((fakeRmt.starts == std::vector<int>{0, 1, 2, 3}));
  assert((fakeRmt.waits == std::vector<int>{0, 1, 2, 3}));
  assert((fakeRmt.events == std::vector<int>{100, 101, 102, 103, 200, 201, 202, 203, 300, 301, 302, 303}));
  for (size_t i = 0; i < pixels.frameSize(); ++i) pixels.frame()[i] = i + 1;
  fakeRmt.starts.clear();
  fakeRmt.waits.clear();
  pixels.showFrame();
  assert((fakeRmt.starts == std::vector<int>{0, 1, 2, 3}));
  assert((fakeRmt.waits == std::vector<int>{0, 1, 2, 3}));
  assert((fakeRmt.data[0] == std::vector<uint8_t>{2, 1, 3, 5, 4, 6}));
  assert((fakeRmt.data[1] == std::vector<uint8_t>{8, 7, 9}));
  assert((fakeRmt.data[2] == std::vector<uint8_t>{11, 10, 12}));
  assert((fakeRmt.data[3] == std::vector<uint8_t>{14, 13, 15, 17, 16, 18}));
  const uint8_t crossing[] = {0x41, 0, 0x0b, 1, 0, 0, 0, 5, 0, 4, 99, 100, 101, 102};
  assert(ddp::applyPacket(crossing, sizeof(crossing), pixels.frame(), pixels.frameSize()) ==
         ddp::Result::push);
  pixels.showFrame();
  assert((fakeRmt.data[0] == std::vector<uint8_t>{2, 1, 3, 5, 4, 99}));
  assert((fakeRmt.data[1] == std::vector<uint8_t>{101, 100, 102}));
  pixels.showOtaProgress(3);
  assert((fakeRmt.data[0] == std::vector<uint8_t>{42, 0, 0, 42, 0, 0}));
  assert((fakeRmt.data[1] == std::vector<uint8_t>{42, 0, 0}));
  assert((fakeRmt.data[2] == std::vector<uint8_t>{0, 0, 0}));
  assert((fakeRmt.data[3] == std::vector<uint8_t>{0, 0, 0, 0, 0, 0}));
  pixels.showFrame();
  assert((fakeRmt.data[1] == std::vector<uint8_t>{101, 100, 102}));
  uint8_t sample[] = {0x80};
  rmt_item32_t items[8] = {};
  size_t used = 0, produced = 0;
  fakeRmt.translators[0](sample, items, 1, 8, &used, &produced);
  assert(used == 1 && produced == 8);
  assert(items[0].duration0 == 32 && items[0].duration1 == 18);
  assert(items[1].duration0 == 16 && items[1].duration1 == 34);
  fakeRmt.failWriteOn = 2;
  pixels.showFrame();
  assert(fakeRmt.uninstalled == 4);
  assert(serial.output.find("RMT-verzending starten mislukt") != std::string::npos);
}
