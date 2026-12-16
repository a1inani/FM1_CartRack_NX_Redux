#!/bin/sh
set -eu
export COPYFILE_DISABLE=1
dest=${1:-}
if [ -z "$dest" ]; then
 dest=$(/usr/bin/osascript -e 'POSIX path of (choose folder with prompt "Quit CartRack first. Choose the Brick share or its roms/ports folder.")')
fi
dest=${dest%/}
if [ -d "$dest/roms/ports" ]; then dest="$dest/roms/ports"; fi
case "$dest" in */roms/ports) ;; *) echo "Select the existing roms/ports folder."; exit 1;; esac
dest=$(cd "$dest" && pwd)
cd "$(dirname "$0")"
src=$(pwd)
echo 'Verifying CartRack v0.14.0 package'
cd ports
shasum -a 256 -c ../SHA256SUMS
mkdir -p "$dest/cartrack"
tmp=''
trap 'if [ -n "$tmp" ]; then rm -f "$tmp"; fi' EXIT
count=0
for f in cartrack/catalog.tsv cartrack/manifest.tsv cartrack/font.ttf cartrack/FONT-LICENSE.txt cartrack/start.bmp cartrack/shelf.bmp cartrack/cartrack-arm64 CartRack.sh; do
 out="$dest/$f"
 [ ! -d "$out" ] || exit 1
 if ! cmp -s "$f" "$out"; then
   echo "Updating $f"
   tmp=$(mktemp "$out.XXXXXX")
   cat "$f" > "$tmp"
   cmp "$f" "$tmp"
   mv -f "$tmp" "$out"
   tmp=''
   count=$((count+1))
 fi
 case "$f" in *.sh|*arm64) chmod +x "$out" || echo 'Check mount permissions if launch fails.';; esac
done
echo "Checking installed files in $dest"
cd "$dest"
shasum -a 256 -c "$src/SHA256SUMS"
echo "CartRack v0.14.0 verified ($count files changed). Relaunch from Ports and check v0.14.0 beside the logo."
