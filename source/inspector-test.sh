#!/bin/sh
# Exercise the actual Inspector with socket pairs in place of ALSA endpoints.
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
int main(void){
 bind_sdl();assert(!Init(1));
 recordScan();assert(reported==1&&strstr(summary,"No recognized"));
 route.candidates=2;recordScan();assert(strstr(summary,"Multiple"));
 route.candidates=1;
 for(int loader=0;loader<2;loader++){
 int pair[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,pair));
 strcpy(route.product,loader?"FM-1 Update":"FM-1");
 sprintf(route.node,"%d",pair[0]);
 fcntl(pair[0],F_SETFL,O_NONBLOCK);
 int pid=fork();assert(pid>=0);
 if(!pid){
 close(pair[0]);Byte b[520]={0};
 if(loader){
 assert(response(pair[1],18,b)==0);
 memcpy(b,"MBOOT\1\1",7);b[12]=16;b[14]=0x14;b[15]=0x60;b[16]=0x85;
 memcpy(b+18,"TEST-ID!",8);memcpy(b+28,"2.4",4);answer(pair[1],18,b,32);
 }else{
 Byte q[10];assert(read(pair[1],q,10)==10&&q[3]==0x45);
 memcpy(b,"FM-1_918",8);answer(pair[1],17,b,27);}
 usleep(100000);assert(read(pair[1],b,1)==0);_exit(0);}
 close(pair[1]);recordScan();close(pair[0]);
 assert(reported==1&&!ready&&reader<0);
 assert(strstr(summary,loader?"M-Bootloader 2.4":"FM-1_918"));
 int status;waitpid(pid,&status,0);assert(!status);
 }
 Quit();
}
CODE
cc -O1 mock.c sha256.c -o mock -lm -ldl
timeout 10 ./mock
python3 - <<'PY'
import json
rows=list(map(json.loads,open("FM1-Inventory.jsonl")))
assert [r['result'] for r in rows]==['unmatched','unmatched','identity','loader_hello']
assert rows[-1]['jedec']=='0x856014' and rows[-2]['observed_identity']=='FM-1_918'
print('PASS Inspector from inquiry to report, no flash commands')
PY
