#!/usr/bin/env bash
set -euo pipefail
umask 077
cd -- "$(dirname -- "$0")"
[[ $# == 0 && -f secrets.yaml && ! -L secrets.yaml ]] || { echo 'Create a private secrets.yaml from secrets.example.yaml first.' >&2; exit 2; }
if grep -Eq 'REPLACE_ME|TEST_ONLY_' secrets.yaml; then echo 'Replace example values before building.' >&2; exit 2; fi
chmod 600 secrets.yaml
image=ghcr.io/esphome/esphome:2024.12.4@sha256:9874fb1af9aac33595881c9ae3b6caa3a6424a09589f3f35368da54abfde7fa6
root=$(mktemp -d "$PWD/private-build.XXXXXXXX")
mkdir "$root/home" "$root/config"
cp -r src fujitsu.yaml "$root/config/"
for key in api_password ota_password wifi_ssid wifi_password fallback_ssid fallback_password; do
  printf '%s: "TEST_ONLY_%s"\n' "$key" "$key"
done > "$root/config/secrets.yaml"
docker pull "$image"
ref="$image"
run=(docker run --rm --pull=never --user "$(id -u):$(id -g)" --cap-drop ALL --security-opt no-new-privileges --entrypoint esphome -w /config -e HOME=/local -e PLATFORMIO_GLOBALLIB_DIR=/local/libs -e ESPHOME_DATA_DIR=/config/.esphome -e PLATFORMIO_CORE_DIR=/local/pio -e ESPHOME_BUILD_PATH=/config/.esphome/build -v "$root/home:/local" -v "$root/config:/config")
echo 'Online: building with dummy credentials only.'
"${run[@]}" "$ref" compile fujitsu.yaml
bin="$root/config/.esphome/build/aircon/.pioenvs/aircon/firmware.ota.bin"
test -s "$bin"
old=$(sha256sum "$bin")
echo 'Offline: compiling with local secrets. Keep this directory private.'
"${run[@]}" --network none -v "$PWD/secrets.yaml:/config/secrets.yaml:ro" "$ref" compile fujitsu.yaml
test -s "$bin" && [[ $(sha256sum "$bin") != "$old" ]] || { echo 'No new binary; do not use.' >&2; exit 1; }
install -m 600 "$bin" "$root/aircon-diagnostic.ota.bin"
printf 'Built only. No upload. Private file: %s/aircon-diagnostic.ota.bin\n' "$root"
