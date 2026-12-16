// A page can live on either rail. Leaf pages enter their existing modal
// workflow.
enum Rail { MAIN, TOOLS };
enum Tier { NAV, CONTENT, ACTIONS };
enum PageId {
  DISC,
  LIB,
  TOOLBOX,
  DEVICE,
  BACKUPS,
  PACKAGES,
  ABOUT,
  PAGE_COUNT
};
typedef struct {
  const char *title, *hint;
  enum Rail rail;
  void (*enter)(void);
  void (*paint)(void);
  void (*key)(char);
} Page;
static int page = LIB, tool = DEVICE, tier = CONTENT, option, wifi,
           directBackup;
static void action(char);
static void browse(char);
static void collection(void);
static void toolsView(void);
static void toolsKey(char);
static void openDevice(void) {
  panel = 1;
  clearInspection();
  routes();
}
static void archives(void) {
  directBackup = 1;
  opensessions(NULL);
}
static void packagesPage(void) { panel = 2; }
static void credits(void) { about = 1; }
#ifndef INSPECTOR_RAIL
#define INSPECTOR_RAIL TOOLS
#endif
static Page pages[PAGE_COUNT] = {
    [DISC] = {"Discover", "", MAIN, NULL, collection, browse},
    [LIB] = {"Library", "", MAIN, NULL, collection, browse},
    [TOOLBOX] = {"Tools", "", MAIN, NULL, toolsView, toolsKey},
    [DEVICE] = {"Device", "Inspect one FM-1 and save a report.", INSPECTOR_RAIL,
                openDevice},
    [BACKUPS] = {"All sessions", "Find and check backups from every cartridge.",
                 TOOLS, archives},
    [PACKAGES] = {"Packages", "Inspect downloads and import local files.",
                  TOOLS, packagesPage},
    [ABOUT] = {"About", "Version, credits and controls.", TOOLS, credits}};
static int neighbor(int i, int d, enum Rail r) {
  for (int j = 0; j < PAGE_COUNT; j++) {
    i = (i + PAGE_COUNT + d) % PAGE_COUNT;
    if (pages[i].rail == r)
      return i;
  }
  return i;
}
static void resetTier(void) {
  tier = CONTENT;
  option = 0;
}
static void changePage(int id) {
  if (panel == 4)
    sessionkeys('b');
  panel = directBackup = detail = filter = delta = 0;
  page = id;
  discover = id == DISC;
  resetTier();
  if (pages[tool].rail != TOOLS)
    tool = neighbor(tool, 1, TOOLS);
}
static void toolsKey(char k) {
  if (k == '<' || k == '>')
    tool = neighbor(tool, k == '<' ? -1 : 1, TOOLS);
  if (k == 'a')
    pages[tool].enter();
}
static int tapes(void) { return panel == 4 && mode <= ALL_FILES; }
typedef struct {
  const char *label;
  char key;
} Command;
static int commands(Command *c) {
  int i = 0;
  if (tapes()) {
    if (nlinks)
      c[i++] =
          (Command){instrument && allBackups ? "File here" : "Rename", 'a'};
    c[i++] = (Command){"New session", 'x'};
    if (nlinks)
      c[i++] = (Command){"Check", 'y'};
    if (nlinks)
      c[i++] = (Command){"Restore", 'T'};
    if (instrument)
      c[i++] = (Command){allBackups ? "Mine" : "All sessions", 's'};
  } else if (detail && current()) {
    Item *x = current();
    c[i++] = (Command){x->own ? "Sessions" : "Add to library", 'a'};
    if (!discover && info[x - data].stored)
      c[i++] = (Command){"Install", 'I'};
    else
      c[i++] = (Command){"Download", 'D'};
    c[i++] = (Command){x->fav ? "Unfavorite" : "Favorite", 'y'};
    if (!discover)
      c[i++] = (Command){"Manage", 'x'};
  } else if (discover) {
    if (m)
      c[i++] = (Command){"Details", 'a'};
    c[i++] = (Command){"Filters", 'x'};
    if (m)
      c[i++] = (Command){current()->fav ? "Unfavorite" : "Favorite", 'y'};
  }
  return i;
}
static void browse(char k) {
  if (k == '<' || k == '>') {
    int num = discover ? m : n, *pos = discover ? &b : &a;
    if (num > 1) {
      int d = k == '<' ? -1 : 1;
      *pos = (*pos + d + num) % num;
      if (!discover && !detail && !view) {
        slide = GetTicks();
        delta = d;
      }
    }
    return;
  }
  if (k == 'I' && !discover && detail && current() && current()->own) {
    openSwap(current());
    return;
  }
  if (k == 'D') {
    if (current() && !job)
      download(current());
    return;
  }
  workflowKey(k);
  if (detail && k == 'a' && !panel)
    tier = ACTIONS;
  if (!detail && !panel)
    resetTier();
}
static void action(char k) {
  if (!k)
    return;
  if (dialog || askingQuit || about || filter || (panel && !tapes())) {
    int prev = panel;
    workflowKey(k);
    if (prev == 4 && tapes())
      resetTier();
    if (!detail && !panel)
      resetTier();
    if (dialog == CLOSED)
      option = 0;
    return;
  }
  if (!job)
    *message = 0;
  if (k == 'b') {
    if (tier == NAV) {
      resetTier();
      return;
    }
    if (tapes()) {
      sessionkeys('b');
      if (directBackup)
        panel = directBackup = 0;
      resetTier();
      if (detail)
        tier = ACTIONS;
      return;
    }
    resetTier();
    if (detail)
      detail = 0;
    else if (page != LIB)
      changePage(LIB);
    else
      workflowKey(k);
    return;
  }
  if (k == 'l' || k == 'r' || (tier == NAV && (k == '<' || k == '>'))) {
    int next = neighbor(page, k == 'l' || k == '<' ? -1 : 1, MAIN);
    changePage(next);
    tier = (k == '<' || k == '>' || pages[next].enter) ? NAV : CONTENT;
    return;
  }
  if (tier == NAV) {
    if (k == 'a' || k == 'd') {
      resetTier();
      if (pages[page].enter && !panel)
        pages[page].enter();
    }
    return;
  }
  if (pages[page].enter && !panel) {
    if (k == 'a')
      pages[page].enter();
    else
      tier = NAV;
    return;
  }
  Command c[5];
  int num = commands(c);
  if (option >= num)
    option = 0;
  if (k == 'u') {
    tier = tier == ACTIONS ? CONTENT : NAV;
    option = 0;
    return;
  }
  if (k == 'd') {
    if (num)
      tier = ACTIONS;
    return;
  }
  if (tier == ACTIONS && num) {
    if (k == '<' || k == '>') {
      option = (option + num + (k == '<' ? -1 : 1)) % num;
      return;
    }
    if (k == 'a')
      k = c[option].key;
  }
  if (tapes()) {
    if (k == 'T') {
      resetTier();
      openTape();
      return;
    }
    if (k == '<' || k == '>')
      sessionkeys(k == '<' ? 'u' : 'd');
    else {
      sessionkeys(k);
      resetTier();
    }
    return;
  }
  if (k == '?') {
    openDevice();
    return;
  }
  pages[page].key(k);
  if (panel)
    resetTier();
}
static void center(int x, int y, int h, int w, U color, const char *s) {
  float len = 0;
  for (const unsigned char *p = (const unsigned char *)s; *p; p++)
    if (*p >= 32 && *p < 128)
      len += glyph[*p - 32].xadvance * h / 48.f;
  text(x - (int)fminf(len, w) / 2, y, h, w, color, s);
}
static void toolsView(void) {
  int id = pages[page].enter ? page : tool;
  if (!pages[page].enter) {
    int count = 0, j = 0;
    for (int i = 0; i < PAGE_COUNT; i++)
      count += pages[i].rail == TOOLS;
    int width = 720 / (count ? count : 1);
    for (int i = 0; i < PAGE_COUNT; i++)
      if (pages[i].rail == TOOLS) {
        int x = 40 + j++ * width;
        box(x, 161, width - 6, 64, i == id ? FIRE : 0x674531);
        center(x + width / 2 - 3, 178, 27, width - 18, i == id ? INK : PAPER,
               pages[i].title);
      }
  }
  box(74, 255, 652, 246, PAPER);
  text(103, 274, 43, 591, INK, pages[id].title);
  box(103, 333, 592, 4, FIRE);
  text(103, 352, 26, 590, INK, pages[id].hint);
  text(103, 441, 28, 580, INK, "A   Open tool");
}
static void tapeView(void) {
  char line[384], base[256] = "";
  for (int i = 2; i >= 0; i--) {
    int x = 110 - i * 24, y = 148 + i * 14;
    box(x - 5, y + 4, 215, 291, 0x33261c);
    box(x, y, 210, 284, i ? 0xb79c79 : PAPER);
    if (i)
      continue;
    box(x + 12, y + 22, 184, 235, INK);
    for (int j = 0; j < 4; j++)
      box(x + 124, y + 22 + j * 12, 72, 12,
          (U[]){0xffbd27, 0xff7819, 0xed4625, 0xae3024}[j]);
    for (int j = 0; j < 2; j++)
      for (int z = -26; z <= 26; z++) {
        int w = sqrt(676 - z * z);
        box(x + 88 - w, y + 78 + j * 122 + z, 2 * w, 1, PAPER);
        if (abs(z) < 12) {
          w = sqrt(144 - z * z);
          box(x + 88 - w, y + 78 + j * 122 + z, 2 * w, 1, DARK);
        }
      }
    box(x + 75, y + 118, 26, 45, 0x875d40);
  }
  box(363, 149, 396, 282, PAPER);
  const char *title = "No sessions yet",
             *name = instrument ? instrument->v[1] : "All cartridges";
  if (nlinks) {
    Session *r = links + pick;
    basenameof(sourcefile(pick), base);
    title = *r->title ? r->title : base;
    Item *old = byid(r->id);
    name = old ? old->v[1] : "Unassigned";
    snprintf(line, sizeof line, "%d / %d     Unit %s", pick + 1, nlinks,
             *r->shortid ? r->shortid : "unknown");
  } else
    strcpy(line, "Choose New session to save.");
  text(382, 167, 33, 355, INK, title);
  text(382, 222, 27, 354, INK, name);
  box(380, 265, 354, 3, FIRE);
  text(382, 278, 21, 352, INK, base);
  text(382, 321, 24, 350, INK, line);
  text(382, 376, 21, 356, INK, "Full firmware + saved music");
  center(526, 440, 21, 514, PAPER,
         *notice      ? notice
         : allBackups ? "All sessions   /   Newest first"
                      : "Filed under this cartridge   /   Newest first");
}
static void collection(void) {
  Item *x = current();
  char line[300];
  if (detail && x) {
    cart(x, 62, 153, 276, 0);
    center(200, 431, 24, 285, GOLD, x->fav ? "* FAVORITE *" : x->v[3]);
    box(367, 142, 394, 315, PAPER);
    text(384, 153, 40, 360, INK, x->v[1]);
    text(384, 209, 24, 358, INK, x->v[2]);
    box(384, 248, 356, 3, FIRE);
    snprintf(line, sizeof line, "%s    /    Catalog %s", x->v[3], x->v[4]);
    text(384, 265, 25, 356, INK, line);
    snprintf(line, sizeof line, "%s    /    %s stars", x->v[5], x->v[9]);
    text(384, 302, 23, 356, INK, line);
    text(384, 338, 21, 356, INK, x->v[14]);
    snprintf(line, sizeof line, "Chip: %s    /    %s", x->v[12], x->v[13]);
    text(384, 370, 21, 356, INK, line);
    Info *in = info + (x - data);
    text(384, 408, 22, 356, INK,
         in->stored                           ? "Verified package on card"
         : in->other                          ? "Other version saved"
         : isdigit((unsigned char)*in->asset) ? "Available to download"
                                              : "Import only");
  } else if (discover || view == 2) {
    int pos = discover ? b : a, num = discover ? m : n;
    int rows = discover ? 4 : 5;
    snprintf(line, sizeof line, "%d / %d     %s    %s", num ? pos + 1 : 0, num,
             discover ? keys[sort] : "Library",
             discover ? (rev ? "DESC" : "ASC") : "");
    text(43, 134, 24, 697, PAPER,
         num        ? line
         : discover ? "No matches. X opens filters."
                    : "Select to add back a cartridge.");
    for (int j = pos / rows * rows; j < num && j < pos / rows * rows + rows;
         j++) {
      Item *r = discover ? hub[j] : local[j];
      int y = 171 + j % rows * 74;
      box(41, y, 718, 70, j == pos ? FIRE : PAPER);
      cart(r, 49, y + 4, 62, 0);
      text(124, y + 4, 29, 390, INK, r->v[1]);
      text(124, y + 39, 21, 384, INK, r->v[2]);
      text(534, y + 6, 24, 180, INK, r->v[discover && sort ? fields[sort] : 3]);
      text(534, y + 38, 19, 189, INK,
           info[r - data].stored ? "SAVED"
           : r->own              ? "IN LIBRARY"
                                 : "");
      if (r->fav)
        text(718, y + 12, 36, 28, INK, "*");
    }
  } else if (x) {
    if (view == 1) {
      for (int j = a / 6 * 6; j < n && j < a / 6 * 6 + 6; j++)
        cart(local[j], 83 + j % 3 * 226, 145 + j % 6 / 3 * 175, 159, j == a);
    } else
      carousel();
    snprintf(line, sizeof line, "%s%s    %d / %d", x->fav ? "* " : "", x->v[1],
             a + 1, n);
    center(400, 480, 32, 712, PAPER, line);
    snprintf(line, sizeof line, "%s   /   Catalog %s", x->v[2], x->v[4]);
    center(400, 518, 22, 714, MUTED, line);
  } else
    center(400, 282, 29, 700, PAPER,
           "Empty library. Select adds back a cartridge.");
}
static void frame(void) {
  if (dialog || askingQuit || about || filter || (panel && !tapes())) {
    workflowFrame();
    return;
  }
  box(0, 0, 800, 600, DARK);
  for (int j = 0; j < 10; j++)
    box(80 * j, 127, 79, 421,
        j % 3 == 0   ? 0x422618
        : j % 3 == 1 ? 0x492b1a
                     : 0x502f1d);
  if (tapes())
    tapeView();
  else if (pages[page].enter)
    toolsView();
  else
    pages[page].paint();
  RenderCopy(ren, logo, &(Rect){108, 398, 1280, 172}, &(Rect){13, 15, 198, 28});
  text(222, 15, 24, 105, GOLD, "v" RELEASE);
  text(580, 15, 23, 120, usb == 2 ? GOLD : MUTED,
       usb == 2 ? "FM-1 USB"
       : usb    ? "MIDI"
                : "FM-1 --");
  text(705, 15, 23, 88, wifi ? GOLD : MUTED, wifi ? "WiFi +" : "WiFi -");
  box(0, 58, 800, 69, tier == NAV ? FIRE : 0x291e16);
  U nav = tier == NAV ? INK : MUTED;
  center(110, 76, 29, 164, nav, pages[neighbor(page, -1, MAIN)].title);
  center(690, 76, 29, 164, nav, pages[neighbor(page, 1, MAIN)].title);
  center(400, 69, 42, 390, tier == NAV ? INK : GOLD,
         tapes()  ? "Sessions"
         : detail ? (discover ? "Discover > Firmware" : "Library > Firmware")
                  : pages[page].title);
  for (int i = 0; i < 2; i++) {
    text(i ? 767 : 5, 73, 33, 28, nav, i ? ">" : "<");
    box(i ? 765 : 0, 282, 35, 49, INK);
    text(i ? 767 : 5, 289, 33, 28, tier == CONTENT ? FIRE : MUTED,
         i ? ">" : "<");
  }
  Command c[5];
  int num = commands(c);
  if (num) {
    int w = 736 / num;
    for (int i = 0; i < num; i++) {
      int active = tier == ACTIONS && option == i;
      box(34 + w * i, 479, w - 6, 57, active ? FIRE : 0x382920);
      center(31 + w * i + w / 2, 493, 25, w - 16, active ? INK : PAPER,
             c[i].label);
    }
  }
  const char *help =
      tier == NAV ? "Left / Right   Sections      Down   Enter      B   Back"
      : tier == ACTIONS
          ? "Left / Right   Actions     A   Choose     Up   Browse     B   Back"
      : tapes() ? "Left / Right  Sessions    Down  Actions    X  New    B  Back"
      : page == TOOLBOX || pages[page].enter
          ? "Up   Sections     Left / Right   Tools     A   Open     B   Back"
      : detail
          ? "Up  Sections    Left / Right  Browse    Down  Actions    B  Back"
      : discover
          ? "Up  Sections    A  Details    X  Filter    Select  +25    B  "
            "Library"
          : "Up  Sections    A  Open    X  View    Select  Add back    B  Quit";
  center(400, 560, 25, 762, failed ? FIRE : PAPER,
         failed ? "Could not save preferences" : help);
  if (*message) {
    box(24, 550, 756, 48, GOLD);
    center(400, 561, 24, 725, INK, message);
  }
}
static int wifiLink(void) {
  FILE *f = fopen("/proc/net/wireless", "r");
  if (!f)
    return 0;
  char line[256], dev[32], path[90];
  int up = 0;
  while (fgets(line, sizeof line, f))
    if (sscanf(line, " %31[^ :]:", dev) == 1 && strchr(line, ':') &&
        !strchr(dev, '/')) {
      snprintf(path, sizeof path, "/sys/class/net/%s/carrier", dev);
      FILE *c = fopen(path, "r");
      if (c) {
        up |= fgetc(c) == '1';
        fclose(c);
      }
    }
  fclose(f);
  return up;
}
