#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
lib=firmware/lib/cw-cf-0x05
python3 - "$lib/Clockface.h" "$tmp/map.inc" <<'PY'
import re,sys,pathlib
src=pathlib.Path(sys.argv[1]).read_text()
m=re.search(r'_MAP_CONST\[12\]\[12\]\s*=\s*(\{.*?\})\s*;',src,re.S)
assert m
pathlib.Path(sys.argv[2]).write_text(m.group(1))
PY
cxx="${CXX:-g++}"
for test in test_fuite test_labyrinthe test_personnalites test_chasse; do
    "$cxx" -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
      -I "$lib" -I "$tmp" "tests-pacman/$test.cpp" -o "$tmp/$test"
    "$tmp/$test"
done
"$cxx" -std=c++11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
  -I tests-pacman/host -I firmware/lib/cw-gfx-engine -I "$lib" -I "$tmp" \
  "$lib/ghost.cpp" tests-pacman/test_fantomes_mouvement.cpp -o "$tmp/test_fantomes_mouvement"
"$tmp/test_fantomes_mouvement"
