#!/bin/sh
set -eu
cd "$(dirname "$0")/../ports/cartrack"
tmp=$(mktemp -d)
cc -O1 ../../source/main.c ../../source/sha256.c -o "$tmp/cart-native" -lm -ldl
cp *.bmp font.ttf catalog.tsv manifest.tsv "$tmp/"
(cd "$tmp" && SDL_VIDEODRIVER=dummy ./cart-native --selftest)
cc -O1 ../../source/check.c ../../source/sha256.c -o "$tmp/cr-check" -lm -ldl
mkdir "$tmp/fixtures"; cp *.tsv "$tmp/fixtures/"
(cd "$tmp/fixtures" && ../cr-check)
python3 ../../source/test-passports.py "$tmp"
echo "Self-test screenshots in $tmp"
python3 -m ziglang cc -target aarch64-linux-gnu.2.17 -O2 -s ../../source/main.c ../../source/sha256.c -o cartrack-arm64 -lm -ldl
