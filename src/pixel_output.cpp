#include "pixel_output.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_intr_alloc.h>
#include <new>

#include "logger.h"

namespace {
void IRAM_ATTR translate(const void* source, rmt_item32_t* destination, size_t sourceSize,
                         size_t capacity, size_t* used, size_t* produced,
                         uint16_t zeroHigh, uint16_t zeroLow,
                         uint16_t oneHigh, uint16_t oneLow) {
  const auto* bytes = static_cast<const uint8_t*>(source);
  size_t count = 0;
  while (count < sourceSize && (count + 1) * 8 <= capacity) {
    for (unsigned bit = 0; bit < 8; ++bit) {
      const bool one = (bytes[count] & (0x80 >> bit)) != 0;
      rmt_item32_t item{};
      item.level0 = 1;
      item.duration0 = one ? oneHigh : zeroHigh;
      item.level1 = 0;
      item.duration1 = one ? oneLow : zeroLow;
      destination[count * 8 + bit] = item;
    }
    ++count;
  }
  *used = count;
  *produced = count * 8;
}

void IRAM_ATTR translate800(const void* src, rmt_item32_t* dst, size_t size, size_t capacity,
                            size_t* used, size_t* produced) {
  translate(src, dst, size, capacity, used, produced, 16, 34, 32, 18);
}

void IRAM_ATTR translate400(const void* src, rmt_item32_t* dst, size_t size, size_t capacity,
                            size_t* used, size_t* produced) {
  translate(src, dst, size, capacity, used, produced, 20, 80, 48, 52);
}
}

PixelOutput::~PixelOutput() {
  stop();
  delete[] frame_;
  heap_caps_free(wire_);
}

void PixelOutput::stop() {
  ready_ = false;
  for (size_t i = 0; i < installedCount_; ++i) {
    rmt_tx_stop(outputs_[i].channel);
    rmt_remove_channel_from_group(outputs_[i].channel);
    rmt_driver_uninstall(outputs_[i].channel);
  }
  installedCount_ = 0;
}

bool PixelOutput::begin(const Settings& settings) {
  if (!validSettings(settings)) {
    logger.log(LogLevel::Error, "Ongeldige pixelconfiguratie.");
    return false;
  }
  pixelType_ = settings.pixelType;
  otaProgressGreen_ = settings.otaProgressGreen;
  for (size_t i = 0; i < maxOutputs; ++i) {
    if (!settings.outputs[i].pixelCount) continue;
    Output& output = outputs_[outputCount_];
    output.count = settings.outputs[i].pixelCount;
    output.offset = static_cast<size_t>(pixelCount_) * 3;
    output.channel = static_cast<rmt_channel_t>(outputCount_);
    pixelCount_ += output.count;
    ++outputCount_;
  }
  frame_ = new (std::nothrow) uint8_t[frameSize()]();
  wire_ = static_cast<uint8_t*>(heap_caps_calloc(frameSize(), 1, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (!frame_ || !wire_) {
    logger.log(LogLevel::Error, "Onvoldoende geheugen voor pixelbuffers.");
    return false;
  }
  size_t active = 0;
  for (size_t i = 0; i < maxOutputs; ++i) {
    if (!settings.outputs[i].pixelCount) continue;
    const rmt_channel_t channel = outputs_[active].channel;
    rmt_config_t config = RMT_DEFAULT_CONFIG_TX(static_cast<gpio_num_t>(settings.outputs[i].dataPin), channel);
    config.clk_div = 2;
    esp_err_t error = rmt_config(&config);
    if (error == ESP_OK) error = rmt_driver_install(channel, 0, ESP_INTR_FLAG_IRAM);
    if (error != ESP_OK) {
      logger.log(LogLevel::Error, "RMT-uitgang %u initialiseren mislukt: %d.", static_cast<unsigned>(i + 1), error);
      stop();
      return false;
    }
    ++installedCount_;
    uint32_t clock = 0;
    error = rmt_get_counter_clock(channel, &clock);
    if (error == ESP_OK && clock == 40000000) {
      error = rmt_translator_init(channel, (pixelType_ & NEO_KHZ400) ? translate400 : translate800);
    } else if (error == ESP_OK) {
      error = ESP_FAIL;
    }
    if (error != ESP_OK) {
      logger.log(LogLevel::Error, "RMT-timing uitgang %u instellen mislukt: %d.", static_cast<unsigned>(i + 1), error);
      stop();
      return false;
    }
    ++active;
  }
  ready_ = true;
  return transmit();
}

uint8_t* PixelOutput::frame() { return frame_; }
size_t PixelOutput::frameSize() const { return static_cast<size_t>(pixelCount_) * 3; }

bool PixelOutput::transmit() {
  if (!ready_) return false;
  delayMicroseconds(300);
  for (size_t i = 0; i < outputCount_; ++i) {
    const esp_err_t error = rmt_add_channel_to_group(outputs_[i].channel);
    if (error != ESP_OK) {
      logger.log(LogLevel::Error, "RMT-synchronisatie mislukt: %d.", error);
      stop();
      return false;
    }
  }
  for (size_t i = 0; i < outputCount_; ++i) {
    const Output& output = outputs_[i];
    const esp_err_t error = rmt_write_sample(output.channel, wire_ + output.offset,
                                             static_cast<size_t>(output.count) * 3, false);
    if (error != ESP_OK) {
      logger.log(LogLevel::Error, "RMT-verzending starten mislukt: %d.", error);
      stop();
      return false;
    }
  }
  for (size_t i = 0; i < outputCount_; ++i) {
    const uint32_t millisPerPixel = (pixelType_ & NEO_KHZ400) ? 60 : 30;
    const uint32_t timeout = static_cast<uint32_t>(outputs_[i].count) * millisPerPixel / 1000 + 1000;
    const esp_err_t error = rmt_wait_tx_done(outputs_[i].channel, pdMS_TO_TICKS(timeout));
    if (error != ESP_OK) {
      logger.log(LogLevel::Error, "RMT-verzending niet voltooid: %d.", error);
      stop();
      return false;
    }
  }
  return true;
}

void PixelOutput::showFrame() {
  if (!ready_) return;
  const uint8_t r = (pixelType_ >> 4) & 3;
  const uint8_t g = (pixelType_ >> 2) & 3;
  const uint8_t b = pixelType_ & 3;
  for (size_t i = 0; i < frameSize(); i += 3) {
    wire_[i + r] = frame_[i];
    wire_[i + g] = frame_[i + 1];
    wire_[i + b] = frame_[i + 2];
  }
  transmit();
}

void PixelOutput::showOtaProgress(uint16_t completed) {
  if (!ready_) return;
  const uint8_t g = (pixelType_ >> 2) & 3;
  for (uint16_t i = 0; i < pixelCount_; ++i) {
    const size_t offset = static_cast<size_t>(i) * 3;
    wire_[offset] = wire_[offset + 1] = wire_[offset + 2] = 0;
    wire_[offset + g] = i < completed ? otaProgressGreen_ : 0;
  }
  transmit();
}
