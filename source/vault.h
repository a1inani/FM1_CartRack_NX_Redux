// M-Bootloader SPEC 11.6. Only two constant request types. Never stage code.
#include <time.h>
#define CAP (1024 * 1024)
typedef unsigned char Byte;
static Byte imagebuf[CAP];
static int reader = -1, blockno, slot, ready;
static Route opened;
static char note[150] = "A checks M-Bootloader in MIDI MODE";
static const char *names[] = {"Original", "Session", "Studio", "Experiment",
                              "Before-update","Before-restore"};
static glob_t saves;
static char lastCapture[256];
static void listfiles(void) {
  globfree(&saves);
  memset(&saves, 0, sizeof saves);
  glob("vault/*/flash.bin", 0, NULL, &saves);
}
static int pack7(const Byte *src, int n, Byte *dst) {
  unsigned a = 0, k = 0;
  int z = 0;
  dst[z++] = 240;
  for (int i = 0; i < n; i++) {
    a |= (unsigned)src[i] << k;
    k += 8;
    while (k >= 7) {
      dst[z++] = a & 127;
      a >>= 7;
      k -= 7;
    }
  }
  if (k)
    dst[z++] = a;
  dst[z++] = 247;
  return z;
}
static const char *rxStatus = "idle";
static int rxCmd = -1, rxErr;
static int rxFailure(const char *why) {
  rxStatus = why;
  return -1;
}
static int response(int fd, int cmd, Byte *body) {
  rxStatus = "waiting";
  rxCmd = -1;
  rxErr = 0;
  Byte raw[527], buf[768];
  unsigned a = 0, k = 0;
  int n = -1;
  U start = GetTicks();
  while (GetTicks() - start < (cmd == 48 ? 12000u : 1500u)) {
    struct pollfd pf = {fd, POLLIN, 0};
    if (poll(&pf, 1, 30) < 0) {
      if (errno == EINTR)
        continue;
      rxErr = errno;
      return rxFailure("poll error");
    }
    if (!(pf.revents & POLLIN) && (pf.revents & (POLLHUP | POLLERR | POLLNVAL)))
      return rxFailure("USB MIDI disconnected");
    if (!(pf.revents & POLLIN))
      continue;
    int z = read(fd, buf, sizeof buf);
    if (z < 0 && (errno == EINTR || errno == EAGAIN))
      continue;
    if (z <= 0) {
      rxErr = z < 0 ? errno : 0;
      return rxFailure("MIDI read stopped");
    }
    for (int i = 0; i < z; i++) {
      Byte v = buf[i];
      if (v >= 248)
        continue;
      if (v == 240) {
        n = 0;
        k = a = 0;
        continue;
      }
      if (n < 0)
        continue;
      if (v == 247) {
        rxCmd = n >= 3 ? raw[2] : -1;
        if (n < 7 || a || k >= 7 || raw[0] || raw[1] != 89 ||
            n != 7 + raw[3] + 256 * raw[4] + 65536 * raw[5])
          return rxFailure("invalid frame");
        Byte sum = 0;
        for (int j = 6; j < n; j++)
          sum += raw[j];
        if (sum != 255)
          return rxFailure("checksum error");
        if (rxCmd != cmd)
          return rxFailure(rxCmd == 0 ? "loader rejected request"
                                      : "unexpected reply");
        rxStatus = "received";
        memcpy(body, raw + 6, n - 7);
        return n - 7;
      }
      if (v >= 128)
        return rxFailure("unexpected MIDI status");
      a |= (unsigned)v << k;
      k += 7;
      if (k >= 8) {
        if (n >= 527)
          return rxFailure("oversize frame");
        raw[n++] = a & 255;
        a >>= 8;
        k -= 8;
      }
    }
  }
  return rxFailure("timeout waiting for MIDI");
}
static int digest(const char *, char[65]);
#include "profiles.h"
static char bootVersion[64], flashModel[16];
static int hello(int fd, char *version) {
  const Byte request[] = {0, 89, 18, 0, 0, 0, 255};
  Byte out[16], body[520];
  int len = pack7(request, sizeof request, out);
  if (write(fd, out, len) != len)
    return 0;
  int n = response(fd, 18, body);
  if (n < 30 || n > 91 || memcmp(body, "MBOOT\x01\x01", 7) ||
      memcmp(body + 10, "\0\0\x10\0", 4) || body[26] || body[27] || body[n - 1])
    return 0;
  for (int j = 28; j < n - 1; j++)
    if (!isprint(body[j]))
      return 0;
  unsigned model =
      body[14] | body[15] << 8 | body[16] << 16 | ((unsigned)body[17] << 24);
  flashModel[0] = 0;
  if (model && model != 0xffffff && model != 0xffffffff)
    snprintf(flashModel, sizeof flashModel, "0x%06X", model);
  memcpy(bootVersion, body + 28, n - 28);
  fingerprint(body + 18, seen);
  memcpy(version, body + 28, n - 28);
  return 1;
}
static int chunk(int fd, int idx) {
  if (idx < 0 || idx >= 4096)
    return 0;
  unsigned addr = (idx % 2048) * 512u;
  Byte req[] = {0,         89,         0x23, 8, 0, 0, 0, 0,
                addr >> 8, addr >> 16, 0,    0, 2, 0, 0};
  Byte sum = 0;
  for (int j = 6; j < 14; j++)
    sum += req[j];
  req[14] = ~sum;
  Byte out[32], body[520];
  int len = pack7(req, sizeof req, out);
  if (write(fd, out, len) != len || response(fd, 0x23, body) != 520 ||
      memcmp(body, req + 6, 8))
    return 0;
  if (idx < 2048)
    memcpy(imagebuf + addr, body + 8, 512);
  else if (memcmp(imagebuf + addr, body + 8, 512))
    return 0;
  return 1;
}
static int attr(const char *field, const char *want) {
  char p[PATH_MAX + 32], s[40];
  snprintf(p, sizeof p, "%s/%s", route.path, field);
  FILE *f = fopen(p, "r");
  if (!f)
    return 0;
  int ok = fscanf(f, "%39s", s) == 1 && !strcasecmp(s, want);
  fclose(f);
  return ok;
}
static void endread(const char *s) {
  if (reader >= 0)
    close(reader);
  reader = -1;
  ready = 0;
  snprintf(note, sizeof note, "%s", s);
  fprintf(stderr, "Vault: %s\n", note);
}
static void probe(int start) {
  routes();
  if (route.candidates != 1 || strcmp(route.product, "FM-1 Update") ||
      !attr("idVendor", "1209") || !attr("idProduct", "0002")) {
    endread("Need one FM-1 Update in MIDI MODE");
    return;
  }
  if (start && memcmp(&opened, &route, sizeof route)) {
    endread("Device changed. Check again.");
    return;
  }
  opened = route;
  reader = open(route.node, O_RDWR | O_NONBLOCK | O_CLOEXEC);
  if (reader < 0) {
    endread("Cannot open MIDI");
    return;
  }
  routes();
  char version[64];
  if (memcmp(&opened, &route, sizeof route) || !hello(reader, version)) {
    endread("No compatible MBOOT v1 reply. No read.");
    return;
  }
  if (start && strcmp(checked, seen)) {
    endread("Different flash ID. Check again.");
    return;
  }
  if (!start) {
    strcpy(checked, seen);
    close(reader);
    reader = -1;
    ready = 1;
    snprintf(note, sizeof note, "Ready   /   M-Bootloader %s   /   Unit %.8s",
             version, checked);
  } else {
    blockno = 0;
    ready = 0;
    strcpy(note, "Reading flash...");
  }
}
static int digest(const char *file, char hex[65]) {
  FILE *f = fopen(file, "rb");
  if (!f)
    return 0;
  SHA256_CTX c;
  sha256_init(&c);
  Byte buf[8192], sum[32];
  int size = 0;
  size_t n;
  while ((n = fread(buf, 1, sizeof buf, f))) {
    size += n;
    if (size > CAP)
      break;
    sha256_update(&c, buf, n);
  }
  int ok = !ferror(f) && size == CAP;
  fclose(f);
  if (!ok)
    return 0;
  sha256_final(&c, sum);
  for (int j = 0; j < 32; j++)
    sprintf(hex + 2 * j, "%02x", sum[j]);
  return 1;
}
static int verifyfile(const char *path) {
  char tmp[PATH_MAX], a[65], b[65];
  snprintf(tmp, sizeof tmp, "%s.sha256", path);
  FILE *f = fopen(tmp, "r");
  if (!f)
    return 0;
  int ok = fscanf(f, "%64s", a) == 1;
  fclose(f);
  return ok && digest(path, b) && !strcmp(a, b);
}
static int storeimage(void) {
  int i = 1;
  while (i < CAP && imagebuf[i] == imagebuf[0])
    i++;
  if (i == CAP)
    return 0;
  mkdir("vault", 0700);
  char dir[160], stamp[32], file[192], temp[205], meta[205], hex[65];
  time_t t = time(NULL);
  strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", localtime(&t));
  snprintf(dir, sizeof dir, "vault/%s-%s-XXXXXX", stamp, names[slot]);
  if (!mkdtemp(dir))
    return 0;
  snprintf(file, sizeof file, "%s/flash.bin", dir);
  snprintf(temp, sizeof temp, "%s.part", file);
  snprintf(meta, sizeof meta, "%s.sha256", file);
  Byte sum[32];
  SHA256_CTX ctx;
  sha256_init(&ctx);
  sha256_update(&ctx, imagebuf, CAP);
  sha256_final(&ctx, sum);
  for (int j = 0; j < 32; j++)
    sprintf(hex + 2 * j, "%02x", sum[j]);
  FILE *f = fopen(temp, "wb");
  if (!f)
    goto fail;
  int ok =
      fwrite(imagebuf, 1, CAP, f) == CAP && !fflush(f) && !fsync(fileno(f));
  if (fclose(f) || !ok)
    goto fail;
  char back[65];
  if (!digest(temp, back) || strcmp(back, hex))
    goto fail;
  f = fopen(meta, "w");
  if (!f)
    goto fail;
  ok =
      fprintf(f, "%s  flash.bin\n", hex) > 0 && !fflush(f) && !fsync(fileno(f));
  if (fclose(f) || !ok || !captureinfo(file, hex) || rename(temp, file))
    goto fail;
  snprintf(lastCapture, sizeof lastCapture, "%s", file);
  listfiles();
  return 1;
fail:;
  char unitpath[256];
  snprintf(unitpath, sizeof unitpath, "%s.unit", file);
  unlink(unitpath);
  unlink(temp);
  unlink(meta);
  rmdir(dir);
  return 0;
}
static void stepread(void) {
  U start = GetTicks();
  do {
    if (!chunk(reader, blockno)) {
      endread("Read or comparison failed. Nothing saved.");
      return;
    }
    blockno++;
    if (blockno == 4096) {
      endread(storeimage() ? "Two reads matched. Saved and rechecked."
                           : "Save or integrity check failed.");
      return;
    }
  } while (GetTicks() - start < 28);
  snprintf(note, sizeof note, "Pass %d / 2     %d%%     B  Cancel",
           1 + blockno / 2048, (blockno % 2048) * 100 / 2048);
}
