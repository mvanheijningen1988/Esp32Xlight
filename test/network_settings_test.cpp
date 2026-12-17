#include <assert.h>
#include <string.h>

#include "network_settings.h"

std::map<std::string, std::vector<uint8_t>> fakeEeprom;
bool fakeEepromBeginOk = true;
bool fakeEepromCommitOk = true;

int main() {
  NetworkSettings defaults{};
  strcpy(defaults.ssid, "initial");
  strcpy(defaults.wifiPassword, "initialpassword");
  strcpy(defaults.otaPassword, "initialotapassword");
  strcpy(defaults.recoveryPassword, "1234567890abcdef");
  NetworkSettingsStore store;
  assert(store.begin(defaults) == NetworkLoad::initialized);
  NetworkSettings changed = store.current();
  strcpy(changed.ssid, "new-network");
  strcpy(changed.wifiPassword, "new-password");
  assert(store.save(changed));
  NetworkSettingsStore reloaded;
  assert(reloaded.begin(defaults) == NetworkLoad::loaded);
  assert(strcmp(reloaded.current().ssid, "new-network") == 0);
  assert(strcmp(reloaded.current().wifiPassword, "new-password") == 0);
  assert(strcmp(reloaded.current().recoveryPassword, defaults.recoveryPassword) == 0);
  changed.wifiPassword[0] = '\0';
  assert(validNetworkSettings(changed, true));
  strcpy(changed.wifiPassword, "short");
  assert(!validNetworkSettings(changed, true));
  strcpy(changed.wifiPassword, "validpassword");
  strcpy(changed.otaPassword, "short");
  assert(!validNetworkSettings(changed, true));
  strcpy(changed.otaPassword, "validotapassword");
  strcpy(changed.recoveryPassword, "short");
  assert(!validNetworkSettings(changed, true));

  fakeEepromCommitOk = false;
  assert(!store.save(reloaded.current()));
  fakeEepromCommitOk = true;
  fakeEeprom["xlightnet"][10] ^= 1;
  NetworkSettingsStore corrupt;
  assert(corrupt.begin(defaults) == NetworkLoad::corrupt);
  assert(!corrupt.ready());
  assert(corrupt.save(defaults));
  NetworkSettingsStore restored;
  assert(restored.begin(defaults) == NetworkLoad::loaded);
  assert(strcmp(restored.current().ssid, defaults.ssid) == 0);
  fakeEepromBeginOk = false;
  NetworkSettingsStore unavailable;
  assert(unavailable.begin(defaults) == NetworkLoad::ioError);
}
