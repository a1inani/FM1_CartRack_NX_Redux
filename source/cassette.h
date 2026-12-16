// In-memory logical update for a private, same-device FM-1 cassette.
// M-Bootloader SPEC 5.1, package format and 11.6. Never emit a .fwsc
// or offer this data to a running firmware, ROM or stock updater.
enum { APP_START = 0x4000, APP_END = 0xff000, MEMBER = 144 };
static int restoring, changedSectors;
static Byte cassette[CAP];
static char tapePath[PATH_MAX], tapeHash[65], tapeUnit[65], tapeTitle[256];
static unsigned short xmodem(const Byte *p, size_t n) {
  unsigned short crc = 0;
  while (n--) {
    crc ^= (unsigned)*p++ << 8;
    for (int i = 0; i < 8; i++)
      crc = (crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0);
  }
  return crc;
}
static void encBytes(Byte *p, size_t n, unsigned short state) {
  while (n--) {
    *p++ ^= (Byte)state;
    state = (state << 1) ^ ((state & 0x8000) ? 0x1021 : 0);
  }
}
static void little16(Byte *p, unsigned v) {
  p[0] = v;
  p[1] = v >> 8;
}
static void little32(Byte *p, unsigned v) {
  little16(p, v);
  little16(p + 2, v >> 16);
}
static int validApp(const Byte *image) {
  Byte first[32];
  memcpy(first, image + APP_START, sizeof first);
  encBytes(first, 32, 0x980f);
  return xmodem(first + 2, 30) == (first[0] | first[1] << 8);
}
static int readCassette(int pin) {
  char id[65], sum[65], fromMemory[65];
  if (!verifyfile(tapePath) || !getunit(tapePath, id) || !digest(tapePath, sum))
    return 0;
  if (!pin && (strcmp(id, tapeUnit) || strcmp(sum, tapeHash)))
    return 0;
  int fd = open(tapePath, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
  if (fd < 0)
    return 0;
  struct stat st;
  int ok = !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size == CAP;
  size_t at = 0;
  while (ok && at < CAP) {
    ssize_t got = read(fd, cassette + at, CAP - at);
    if (got <= 0)
      ok = 0;
    else
      at += got;
  }
  close(fd);
  if (!ok)
    return 0;
  SHA256_CTX sha;
  Byte hash[32];
  sha256_init(&sha);
  sha256_update(&sha, cassette, CAP);
  sha256_final(&sha, hash);
  for (int i = 0; i < 32; i++)
    sprintf(fromMemory + i * 2, "%02x", hash[i]);
  if (strcmp(sum, fromMemory) || !validApp(cassette))
    return 0;
  if (pin) {
    strcpy(tapeUnit, id);
    strcpy(tapeHash, sum);
  }
  return 1;
}
static int prepareMember(void) {
  packageLen = 0;
  changedSectors = 0;
  if (strcmp(unitAtCopy, tapeUnit) || memcmp(imagebuf, cassette, APP_START) ||
      memcmp(imagebuf + APP_END, cassette + APP_END, CAP - APP_END) ||
      !validApp(cassette))
    return 0;
  for (int a = APP_START; a < APP_END; a += 4096)
    changedSectors += memcmp(imagebuf + a, cassette + a, 4096) != 0;
  if (!changedSectors)
    return 1;
  // Header and one file entry. The boot area is never needed by MIDI MODE.
  Byte *h = packageBytes, *entry = h + 64, *payload = h + MEMBER;
  memset(h, 0, MEMBER);
  memset(payload, 255, APP_START);
  memcpy(payload + APP_START, cassette + APP_START, APP_END - APP_START);
  little16(entry + 4, xmodem(payload, APP_END));
  little32(entry + 8, MEMBER);
  little32(entry + 12, APP_END);
  memcpy(entry + 64, "flash.bin", 9);
  encBytes(entry, 80, 0xffff);
  little16(h + 2, xmodem(entry, 80));
  little32(h + 4, MEMBER + APP_END);
  little16(h + 8, 1);
  little16(h, xmodem(h + 2, 62));
  encBytes(h, 64, 0xffff);
  packageLen = MEMBER + APP_END;
  return 1;
}
