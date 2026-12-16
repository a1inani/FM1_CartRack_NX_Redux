// JSON sidecars are advisory. Trust remains with checksums and live probes.
static void js(FILE *f, const char *s) {
  if (!s || !*s) {
    fputs("null", f);
    return;
  }
  fputc('"', f);
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    if (*p == '"' || *p == '\\')
      fputc('\\', f);
    if (*p < 32 || *p >= 127)
      fprintf(f, "\\u%04x", *p);
    else
      fputc(*p, f);
  }
  fputc('"', f);
}
static void header(FILE *f, const char *kind) {
  fprintf(f,
          "{\"schema\":1,\"kind\":\"%s\",\"cartrack\":\"" RELEASE
          "\",\"brick_unix_time\":%lld",
          kind, (long long)time(NULL));
}
static void catalogJSON(FILE *f, Item *x) {
  fputs(",\"catalog_reference\":", f);
  if (!x) {
    fputs("null", f);
    return;
  }
  const int fields[] = {0, 1, 2, 3, 4, 5, 12, 13, 14};
  const char *names[] = {"id",       "title",   "author",
                         "category", "version", "released",
                         "chip_tag", "license", "repository"};
  for (int i = 0; i < 9; i++) {
    fprintf(f, "%s\"%s\":", i ? "," : "{", names[i]);
    js(f, x->v[fields[i]]);
  }
  fputs(",\"source\":\"The Firmware Hub\"}", f);
}
static int finishJSON(FILE *f, char **buf, const char *path) {
  fputs("}\n", f);
  int ok = !ferror(f);
  if (fclose(f))
    ok = 0;
  if (ok)
    ok = atomictext(path, *buf);
  free(*buf);
  return ok;
}
static void packageRecord(const Package *r, int downloaded) {
  char path[180], *buf = NULL;
  size_t size = 0;
  snprintf(path, sizeof path, "packages/%s.json", r->hash);
  FILE *f = open_memstream(&buf, &size);
  if (!f)
    return;
  header(f, "package");
  fprintf(f,
          ",\"sha256\":\"%s\",\"origin\":\"%s\",\"observed_product\":", r->hash,
          downloaded ? "download" : "import");
  js(f, r->product);
  catalogJSON(f, r->match);
  if (!finishJSON(f, &buf, path))
    fprintf(stderr, "Cannot save package metadata\n");
}
static void bootJSON(FILE *f) {
  fputs(",\"bootloader\":", f);
  js(f, bootVersion);
  fputs(",\"jedec\":", f);
  js(f, flashModel);
  fprintf(f, ",\"capacity_bytes\":%d,\"flash_fingerprint\":", CAP);
  js(f, strlen(seen) == 64 ? seen : NULL);
}
static int sessionRecord(const char *path, Item *label) {
  char hash[65], dest[PATH_MAX + 32], *buf = NULL;
  size_t size = 0;
  if (!digest(path, hash))
    return 0;
  snprintf(dest, sizeof dest, "%s", path);
  char *slash = strrchr(dest, '/');
  if (!slash)
    return 0;
  *slash = 0;
  FILE *f = open_memstream(&buf, &size);
  if (!f)
    return 0;
  header(f, "session");
  fputs(",\"capture_id\":", f);
  js(f, strrchr(dest, '/') ? strrchr(dest, '/') + 1 : dest);
  strcpy(slash, "/session.json");
  fprintf(f,
          ",\"sha256\":\"%s\",\"double_read_verified\":true,\"format\":\"full-"
          "flash\",\"observed_firmware\":null,\"filed_at_capture_by_user\":",
          hash);
  js(f, label ? label->v[0] : NULL);
  catalogJSON(f, label);
  bootJSON(f);
  return finishJSON(f, &buf, dest);
}
