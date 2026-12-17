#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
tmpdir="$(mktemp -d)"
trap 'rm -f "$tmpdir/pio" "$tmpdir/output"; rmdir "$tmpdir"' EXIT

cat > "$tmpdir/pio" <<'EOF'
#!/usr/bin/env bash
set -eu
[[ "$#" -eq 7 && "$1" == run && "$2" == -e && "$3" == esp32-s3-ota ]]
[[ "$4" == -t && "$5" == upload && "$6" == --upload-port && "$7" == 192.0.2.1 ]]
[[ "$PLATFORMIO_UPLOAD_FLAGS" == '--auth=test $; password' ]]
echo "MOCK_UPLOAD"
exit "${MOCK_EXIT_CODE:-0}"
EOF
chmod +x "$tmpdir/pio"
export PATH="$tmpdir:$PATH"

printf '%s\n' '192.0.2.1' 'test $; password' |
  bash "$root/scripts/upload_ota.sh" > "$tmpdir/output"
grep -q 'MOCK_UPLOAD' "$tmpdir/output"
if grep -Fq 'test $; password' "$tmpdir/output"; then
  echo "Wachtwoord is zichtbaar in de uitvoer." >&2
  exit 1
fi

if printf '\n' | bash "$root/scripts/upload_ota.sh" > "$tmpdir/output" 2>&1; then
  echo "Leeg IP-adres is onterecht geaccepteerd." >&2
  exit 1
fi
if printf '192.0.2.1\n\n' | bash "$root/scripts/upload_ota.sh" > "$tmpdir/output" 2>&1; then
  echo "Leeg wachtwoord is onterecht geaccepteerd." >&2
  exit 1
fi
if printf '%s\n' '192.0.2.1' 'test $; password' |
  MOCK_EXIT_CODE=1 bash "$root/scripts/upload_ota.sh" > "$tmpdir/output" 2>&1; then
  echo "Een mislukte upload is onterecht geslaagd." >&2
  exit 1
fi
echo "OTA-uploadtaaktests geslaagd."
