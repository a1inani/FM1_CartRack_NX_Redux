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
knulli="$stage/knulli"
nxredux="$stage/nx-redux"
pak="$nxredux/Tools/tg5040/CartRack.pak"
mkdir -p "$knulli/ports/cartrack" "$knulli/docs/images" "$pak" \
  "$nxredux/docs/images" "$nxredux/source" dist
cp ports/CartRack.sh "$knulli/ports/"
for f in catalog.tsv manifest.tsv start.bmp shelf.bmp font.ttf FONT-LICENSE.txt cartrack-arm64; do
  cp "ports/cartrack/$f" "$knulli/ports/cartrack/"
  cp "ports/cartrack/$f" "$pak/"
done
cp nx-redux/launch.sh nx-redux/cacert.pem "$pak/"
chmod +x "$pak/launch.sh" "$pak/cartrack-arm64"
cp Update-CartRack.command NOTICE.md CHANGELOG.md CONTRIBUTING.md "$knulli/"
cp nx-redux/INSTALL.txt CHANGELOG.md NOTICE.md CONTRIBUTING.md "$nxredux/"
cp docs/GUIDE.md "$knulli/docs/"
cp docs/GUIDE.md "$nxredux/docs/"
cp docs/images/install.png "$knulli/docs/images/"
cp docs/images/install.png "$nxredux/docs/images/"
mkdir "$knulli/source"
cp source/HARDWARE.md "$knulli/source/"
cp source/HARDWARE.md "$nxredux/source/"
cp docs/START.txt "$knulli/START-HERE.txt"
(cd "$knulli/ports" && shasum -a 256 cartrack/* CartRack.sh > ../SHA256SUMS)
python3 - "$knulli" "$nxredux" "$v" <<'PY'
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import sys, hashlib
version=sys.argv[3]
for platform, base in (('Knulli-arm64', Path(sys.argv[1])),
                       ('NX-Redux-tg5040', Path(sys.argv[2]))):
    dest=Path('dist')/f'CartRack-{version}-{platform}.zip'
    with ZipFile(dest,'w',ZIP_DEFLATED) as z:
        for f in sorted(base.rglob('*')):
            if f.is_file():
                z.write(f,f.relative_to(base))
    dest.with_suffix('.zip.sha256').write_text(
        hashlib.sha256(dest.read_bytes()).hexdigest()+'  '+dest.name+'\n')
    print(dest)
PY
