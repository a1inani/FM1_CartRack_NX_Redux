#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "device.h"
#include "sdl.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb.h"
#define RELEASE "0.14.0"
#define DARK 0x171514
#define PAPER 0xffebc3
#define INK 0x221e19
#define FIRE 0xff791e
#define GOLD 0xffbe31
#define MUTED 0xc2b39b
#define MAX 1024
#define RGB(c) ((c) >> 16) & 255, ((c) >> 8) & 255, (c) & 255
static P ren, logo, sheet, font;
static stbtt_bakedchar glyph[96];
static unsigned char bytes[1200000], atlas[1024 * 512];
static U bitmap[1024 * 512];
static void box(int x, int y, int w, int h, U c) {
  SetRenderDrawColor(ren, RGB(c), 255);
  RenderFillRect(ren, &(Rect){x, y, w, h});
}
static void text(int x, int y, int h, int width, U color, const char *s) {
  float len = 0;
  for (const char *p = s; *p; p++)
    if (*p >= 32 && *p < 128)
      len += glyph[*p - 32].xadvance;
  float z = h / 48.f;
  if (len * z > width)
    z = width / len;
  float start = x;
  SetTextureColorMod(font, RGB(color));
  for (; *s; s++)
    if (*s >= 32 && *s < 128) {
      stbtt_bakedchar g = glyph[*s - 32];
      int w = g.x1 - g.x0, d = g.y1 - g.y0;
      if (w && d)
        RenderCopy(ren, font, &(Rect){g.x0, g.y0, w, d},
                   &(Rect){start + g.xoff * z + .5,
                           y + h * .8 + g.yoff * z + .5, w * z + .5,
                           d * z + .5});
      start += g.xadvance * z;
    }
}
static P image(const char *path) {
  P file = RWFromFile(path, "rb"), s = file ? LoadBMP_RW(file, 1) : NULL;
  if (!s) {
    fprintf(stderr, "Image %s: %s\n", path, GetError());
    exit(2);
  }
  P t = CreateTextureFromSurface(ren, s);
  FreeSurface(s);
  if (!t)
    exit(2);
  return t;
}
// Static resources stay beside the executable. Mutable paths resolve in the
// save directory.
static const char *asset(const char *name) {
  const char *base = getenv("CARTRACK_ASSETS");
  static char path[8192];
  if (!base)
    return name;
  int size = snprintf(path, sizeof path, "%s/%s", base, name);
  if (size < 0 || (size_t)size >= sizeof path)
    exit(3);
  return path;
}
static void assets(void) {
  logo = image(asset("start.bmp"));
  sheet = image(asset("shelf.bmp"));
  FILE *f = fopen(asset("font.ttf"), "rb");
  if (!f)
    exit(2);
  fread(bytes, 1, sizeof bytes, f);
  fclose(f);
  if (stbtt_BakeFontBitmap(bytes, 0, 48, atlas, 1024, 512, 32, 96, glyph) < 0)
    exit(2);
  for (int i = 0; i < 1024 * 512; i++)
    bitmap[i] = ((U)atlas[i] << 24) | 0xffffff;
  font = CreateTexture(ren, 0x16362004, 0, 1024, 512);
  if (!font || UpdateTexture(font, NULL, bitmap, 4096))
    exit(2);
  SetTextureBlendMode(font, 1);
}
typedef struct {
  char *v[16];
  int fav, own, art, removed;
} Item;
static Item data[MAX], *local[MAX], *hub[MAX];
static int count, n, m, a, b, discover, view, detail, filter, sort, rev, flags,
    focus, usb, failed, quit;
static const char *ids[] = {"felucca", "choralroot", "infekt", "sloopdx",
                            "tonitor"};
static const char *keys[] = {
    "Name",     "Maker",       "Category", "Release", "Added",
    "Installs", "7d installs", "Stars",    "Bytes",   "30d commits",
    "License",  "Chip flag",   "Version"};
static int fields[] = {1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 13, 12, 4};
static const char *opts[] = {"Sort by",    "Direction",    "Favorites only",
                             "Ambient",    "Generative",   "Vintage",
                             "Has editor", "Has player",   "Beta",
                             "Category",   "Reset filters"};
static const char *kinds[] = {"All",    "synth",   "groove", "drums",
                              "chords", "tracker", "dev",    "other"};
static int kind;
static int compare(const void *p, const void *q) {
  Item *x = *(Item **)p, *y = *(Item **)q;
  int k = fields[sort];
  char *s = x->v[k], *t = y->v[k];
  int d = (!strcmp(s, "-")) - (!strcmp(t, "-"));
  if (d)
    return d;
  d = k >= 7 && k <= 11 ? atoi(s) - atoi(t) : strcasecmp(s, t);
  return d ? (rev ? -d : d) : strcasecmp(x->v[1], y->v[1]);
}
static void rebuild(void) {
  n = m = 0;
  for (int j = 0; j < count; j++) {
    Item *x = &data[j];
    if (x->own)
      local[n++] = x;
    if ((flags & 1) && !x->fav)
      continue;
    if (kind && !strstr(x->v[3], kinds[kind]))
      continue;
    int ok = 1;
    for (int i = 0; i < 6; i++)
      if ((flags & (2 << i)) && x->v[15][i] != '1')
        ok = 0;
    if (ok)
      hub[m++] = x;
  }
  qsort(hub, m, sizeof(Item *), compare);
  if (a >= n)
    a = n ? n - 1 : 0;
  if (b >= m)
    b = m ? m - 1 : 0;
}
static Item *current(void) {
  return discover ? (m ? hub[b] : NULL) : (n ? local[a] : NULL);
}
static void save(void) {
  FILE *f = fopen("state.tmp", "w");
  failed = 1;
  if (!f)
    return;
  fprintf(f, "CR3 %d %d %d %d %d %d\n", view, a, sort, rev, flags, kind);
  for (int i = 0; i < count; i++)
    if (data[i].own || data[i].fav || data[i].removed)
      fprintf(f, "%s %d %d\n", data[i].v[0], data[i].own, data[i].fav);
  int bad = ferror(f);
  if (!fclose(f) && !bad && !rename("state.tmp", "state.txt"))
    failed = 0;
}
static void load(void) {
  FILE *f = fopen(asset("catalog.tsv"), "r");
  if (!f)
    exit(3);
  char line[4096];
  while (count < MAX && fgets(line, sizeof line, f)) {
    Item *x = &data[count];
    char *t = strdup(line);
    int j = 0;
    while (j < 16 && (x->v[j] = strsep(&t, "\t\r\n")))
      j++;
    if (j < 16 || strlen(x->v[15]) != 6)
      continue;
    x->art = -1;
    for (j = 0; j < 5; j++)
      if (!strcmp(ids[j], x->v[0]))
        x->art = j;
    x->own = x->art >= 0;
    count++;
  }
  fclose(f);
  if (!count)
    exit(3);
  // Starter cartridges in display order
  for (int i = 0; i < 5 && i < count; i++)
    for (int j = i; j < count; j++)
      if (data[j].art == i) {
        Item tmp = data[i];
        data[i] = data[j];
        data[j] = tmp;
        break;
      }
  f = fopen("state.txt", "r");
  if (f) {
    int u, v;
    char id[256];
    if (fscanf(f, "CR3 %d%d%d%d%d%d", &view, &a, &sort, &rev, &flags, &kind) !=
            6 ||
        view < 0 || view > 2 || a < 0 || sort < 0 || sort >= 13 || kind < 0 ||
        kind > 7) {
      fclose(f);
      fprintf(stderr, "Invalid state.txt\n");
      exit(4);
    }
    for (int i = 0; i < count; i++)
      data[i].own = 0;
    while (fscanf(f, "%255s%d%d", id, &u, &v) == 3)
      for (int i = 0; i < count; i++)
        if (!strcmp(data[i].v[0], id)) {
          data[i].own = u;
          data[i].removed = !u;
          data[i].fav = v;
        }
    fclose(f);
  }
  rebuild();
}
#include "library.h"
static void cart(Item *x, int l, int t, int w, int selected) {
  if (selected)
    box(l - 5, t - 5, w + 10, w + 10, FIRE);
  if (x->art >= 0) {
    Rect src[] = {{91, 151, 375, 352},
                  {540, 139, 403, 391},
                  {963, 135, 410, 394},
                  {72, 552, 416, 401},
                  {533, 552, 413, 404}};
    RenderCopy(ren, sheet, &src[x->art], &(Rect){l, t, w, w});
    return;
  }
  U hash = 0, colors[] = {0xac4020, 0x205878, 0x526426, 0x783250, 0x385765};
  for (char *p = x->v[0]; *p; p++)
    hash = hash * 33 + *p;
  box(l, t, w, w, 0x312d29);
  box(l + w / 20, t + w / 6, w * 9 / 10, w * 7 / 10, colors[hash % 5]);
  for (int j = 0; j < 5; j++)
    box(l + w / 10, t + w / 2 + j * w / 20,
        w * (30 + (hash >> (j * 4)) % 50) / 100, w / 35, PAPER);
  if (w > 100) {
    text(l + w / 10, t + w / 5, w / 6, w * 8 / 10, PAPER, x->v[1]);
    text(l + w / 10, t + w * 37 / 100, w / 12, w * 8 / 10, PAPER, x->v[3]);
  }
}
#include "midi.h"
#include "ui.h"
#include "shelf.h"
static void draw(void) {
  char s[512];
  Item *x = current();
  box(0, 0, 800, 600, DARK);
  RenderCopy(ren, logo, &(Rect){108, 398, 1280, 172}, &(Rect){13, 17, 198, 28});
  text(221, 17, 24, 92, GOLD, "v" RELEASE);
  text(459, 16, 24, 315, GOLD,
       panel == 5   ? (restoring ? "SESSION  /  RESTORE" : "LIBRARY  /  INSTALL")
       : panel == 4 ? "SESSION  /  BACKUP"
       : filter     ? "DISCOVER  /  FILTERS"
       : panel      ? "TOOLS"
       : discover   ? "DISCOVER"
                    : "LIBRARY");
  const char *foot =
      "A Open   X View   Select Add back   Start Device   B Quit";
  if (discover)
    box(0, 66, 800, 476, PAPER);
  if (filter) {
    snprintf(s, sizeof s, "FILTERS    /    %d matches", m);
    text(32, 76, 32, 650, INK, s);
    for (int j = 0; j < 11; j++) {
      int y = 120 + j * 37;
      if (j == focus)
        box(18, y, 764, 36, FIRE);
      text(38, y + 2, 27, 370, INK, opts[j]);
      text(470, y + 2, 27, 285, INK,
           j == 0                   ? keys[sort]
           : j == 1                 ? (rev ? "Descending" : "Ascending")
           : j == 9                 ? kinds[kind]
           : j == 10                ? "Clear"
           : flags & (1 << (j - 2)) ? "YES"
                                    : "-");
    }
    foot = "Left / Right  Change      A  Cycle      B  Done";
  }
  box(18, 548, 764, 2, MUTED);
  text(24, 562, 26, 750, failed ? FIRE : PAPER,
       failed ? "Could not save preferences" : foot);
}
static int about, askingQuit, chooseQuit;
static void quitDialog(void) {
  SetRenderDrawBlendMode(ren, 1);
  SetRenderDrawColor(ren, 0, 0, 0, 166);
  RenderFillRect(ren, &(Rect){0, 0, 800, 600});
  SetRenderDrawBlendMode(ren, 0);
  box(138, 178, 540, 260, DARK);
  box(130, 170, 540, 260, PAPER);
  box(130, 170, 360, 9, 0xc73516);
  box(490, 170, 90, 9, FIRE);
  box(580, 170, 90, 9, GOLD);
  text(164, 196, 23, 460, INK, "CARTRACK   /   MY COLLECTION");
  text(160, 232, 56, 470, INK, "Really Quit?");
  for (int i = 0; i < 2; ++i) {
    int x = 164 + 243 * i;
    box(x, 310, 229, 65, i == chooseQuit ? FIRE : INK);
    text(x + 70, 323, 34, 145, i == chooseQuit ? INK : PAPER,
         i ? "Quit" : "Stay");
  }
  text(165, 389, 22, 470, INK,
       "Left / Right    Choose       A    Select       B    Stay");
}
static void workflowFrame(void) {
  draw();
  if (dialog) {
    shelfDialog();
    return;
  }
  if (askingQuit) {
    quitDialog();
    return;
  }
  if (!about) {
    panels();
    return;
  }
  box(20, 63, 760, 480, PAPER);
  const char *lines[] = {"CARTRACK    /    " RELEASE "   BACKUPS",
                         "Firmware list: The Firmware Hub",
                         "https://thefirmwarehub.com",
                         "CC BY 4.0   /   reformatted 15 Dec 2026 UTC",
                         "https://creativecommons.org/licenses/by/4.0/",
                         "Install via normal boot or M-Bootloader.",
                         "L and R switch sections. Up opens navigation.",
                         "Select: Add back on shelf, jump 25 in Discover",
                         "Device inquiry requires A on the Device screen."};
  for (int j = 0; j < 9; j++)
    text(40, 87 + j * 49, j ? 25 : 35, 712, INK, lines[j]);
  box(0, 551, 800, 49, DARK);
  text(28, 560, 26, 720, PAPER, "B  Close");
}
static void workflowKey(char k) {
  if (!k)
    return;
  if (dialog) {
    shelfKeys(k);
    return;
  }
  if (askingQuit) {
    if (k == '<')
      chooseQuit = 0;
    if (k == '>')
      chooseQuit = 1;
    if (k == 'b' || k == 'a') {
      quit = k == 'a' && chooseQuit;
      askingQuit = chooseQuit = 0;
    }
    return;
  }
  if (about) {
    about = 0;
    return;
  }
  if (panel == 5) {
    swapKeys(k);
    return;
  }
  if (panel == 4) {
    sessionkeys(k);
    return;
  }

  if (!job)
    *message = 0;
  if (panel) {
    if (k == 'b') {
      panel = 0;
      return;
    }
    if (k == 's') {
      panel = 3 - panel;
      return;
    }
    if (panel == 1) {
      if (k == '<' || k == '>') {
        unitIndex = (unitIndex + (k == '<' ? 4 : 1)) % 5;
        clearInspection();
        return;
      }
      if (k == 'x' && !job) {
        opensessions(NULL);
        return;
      }
      if (k == 'a') {
        recordScan();
      }
      if (k == 'y')
        about = 1;
    } else if (k == 'x' && !job) {
      imports();
      fprintf(stderr, "%s\n", message);
    } else if (total) {
      if (k == 'u')
        chosen = (chosen + total - 1) % total;
      if (k == 'd')
        chosen = (chosen + 1) % total;
    }
    return;
  }
  if (!discover && !detail && k == 's') {
    addBackMenu();
    return;
  }
  if (detail && k == 'x' && !discover && current()) {
    managed = current();
    choice = 0;
    dialog = MANAGE;
    return;
  }
  if (detail && k == 's' && current()) {
    opensessions(current());
    return;
  }
  if (detail && k == 'x' && current()) {
    download(current());
    return;
  }
  if (filter) {
    int d = k == '<' ? -1 : 1;
    if (k == 'u' || k == 'd')
      focus = (focus + (k == 'u' ? 10 : 1)) % 11;
    else if (k == 'b' || k == 'x')
      filter = 0;
    else if (k == 'a' || k == '<' || k == '>') {
      if (!focus) {
        sort = (sort + 13 + d) % 13;
        rev = sort >= 3 && sort <= 9;
      } else if (focus == 1)
        rev = !rev;
      else if (focus == 9)
        kind = (kind + 8 + d) % 8;
      else if (focus == 10)
        flags = kind = sort = rev = 0;
      else
        flags ^= 1 << (focus - 2);
      b = 0;
      rebuild();
    }
    return;
  }
  Item *x = current();
  if (k == 'b') {
    if (detail)
      detail = 0;
    else if (discover)
      discover = 0;
    else if (job)
      strcpy(message, "Download in progress. Wait before exiting.");
    else {
      askingQuit = 1;
      chooseQuit = 0;
    }
    return;
  }
  if (k == 'y' && x) {
    x->fav = !x->fav;
    rebuild();
    if (discover && (flags & 1))
      detail = 0;
    return;
  }
  if (k == 'a' && x) {
    if (!detail)
      detail = 1;
    else if (x->own) {
      opensessions(x);
    } else {
      addToShelf(x);
      detail = 0;
    }
    return;
  }
  if (detail)
    return;
  if (k == 'x') {
    if (discover)
      filter = 1;
    else
      view = (view + 1) % 3;
    return;
  }
  if (discover && k == 's')
    b = b + 25 < m ? b + 25 : 0;
}
#include "pages.h"
static char keyboard(int sym) {
  switch (sym) {
  case 13:
  case 'a':
    return 'a';
  case 27:
  case 'b':
    return 'b';
  case 'x':
  case 'y':
  case 'r':
  case 'l':
  case 's':
    return sym;
  case 1073741906:
    return 'u';
  case 1073741905:
    return 'd';
  case 1073741904:
    return '<';
  case 1073741903:
    return '>';
  case ' ':
    return '?';
  }
  return 0;
}
static void shot(const char *path) {
  frame();
  static U pixels[600][800];
  assert(!RenderReadPixels(ren, NULL, 0x16362004, pixels, 3200));
  FILE *f = fopen(path, "wb");
  assert(f);
  fprintf(f, "P6\n800 600\n255\n");
  for (int j = 0; j < 600; j++)
    for (int i = 0; i < 800; i++) {
      U c = pixels[j][i];
      unsigned char p[] = {RGB(c)};
      fwrite(p, 1, 3, f);
    }
  fclose(f);
  RenderPresent(ren);
}
static void test(void) {
  assert(n == 5 && m == 485);
  pages[DEVICE].rail = TOOLS;
  action('u');
  assert(tier == NAV);
  shot("nav.ppm");
  action('>');
  action('d');
  assert(page == TOOLBOX);
  shot("tools.ppm");
  action('a');
  assert(panel == 1);
  action('b');
  action('>');
  action('a');
  assert(tapes() && directBackup);
  action('b');
  assert(!panel && page == TOOLBOX);
  action('>');
  action('a');
  assert(panel == 2);
  action('b');
  action('>');
  action('a');
  assert(about);
  action('b');
  action('b');
  assert(page == LIB);
  tool = DEVICE;
  pages[DEVICE].rail = MAIN;
  action('r');
  action('r');
  assert(page == DEVICE && tier == NAV);
  action('d');
  assert(panel == 1);
  action('b');
  action('b');
  assert(page == LIB);
  pages[DEVICE].rail = TOOLS;
  tool = DEVICE;
  action('a');
  assert(tier == ACTIONS);
  action('u');
  action('>');
  assert(a == 1);
  action('<');
  action('d');
  action('>');
  action('>');
  action('>');
  action('a');
  assert(dialog == MANAGE && choice == 0);
  action('b');
  action('b');
  assert(!detail && a == 0);
  puts("PASS page promotion, tiers and tool return");

  for (view = 0; view < 3; ++view) {
    action('b');
    assert(askingQuit && !chooseQuit && !quit);
    if (!view)
      shot("quit.ppm");
    action('b');
    assert(!askingQuit && !quit);
    action('b');
    action('>');
    action('b');
    action('b');
    action('a');
    assert(!askingQuit && !quit);
    action('b');
    action('l');
    action('x');
    action('>');
    assert(!discover && askingQuit && chooseQuit);
    action('a');
    assert(quit);
    quit = 0;
  }
  view = 0;
  action('a');
  action('b');
  assert(!detail && !askingQuit);
  action('l');
  action('b');
  assert(!discover && !askingQuit);
  job = 1;
  action('b');
  assert(!askingQuit && !quit);
  job = 0;
  puts("PASS: all quit dialogs, cancellation, confirmation, back and download "
       "guard");
  action('?');
  assert(panel == 1 && unitIndex == 1);
  shot("device.ppm");
  action('>');
  assert(unitIndex == 2);
  action('<');
  assert(unitIndex == 1);
  strcpy(summary, "Firmware ID   FM-1_918");
  strcpy(extra, "Interpretation   FM-1_918   /   Felucca");
  reported = 1;
  shot("sample-id.ppm");
  strcpy(summary, "M-Bootloader 2.4   /   Example");
  strcpy(extra, "JEDEC 0x856014    /    1 MiB    /    Unit d1695eb56f1c");
  shot("sample-loader.ppm");
  action('>');
  assert(!*summary && !reported);
  action('<');
  action('x');
  assert(panel == 4 && !instrument && allBackups);
  shot("vault.ppm");
  action('b');
  action('s');
  shot("packages.ppm");
  action('b');
  action('>');
  assert(a == 1);
  slide = GetTicks() - 50;
  shot("slide.ppm");
  action('<');
  delta = 0;
  action('a');
  shot("cart.ppm");
  info[current() - data].stored = 1;
  shot("downloaded.ppm");
  action('>');
  action('a');
  assert(swapState == STOPPED);
  action('b');
  assert(panel == 0);
  info[current() - data].stored = 0;
  targetCart = current();
  panel = 5;
  swapInfo[0] = 0;
  swapState = PREPARE;
  suggestTitle();
  chooseRoute=1; shot("route.ppm"); action('x'); assert(!chooseRoute);
  direct=APP_CHECK; strcpy(runningID,"FM-1_920"); keepCopy=0; swapState=REVIEW; shot("direct.ppm");
  swapState=ARMED; shot("direct-arm.ppm"); swapState=SERVING; direct=WAIT_UPDATE; shot("handoff.ppm");
  direct=OFFLINE_INSTALL; keepCopy=1; swapState=PREPARE;
  shot("swap.ppm");
  action('>');
  assert(!keepCopy);
  shot("skip.ppm");
  action('<');
  assert(keepCopy);
  strcpy(unitAtCopy, "0123456789ab");
  strcpy(chipAtCopy, "0x856014");
  swapState = REVIEW;
  shot("review.ppm");
  action('a');
  action('x');
  assert(swapState == REVIEW);
  action('>');
  shot("armed.ppm");
  action('a');
  assert(swapState == ARMED);
  action('b');
  assert(!panel && swapState == IDLE);
  tier = ACTIONS;
  option = 0;
  action('a');
  assert(panel == 4 && !nlinks);
  shot("empty.ppm");
  action('x');
  assert(mode == CONFIRM_CART);
  shot("label.ppm");
  action('a');
  assert(mode == CONFIRM_CART);
  action('b');
  assert(tapes());
  action('x');
  action('>');
  action('a');
  assert(mode == CREATE);
  char beforeTitle[25];
  strcpy(beforeTitle, tapeName);
  action('x');
  assert(strcmp(tapeName, beforeTitle));
  shot("prepare.ppm");
  memset(imagebuf, 0x25, CAP);
  imagebuf[3] = 31;
  little16(imagebuf + APP_START, xmodem(imagebuf + APP_START + 2, 30));
  encBytes(imagebuf + APP_START, 32, 0x980f);
  fingerprint((Byte *)"12345678", seen);
  assert(storeimage());
  finishCapture();
  assert(!strcmp(links[0].title, tapeName));
  assert(mode == LINKED && nlinks == 1 &&
         !strcmp(links[0].id, current()->v[0]));
  char oldsha[65], newsha[65];
  assert(digest(saves.gl_pathv[0], oldsha));
  action('s');
  assert(mode == 1 && nlinks == 1);
  action('a');
  assert(mode == 2);
  shot("link.ppm");
  action('a');
  assert(!mode && nlinks == 1);
  action('a');
  assert(mode == 3);
  shot("keyboard.ppm");
  strcpy(draft, "SUNDAY AFTERNOON");
  action('y');
  action('b');
  action('s');
  assert(nlinks == 1 && !strcmp(links[0].title, "SUNDAY AFTERNOON"));
  shot("sessions.ppm");
  action('d');
  action('>');
  action('>');
  action('>');
  action('a');
  assert(restoring && panel == 5 && swapState == PREPARE);
  shot("restore.ppm");
  action('>');
  assert(!keepCopy && swapState == PREPARE);
  swapState = COMPARED;
  shot("same.ppm");
  changedSectors = 3;
  shot("compare.ppm");
  swapState = REVIEW;
  strcpy(tapeName, "Morning Sun");
  shot("tape-review.ppm");
  keepCopy = 1; shot("tape-save.ppm"); keepCopy = 0;
  action('x');
  assert(swapState == REVIEW);
  action('>');
  shot("tape-armed.ppm");
  action('b');
  assert(tapes() && !restoring && nlinks == 1 && pick == 0);
  action('d');
  action('>');
  action('>');
  action('a');
  assert(mode == RESULTS);
  action('b');
  assert(tapes());
  char unit[65], other[65];
  assert(getunit(sourcefile(0), unit) && !strcmp(unit, seen));
  fingerprint((Byte *)"87654321", other);
  fileOK = 1;
  mode = RESULTS;
  usb = 2;
  compareID(unit, other);
  assert(unitCheck == DIFFERENT);
  shot("different.ppm");
  compareID(unit, seen);
  assert(unitCheck == MATCH);
  shot("match.ppm");
  usb = 0;
  fingerprint((Byte *)"00000000", other);
  compareID(unit, other);
  assert(unitCheck == UNKNOWN);
  action('b');
  char oldmeta[512];
  snprintf(oldmeta, sizeof oldmeta, "%s.unit", sourcefile(0));
  assert(!unlink(oldmeta));
  action('y');
  assert(mode == RESULTS && fileOK && unitCheck == UNKNOWN);
  shot("legacy.ppm");
  action('b');
  action('s');
  action('a');
  action('x');
  assert(nlinks == 1 && mode == ALL_FILES && !strcmp(links[0].id, "-"));
  action('a');
  action('a');
  assert(nlinks == 1 && mode == LINKED);
  action('b');
  action('b');
  action('?');
  action('x');
  assert(!instrument && nlinks == 1);
  shot("all.ppm");
  action('y');
  assert(mode == RESULTS && fileOK && unitCheck == UNKNOWN);
  action('b');
  action('b');
  action('b');
  action('a');
  action('a');
  assert(digest(sourcefile(0), newsha) && !strcmp(oldsha, newsha) &&
         verifyfile(sourcefile(0)));
  action('b');
  assert(!panel && detail);
  puts("PASS: session UI, rename, persistence, unlink, legacy image "
       "preservation, unit match and refusal");
  action('b');
  Item *kept = current();
  for (view = 0; view < 3; view++) {
    action('a');
    action('a');
    action('a');
    assert(panel == 4 && mode == 3 && kept->own);
    action('b');
    action('b');
    action('x');
    shot("manage.ppm");
    action('d');
    action('d');
    action('a');
    shot("remove.ppm");
    action('a');
    assert(kept->own && !dialog);
    action('x');
    action('d');
    action('d');
    action('a');
    action('>');
    action('b');
    assert(kept->own && dialog == MANAGE);
    action('b');
    action('b');
  }
  view = 0;
  action('a');
  action('x');
  action('d');
  action('d');
  action('a');
  action('>');
  action('a');
  assert(!kept->own && n == 4 && !detail);
  action('s');
  assert(dialog == ADD_BACK && available == 1);
  action('a');
  assert(current() == kept && kept->own);
  action('a');
  action('a');
  assert(nlinks == 1 && verifyfile(sourcefile(0)));
  action('b');
  action('b');
  Item *lost = byid("infekt");
  lost->own = 0;
  lost->removed = 0;
  rebuild();
  action('s');
  shot("addback.ppm");
  assert(available == 1 && missing[0] == lost);
  action('a');
  assert(current() == lost && n == 5);
  shot("collection.ppm");
  puts("PASS repeated A, Keep, Back, confirm remove, re-link intact, missing "
       "InfeKt recovery");
  action('x');
  shot("shelf.ppm");
  action('l');
  shot("discover.ppm");
  action('x');
  action('d');
  action('d');
  action('d');
  action('a');
  action('d');
  action('a');
  assert(m == 9);
  shot("filter.ppm");
  action('b');
  action('a');
  shot("detail.ppm");
  action('y');
  int old = n;
  int add = !current()->own;
  action('a');
  assert(n == old + add);
  save();
  assert(!failed);
  count = 0;
  load();
  assert(m == 9 && view == 1 && hub[0]->fav && n == old + add);
  puts("PASS: 485 entries, shelf, compound filters, favorite and state "
       "roundtrip");
}
int main(int argc, char **argv) {
  int testing = argc > 1 && !strcmp(argv[1], "--selftest");
  fprintf(stderr, "CartRack v%s started\n", RELEASE);
  load();
  manifest();
  mkdir("packages", 0755);
  mkdir("inbox", 0755);
  if (argc == 3 && !strcmp(argv[1], "--fetch")) {
    Item *x = byid(argv[2]);
    return x ? fetch(x) : 4;
  }
  bind_sdl();
  scan();
  if (Init(0x2020)) {
    fprintf(stderr, "%s\n", GetError());
    return 1;
  }
  SetHint("SDL_RENDER_SCALE_QUALITY", "1");
  ShowCursor(0);
  P window = CreateWindow("CartRack", 0, 0, 800, 600, testing ? 8 : 0x1001);
  if (!window || !(ren = CreateRenderer(window, -1, 0))) {
    fprintf(stderr, "%s\n", GetError());
    return 1;
  }
  RenderSetLogicalSize(ren, 800, 600);
  assets();
  if (testing) {
    test();
    Quit();
    return 0;
  }
  for (int i = 0; i < NumJoysticks(); i++) {
    int mapped = IsGameController(i);
    P pad = mapped ? GameControllerOpen(i) : JoystickOpen(i);
    fprintf(stderr, "pad %d mapped %d open %d\n", i, mapped, pad != NULL);
  }
  RenderCopy(ren, logo, NULL, NULL);
  RenderPresent(ren);
  Delay(800);
  U next = 0, repeat = 0;
  char held = 0;
  int dirty = 1;
  while (!quit) {
    union {
      uint64_t align;
      U type;
      unsigned char e[64];
    } ev;
    while (PollEvent(&ev)) {
      U t = ev.type;
      int key = 0;
      memcpy(&key, ev.e + 20, 4);
      int btn = ev.e[12];
      char k = 0;
      if (t == 0x100 && swapState != SERVING && swapState != RECHECK)
        quit = 1;
      if (t == 0x300)
        k = keyboard(key);
      if ((t == 0x650 || (t == 0x600 && !IsGameController(0))) && btn < 2) {
        int16_t value;
        memcpy(&value, ev.e + 16, 2);
        static char axes[2];
        char dir = value > 16000    ? (btn ? 'd' : '>')
                   : value < -16000 ? (btn ? 'u' : '<')
                                    : 0;
        if (dir == axes[btn])
          continue;
        if (held == axes[btn])
          held = 0;
        axes[btn] = dir;
        k = dir;
      }
      if (t == 0x651 || t == 0x652) {
        const char map[] = "bayxs ?  lrud<>";
        if (btn < 15)
          k = map[btn];
        if (t == 0x652) {
          if (k == held)
            held = 0;
          continue;
        }
      } else if ((t == 0x603 || t == 0x604) && !IsGameController(0)) {
        const char map[] = "bayxlr  s?ud<>";
        if (btn < 14)
          k = map[btn];
        if (t == 0x604) {
          if (k == held)
            held = 0;
          continue;
        }
      } else if (t == 0x602 && !IsGameController(0)) {
        int h = ev.e[13];
        k = h & 1 ? 'u' : h & 2 ? '>' : h & 4 ? 'd' : h & 8 ? '<' : 0;
        held = 0;
      }
      if (k) {
        if (!strchr("ud<>", k)) {
          held = 0;
          delta = 0;
        }
        if (t != 0x300 && strchr("ud<>", k)) {
          held = k;
          repeat = GetTicks() + 350;
        }
        action(k);
        dirty = 1;
        if (!strchr("ud<>", k))
          save();
      }
    }
    U now = GetTicks();
    if (held && now >= repeat) {
      action(held);
      dirty = 1;
      repeat = now + ((!discover && !view && !panel) ? 180 : 105);
    }
    if (now >= next) {
      int status = passive_status();
      int link = wifiLink();
      if (wifi != link)
        dirty = 1;
      wifi = link;
      if (status != usb || panel == 1)
        dirty = 1;
      usb = status;
      next = now + 1200;
    }
    if (panel == 5 && (swapState == SERVING || (reader >= 0 && swapState != REVIEW && swapState != ARMED))) {
      swapTick();
      dirty = 1;
    } else if (reader >= 0 && panel != 5) {
      stepread();
      if (reader < 0 && *lastCapture)
        finishCapture();
      dirty = 1;
    }
    if (finished() || delta)
      dirty = 1;
    if (dirty) {
      frame();
      RenderPresent(ren);
      dirty = 0;
    }
    if (reader < 0 || swapState == REVIEW || swapState == ARMED)
      Delay(14);
  }
  if (job) {
    kill(job, SIGTERM);
    waitpid(job, NULL, 0);
    unlink("packages/download.part");
  }
  save();
  Quit();
  return 0;
}
