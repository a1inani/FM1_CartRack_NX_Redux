#!/bin/sh
# Package only named runtime assets. Never recurse through a live port.
set -eu
cd "$(dirname "$0")/.."
v=$(sed -n 's/^#define RELEASE "\(.*\)"/\1/p' source/main.c)
test -n "$v"
grep -Fq "CartRack v$v verified" Update-CartRack.command
test -f ports/cartrack/cartrack-arm64
strings ports/cartrack/cartrack-arm64 | grep -Fxq "v$v"
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
mkdir -p "$stage/ports/cartrack" "$stage/docs/images" dist
cp ports/CartRack.sh "$stage/ports/"
for f in catalog.tsv manifest.tsv start.bmp shelf.bmp font.ttf FONT-LICENSE.txt cartrack-arm64; do
  cp "ports/cartrack/$f" "$stage/ports/cartrack/"
done
cp Update-CartRack.command NOTICE.md CHANGELOG.md CONTRIBUTING.md "$stage/"
cp docs/GUIDE.md "$stage/docs/"
cp docs/images/install.png "$stage/docs/images/"
mkdir "$stage/source"
cp source/HARDWARE.md "$stage/source/"
cp docs/START.txt "$stage/START-HERE.txt"
(cd "$stage/ports" && shasum -a 256 cartrack/* CartRack.sh > ../SHA256SUMS)
python3 - "$stage" "$v" <<'PY'
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import sys, hashlib
base=Path(sys.argv[1])
dest=Path('dist')/f'CartRack-{sys.argv[2]}-Knulli-arm64.zip'
with ZipFile(dest,'w',ZIP_DEFLATED) as z:
    for f in sorted(base.rglob('*')):
        if f.is_file():
            z.write(f,f.relative_to(base))
dest.with_suffix('.zip.sha256').write_text(hashlib.sha256(dest.read_bytes()).hexdigest()+'  '+dest.name+'\n')
print(dest)
PY
