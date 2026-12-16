#!/bin/sh
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cp *.c *.h "$d"
cd "$d"
sed -i 's|/sys/class/sound/|sound/|' normal.h
mkdir -p sound 1-1/1-1:1.0/card2 1-1/1-1.2/1-1.2:1.0/card3 1-10/1-10:1.0/card4
ln -s ../1-1/1-1.2/1-1.2:1.0/card3 sound/midiC3D0
ln -s ../1-10/1-10:1.0/card4 sound/midiC4D0
cat > port.c <<'CODE'
#define main appmain
#include "main.c"
#undef main
int main(void){
 char node[160];
 assert(realpath("1-1",runningPort.path));
 assert(updateNode(node)==0);
 assert(!symlink("../1-1/1-1:1.0/card2","sound/midiC2D0"));
 assert(updateNode(node)==1&&!strcmp(node,"/dev/snd/midiC2D0"));
 assert(!symlink("../1-1/1-1:1.0/card2","sound/midiC2D1"));
 assert(updateNode(node)==2);
 puts("PASS port match, unrelated port and downstream USB exclusion, ambiguity");
}
CODE
cc -O1 port.c sha256.c -o port -lm -ldl
./port
