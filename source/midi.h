// Explicit device screen inquiry only. Never send a loader, packet payload or
// flash command.
#include <poll.h>
typedef struct {
  char node[160], product[160], path[PATH_MAX];
  int candidates;
} Route;
static Route route;
static char observedID[32];
static char reply[128] = "Press A to request identity";
static void routes(void) {
  Route r = {0};
  glob_t g = {0};
  glob("/sys/class/sound/midiC*D*", 0, NULL, &g);
  for (size_t i = 0; i < g.gl_pathc; i++) {
    char buf[PATH_MAX];
    if (!realpath(g.gl_pathv[i], buf))
      continue;
    for (int d = 0; d < 10; d++) {
      char *end = strrchr(buf, '/');
      if (!end)
        break;
      *end = 0;
      char path[PATH_MAX + 16], prod[160];
      snprintf(path, sizeof path, "%s/product", buf);
      FILE *f = fopen(path, "r");
      if (!f)
        continue;
      int ok = fgets(prod, sizeof prod, f) != NULL;
      fclose(f);
      if (!ok)
        break;
      prod[strcspn(prod, "\r\n")] = 0;
      if (strcasestr(prod, "infekt-fm1") || strcasestr(prod, "fm-1")) {
        r.candidates++;
        snprintf(r.node, sizeof r.node, "/dev/snd/%s",
                 strrchr(g.gl_pathv[i], '/') + 1);
        strcpy(r.product, prod);
        strcpy(r.path, buf);
      }
      break;
    }
  }
  globfree(&g);
  if (memcmp(&route, &r, sizeof r))
    strcpy(reply, "Press A to request identity");
  route = r;
}
static int decode(const unsigned char *p, int n, char *out) {
  if (n != 39)
    return 0;
  unsigned acc = 0, bits = 0;
  unsigned char raw[34] = {0};
  int j = 0;
  for (int i = 0; i < n; i++) {
    if (p[i] > 127)
      return 0;
    acc |= (unsigned)p[i] << bits;
    bits += 7;
    if (bits >= 8) {
      raw[j++] = acc & 255;
      acc >>= 8;
      bits -= 8;
    }
  }
  if (j != 34 || raw[0] || raw[1] != 0x59 || raw[2] != 0x11)
    return 0;
  int len = 0;
  while (len < 27 && raw[6 + len]) {
    if (!isprint(raw[6 + len]))
      return 0;
    len++;
  }
  memcpy(out, raw + 6, len);
  out[len] = 0;
  char *sep = strrchr(out, '_');
  if (!sep || sep == out || !sep[1])
    return 0;
  for (sep++; *sep; sep++)
    if (!isdigit((unsigned char)*sep))
      return 0;
  return 1;
}
static void exchange(int fd) {
  const unsigned char request[] = {0xf0, 0, 0x32, 0x45, 0,
                                   0,    0, 0x40, 0x7f, 0xf7};
  unsigned char buf[256], packet[64];
  int n = -1;
  for (int k = 0; k < 4 && read(fd, buf, sizeof buf) > 0; k++) {
  }
  if (write(fd, request, sizeof request) != (ssize_t)sizeof request) {
    strcpy(reply, "Could not send identity request");
    close(fd);
    return;
  }
  strcpy(reply, "No identity reply / unsupported");
  U start = GetTicks();
  while (GetTicks() - start < 1200) {
    struct pollfd pf = {fd, POLLIN, 0};
    if (poll(&pf, 1, 50) < 0 || pf.revents & (POLLERR | POLLHUP | POLLNVAL))
      break;
    if (!(pf.revents & POLLIN))
      continue;
    int z = read(fd, buf, sizeof buf);
    for (int j = 0; j < z; j++) {
      unsigned char c = buf[j];
      if (c >= 248)
        continue;
      if (c == 240) {
        n = 0;
        continue;
      }
      if (c == 247) {
        char id[32];
        if (decode(packet, n, id)) {
          strcpy(observedID,id);int matches = 0;
          Item *x = NULL;
          for (int k = 0; k < count; k++)
            if (!strcmp(info[k].product, id)) {
              matches++;
              x = data + k;
            }
          snprintf(reply, sizeof reply, "%s   /   %s", id,
                   matches == 1 ? x->v[1]
                   : matches    ? "Shared ID"
                                : "Unlisted ID");
          if(!strcasecmp(route.product,"InfeKt-FM1") && strlen(id)==13 && !strncmp(id,"FM-1_49",7)){
            int major,minor,patch;
            Item*entry=byid("infekt");
            if(entry && sscanf(id+7,"%2d%2d%2d",&major,&minor,&patch)==3)
              snprintf(reply,sizeof reply,"InfeKt %s%d.%d.%d  /  Catalog %.24s  /  %s",
                (!strcmp(id,"FM-1_49011908")||!strcmp(info[entry-data].product,id))?"":"~",
                major,minor,patch,entry->v[4],id);
          }
          if(!strcmp(id,"FM-1_901"))snprintf(reply,sizeof reply,"Shared or ambiguous ID / confirm by cartridge");
          if(!strcasecmp(route.product,"LOOM-8 FM-1"))snprintf(reply,sizeof reply,"LOOM-8 suggested by USB / version unknown");
          fprintf(stderr, "Identity response: %s\n", reply);
          close(fd);
          return;
        }
        n = -1;
        continue;
      }
      if (c > 127 || n >= 64)
        n = -1;
      else if (n >= 0)
        packet[n++] = c;
    }
  }
  close(fd);
  fprintf(stderr, "%s\n", reply);
}
static void query(void) {
  routes();
  if (route.candidates != 1) {
    strcpy(reply, "Need one identified FM-1 endpoint");
    return;
  }
  Route before = route;
  int fd = open(route.node, O_RDWR | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0) {
    strcpy(reply, "MIDI busy or unavailable");
    return;
  }
  routes();
  if (memcmp(&route, &before, sizeof route)) {
    close(fd);
    strcpy(reply, "Connection changed");
    return;
  }
  exchange(fd);
}
