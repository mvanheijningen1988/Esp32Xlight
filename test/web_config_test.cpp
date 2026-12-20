#include <assert.h>
#include <string.h>

#include "web_config.h"
#include "logger.h"

std::map<std::string, std::vector<uint8_t>> fakeEeprom;
bool fakeEepromBeginOk = true;
bool fakeEepromCommitOk = true;
FakeWebServer fakeWeb;
FakeEsp ESP;
Stream logSerial;
Logger logger(logSerial, LogLevel::Debug);
unsigned long now = 100;
unsigned long millis() { return now; }

void request(WebConfig& web, HTTPMethod method, const char* path) {
  fakeWeb.method = method;
  fakeWeb.path = path;
  fakeWeb.status = 0;
  fakeWeb.headers.clear();
  web.handle();
}

int main() {
  SettingsStore settings;
  assert(settings.begin() == SettingsLoad::initialized);
  NetworkSettings defaults{};
  strcpy(defaults.ssid, "wifi<&\"");
  strcpy(defaults.wifiPassword, "wifi-secret-password");
  strcpy(defaults.otaPassword, "ota-secret-password");
  strcpy(defaults.recoveryPassword, "recovery-secret");
  NetworkSettingsStore network;
  assert(network.begin(defaults) == NetworkLoad::initialized);
  WebConfig web(settings, network);
  web.begin();
  request(web, HTTP_GET, "/");
  assert(fakeWeb.status == 200);
  assert(fakeWeb.body.find("Live log") != std::string::npos);
  assert(fakeWeb.body.find("src=\"/logs.js\"") != std::string::npos);
  assert(fakeWeb.headers["Content-Security-Policy"].find("script-src 'self'") != std::string::npos);
  assert(fakeWeb.headers["Content-Security-Policy"].find("connect-src 'self'") != std::string::npos);
  assert(fakeWeb.body.find("wifi&lt;&amp;&quot;") != std::string::npos);
  assert(fakeWeb.body.find("wifi-secret-password") == std::string::npos);
  assert(fakeWeb.body.find("ota-secret-password") == std::string::npos);
  assert(fakeWeb.body.find("recovery-secret") == std::string::npos);
  const std::string marker = "name=\"token\" value=\"";
  const auto tokenStart = fakeWeb.body.find(marker);
  assert(tokenStart != std::string::npos);
  const auto tokenEnd = fakeWeb.body.find('"', tokenStart + marker.size());
  const std::string token = fakeWeb.body.substr(tokenStart + marker.size(), tokenEnd - tokenStart - marker.size());
  logger.log(LogLevel::Info, "Webtest <script>");
  request(web, HTTP_GET, "/logs");
  assert(fakeWeb.status == 200);
  assert(fakeWeb.contentType == "text/plain; charset=utf-8");
  assert(fakeWeb.headers["Cache-Control"] == "no-store");
  assert(fakeWeb.body.find("Webtest <script>") != std::string::npos);
  request(web, HTTP_GET, "/logs.js");
  assert(fakeWeb.status == 200);
  assert(fakeWeb.body.find("output.textContent") != std::string::npos);

  fakeWeb.args = {{"token", "incorrect"}};
  request(web, HTTP_POST, "/settings");
  assert(fakeWeb.status == 403);
  fakeWeb.args = {{"token", token.c_str()}, {"wifiHostname", "test-esp"},
                  {"pixelType", "GRB-800"}, {"otaProgressGreen", "20"}, {"logLevel", "INFO"},
                  {"enabled1", "on"}, {"pin1", "4"}, {"count1", "100"},
                  {"enabled2", "on"}, {"pin2", "4"}, {"count2", "50"},
                  {"enabled3", "off"}, {"enabled4", "off"}};
  request(web, HTTP_POST, "/settings");
  assert(fakeWeb.status == 400 && settings.current().outputs[0].pixelCount == config::pixelCount);
  fakeWeb.args["pin2"] = "5";
  fakeEepromCommitOk = false;
  request(web, HTTP_POST, "/settings");
  assert(fakeWeb.status == 500 && settings.current().outputs[0].pixelCount == config::pixelCount);
  fakeEepromCommitOk = true;
  request(web, HTTP_POST, "/settings");
  assert(fakeWeb.status == 200 && settings.current().outputs[0].pixelCount == 100);
  assert(settings.current().outputs[1].pixelCount == 50);
  now += 1499;
  web.handle();
  assert(!ESP.restarted);
  now++;
  web.handle();
  assert(ESP.restarted);

  ESP.restarted = false;
  fakeWeb.handlers.clear();
  WebConfig restarted(settings, network);
  restarted.begin();
  request(restarted, HTTP_GET, "/");
  assert(fakeWeb.status == 200);
  fakeWeb.args = {{"token", token.c_str()}, {"ssid", "next-network"},
                  {"wifiPassword", ""}, {"otaPassword", ""}, {"recoveryPassword", ""}};
  fakeWeb.args["wifiPassword"] = "short";
  request(restarted, HTTP_POST, "/network");
  assert(fakeWeb.status == 400 && strcmp(network.current().ssid, defaults.ssid) == 0);
  request(restarted, HTTP_GET, "/logs");
  assert(fakeWeb.body.find("Webcommando: netwerkinstellingen") != std::string::npos);
  assert(fakeWeb.body.find("wifi-secret-password") == std::string::npos);
  assert(fakeWeb.body.find("short") == std::string::npos);
  fakeWeb.args["wifiPassword"] = "";
  fakeEepromCommitOk = false;
  request(restarted, HTTP_POST, "/network");
  assert(fakeWeb.status == 500 && strcmp(network.current().ssid, defaults.ssid) == 0);
  fakeEepromCommitOk = true;
  request(restarted, HTTP_POST, "/network");
  assert(fakeWeb.status == 200);
  assert(strcmp(network.current().ssid, "next-network") == 0);
  assert(strcmp(network.current().wifiPassword, defaults.wifiPassword) == 0);
  assert(strcmp(network.current().otaPassword, defaults.otaPassword) == 0);
  assert(strcmp(network.current().recoveryPassword, defaults.recoveryPassword) == 0);
  NetworkSettingsStore loaded;
  assert(loaded.begin(defaults) == NetworkLoad::loaded);
  assert(strcmp(loaded.current().ssid, "next-network") == 0);

  fakeWeb.handlers.clear();
  WebConfig passwordChange(settings, network);
  passwordChange.begin();
  fakeWeb.args = {{"token", token.c_str()}, {"ssid", "open-network"}, {"wifiPassword", ""},
                  {"clearWifi", "1"}, {"otaPassword", ""}, {"clearOta", "1"},
                  {"recoveryPassword", "another-recovery-password"}};
  request(passwordChange, HTTP_POST, "/network");
  assert(fakeWeb.status == 200);
  assert(network.current().wifiPassword[0] == '\0');
  assert(network.current().otaPassword[0] == '\0');
  assert(strcmp(network.current().recoveryPassword, "another-recovery-password") == 0);

  fakeWeb.handlers.clear();
  WebConfig reset(settings, network);
  reset.begin();
  fakeWeb.args = {{"token", token.c_str()}};
  request(reset, HTTP_POST, "/reset");
  assert(fakeWeb.status == 200);
  assert(settings.current().outputs[0].pixelCount == config::pixelCount);
  assert(strcmp(network.current().ssid, "open-network") == 0);
}
