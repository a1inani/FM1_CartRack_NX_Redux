#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export CARTRACK_SAVE_ROOT="$tmp/Mock Share/saves"
export SDL_VIDEODRIVER=dummy
cat > "$tmp/test.c" <<'CODE'
#define main cartmain
#include "main.c"
#undef main
int main(void) {
 if(getenv("MAKE_FIXTURE")){char *args[]={"app","--selftest",NULL};return cartmain(2,args);}
 load();manifest();scan();listfiles();
 assert(count==485 && m==9 && view==1 && hub[0]->fav);
 assert(saves.gl_pathc==1 && verifyfile(saves.gl_pathv[0]));
 assert(strlen(info[0].sha)==64);
 assert(access("packages/marker",F_OK)==0 && access("inbox/marker",F_OK)==0);
 return 0;
}
CODE
cc -O1 -Isource "$tmp/test.c" source/sha256.c -o "$tmp/native" -lm -ldl
install_test_port() {
 cp -R ports "$tmp/ports"
 cp "$tmp/native" "$tmp/ports/cartrack/cartrack-arm64"
}
install_test_port
MAKE_FIXTURE=1 sh "$tmp/ports/CartRack.sh"
dest="$CARTRACK_SAVE_ROOT/cartrack"
test ! -e "$tmp/ports/cartrack/state.txt"
touch "$dest/packages/marker" "$dest/inbox/marker"
cp -R "$dest" "$tmp/reference"
rm -rf "$tmp/ports"
install_test_port
sh "$tmp/ports/CartRack.sh"
diff -r "$tmp/reference" "$dest"
for part in state.txt vault packages inbox; do cp -R "$dest/$part" "$tmp/ports/cartrack/"; done
export CARTRACK_SAVE_ROOT="$tmp/legacy"
sh "$tmp/ports/CartRack.sh"
cmp "$dest/state.txt" "$CARTRACK_SAVE_ROOT/cartrack/state.txt"
diff -r "$dest/vault" "$CARTRACK_SAVE_ROOT/cartrack/vault"
echo invalid > "$tmp/ports/cartrack/state.txt"
sh "$tmp/ports/CartRack.sh"
echo 'PASS fresh launch, clean reinstall, Vault integrity, preferences, package and inbox retention, one-time migration'
