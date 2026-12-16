#!/bin/sh
# Exercise the restore path with socket pairs in place of ALSA endpoints.
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cp *.c *.h "$d"
cd "$d"
sed -i 's/static void routes(void) {/static void routes(void);static void unusedRoutes(void) {/' midi.h
sed -i 's/static int attr(/static int attr(const char*,const char*);static int unusedAttr(/' vault.h
sed -i 's/open(route.node, O_RDWR | O_NONBLOCK | O_CLOEXEC)/dup(atoi(route.node))/g' midi.h vault.h
cat > mock.c <<'CODE'
#define main appmain
#include "main.c"
#undef main
#include <sys/socket.h>
#include "vault_test.h"
static void routes(void){}
static int attr(const char*a,const char*b){return 1;}
static Byte live[CAP],src[CAP];
static void simulate(int fd,int compare,int wrong,int direct){
 Byte b[520]={0};
 for(int pass=0;pass<(compare?2:4);pass++){
 assert(response(fd,18,b)==0);
 memset(b,0,sizeof b);memcpy(b,"MBOOT\1\1",7);b[12]=16;b[14]=0x14;b[15]=0x60;b[16]=0x85;
 memcpy(b+18,wrong?"WRONG-ID":"TEST-ID!",8);memcpy(b+28,"2.4",4);answer(fd,18,b,32);
 if(wrong){assert(read(fd,b,1)==0);return;}
 if(pass==1||pass==2){
 for(int j=0;j<((pass==1&&!compare&&!direct)?4096:2048);j++){
 assert(response(fd,35,b)==8);assert(b[2]==(Byte)(j*2)&&b[3]==(Byte)((j%2048)/128));
 memcpy(b+8,live+(j%2048)*512,512);answer(fd,35,b,520);}
 }}
 if(compare){assert(read(fd,b,1)==0);return;}
 assert(read(fd,b,6)==6&&!memcmp(b,"\360\042\044\065\177\367",6));
 FILE*f=fopen("wire","wb");assert(f);
 for(int pass=0;pass<2;pass++){
 for(unsigned a=0;a<144+0xff000;a+=512){
 unsigned n=144+0xff000-a;if(n>512)n=512;
 Byte req[8]={0,a,a>>8,a>>16,0,n,n>>8,0};answer(fd,48,req,8);
 assert(response(fd,48,b)==8+n&&!memcmp(req,b,8));
 if(!pass)assert(fwrite(b+8,1,n,f)==n);
 if(a>=144+0x4000)assert(!memcmp(b+8,src+a-144,n));}}
 fclose(f);
 Byte end[8]={0,0,0,0,240,8,0,0};answer(fd,48,end,8);
 assert(response(fd,48,b)==16&&!memcmp(b+8,"success",8));
}
int main(void){
 bind_sdl();assert(!Init(1));assert(xmodem((Byte*)"123456789",9)==0x31c3);
 for(int j=0;j<CAP;j++)src[j]=(j*31+j/247)%256;
 little16(src+APP_START,xmodem(src+APP_START+2,30));encBytes(src+APP_START,32,0x980f);
 memcpy(live,src,CAP);live[0x95100]^=1;live[0xfefff]^=37;
 memcpy(imagebuf,src,CAP);fingerprint((Byte*)"TEST-ID!",seen);
 assert(storeimage());char path[256];strcpy(path,lastCapture);
 opensessions(NULL);assert(nlinks==1);
 for(int run=0;run<5;run++){
 int pair[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,pair));route.candidates=1;strcpy(route.product,"FM-1 Update");
 sprintf(route.node,"%d",pair[0]);fcntl(pair[0],F_SETFL,O_NONBLOCK);
 if(run==4)memcpy(live,src,CAP);
 int pid=fork();assert(pid>=0);if(!pid){close(pair[0]);simulate(pair[1],run!=2&&run!=3,run==0,run==3);_exit(0);}
 close(pair[1]);openTape();assert(swapState==PREPARE&&!keepCopy);swapKeys('>');assert(!keepCopy);
 swapKeys(run==2?'x':run==3||run==4?'a':'y');
 while(swapState==COMPARING||swapState==COPYING)swapTick();
 if(run==0)assert(swapState==STOPPED&&strstr(swapInfo,"Different"));
 else if(run!=2&&run!=3)assert(swapState==COMPARED&&changedSectors==(run==1?2:0));
 else{
 assert(swapState==REVIEW&&changedSectors==2);assert(run==2?(keepCopy&&sameBackup()&&strcmp(original,path)):(!keepCopy&&!*original));
 imagebuf[0]^=1;assert(!prepareMember());imagebuf[0]^=1;
 imagebuf[APP_END]^=1;assert(!prepareMember());imagebuf[APP_END]^=1;
 swapKeys('x');assert(swapState==REVIEW);swapKeys('>');swapKeys('x');
 while(swapState==RECHECK||swapState==SERVING)swapTick();
 assert(swapState==FINISHED&&(run==3||sameBackup())&&verifyfile(path));}
 close(pair[0]);int status;waitpid(pid,&status,0);assert(!status);swapKeys('b');assert(tapes()&&!strcmp(sourcefile(pick),path));}
 assert(nlinks==2);
 FILE*f=fopen(path,"ab");fputc(0,f);fclose(f);openTape();assert(swapState==STOPPED);
 Quit();
}
CODE
cc -O1 mock.c sha256.c -o mock -lm -ldl
timeout 120 ./mock
python3 - <<'PY'
from pathlib import Path
import binascii,struct
def decode(s,key=65535):
 out=bytearray()
 for x in s:
  out.append(x^(key&255))
  key=((key<<1)^([0,4129][key>>15]))&65535
 return out
def crc(b):return binascii.crc_hqx(b,0)
assert decode(bytes(32)).hex()=='ffdf9f1f1f3e7cf8f0c1a367cebd5b970f1e3c78d183274e9c1913264c983060'
w=Path('wire').read_bytes();h=decode(w[:64]);e=decode(w[64:144])
assert struct.unpack_from('<HHIH',h)==(crc(h[2:]),crc(w[64:144]),len(w),1)
assert struct.unpack_from('<HHHxxII',e)==(0,0,crc(w[144:]),144,0xff000)
assert e[64:74]==b'flash.bin\0'
src=next(Path('vault').glob('*Original*/flash.bin')).read_bytes()[:1048576]
live=next(Path('vault').glob('*Before-restore*/flash.bin')).read_bytes()
assert w[144:144+16384]==b'\xff'*16384
assert live[:16384]+w[144+16384:]+live[0xff000:]==src
assert src!=live
print("PASS restore, rollback, wrong device, protected bytes, compare, tamper, independent UFW decoding and simulated full-image equality")
PY
