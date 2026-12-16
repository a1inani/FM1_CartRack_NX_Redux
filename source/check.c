// Standalone offline test. Run only in a throwaway directory.
#define main appmain
#include "main.c"
#undef main
#include <sys/socket.h>
#include "vault_test.h"
static void inquiry_test(void) {
  int pair[2];
  assert(!socketpair(AF_UNIX, SOCK_STREAM, 0, pair));
  pid_t child = fork();
  assert(child >= 0);
  if (!child) {
    close(pair[0]);
    unsigned char q[10], expected[] = {240, 0, 50, 69, 0, 0, 0, 64, 127, 247};
    assert(read(pair[1], q, 10) == 10 && !memcmp(q, expected, 10));
    unsigned char raw[34] = {0, 89, 17, 27}, p[44] = {240};
    memcpy(raw + 6, "FM-1_918", 8);
    unsigned acc = 0, bits = 0, n = 1;
    for (int j = 6; j < 33; j++)
      raw[33] -= raw[j];
    raw[33]--;
    for (int j = 0; j < 34; j++) {
      acc |= (unsigned)raw[j] << bits;
      bits += 8;
      while (bits >= 7) {
        p[n++] = acc & 127;
        bits -= 7;
        acc >>= 7;
      }
    }
    if (bits)
      p[n++] = acc;
    p[n++] = 247;
    assert(n == 41);
    assert(write(pair[1], p, 17) == 17);
    usleep(20000);
    assert(write(pair[1], p + 17, n - 17) == n - 17);
    usleep(50000);
    _exit(0);
  }
  close(pair[1]);
  fcntl(pair[0], F_SETFL, O_NONBLOCK);
  exchange(pair[0]);
  int status;
  waitpid(child, &status, 0);
  assert(!status && strstr(reply, "FM-1_918"));
  char id[32];
  unsigned char junk[40] = {0};
  assert(!decode(junk, 39, id) && !decode(junk, 38, id));
}
int main(void) {
  bind_sdl();
  assert(!Init(1));
  load();
  manifest();
  mkdir("packages", 0755);
  mkdir("inbox", 0755);
  inquiry_test();
  assert(!strcmp(observedID,"FM-1_918"));
  vault_test();
  for(unitIndex=0;unitIndex<4;unitIndex++){
    strcpy(summary,"Sample identity");
    strcpy(extra,"Test \"quotes\"");
    assert(appendObservation("identity",0,"FM-1"));
    assert(appendObservation("loader_hello",1,"FM-1 Update"));
  }
  unitIndex=1;assert(appendObservation("loader_hello",1,"FM-1 Update"));
  assert(appendObservation("identity_unknown",0,NULL));
  puts("PASS four labels, repeat observations and absent ID");
  unsigned char buf[1200] = {0};
  const char *id = "FM-1_918";
  for (int i = 0; i < 20; i++)
    buf[i * 48 + 47] = i < 8 ? id[i] + i + 1 : 125;
  FILE *f = fopen("inbox/local.fwsc", "wb");
  fwrite(buf, 1, sizeof buf, f);
  fclose(f);
  f = fopen("inbox/bad.fwsc", "wb");
  fputs("not firmware", f);
  fclose(f);
  imports();
  assert(total == 1 && !records[0].match);
  imports();
  assert(total == 1);
  assert(commit("inbox/local.fwsc", byid("felucca"), "local") == 2);
  char path[160];
  sprintf(path, "packages/%s.fwsc", records[0].hash);
  f = fopen(path, "ab");
  fputc(42, f);
  fclose(f);
  scan();
  assert(ignored == 1 && !total);
  puts("PASS: simulated MIDI exchange, split reply, malformed input, "
       "deduplication, SHA rejection and tamper detection");
  Quit();
}
