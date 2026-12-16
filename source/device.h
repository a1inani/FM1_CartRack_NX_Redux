// Passive indicator never opens USB or MIDI nodes. Do not infer model from
// VID/PID.
#include <glob.h>
static int passive_status(void) {
  glob_t g = {0};
  int result = 0;
  if (!glob("/sys/bus/usb/devices/*/product", 0, NULL, &g)) {
    for (size_t j = 0; j < g.gl_pathc; j++) {
      FILE *f = fopen(g.gl_pathv[j], "r");
      char s[256];
      if (f) {
        if (fgets(s, sizeof s, f) &&
            (strcasestr(s, "infekt-fm1") || strcasestr(s, "fm-1")))
          result = 2;
        fclose(f);
      }
    }
  }
  globfree(&g);
  if (result)
    return result;
  glob_t m = {0};
  result = !glob("/dev/snd/midiC*D*", 0, NULL, &m);
  globfree(&m);
  return result;
}
