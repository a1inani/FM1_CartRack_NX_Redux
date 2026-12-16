// Fingerprint the 8-byte flash ID locally. Do not retain the chip key or raw
// ID.
static char seen[65], checked[65];
static void fingerprint(const Byte *uid, char out[65]) {
  strcpy(out, "-");
  int i = 1;
  while (i < 8 && uid[i] == uid[0])
    i++;
  if (i == 8)
    return;
  SHA256_CTX c;
  Byte hash[32];
  sha256_init(&c);
  sha256_update(&c, (const Byte *)"CartRack-v1", 11);
  sha256_update(&c, uid, 8);
  sha256_final(&c, hash);
  for (int j = 0; j < 32; j++)
    sprintf(out + 2 * j, "%02x", hash[j]);
}
static int atomictext(const char *dest, const char *value) {
  char path[PATH_MAX + 128];
  snprintf(path, sizeof path, "%s-XXXXXX", dest);
  int fd = mkstemp(path);
  if (fd < 0)
    return 0;
  size_t len = strlen(value);
  int ok = write(fd, value, len) == (ssize_t)len && !fsync(fd);
  if (close(fd) || !ok || rename(path, dest)) {
    unlink(path);
    return 0;
  }
  return 1;
}
static int captureinfo(const char *file, const char *sha) {
  char path[PATH_MAX + 32], line[160];
  snprintf(path, sizeof path, "%s.unit", file);
  snprintf(line, sizeof line, "CR6 %s %s\n", sha, *seen ? seen : "-");
  return atomictext(path, line);
}
static int getunit(const char *file, char out[65]) {
  char path[PATH_MAX + 32], sha[65], actual[65];
  snprintf(path, sizeof path, "%s.unit", file);
  FILE *f = fopen(path, "r");
  if (!f)
    return 0;
  int ok = fscanf(f, "CR6 %64s %64s", sha, out) == 2;
  fclose(f);
  return ok && strlen(out) == 64 && digest(file, actual) &&
         !strcmp(actual, sha);
}
