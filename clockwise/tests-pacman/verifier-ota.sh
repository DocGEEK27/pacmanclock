#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:prime256v1 -out "$tmp/test.key"
openssl pkey -in "$tmp/test.key" -pubout -out "$tmp/test.pem"
printf 'static constexpr char CW_OTA_PUBLIC_KEY[] = R"PEM(' > "$tmp/PacManReleaseKey.h"
cat "$tmp/test.pem" >> "$tmp/PacManReleaseKey.h"
printf ')PEM";\n' >> "$tmp/PacManReleaseKey.h"
python3 - "$tmp/image.bin" <<'PY'
from pathlib import Path
import sys
Path(sys.argv[1]).write_bytes(b'\xe9PCW1-RELEASE=13\x00'+bytes(range(256))*50)
PY
python3 tools/pack-pacman-ota.py "$tmp/image.bin" "$tmp/update.cwota" --version 13 --key "$tmp/test.key"
cp firmware/lib/cw-commons/CWOta.h "$tmp/"
"${CXX:-g++}" -std=c++11 -O2 -Wall -Wextra -I tests-pacman/host-ota -I "$tmp" tests-pacman/test_ota_receiver.cpp -lcrypto -o "$tmp/receiver"
"$tmp/receiver" "$tmp/update.cwota"
