#pragma once

#include <stdint.h>
#include <stddef.h>
#include <vector>

#define IRAM_ATTR
#define pdMS_TO_TICKS(x) (x)
using esp_err_t = int;
constexpr esp_err_t ESP_OK = 0;
constexpr esp_err_t ESP_FAIL = -1;
using gpio_num_t = int;
using rmt_channel_t = int;
constexpr rmt_channel_t RMT_CHANNEL_0 = 0;

struct rmt_item32_t {
  unsigned duration0 : 15;
  unsigned level0 : 1;
  unsigned duration1 : 15;
  unsigned level1 : 1;
};
struct rmt_config_t { int gpio_num; int channel; int clk_div; };
#define RMT_DEFAULT_CONFIG_TX(pin, channel) rmt_config_t{pin, channel, 0}
using rmt_translator_t = void (*)(const void*, rmt_item32_t*, size_t, size_t, size_t*, size_t*);

struct FakeRmt {
  std::vector<int> pins;
  std::vector<int> starts;
  std::vector<int> waits;
  std::vector<int> groups;
  std::vector<int> events;
  int failWriteOn = -1;
  unsigned uninstalled = 0;
  std::vector<std::vector<uint8_t>> data = std::vector<std::vector<uint8_t>>(4);
  rmt_translator_t translators[4] = {};
};
extern FakeRmt fakeRmt;
inline int rmt_config(const rmt_config_t* c) { fakeRmt.pins.push_back(c->gpio_num); return ESP_OK; }
inline int rmt_driver_install(int, int, int) { return ESP_OK; }
inline int rmt_driver_uninstall(int) { ++fakeRmt.uninstalled; return ESP_OK; }
inline int rmt_tx_stop(int) { return ESP_OK; }
inline int rmt_remove_channel_from_group(int) { return ESP_OK; }
inline int rmt_add_channel_to_group(int ch) {
  fakeRmt.groups.push_back(ch); fakeRmt.events.push_back(100 + ch); return ESP_OK;
}
inline int rmt_get_counter_clock(int, uint32_t* hz) { *hz = 40000000; return ESP_OK; }
inline int rmt_translator_init(int ch, rmt_translator_t fn) { fakeRmt.translators[ch] = fn; return ESP_OK; }
inline int rmt_write_sample(int ch, const uint8_t* src, size_t size, bool) {
  fakeRmt.events.push_back(200 + ch);
  if (fakeRmt.failWriteOn == ch) return ESP_FAIL;
  fakeRmt.starts.push_back(ch);
  fakeRmt.data[ch].assign(src, src + size);
  return ESP_OK;
}
inline int rmt_wait_tx_done(int ch, unsigned) {
  fakeRmt.events.push_back(300 + ch);
  fakeRmt.waits.push_back(ch);
  return ESP_OK;
}
