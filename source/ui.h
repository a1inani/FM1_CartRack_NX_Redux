static int panel;
#include "vault.h"
#include "passports.h"
#include "inspector.h"
#include "sessions.h"
#include "install.h"
static U slide;
static int delta;
static void carousel(void) {
  float off = 0;
  if (delta && n > 1) {
    float u = (GetTicks() - slide) / 175.f;
    if (u >= 1)
      delta = 0;
    else
      off = delta * (1 - u) * (1 - u) * (1 - u);
  }
  for (int layer = 2; layer >= 0; layer--)
    for (int i = -2; i <= 2; i++) {
      if (n == 1 && i)
        continue;
      float p = i + off, dist = fabsf(p);
      if (dist > 2.5 || (int)(dist + .5f) != layer)
        continue;
      int w = 318 - 85 * fminf(1, dist), left = 400 + 124 * p - w / 2;
      cart(local[(a + i + n * 2) % n], left, 300 - w / 2, w, 0);
    }
}
static void panels(void) {
 if(panel==5){swapDraw();return;}
  if (panel == 4) {
    sessionsdraw();
    return;
  }
  if (panel) {
    box(0, 65, 800, 477, PAPER);
    box(0, 546, 800, 54, DARK);
    if (panel == 1) {
      inspectorView();
    } else {
      char line[512];
      snprintf(line, sizeof line,
               "Packages    /    %d saved    /    %d invalid", total, ignored);
      text(23, 78, 30, 751, INK, line);
      if (!total) {
        text(27, 158, 32, 740, INK, "No saved packages yet");
        text(27, 222, 25, 740, INK,
             "Open an instrument and press X to download.");
        text(27, 277, 25, 742, INK,
             "Or copy .fwsc files into saves/cartrack/inbox, then press X.");
      }
      for (int i = chosen / 5 * 5; i < total && i < chosen / 5 * 5 + 5; i++) {
        Package *r = &records[i];
        int y = 133 + i % 5 * 66;
        if (chosen == i)
          box(18, y, 764, 64, FIRE);
        text(27, y + 4, 28, 445, INK, r->title);
        text(490, y + 4, 24, 273, INK, r->version);
        snprintf(line, sizeof line, "%s   /   %.12s   /   %s", r->product,
                 r->hash, r->match ? "HUB MATCH" : "UNVERIFIED");
        text(27, y + 35, 20, 725, INK, line);
      }
      text(23, 483, 22, 750, INK,
           "Versions kept by hash. Install verified releases from Library.");
      text(24, 561, 25, 750, PAPER,
           "X  Import inbox     Select  Device     B  Back");
    }
  }
  if (*message) {
    box(12, 493, 776, 49, GOLD);
    text(23, 504, 24, 750, INK, message);
  }
}
