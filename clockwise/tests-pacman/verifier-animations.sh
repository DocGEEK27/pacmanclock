#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
lib=firmware/lib
gfx="${GFX_INCLUDE_DIR:-firmware/.pio/libdeps/esp32dev/Adafruit GFX Library}"
test -f "$gfx/gfxfont.h" || { echo "Compiler une fois dans PlatformIO, ou definir GFX_INCLUDE_DIR." >&2; exit 1; }
"${CXX:-g++}" -std=c++11 -O2 -fsanitize=undefined -fno-sanitize-recover=all \
 -I tests-pacman/host-clock -I "$gfx" -I "$lib/cw-cf-0x05" -I "$lib/cw-gfx-engine" \
 tests-pacman/test_animations.cpp "$lib/cw-cf-0x05/"{Clockface.cpp,ghost.cpp,pacman.cpp} \
 "$lib/cw-gfx-engine/Locator.cpp" -o "$tmp/animations"
"$tmp/animations"
for period in 75 82 100 125; do
  echo "Simulation 30 minutes, pas de $period ms"
  "$tmp/animations" stats "$period"
done
