#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>

#include "config.h"
#include "ddp.h"
#include "secrets.h"

namespace {
Adafruit_NeoPixel pixels(config::pixelCount, config::dataPin, config::pixelType);
WiFiUDP udp;
uint8_t frame[static_cast<size_t>(config::pixelCount) * 3] = {};
uint8_t packet[ddp::maxPacketSize];
bool listening = false;
bool configured = false;
uint32_t rejectedPackets = 0;
unsigned long lastReport = 0;
unsigned long lastWifiReport = 0;

void showFrame() {
  for (uint16_t i = 0; i < config::pixelCount; ++i) {
    const size_t offset = static_cast<size_t>(i) * 3;
    pixels.setPixelColor(i, frame[offset], frame[offset + 1], frame[offset + 2]);
  }
  pixels.show();
}

void receivePackets() {
  int packetSize;
  while ((packetSize = udp.parsePacket()) > 0) {
    if (static_cast<size_t>(packetSize) > sizeof(packet)) {
      ++rejectedPackets;
      udp.flush();
      continue;
    }

    const int received = udp.read(packet, packetSize);
    if (received != packetSize) {
      ++rejectedPackets;
      continue;
    }

    const ddp::Result result = ddp::applyPacket(packet, received, frame, sizeof(frame));
    if (result == ddp::Result::push) {
      showFrame();
    } else if (result == ddp::Result::invalid) {
      ++rejectedPackets;
    }
  }
}
}

void setup() {
  Serial.begin(115200);
  pixels.begin();
  if (pixels.getPixels() == nullptr) {
    Serial.println("Fout: onvoldoende geheugen voor de pixels.");
    return;
  }
  pixels.clear();
  pixels.show();

  if (WIFI_SSID[0] == '\0') {
    Serial.println("Fout: maak include/secrets.h met de wifi-gegevens.");
    return;
  }

  configured = true;
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("Wifi verbinden...");
}

void loop() {
  if (!configured) {
    delay(1000);
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    if (listening) {
      udp.stop();
      listening = false;
      Serial.println("Wifi verbroken; opnieuw verbinden...");
    }
    if (millis() - lastWifiReport >= 15000) {
      Serial.println("Nog geen wifi; controleer netwerk en instellingen.");
      lastWifiReport = millis();
    }
    delay(100);
    return;
  }

  if (!listening) {
    if (!udp.begin(ddp::port)) {
      Serial.println("Fout: DDP-poort openen mislukt; over 5 seconden opnieuw.");
      delay(5000);
      return;
    }
    listening = true;
    Serial.print("DDP op IP-adres: ");
    Serial.println(WiFi.localIP());
  }

  receivePackets();
  if (rejectedPackets && millis() - lastReport >= 5000) {
    Serial.printf("Ongeldige of niet-ondersteunde DDP-pakketten: %lu\n",
                  static_cast<unsigned long>(rejectedPackets));
    rejectedPackets = 0;
    lastReport = millis();
  }
  delay(1);
}
