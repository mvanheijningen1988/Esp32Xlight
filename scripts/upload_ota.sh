#!/usr/bin/env bash
set -euo pipefail

if command -v pio >/dev/null 2>&1; then
  pio_command="$(command -v pio)"
elif [[ -x "$HOME/.platformio/penv/bin/pio" ]]; then
  pio_command="$HOME/.platformio/penv/bin/pio"
else
  echo "PlatformIO CLI niet gevonden. Installeer PlatformIO voor VS Code." >&2
  exit 1
fi

read -r -p "IP-adres van de ESP32: " upload_port
if [[ -z "$upload_port" ]]; then
  echo "Een IP-adres is vereist." >&2
  exit 1
fi

read -r -s -p "Huidig OTA-wachtwoord: " ota_password
echo
if [[ -z "$ota_password" ]]; then
  echo "Een OTA-wachtwoord is vereist." >&2
  exit 1
fi

export PLATFORMIO_UPLOAD_FLAGS="--auth=$ota_password"
trap 'unset ota_password PLATFORMIO_UPLOAD_FLAGS' EXIT
"$pio_command" run -e esp32-s3-ota -t upload --upload-port "$upload_port"
