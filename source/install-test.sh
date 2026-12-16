#!/bin/sh
# Exercise the installer with socket pairs in place of ALSA endpoints.
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cp *.c *.h "$d"
cd "$d"
sed -i 's/static void routes(void) {/static void routes(void);static void unusedRoutes(void) {/' midi.h
sed -i 's/static int attr(/static int attr(const char*,const char*);static int unusedAttr(/' vault.h
sed -i 's/open(route.node, O_RDWR | O_NONBLOCK | O_CLOEXEC)/dup(atoi(route.node))/g' midi.h vault.h
sed -i 's/open(route.node, O_RDWR | O_NONBLOCK | O_CLOEXEC)/dup(atoi(route.node))/g;s/static int updateNode(char node/static int updateNode(char*);static int unusedUpdateNode(char node/' normal.h
sed -i 's/open(node,O_RDWR|O_NONBLOCK|O_CLOEXEC)/dup(atoi(node))/g' install.h
cat > mock.c <<'CODE'
#define main appmain
#include "main.c"
#undef main
#include <sys/socket.h>
#include "vault_test.h"
static void routes(void){}
static int attr(const char*a,const char*b){return 1;}
static int updateFD;
static int updateNode(char *node){sprintf(node,"%d",updateFD);return 1;}
static Byte expected[32768], mockPackage[32788];
static void device(int fd,int fault){
 Byte b[520];
 if(fault>=7){
 for(int i=0;i<2;i++){
 assert(response(fd,17,b)==0);memset(b,0,27);
 strcpy((char*)b,(fault==8&&i)?"FM-1_100":"FM-1_920");answer(fd,17,b,27);}
 if(fault==8){assert(read(fd,b,1)==0);return;}
 assert(read(fd,b,6)==6&&!memcmp(b,"\360\042\044\065\177\367",6));
 Byte head[8]={1,0,0,0,0,0,2,0};answer(fd,48,head,8);
 assert(response(fd,48,b)==520&&!memcmp(b+8,expected,512));
 Byte check[8]={0,0,0,0,224,8,0,0};answer(fd,48,check,8);
 assert(response(fd,48,b)==16&&!memcmp(b+8,"success",8));
 if(fault==9){assert(read(fd,b,1)==0);return;}
 struct pollfd waitOTA={fd,POLLIN,0};assert(poll(&waitOTA,1,6000)==1);
 assert(response(fd,17,b)==0);memset(b,0,27);strcpy((char*)b,"ota-FM-1_900");answer(fd,17,b,27);
 } else for(int pass=0;pass<4;pass++){ if(fault==6&&pass==1)continue;
 assert(response(fd,18,b)==0);
 memset(b,0,sizeof b);memcpy(b,"MBOOT\1\1",7);b[12]=16;b[14]=0x14;b[15]=0x60;b[16]=0x85;
 memcpy(b+18,fault==1&&pass==2?"CHANGED!":"TEST-ID!",8);memcpy(b+28,"2.4",4);answer(fd,18,b,32);
 if(fault!=6&&(pass==1||pass==2)){
 if(fault==1&&pass==2)break;
 for(int j=0;j<(pass==1?4096:2048);j++){
 assert(response(fd,35,b)==8);assert(b[2]==(Byte)(j*2)&&b[3]==(Byte)((j%2048)/128));
 for(int i=0;i<512;i++)b[8+i]=(j+i)%256;
 if(fault==2&&pass==2){b[8]++;answer(fd,35,b,520);break;}
 answer(fd,35,b,520);}
 if(fault==2&&pass==2)break;
 if(pass==1&&fault==3)break;}
 }
 if(fault>0&&fault<=3){assert(read(fd,b,1)==0);return;}
 assert(read(fd,b,6)==6&&!memcmp(b,"\360\042\044\065\177\367",6));
 for(int j=0;j<128;j++){
 int sector=j<64?j:127-j;Byte req[8]={1,0,sector*2,0,0,0,2,0};
 if(fault==4)req[4]=254;
 answer(fd,48,req,8);
 if(fault==4){assert(read(fd,b,1)==0);return;}
 assert(response(fd,48,b)==520&&!memcmp(b,req,8)&&!memcmp(b+8,expected+512*sector,512));}
 if(fault==5)return;
 Byte end[8]={0,0,0,0,240,8,0,0};answer(fd,48,end,8);
 assert(response(fd,48,b)==16&&!memcmp(b+8,"success",8));
}
int main(void){
 bind_sdl();assert(!Init(1));mkdir("packages",0700);
 assert(!eligible("0xB36014","old","2.4")&&!eligible("0x856014","new","2.40")&&!eligible("","any","2.4"));
 assert(eligible("0x856014","new","2.4-release"));
 char path[128];Item*x=data;Info*m=info;strcpy(m->product,"FM-1_918");
 for(int i=0;i<16;i++)x->v[i]="mock";
 x->v[12]="new";x->v[10]="32788";
 for(int j=0;j<32768;j++){expected[j]=(j*29+j/251+9)%256;mockPackage[j+(j<940?j/47:20)]=expected[j];}x->own=1;
 memcpy(expected+2000,"FELUCCA-LOADER-1",16);memcpy(mockPackage+2020,expected+2000,16);
 for(int i=0;i<20;i++)mockPackage[48*i+47]=i<8?m->product[i]+i+1:125;
 FILE*f=fopen("pkg","wb");assert(fwrite(mockPackage,1,sizeof mockPackage,f)==sizeof mockPackage);fclose(f);Package fixture={0};assert(inspect("pkg",&fixture));strcpy(m->sha,fixture.hash);
 sprintf(path,"packages/%s.fwsc",m->sha);assert(!rename("pkg",path));
 for(int fault=0;fault<10;fault++){
 int pair[2];assert(!socketpair(AF_UNIX,SOCK_STREAM,0,pair));
 route.candidates=1;strcpy(route.product,"FM-1 Update");sprintf(route.node,"%d",pair[0]);
 if(fault>=7){strcpy(route.product,"M-VAVE FM-1");strcpy(route.path,"/mock/1-1");updateFD=pair[0];}
 fcntl(pair[0],F_SETFL,O_NONBLOCK);
 int pid=fork();assert(pid>=0);if(!pid){close(pair[0]);device(pair[1],fault);_exit(0);}
 close(pair[1]);openSwap(x);assert(swapState==PREPARE);assert(packageLen==sizeof expected&&!memcmp(packageBytes,expected,sizeof expected));
 if(fault>=7){
 x->v[12]="old";swapKeys('a');assert(swapState==PREPARE);x->v[12]="new";
 packageBytes[2000]=0;swapKeys('a');assert(swapState==PREPARE);packageBytes[2000]='F';
 swapKeys('a');assert(swapState==REVIEW&&!keepCopy&&direct==APP_CHECK);
 swapKeys('a');swapKeys('x');assert(swapState==REVIEW);
 swapKeys('>');swapKeys('x');
 while(swapState==RECHECK||swapState==SERVING){
 if(fault==9&&direct==WAIT_UPDATE)waitStart=GetTicks()-34000;
 swapTick();}
 assert(swapState==(fault==7?FINISHED:STOPPED));
 if(fault==7)assert(direct==APP_WRITE&&requests==129&&logSaved);
 }else{
 swapKeys('x');
 if(fault==6)swapKeys('>');
 swapKeys('a');assert(swapState==(fault==6?REVIEW:COPYING));
 while(swapState==COPYING)swapTick();
 assert(swapState==REVIEW&&(fault==6?!*original:sameBackup()));
 if(fault==3){f=fopen(original,"ab");fputc(42,f);fclose(f);}
 swapKeys('a');swapKeys('x');assert(swapState==REVIEW);swapKeys('>');swapKeys('x');
 while(swapState==RECHECK||swapState==SERVING)swapTick();
 assert(swapState==(fault&&fault!=6?STOPPED:FINISHED));
 if(fault==4||fault==5)assert(logSaved&&transferError);
 if(!fault||fault==6)assert(requests==129&&logSaved);}
 close(pair[0]);int status;waitpid(pid,&status,0);assert(!status);swapKeys('b');}
 f=fopen(path,"r+b");fputc(99,f);fclose(f);assert(!packageLoad(x));
 puts("PASS normal boot check, OTA handoff, ID change, timeout, package restrictions, 20-marker conversion and two-pass transfer, backup and skip flows, changed unit, changed bytes, damaged backup, range, disconnect and corrupt package");
 Quit();
}
CODE
cc -O1 mock.c sha256.c -o mock -lm -ldl
timeout 120 ./mock
