// Classic two-stage M-UPGRADE install only. No raw images, resume or fallback.
// Protocol reference: hugelton/felucca-bsp tools/fm1_install.py.
enum DirectPhase { OFFLINE_INSTALL, APP_CHECK, WAIT_UPDATE, APP_WRITE };
static enum DirectPhase direct;
static Route runningPort;
static char runningID[28];
static U waitStart, nextProbe;
static int normalPackage(void) {
  const char *tag = targetCart->v[12];
  return !restoring && (!strcmp(tag,"new") || !strcmp(tag,"any")) &&
         memmem(packageBytes,packageLen,"FELUCCA-LOADER-1",16);
}
static int askModel(int fd, char id[28], int updater) {
  const Byte q[] = {240,0,50,69,0,0,0,64,127,247};
  Byte body[520];
  if (write(fd,q,sizeof q)!=sizeof q || response(fd,17,body)!=27) return 0;
  memcpy(id,body,27);
  id[27]=0;
  const char *prefix=updater?"ota-FM-1_":"FM-1_";
  size_t n=strlen(prefix);
  if (strncmp(id,prefix,n) || !id[n]) return 0;
  for (;id[n];n++) if (!isdigit((unsigned char)id[n])) return 0;
  return 1;
}
// Only consider MIDI nodes on the original USB device path. The card index
// and product string can both change across the updater's reboot.
static int updateNode(char node[160]) {
  glob_t g={0};
  int matches=0;
  glob("/sys/class/sound/midiC*D*",0,NULL,&g);
  size_t n=strlen(runningPort.path);
  for(size_t i=0;i<g.gl_pathc;i++){
    char path[PATH_MAX];
    if (!n || !realpath(g.gl_pathv[i],path) ||
        strncmp(path,runningPort.path,n) || path[n]!='/' ||
        strncmp(path+n+1,strrchr(runningPort.path,'/')+1,
                strlen(strrchr(runningPort.path,'/')+1)) ||
        path[n+1+strlen(strrchr(runningPort.path,'/')+1)]!=':') continue;
    snprintf(node,160,"/dev/snd/%s",strrchr(g.gl_pathv[i],'/')+1);
    matches++;
  }
  globfree(&g);
  return matches;
}
static int normalOpen(void) {
  routes();
  if(route.candidates!=1 || !route.path[0] || !strcmp(route.product,"FM-1 Update")) return 0;
  runningPort=route;
  reader=open(route.node, O_RDWR | O_NONBLOCK | O_CLOEXEC);
  if(reader<0 || !askModel(reader,runningID,0)) return 0;
  routes();
  return !memcmp(&runningPort,&route,sizeof route);
}
static int stillRunning(void) {
  char id[28];
  routes();
  return !memcmp(&runningPort,&route,sizeof route) && reader>=0 &&
         askModel(reader,id,0) && !strcmp(id,runningID);
}
static int beginClassic(void) {
  const Byte start[]={240,34,36,53,127,247};
  if(write(reader,start,sizeof start)!=sizeof start) return 0;
  Delay(2000);
  return 1;
}
