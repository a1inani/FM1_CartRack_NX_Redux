#!/bin/sh
# Synthetic bytes. No distribution of firmware, MIDI access or device reads.
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cat > "$tmp/verify.c" <<'CODE'
#define main appmain
#include "main.c"
#undef main
#include <sys/socket.h>
#include "vault_test.h"
int main(void){
 bind_sdl();assert(!Init(1));
 Item*x=data;
 for(int i=0;i<16;i++)x->v[i]="fixture";
 x->v[10]="612216";
 FILE*f=fopen("expected","rb");
 static Byte expected[612196];
 assert(f&&fread(expected,1,sizeof expected,f)==sizeof expected);fclose(f);
 f=fopen("hash","r");assert(f&&fscanf(f,"%64s",info->sha)==1);fclose(f);
 strcpy(info->product,"FM-1_918");
 assert(packageLoad(x)&&packageLen==sizeof expected&&!memcmp(expected,packageBytes,sizeof expected));
 int pair[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,pair));
 unsigned offsets[]={0,46,47,48,939,940,959,960,0x4000,612196-512,612195,612196};
 for(unsigned i=0;i<sizeof offsets/sizeof *offsets;i++){
 unsigned a=offsets[i],n=a>=612195?1:512;
 Byte req[8]={0,a,a>>8,a>>16,a>>24,n,n>>8,0},resp[520];
 answer(pair[1],48,req,8);
 if(a==612196){assert(serveBlock(pair[0])<0);break;}
 assert(serveBlock(pair[0])==0);
 assert(response(pair[1],48,resp)==8+n&&!memcmp(req,resp,8)&&!memcmp(resp+8,expected+a,n));}
 puts("PASS Felucca-size synthetic image: every byte, marker boundaries, tail and bounds");
}
CODE
cc -I. "$tmp/verify.c" sha256.c -o "$tmp/check" -lm -ldl
cd "$tmp"
python3 - <<'PY'
import hashlib,random,pathlib
r=random.Random(1)
logical=r.randbytes(612196)
raw=bytearray(logical)
for i in range(20):
 raw.insert(48*i+47, b'FM-1_918'[i]+i+1 if i<8 else 125)
h=hashlib.sha256(raw).hexdigest()
pathlib.Path("packages").mkdir()
pathlib.Path("packages/"+h+".fwsc").write_bytes(raw)
pathlib.Path('expected').write_bytes(logical)
pathlib.Path('hash').write_text(h)
PY
./check
