#include "web_config.h"

#include <Arduino.h>
#include <esp_system.h>
#include <stdio.h>
#include <string.h>

#include "logger.h"

namespace {
String escapeHtml(const char* input) {
  String result;
  for (; *input; ++input) {
    switch (*input) {
      case '&': result += F("&amp;"); break;
      case '<': result += F("&lt;"); break;
      case '>': result += F("&gt;"); break;
      case '"': result += F("&quot;"); break;
      case '\'': result += F("&#39;"); break;
      default: result += *input;
    }
  }
  return result;
}

bool copyValue(char* destination, size_t capacity, const String& value) {
  if (value.length() >= capacity || strlen(value.c_str()) != value.length()) return false;
  memcpy(destination, value.c_str(), value.length() + 1);
  return true;
}
}

WebConfig::WebConfig(SettingsStore& settings, NetworkSettingsStore& network)
    : settings_(settings), network_(network) {}

void WebConfig::begin() {
  char token[33];
  uint8_t bytes[16];
  esp_fill_random(bytes, sizeof(bytes));
  for (size_t i = 0; i < sizeof(bytes); ++i) snprintf(token + i * 2, 3, "%02x", static_cast<unsigned>(bytes[i]));
  token_ = token;
  server_.on("/", HTTP_GET, [this]() { show(); });
  server_.on("/logs", HTTP_GET, [this]() { showLogs(); });
  server_.on("/logs.js", HTTP_GET, [this]() { showLogScript(); });
  server_.on("/settings", HTTP_POST, [this]() { saveSettings(); });
  server_.on("/network", HTTP_POST, [this]() { saveNetwork(); });
  server_.on("/reset", HTTP_POST, [this]() { resetSettings(); });
  server_.onNotFound([this]() { server_.send(404, "text/plain", "Niet gevonden"); });
  server_.begin();
}

void WebConfig::handle() {
  server_.handleClient();
  if (restartPending_ && static_cast<long>(millis() - restartAt_) >= 0) ESP.restart();
}

bool WebConfig::checkRequest() {
  if (restartPending_) {
    server_.send(503, "text/plain", "Herstart wordt uitgevoerd.");
    return false;
  }
  if (!server_.hasArg("token") || server_.arg("token") != token_) {
    server_.send(403, "text/plain", "Ongeldige aanvraag. Vernieuw de pagina.");
    return false;
  }
  return true;
}

void WebConfig::saved() {
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "text/html; charset=utf-8",
               "<!doctype html><meta charset=utf-8><title>Opgeslagen</title>"
               "<h1>Opgeslagen</h1><p>De ESP32 herstart. Open daarna het nieuwe IP-adres.</p>");
  restartAt_ = millis() + 1500;
  restartPending_ = true;
}

void WebConfig::showLogs() {
  String text;
  for (size_t i = 0; i < logHistory.size(); ++i) {
    text += logHistory.line(i);
    text += '\n';
  }
  server_.sendHeader("Cache-Control", "no-store");
  server_.sendHeader("X-Content-Type-Options", "nosniff");
  server_.send(200, "text/plain; charset=utf-8", text);
}

void WebConfig::showLogScript() {
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/javascript; charset=utf-8", F(R"JS(
const output = document.getElementById('live-log');
const status = document.getElementById('log-status');
async function updateLog() {
  try {
    const response = await fetch('/logs', {cache: 'no-store'});
    if (!response.ok) throw new Error('HTTP ' + response.status);
    const text = (await response.text()) || 'Nog geen meldingen.';
    if (output.textContent !== text) {
      const follow = output.scrollTop + output.clientHeight >= output.scrollHeight - 4;
      output.textContent = text;
      if (follow) output.scrollTop = output.scrollHeight;
    }
    status.textContent = 'Live';
  } catch (error) {
    status.textContent = 'Verbinding verbroken; opnieuw proberen...';
  } finally {
    setTimeout(updateLog, 1000);
  }
}
updateLog();
)JS"));
}

void WebConfig::show() {
  if (!settings_.ready() || !network_.ready()) {
    server_.send(503, "text/plain", "Configuratie niet beschikbaar; herstel via USB en de seriële monitor.");
    return;
  }
  const Settings& settings = settings_.current();
  const NetworkSettings& network = network_.current();
  String page;
  page.reserve(7500);
  page += F(R"HTML(<!doctype html><html lang="nl"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32 xLights configuratie</title>
<style>body{font:16px system-ui;background:#f1f5f9;color:#142235;margin:0}main{max-width:760px;margin:auto;padding:20px}section{background:white;border-radius:12px;padding:20px;margin:16px 0;box-shadow:0 2px 9px #0001}label{display:block;margin:12px 0 4px}input,select,button{box-sizing:border-box;font:inherit;padding:9px;border:1px solid #9aabbb;border-radius:6px;max-width:100%}input,select{width:100%}button{background:#1451a1;color:white;border:0;margin-top:16px;cursor:pointer}fieldset{border:1px solid #cbd5e1;border-radius:8px;margin:12px 0}small{color:#42576d}.warning{background:#fff5da;padding:12px;border-radius:8px}pre{background:#172231;color:#e3edf8;padding:12px;border-radius:8px;height:220px;overflow:auto;white-space:pre-wrap;overflow-wrap:anywhere}</style>
<main><h1>ESP32 xLights</h1><p class="warning">Iedereen met toegang tot dit netwerk kan deze instellingen wijzigen. Gebruik alleen een vertrouwd netwerk.</p>
<section><h2>Live log</h2><p><small id="log-status">Verbinden...</small> <small>Toont de laatste 32 meldingen op het ingestelde logniveau.</small></p><pre id="live-log" role="log">Verbinden...</pre><noscript>Schakel JavaScript in voor live updates.</noscript></section>
<section><h2>Controller</h2><form method="post" action="/settings"><input type="hidden" name="token" value=")HTML");
  page += token_;
  page += F("\"><label for=\"hostname\">Wifi-hostname</label><input id=\"hostname\" name=\"wifiHostname\" required maxlength=\"31\" value=\"");
  page += escapeHtml(settings.wifiHostname);
  page += F("\">");
  unsigned start = 1;
  for (size_t i = 0; i < maxOutputs; ++i) {
    const OutputSettings& output = settings.outputs[i];
    const String n(static_cast<unsigned>(i + 1));
    page += F("<fieldset><legend>Uitgang "); page += n; page += F("</legend>");
    page += F("<label for=\"enabled"); page += n; page += F("\">Status</label><select id=\"enabled"); page += n;
    page += F("\" name=\"enabled"); page += n; page += F("\"><option value=\"off\"");
    if (!output.pixelCount) page += F(" selected");
    page += F(">Uit</option><option value=\"on\"");
    if (output.pixelCount) page += F(" selected");
    page += F(">Aan</option></select><label for=\"pin"); page += n; page += F("\">GPIO</label><input type=\"number\" min=\"0\" max=\"48\" id=\"pin"); page += n;
    page += F("\" name=\"pin"); page += n; page += F("\" value=\""); page += String(output.dataPin);
    page += F("\"><label for=\"count"); page += n; page += F("\">Pixels</label><input type=\"number\" min=\"1\" max=\"21845\" id=\"count"); page += n;
    page += F("\" name=\"count"); page += n; page += F("\" value=\""); page += String(output.pixelCount ? output.pixelCount : 1);
    page += F("\"><small>");
    if (output.pixelCount) {
      page += F("Huidige DDP-kanalen: "); page += String(start); page += '-';
      start += static_cast<unsigned>(output.pixelCount) * 3;
      page += String(start - 1);
    } else {
      page += F("Uitgeschakeld");
    }
    page += F("</small></fieldset>");
  }
  page += F("<p><small>Controleer of de GPIO's op jouw bord beschikbaar zijn. Elke actieve uitgang moet een unieke GPIO hebben.</small></p>");
  page += F("<label for=\"pixelType\">Kleurvolgorde en snelheid</label><select id=\"pixelType\" name=\"pixelType\">");
  const char* colors[] = {"RGB", "RBG", "GRB", "GBR", "BRG", "BGR"};
  const char* speeds[] = {"800", "400"};
  for (const char* speed : speeds) {
    for (const char* color : colors) {
      String value = String(color) + "-" + speed;
      page += F("<option value=\""); page += value; page += '"';
      if (value == pixelTypeName(settings.pixelType)) page += F(" selected");
      page += '>'; page += value; page += F("</option>");
    }
  }
  page += F("</select><label for=\"otaProgressGreen\">Groene OTA-voortgang (0–255)</label><input type=\"number\" min=\"0\" max=\"255\" id=\"otaProgressGreen\" name=\"otaProgressGreen\" value=\"");
  page += String(settings.otaProgressGreen);
  page += F("\"><label for=\"logLevel\">Logniveau</label><select id=\"logLevel\" name=\"logLevel\">");
  for (unsigned i = 0; i <= static_cast<unsigned>(LogLevel::Error); ++i) {
    const char* name = settingLogLevelName(static_cast<LogLevel>(i));
    page += F("<option value=\""); page += name; page += '"';
    if (settings.logLevel == static_cast<LogLevel>(i)) page += F(" selected");
    page += '>'; page += name; page += F("</option>");
  }
  page += F("</select><button type=\"submit\">Controller opslaan en herstarten</button></form>");
  page += F("<form method=\"post\" action=\"/reset\"><input type=\"hidden\" name=\"token\" value=\"");
  page += token_;
  page += F("\"><p><small>Herstel controllerinstellingen naar de standaardwaarden van de huidige firmware. Netwerkinstellingen blijven behouden.</small></p><button type=\"submit\">Controllerinstellingen herstellen</button></form></section>");
  page += F("<section><h2>Netwerk en OTA</h2><p><small>Wachtwoorden blijven leeg en worden niet getoond. Laat een veld leeg om het wachtwoord te behouden.</small></p><form method=\"post\" action=\"/network\"><input type=\"hidden\" name=\"token\" value=\"");
  page += token_;
  page += F("\"><label for=\"ssid\">Wifi-naam (SSID)</label><input id=\"ssid\" name=\"ssid\" required maxlength=\"32\" value=\"");
  page += escapeHtml(network.ssid);
  page += F(R"HTML("><label for="wifiPassword">Nieuw wifi-wachtwoord</label><input id="wifiPassword" name="wifiPassword" type="password" maxlength="63" autocomplete="new-password">
<label><input type="checkbox" name="clearWifi" value="1" style="width:auto"> Open wifi-netwerk (wifi-wachtwoord wissen)</label>
<label for="otaPassword">Nieuw OTA-wachtwoord (minimaal 12 tekens)</label><input id="otaPassword" name="otaPassword" type="password" maxlength="64" autocomplete="new-password">
<label><input type="checkbox" name="clearOta" value="1" style="width:auto"> OTA uitschakelen (wachtwoord wissen)</label>
<label for="recoveryPassword">Nieuw wachtwoord herstelnetwerk (12–63 tekens)</label><input id="recoveryPassword" name="recoveryPassword" type="password" minlength="12" maxlength="63" autocomplete="new-password">
<p><small>Bewaar het herstelwachtwoord veilig. Bij verbindingsproblemen wordt het herstelnetwerk gestart; het wachtwoord staat dan ook in de seriële monitor. Controleer het IP-adres na de herstart.</small></p><button type="submit">Netwerk opslaan en herstarten</button></form></section><script src="/logs.js" defer></script></main></html>)HTML");
  server_.sendHeader("Cache-Control", "no-store");
  server_.sendHeader("X-Content-Type-Options", "nosniff");
  server_.sendHeader("Content-Security-Policy", "default-src 'none'; script-src 'self'; connect-src 'self'; style-src 'unsafe-inline'; form-action 'self'; base-uri 'none'; frame-ancestors 'none'");
  server_.send(200, "text/html; charset=utf-8", page);
}

void WebConfig::resetSettings() {
  if (!checkRequest()) return;
  logger.log(LogLevel::Debug, "Webcommando: controllerinstellingen herstellen.");
  if (!settings_.save(defaultSettings())) {
    server_.send(500, "text/plain", "Herstellen in EEPROM mislukt.");
    return;
  }
  saved();
}

void WebConfig::saveSettings() {
  if (!checkRequest()) return;
  logger.log(LogLevel::Debug, "Webcommando: controllerinstellingen opslaan (waarden verborgen).");
  if (!settings_.ready()) {
    server_.send(503, "text/plain", "Instellingen niet beschikbaar.");
    return;
  }
  const char* names[] = {"wifiHostname", "pixelType", "otaProgressGreen", "logLevel",
                         "output1", "output2", "output3", "output4"};
  String values[8];
  SettingUpdate updates[8];
  for (size_t i = 0; i < 4; ++i) {
    if (!server_.hasArg(names[i])) {
      server_.send(400, "text/plain", "Een instelling ontbreekt.");
      return;
    }
    values[i] = server_.arg(names[i]);
  }
  for (size_t i = 0; i < maxOutputs; ++i) {
    const String number(static_cast<unsigned>(i + 1));
    const String enabled = "enabled" + number;
    const String pin = "pin" + number;
    const String count = "count" + number;
    if (!server_.hasArg(enabled) || (server_.arg(enabled) != "on" && server_.arg(enabled) != "off")) {
      server_.send(400, "text/plain", "Ongeldige uitgangsstatus.");
      return;
    }
    if (server_.arg(enabled) == "off") {
      values[4 + i] = "off";
    } else {
      if (!server_.hasArg(pin) || !server_.hasArg(count)) {
        server_.send(400, "text/plain", "GPIO of pixelaantal ontbreekt.");
        return;
      }
      values[4 + i] = server_.arg(pin) + "," + server_.arg(count);
    }
  }
  for (size_t i = 0; i < 8; ++i) {
    if (strlen(values[i].c_str()) != values[i].length()) {
      server_.send(400, "text/plain", "Ongeldige instelling.");
      return;
    }
    updates[i] = {names[i], values[i].c_str()};
  }
  Settings candidate = settings_.current();
  if (!setSettings(candidate, updates, 8)) {
    server_.send(400, "text/plain; charset=utf-8",
                 "Ongeldige instellingen. Controleer hostname, GPIO's, pixelaantallen en dubbele GPIO's.");
    return;
  }
  if (!settings_.save(candidate)) {
    server_.send(500, "text/plain", "Opslaan in EEPROM mislukt.");
    return;
  }
  saved();
}

void WebConfig::saveNetwork() {
  if (!checkRequest()) return;
  logger.log(LogLevel::Debug, "Webcommando: netwerkinstellingen opslaan (waarden verborgen).");
  if (!network_.ready()) {
    server_.send(503, "text/plain", "Netwerkinstellingen niet beschikbaar.");
    return;
  }
  if (!server_.hasArg("ssid") || !server_.hasArg("wifiPassword") ||
      !server_.hasArg("otaPassword") || !server_.hasArg("recoveryPassword")) {
    server_.send(400, "text/plain", "Een netwerkveld ontbreekt.");
    return;
  }
  NetworkSettings candidate = network_.current();
  const String wifi = server_.arg("wifiPassword");
  const String ota = server_.arg("otaPassword");
  const String recovery = server_.arg("recoveryPassword");
  if ((server_.hasArg("clearWifi") && wifi.length()) ||
      (server_.hasArg("clearOta") && ota.length()) ||
      !copyValue(candidate.ssid, sizeof(candidate.ssid), server_.arg("ssid")) ||
      (wifi.length() && !copyValue(candidate.wifiPassword, sizeof(candidate.wifiPassword), wifi)) ||
      (ota.length() && !copyValue(candidate.otaPassword, sizeof(candidate.otaPassword), ota)) ||
      (recovery.length() && !copyValue(candidate.recoveryPassword, sizeof(candidate.recoveryPassword), recovery))) {
    server_.send(400, "text/plain", "Ongeldige netwerkvelden.");
    return;
  }
  if (server_.hasArg("clearWifi")) candidate.wifiPassword[0] = '\0';
  if (server_.hasArg("clearOta")) candidate.otaPassword[0] = '\0';
  if (!validNetworkSettings(candidate, true)) {
    server_.send(400, "text/plain", "Controleer SSID en wachtwoordlengtes.");
    return;
  }
  if (!network_.save(candidate)) {
    server_.send(500, "text/plain", "Opslaan in EEPROM mislukt.");
    return;
  }
  saved();
}
