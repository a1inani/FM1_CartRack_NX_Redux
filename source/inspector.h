// Only user-initiated identity and loader hello requests. No flash reads.
#define REPORT "FM1-Inventory.jsonl"
static const char *labels[] = {"#1 Orange 1", "#2 White", "#3 Black",
                               "#4 Orange 2", "Other"};
static int unitIndex = 1, reported;
static char summary[160], extra[180];
static void clearInspection(void) {
  reported = 0;
  summary[0] = extra[0] = 0;
}
static int appendObservation(const char *type, int boot, const char *product) {
  char *line = NULL;
  size_t size = 0;
  FILE *f = open_memstream(&line, &size);
  if (!f)
    return 0;
  header(f, "inspection");
  fputs(",\"user_label\":", f);
  js(f, labels[unitIndex]);
  fputs(",\"result\":", f);
  js(f, type);
  fputs(",\"usb_product\":", f);
  js(f, product);
  fputs(",\"status\":", f);
  js(f, summary);
  if (boot)
    bootJSON(f);
  else if (!strcmp(type, "identity")) {
    fputs(",\"observed_identity\":", f);
    js(f, observedID);
    fputs(",\"catalog_interpretation\":", f);
    js(f, extra);
  }
  fputs("}\n", f);
  int ok = !ferror(f);
  if (fclose(f))
    ok = 0;
  if (!ok) {
    free(line);
    return 0;
  }
  // Preserve earlier observations, including failures and repeat readings.
  char *old = NULL;
  size_t n = 0;
  FILE *in = fopen(REPORT, "rb");
  if (!in && errno != ENOENT)
    ok = 0;
  if (in) {
    if (fseek(in, 0, SEEK_END) || ftell(in) < 0 || ftell(in) > 4194304)
      ok = 0;
    if (ok) {
      n = ftell(in);
      rewind(in);
      old = malloc(n + size + 1);
      if (!old || fread(old, 1, n, in) != n || (n && old[n - 1] != '\n') ||
          memchr(old, 0, n))
        ok = 0;
    }
    fclose(in);
  }
  if (ok && old)
    memcpy(old + n, line, size + 1);
  if (ok)
    ok = atomictext(REPORT, old ? old : line);
  free(old);
  free(line);
  return ok;
}
static void recordScan(void) {
  clearInspection();
  routes();
  Route before = route;
  const char *result = "unmatched";
  int boot = 0;
  if (route.candidates != 1) {
    strcpy(summary, route.candidates ? "Multiple MIDI endpoints"
                                     : "No recognized FM-1 MIDI endpoint");
    strcpy(extra, route.candidates
                      ? "Connect just one FM-1."
                      : "Check power, USB data cable and host port.");
  } else if (!strcmp(route.product, "FM-1 Update")) {
    probe(0);
    boot = ready;
    ready = 0;
    if (boot) {
      result = "loader_hello";
      snprintf(summary, sizeof summary, "M-Bootloader %s", bootVersion);
      snprintf(extra, sizeof extra, "JEDEC %s    /    1 MiB    /    Unit %.12s",
               *flashModel ? flashModel : "unknown",
               strlen(seen) == 64 ? seen : "unknown");
    } else {
      result = "loader_unknown";
      snprintf(summary, sizeof summary, "%s", note);
      strcpy(extra,
             "Version and flash chip unknown. No update needed for this test.");
    }
  } else {
    observedID[0] = 0;
    query();
    if (*observedID && !strncasecmp(observedID, "MBOOT", 5)) {
      result = "loader_identity";
      strcpy(summary, "Bootloader identity received");
      strcpy(extra, "Chip details unknown. Use MIDI MODE if available.");
    } else if (*observedID) {
      result = "identity";
      snprintf(summary, sizeof summary, "Firmware ID   %s", observedID);
      snprintf(extra, sizeof extra, "Interpretation   %s", reply);
    } else {
      result = "identity_unknown";
      snprintf(summary, sizeof summary, "%s", reply);
      strcpy(extra, "Firmware and bootloader remain unknown.");
    }
  }
  routes();
  if (memcmp(&before, &route, sizeof route)) {
    strcpy(summary, "Connection changed. Try again.");
    extra[0] = 0;
    return;
  }
  reported = appendObservation(result, boot,
                               route.candidates == 1 ? route.product : NULL)
                 ? 1
                 : -1;
}
static void inspectorView(void) {
  routes();
  text(26, 76, 34, 747, INK, "Device Inspector    /    Read only");
  box(24, 128, 752, 60, FIRE);
  char label[128];
  snprintf(label, sizeof label, "<   %s   >       Left / Right selects a label",
           labels[unitIndex]);
  text(40, 143, 28, 716, INK, label);
  text(28, 202, 21, 724, INK, "CURRENT USB CONNECTION");
  text(28, 229, 31, 739, INK,
       route.candidates == 1 ? route.product
       : route.candidates    ? "Multiple endpoints"
                             : "No recognized FM-1 MIDI endpoint");
  box(23, 282, 754, 139, INK);
  text(38, 296, 21, 720, GOLD,
       *summary ? "LAST INSPECTION FOR THIS LABEL"
                : "START WITH THE FM-1 POWERED ON NORMALLY");
  text(38, 330, 29, 720, PAPER,
       *summary ? summary : "A   Inspect and add to report");
  text(38, 378, 22, 717, PAPER,
       *summary ? extra : "In MIDI MODE, A checks the bootloader instead.");
  text(26, 438, 25, 748, INK,
       reported > 0   ? "Saved on Brick    /    saves/cartrack/" REPORT
       : reported < 0 ? "Report not saved. Check storage and permissions."
                      : "Select the color before pressing A. No synth writes.");
  text(26, 488, 23, 746, INK,
       "Keep the same label for both modes. Unknown is OK.");
  text(
      24, 558, 24, 754, PAPER,
      "A Inspect + save    X Sessions    Select Packages    Y About    B Back");
}
