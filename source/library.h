// Local content-addressed archive. Raw imports never become trusted by file
// name.
#include "sha256.h"
#include <ctype.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#define LIMIT 2097152
typedef struct {
  char sha[65], product[64], asset[32];
  int stored, other;
} Info;
static Info info[MAX];
typedef struct {
  char hash[65], product[32], title[256], version[128];
  int valid;
  Item *match;
} Package;
static Package records[2048];
static int total, chosen, ignored;
static char message[256];
static Item *byid(const char *id) {
  for (int j = 0; j < count; j++)
    if (!strcmp(data[j].v[0], id))
      return data + j;
  return NULL;
}
static void manifest(void) {
  FILE *f = fopen(asset("manifest.tsv"), "r");
  if (!f)
    return;
  char id[256], sha[65], prod[64], asset[32];
  while (fscanf(f, "%255s%64s%63s%31s", id, sha, prod, asset) == 4) {
    Item *x = byid(id);
    if (!x || strlen(sha) != 64)
      continue;
    Info *r = info + (x - data);
    strcpy(r->sha, sha);
    strcpy(r->product, prod);
    strcpy(r->asset, asset);
  }
  fclose(f);
}
static int identity(const unsigned char *bytes, char *out) {
  int p = 0;
  for (int j = 0; j < 20; j++) {
    unsigned char v = bytes[48 * j + 47];
    if (v == 125)
      continue;
    int c = v - j - 1;
    if (c < 33 || c > 126)
      return 0;
    out[p++] = c;
  }
  out[p] = 0;
  return p > 5 && !strncmp(out, "FM-1_", 5);
}
static int inspect(const char *path, Package *r) {
  struct stat st;
  if (lstat(path, &st) || !S_ISREG(st.st_mode) || st.st_size < 960 ||
      st.st_size > LIMIT)
    return 0;
  FILE *f = fopen(path, "rb");
  if (!f)
    return 0;
  SHA256_CTX ctx;
  sha256_init(&ctx);
  unsigned char buf[16384], sum[32];
  size_t len = 0, z;
  while ((z = fread(buf, 1, sizeof buf, f))) {
    if (!len && (z < 960 || !identity(buf, r->product))) {
      fclose(f);
      return 0;
    }
    len += z;
    if (len > LIMIT) {
      fclose(f);
      return 0;
    }
    sha256_update(&ctx, buf, z);
  }
  int ok = !ferror(f) && len == (size_t)st.st_size;
  fclose(f);
  if (!ok)
    return 0;
  sha256_final(&ctx, sum);
  for (int j = 0; j < 32; j++)
    sprintf(r->hash + 2 * j, "%02x", sum[j]);
  for (int i = 0; i < count; i++)
    if (!strcmp(r->hash, info[i].sha) && !strcmp(r->product, info[i].product) &&
        len == (size_t)atoi(data[i].v[10])) {
      r->match = data + i;
      break;
    }
  return 1;
}
static void scan(void) {
  total = ignored = 0;
  for (int i = 0; i < count; i++)
    info[i].stored = info[i].other = 0;
  glob_t g = {0};
  glob("packages/*.fwsc", 0, NULL, &g);
  for (size_t i = 0; i < g.gl_pathc; i++) {
    if (total >= 2048) {
      ignored++;
      continue;
    }
    Package *r = records + total;
    memset(r, 0, sizeof *r);
    char *path = g.gl_pathv[i];
    if (!inspect(path, r) || strlen(path + 9) != 69 ||
        strncmp(path + 9, r->hash, 64)) {
      ignored++;
      continue;
    }
    if (r->match) {
      for (int k = 0; k < count; k++)
        if (!strcmp(info[k].sha, r->hash) &&
            !strcmp(info[k].product, r->product))
          info[k].stored = 1;
      snprintf(r->title, sizeof r->title, "%s", r->match->v[1]);
      snprintf(r->version, sizeof r->version, "%s", r->match->v[4]);
    } else {
      char name[128], id[256] = {0};
      snprintf(name, sizeof name, "packages/%s.txt", r->hash);
      FILE *f = fopen(name, "r");
      if (f) {
        if (fgets(id, sizeof id, f) &&
            fgets(r->version, sizeof r->version, f) &&
            fgets(r->title, sizeof r->title, f)) {
          id[strcspn(id, "\r\n")] = 0;
          r->version[strcspn(r->version, "\r\n")] = 0;
          r->title[strcspn(r->title, "\r\n")] = 0;
          Item *x = byid(id);
          if (x)
            info[x - data].other = 1;
        }
        fclose(f);
      }
      if (!*r->title)
        strcpy(r->title, r->product);
    }
    total++;
  }
  globfree(&g);
  if (chosen >= total)
    chosen = total ? total - 1 : 0;
}
static void packageRecord(const Package*,int);
static int commit(const char *temp, Item *expected, const char *original) {
  Package r = {0};
  if (!inspect(temp, &r))
    return 1;
  if (expected) {
    Info *e = info + (expected - data);
    if (!r.match || strcmp(e->sha, r.hash) || strcmp(e->product, r.product) ||
        strcmp(expected->v[10], r.match->v[10]))
      return 2;
    r.match = expected;
  }
  char path[128], meta[128];
  snprintf(path, sizeof path, "packages/%s.fwsc", r.hash);
  snprintf(meta, sizeof meta, "packages/%s.txt", r.hash);
  Package old = {0};
  if (inspect(path, &old) && !strcmp(old.hash, r.hash)) {
    unlink(temp);
    return 0;
  }
  if (rename(temp, path))
    return 3;
  packageRecord(&r,expected!=NULL);
  FILE *f = fopen(meta, "w");
  if (f) {
    fprintf(f, "%s\n%s\n%s\n", r.match ? r.match->v[0] : "-",
            r.match ? r.match->v[4] : "local",
            r.match ? r.match->v[1] : original);
    fclose(f);
  }
  return 0;
}
static void imports(void) {
  glob_t g = {0};
  glob("inbox/*.[fF][wW][sS][cC]", 0, NULL, &g);
  int ok = 0, no = 0;
  for (size_t i = 0; i < g.gl_pathc; i++) {
    char *path = g.gl_pathv[i];
    Package p = {0};
    if (!inspect(path, &p)) {
      no++;
      continue;
    }
    FILE *src = fopen(path, "rb");
    if (!src) {
      no++;
      continue;
    }
    FILE *out = fopen("packages/import.part", "wb");
    if (!out) {
      fclose(src);
      no++;
      continue;
    }
    unsigned char buf[16384];
    size_t z;
    int bad = 0;
    size_t bytes = 0;
    while ((z = fread(buf, 1, sizeof buf, src))) {
      bytes += z;
      if (bytes > LIMIT || fwrite(buf, 1, z, out) != z) {
        bad = 1;
        break;
      }
    }
    if (ferror(src))
      bad = 1;
    fclose(src);
    if (fclose(out))
      bad = 1;
    Package copy = {0};
    if (!bad && inspect("packages/import.part", &copy) &&
        !strcmp(copy.hash, p.hash) &&
        !commit("packages/import.part", NULL, path + 6))
      ok++;
    else
      no++;
    unlink("packages/import.part");
  }
  globfree(&g);
  scan();
  snprintf(message, sizeof message,
           "Inbox: %d accepted (incl. repeats), %d rejected", ok, no);
}
// HTTPS using libcurl's stable ABI. Never disable TLS verification.
typedef struct {
  FILE *f;
  size_t limit;
} Sink;
static size_t receive(char *ptr, size_t size, size_t n, void *ctx) {
  Sink *s = ctx;
  size_t len = size * n;
  if (len > s->limit)
    return 0;
  s->limit -= len;
  return fwrite(ptr, 1, len, s->f);
}
static int fetch(Item *x) {
  Info *r = info + (x - data);
  if (!isdigit((unsigned char)*r->asset))
    return 4;
  char url[640];
  snprintf(url, sizeof url,
           "https://api.github.com/repos/%s/releases/assets/%s", x->v[14],
           r->asset);
  P lib = dlopen("libcurl.so.4", RTLD_NOW);
  if (!lib)
    lib = dlopen("libcurl.so", RTLD_NOW);
  if (!lib)
    return 5;
#define CURLAPI(type, n, ...)                                                  \
  type (*n)(__VA_ARGS__) = dlsym(lib, "curl_" #n);                             \
  if (!n)                                                                      \
  return 5
  CURLAPI(P, easy_init, void);
  CURLAPI(int, easy_setopt, P, int, ...);
  CURLAPI(int, easy_perform, P);
  CURLAPI(P, slist_append, P, const char *);
  CURLAPI(void, easy_cleanup, P);
  CURLAPI(void, slist_free_all, P);
  P h = easy_init();
  if (!h)
    return 5;
  P headers = slist_append(NULL, "Accept: application/octet-stream");
  if (!headers)
    return 5;
  Sink s = {fopen("packages/download.part", "wb"), LIMIT};
  if (!s.f)
    return 3;
#define OPT(k, v)                                                              \
  if (easy_setopt(h, k, v))                                                    \
  return 5
  const char *ca = getenv("SSL_CERT_FILE");
  if (ca && *ca) {
    OPT(10065, ca);
  }
  OPT(10002, url);
  OPT(10018, "CartRack/0.4");
  OPT(10023, headers);
  OPT(52, 1L);
  OPT(68, 6L);
  OPT(181, 2L);
  OPT(182, 2L);
  OPT(45, 1L);
  OPT(78, 12L);
  OPT(13, 60L);
  OPT(20011, receive);
  OPT(10001, &s);
  int err = easy_perform(h);
  easy_cleanup(h);
  slist_free_all(headers);
  if (fclose(s.f))
    return 3;
  if (err) {
    fprintf(stderr, "HTTPS error %d\n", err);
    return err == 60 ? 6 : 7;
  }
  return commit("packages/download.part", x, "download");
}
static pid_t job;
static Item *target;
static void download(Item *x) {
  if (job)
    return;
  if (info[x - data].stored) {
    strcpy(message, "Already saved. Start then Select for packages.");
    return;
  }
  if (!isdigit((unsigned char)*info[x - data].asset)) {
    strcpy(message, "No direct asset. Use the inbox.");
    return;
  }
  target = x;
  job = fork();
  if (job < 0) {
    job = 0;
    strcpy(message, "Cannot start download");
    return;
  }
  if (!job) {
    execl("/proc/self/exe", "cartrack", "--fetch", x->v[0], (char *)NULL);
    _exit(8);
  }
  snprintf(message, sizeof message, "Downloading %s ...", x->v[1]);
}
static int finished(void) {
  int status;
  if (!job || waitpid(job, &status, WNOHANG) != job)
    return 0;
  job = 0;
  unlink("packages/download.part");
  int code = WIFEXITED(status) ? WEXITSTATUS(status) : 8;
  const char *errors[] = {"Verified and saved",
                          "Invalid FM-1 package",
                          "Checksum or identity mismatch",
                          "Storage error",
                          "Import only",
                          "libcurl unavailable",
                          "Check clock / TLS certificates",
                          "HTTPS failed. Check Wi-Fi or release",
                          "Worker interrupted"};
  snprintf(message, sizeof message, "%s: %s", target->v[1],
           errors[code <= 8 ? code : 8]);
  fprintf(stderr, "Package result: %s\n", message);
  if (!code) {
    scan();
    target->own = 1;
    rebuild();
    save();
  }
  return 1;
}
