#include "ota_service.h"

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <string.h>

#include "logger.h"
#include "ota_progress.h"

OtaService::OtaService(PixelOutput& output) : output_(output) {}

void OtaService::configure(const char* password) {
  if (strlen(password) < 12) {
    logger.log(LogLevel::Warning, "OTA uit: stel OTA_PASSWORD van minimaal 12 tekens in secrets.h in.");
    return;
  }

  enabled_ = true;
  ArduinoOTA.setPassword(password);
  ArduinoOTA.onStart([this]() {
    updating_ = true;
    lastProgressPixels_ = 0;
    lastProgressUpdate_ = millis();
    output_.showOtaProgress(0);
    logger.log(LogLevel::Info, "OTA-update gestart.");
  });
  ArduinoOTA.onProgress([this](unsigned int progress, unsigned int total) {
    const uint16_t completed = ota::completedPixels(progress, total, output_.pixelCount());
    // Een lange ledstreng niet bij elk netwerkpakket opnieuw versturen.
    if (completed != lastProgressPixels_ && millis() - lastProgressUpdate_ >= 100) {
      output_.showOtaProgress(completed);
      lastProgressPixels_ = completed;
      lastProgressUpdate_ = millis();
      logger.log(LogLevel::Debug, "OTA-voortgang: %u van %u bytes.", progress, total);
    }
  });
  ArduinoOTA.onEnd([this]() {
    output_.showOtaProgress(output_.pixelCount());
    logger.log(LogLevel::Info, "OTA-update voltooid; opnieuw opstarten.");
  });
  ArduinoOTA.onError([this](ota_error_t error) {
    logger.log(LogLevel::Error, "OTA-update mislukt (foutcode %u).", static_cast<unsigned>(error));
    if (updating_) {
      updating_ = false;
      output_.showFrame();
    }
  });
}

void OtaService::onConnected() {
  if (enabled_) {
    logger.log(LogLevel::Info, "OTA initialiseren op UDP-poort 3232.");
    ArduinoOTA.begin();
    lastAttempt_ = millis();
  }
}

void OtaService::onDisconnected() {
  if (enabled_) {
    ArduinoOTA.end();
  }
}

void OtaService::handle() {
  if (!enabled_) {
    return;
  }
  // ArduinoOTA geeft geen startresultaat terug; begin is veilig te herhalen.
  if (millis() - lastAttempt_ >= 30000) {
    ArduinoOTA.begin();
    lastAttempt_ = millis();
  }
  ArduinoOTA.handle();
}
