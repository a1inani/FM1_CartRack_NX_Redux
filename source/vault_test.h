static void answer(int fd, int cmd, Byte *b, int n) {
  Byte raw[527] = {0, 89, cmd, n, n >> 8, 0}, out[640];
  Byte sum = 0;
  for (int i = 0; i < n; i++) {
    raw[6 + i] = b[i];
    sum += b[i];
  }
  raw[6 + n] = ~sum;
  int len = pack7(raw, n + 7, out);
  assert(write(fd, out, len) == len);
}
static void vault_test(void) {
  int f[2];
  assert(!socketpair(AF_UNIX, SOCK_STREAM, 0, f));
  pid_t pid = fork();
  assert(pid >= 0);
  if (!pid) {
    close(f[0]);
    Byte body[520] = {0};
    assert(response(f[1], 18, body) == 0);
    memcpy(body, "MBOOT\1\1", 7);
    body[12] = 16;
    body[14]=0x14;body[15]=0x60;body[16]=0x85;
    memcpy(body+18,"TEST-ID!",8);
    memcpy(body + 28, "test", 5);
    answer(f[1], 18, body, 33);
    for (int j = 0; j < 4097; j++) {
      assert(response(f[1], 35, body) == 8);
      unsigned ad = body[1] + 256 * body[2] + 65536 * body[3];
      assert(body[0] == 0 && ad == (j % 2048) * 512 && body[5] == 0 &&
             body[6] == 2 && body[7] == 0);
      for (int i = 0; i < 512; i++)
        body[i + 8] = (i + j) % 256;
      if (j == 4096)
        body[9] ^= 1;
      answer(f[1], 35, body, 520);
    }
    usleep(100000);
    _exit(0);
  }
  close(f[1]);
  char ver[64];
  assert(hello(f[0], ver) && !strcmp(ver, "test"));
  assert(!strcmp(flashModel,"0x856014") && strlen(seen)==64 && !strcmp(bootVersion,"test"));
  for (int j = 0; j < 4096; j++)
    assert(chunk(f[0], j));
  assert(!chunk(f[0], 2048));
  close(f[0]);
  int status;
  waitpid(pid, &status, 0);
  assert(!status);
  assert(storeimage() && storeimage() && saves.gl_pathc == 2);
  assert(verifyfile(saves.gl_pathv[0]));
  FILE *z = fopen(saves.gl_pathv[0], "ab");
  assert(z);
  fputc(7, z);
  fclose(z);
  assert(!verifyfile(saves.gl_pathv[0]));
  memset(imagebuf, 255, CAP);
  assert(!storeimage());
  puts("PASS simulated full double read, mismatch, unique saves, bad file, "
       "erased image");
}
