#include "titles.h"
// Human labels are deliberately separate from capture provenance.
typedef struct {
  char id[256], title[48], shortid[10];
  int index;
} Session;
static Session *links;
static int nlinks, pick, mode, keypos, allBackups;
enum {
  LINKED,
  ALL_FILES,
  FILE_UNDER,
  EDIT_NAME,
  RESULTS,
  CREATE,
  CONFIRM_CART
};
static int confirmLabel;
static int fileOK, unitCheck;
static char statusHelp[180];
static void showList(void) { mode = allBackups ? ALL_FILES : LINKED; }
static char draft[48], notice[160];
static Item *instrument;
static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -._";
static const char *sourcefile(int i) { return saves.gl_pathv[links[i].index]; }
static void basenameof(const char *file, char out[256]) {
  snprintf(out, 256, "%s", file + 6);
  out[strcspn(out, "/")] = 0;
}
static void refresh(int all) {
  free(links);
  links = NULL;
  nlinks = pick = 0;
  listfiles();
  if (!saves.gl_pathc)
    return;
  links = calloc(saves.gl_pathc, sizeof *links);
  if (!links) {
    strcpy(notice, "Insufficient memory");
    return;
  }
  for (int j = saves.gl_pathc - 1; j >= 0; j--) {
    const char *path = saves.gl_pathv[j];
    char meta[PATH_MAX + 32];
    snprintf(meta, sizeof meta, "%s.session", path);
    Session r = {.index = j};
    strcpy(r.id, "-");
    FILE *f = fopen(meta, "r");
    if (f) {
      if (fscanf(f, "CR6 %255s\n", r.id) == 1 &&
          fgets(r.title, sizeof r.title, f))
        r.title[strcspn(r.title, "\r\n")] = 0;
      fclose(f);
    }
    if (all || !strcmp(r.id, instrument->v[0])) {
      snprintf(meta, sizeof meta, "%s.unit", path);
      f = fopen(meta, "r");
      if (f) {
        char u[65];
        if (fscanf(f, "CR6 %*64s %64s", u) == 1 && strlen(u) == 64)
          snprintf(r.shortid, 10, "%.8s", u);
        fclose(f);
      }
      links[nlinks++] = r;
    }
  }
}
static void opensessions(Item *x) {
  instrument = x;
  allBackups = !x;
  showList();
  panel = 4;
  notice[0] = 0;
  refresh(allBackups);
}
static void savecaption(const char *id, const char *label) {
  char file[PATH_MAX + 32], line[340];
  const char *p = sourcefile(pick);
  if (!verifyfile(p)) {
    strcpy(notice, "Checksum failed. Label unchanged.");
    showList();
    return;
  }
  snprintf(file, sizeof file, "%s.session", p);
  snprintf(line, sizeof line, "CR6 %s\n%s\n", id, label);
  if (!atomictext(file, line)) {
    strcpy(notice, "Could not save label");
    showList();
    return;
  }
  int selected = links[pick].index;
  allBackups = !instrument || !strcmp(id, "-");
  showList();
  refresh(allBackups);
  for (int i = 0; i < nlinks; i++)
    if (links[i].index == selected)
      pick = i;
  strcpy(notice, "Saved. Image and checksum unchanged.");
}
enum { UNCHECKED, MATCH, DIFFERENT, UNKNOWN };
static void compareID(const char *unit, const char *live) {
  if (strlen(unit) != 64 || strlen(live) != 64) {
    unitCheck = UNKNOWN;
    strcpy(statusHelp, "This FM-1 did not provide a usable flash ID.");
    return;
  }
  unitCheck = !strcmp(unit, live) ? MATCH : DIFFERENT;
  strcpy(statusHelp, unitCheck == MATCH
                         ? "The connected FM-1 reports the same flash ID."
                         : "This backup reports a different flash ID.");
}
static void compareunit(void) {
  const char *p = sourcefile(pick);
  char unit[65];
  mode = RESULTS;
  ready = 0;
  unitCheck = UNCHECKED;
  fileOK = verifyfile(p);
  if (!fileOK) {
    strcpy(statusHelp,
           "Keep this file separate. Its checksum is missing or wrong.");
    return;
  }
  if (!getunit(p, unit)) {
    unitCheck = UNKNOWN;
    strcpy(statusHelp,
           "This backup has no usable device ID. Keep the original.");
    return;
  }
  probe(0);
  if (!ready) {
    snprintf(statusHelp, sizeof statusHelp, "%s", note);
    return;
  }
  ready = 0;
  compareID(unit, checked);
}
static void finishCapture(void) {
  int labeled=attachTitle(lastCapture,instrument);
  int linked=instrument&&labeled;
  allBackups=!linked;
  showList();
  refresh(allBackups);
  for (int j = 0; j < nlinks; j++)
    if (!strcmp(sourcefile(j), lastCapture))
      pick = j;
  snprintf(notice, sizeof notice, "%s",
           linked ? "Saved here. Both reads and file matched. Y checks unit."
           : instrument
               ? "Saved in All backups. Could not file under cartridge."
               : "Saved. Both reads and file matched. Y checks unit.");
  if (!sessionRecord(lastCapture, instrument))
    strcpy(notice, "Backup saved. Extra metadata could not be written.");
  lastCapture[0] = 0;
}
static void sessionkeys(char k) {
  notice[0] = 0;
  if (mode == CONFIRM_CART) {
    if (k == 'b') {
      showList();
      return;
    }
    if (k == '<')
      confirmLabel = 0;
    if (k == '>')
      confirmLabel = 1;
    if (k == 'a' && confirmLabel)
      mode = CREATE;
    return;
  }
  if (mode == CREATE) {
    if (reader >= 0) {
      if (k == 'b')
        endread("Cancelled. No new backup.");
      return;
    }
    if (k == 'b') {
      ready = 0;
      showList();
      return;
    }
    if (k == '<' || k == '>')
      suggestTitle();
    if(k=='x')suggestTitle();
    if (k == 'a') {
      if (job) {
        strcpy(note, "Wait for the download to finish.");
        return;
      }
      if (ready)
        probe(1);
      else
        probe(0);
    }
    return;
  }
  if (mode == RESULTS) {
    if (k == 'b' || k == 'a')
      showList();
    else if (k == 'y')
      compareunit();
    return;
  }
  if (mode == 3) {
    if (k == 'b') {
      showList();
      return;
    }
    if (k == 'u' || k == 'd')
      keypos = (keypos + (k == 'u' ? 30 : 10)) % 40;
    if (k == '<' || k == '>')
      keypos = (keypos + (k == '<' ? 39 : 1)) % 40;
    size_t len = strlen(draft);
    if (k == 'a' && len < 24) {
      draft[len] = alphabet[keypos];
      draft[len + 1] = 0;
    }
    if (k == 'x' && len)
      draft[len - 1] = 0;
    if (k == 'y')
      savecaption(links[pick].id, draft);
    return;
  }
  if (mode == FILE_UNDER) {
    if (k == 'b')
      showList();
    if (k == 'a')
      savecaption(instrument->v[0], links[pick].title);
    if (k == 'x' && !strcmp(links[pick].id, instrument->v[0]))
      savecaption("-", links[pick].title);
    return;
  }
  if (k == 'b') {
    panel = instrument ? 0 : 1;
    free(links);
    links = NULL;
    nlinks = 0;
    return;
  }
  if (k == 'x') {
    suggestTitle();confirmLabel = 0;
    mode = instrument ? CONFIRM_CART : CREATE;
    ready = 0;
    slot = 1;
    lastCapture[0] = 0;
    strcpy(note, "Connect the FM-1 to the rear USB port.");
    return;
  }
  if (k == 's' && instrument) {
    allBackups = !allBackups;
    showList();
    refresh(allBackups);
    return;
  }
  if (!nlinks)
    return;
  if (k == 'u' || k == 'd')
    pick = (pick + (k == 'u' ? nlinks - 1 : 1)) % nlinks;
  if (k == 'a') {
    if (allBackups && instrument)
      mode = FILE_UNDER;
    else {
      mode = EDIT_NAME;
      keypos = 0;
      strcpy(draft, links[pick].title);
    }
  } else if (k == 'y')
    compareunit();
}
static void sessionsdraw(void) {
  char s[560], base[256];
  box(0, 65, 800, 477, PAPER);
  box(0, 546, 800, 54, DARK);
  const char *heading = mode == EDIT_NAME      ? "Name backup"
                        : mode == FILE_UNDER   ? "File backup"
                        : mode == RESULTS      ? "Backup check"
                        : mode == CONFIRM_CART ? "Record session"
                        : mode == CREATE       ? "New backup"
                        : allBackups           ? "All backups"
                                               : "My backups";
  if (instrument)
    snprintf(s, sizeof s, "%s   /   %s", instrument->v[1], heading);
  else
    snprintf(s, sizeof s, "%s", heading);
  text(26, 78, 36, 745, INK, s);
  const char *foot = "B Back";
  if (mode == 3) {
    box(22, 139, 756, 61, INK);
    text(38, 152, 30, 716, PAPER, *draft ? draft : "_");
    for (int i = 0; i < 40; i++) {
      int l = 25 + i % 10 * 75, t = 225 + (i / 10) * 65;
      box(l, t, 65, 54, keypos == i ? FIRE : INK);
      char letter[2] = {alphabet[i], 0};
      text(l + 15, t + 10, 29, 40, keypos == i ? INK : PAPER,
           alphabet[i] == ' ' ? "SP" : letter);
    }
    text(26, 492, 20, 739, INK,
         "24 characters   /   Empty name restores the folder label");
    foot = "A Type     X Erase     Y Save     B Cancel";
  } else if (mode == CONFIRM_CART) {
    text(28, 159, 32, 740, INK, "Is this the firmware on your FM-1?");
    box(26, 227, 748, 75, INK);
    text(45, 243, 36, 710, GOLD, instrument->v[1]);
    text(28, 325, 23, 739, INK,
         "Check the instrument before switching to MIDI MODE.");
    text(28, 365, 23, 739, INK,
         "Unsure? Use Tools > All sessions > New for an unassigned copy.");
    for (int j = 0; j < 2; j++) {
      int x = 26 + 382 * j;
      box(x, 429, 362, 69, j == confirmLabel ? FIRE : INK);
      text(x + 20, 444, 27, 322, j == confirmLabel ? INK : PAPER,
           j ? "Yes, file here" : "Check first");
    }
    foot = "Right then A   Confirm label        B   Back";
  } else if (mode == CREATE) {
    if (reader >= 0) {
      text(26, 164, 34, 740, INK, "Copying the entire FM-1");
      text(26, 222, 24, 740, INK,
           "Keep the cable connected. Your FM-1 stays unchanged.");
      box(28, 302, 744, 32, INK);
      box(28, 302, 744 * blockno / 4096, 32, FIRE);
      text(28, 370, 31, 741, INK, note);
      foot = "B  Cancel backup";
    } else {
      snprintf(s, sizeof s, "Save under    /    %s",
               instrument ? instrument->v[1] : "All backups");
      text(28, 145, 27, 738, INK, s);
      text(28, 190, 22, 740, INK,
           "Full copy of saved data and firmware. The label is yours.");
      text(28, 245, 24, 741, INK,
           "1   Save your music. Power off. Hold PLAY at power-on.");
      text(28, 284, 24, 741, INK,
           "2   Choose MIDI MODE. Connect the USB cable.");
      snprintf(s, sizeof s, "Cassette   /   %s", tapeName);
      text(28, 346, 28, 735, INK, s);
      box(23, 405, 754, 63, FIRE);
      text(36, 423, 26, 724, INK, note);
      text(28, 488, 22, 735, INK,
           ready ? "Ready to copy. The bootloader cannot identify the song."
                 : "Checking reads the bootloader ID only.");
      foot = ready
                 ? "A  Save backup      X  New title      B  Cancel"
                 : "A  Check connection     X  New title     B  Cancel";
    }
  } else if (mode == RESULTS) {
    Session *r = &links[pick];
    basenameof(sourcefile(pick), base);
    text(26, 142, 26, 742, INK, *r->title ? r->title : base);
    const char *unit = unitCheck == MATCH       ? "MATCH"
                       : unitCheck == DIFFERENT ? "DIFFERENT"
                       : unitCheck == UNKNOWN   ? "UNKNOWN"
                                                : "NOT CHECKED";
    for (int j = 0; j < 2; j++) {
      int y = 206 + j * 85;
      box(22, y, 755, 75, INK);
      text(38, y + 20, 29, 375, PAPER, j ? "Connected FM-1" : "Backup file");
      text(425, y + 20, 29, 329,
           (j ? unitCheck == MATCH : fileOK) ? 0x97e6a2 : GOLD,
           j        ? unit
           : fileOK ? "INTACT"
                    : "CHECK FAILED");
    }
    text(26, 400, 25, 743, INK, statusHelp);
    text(26, 457, 22, 742, INK,
         unitCheck == UNCHECKED && fileOK
             ? "Choose MIDI MODE on the FM-1, connect it and press Y."
             : "This check never changes the instrument.");
    foot = "Y  Check again       B  Back";
  } else if (mode == FILE_UNDER) {
    Session *r = &links[pick];
    basenameof(sourcefile(pick), base);
    text(28, 162, 24, 740, INK, base);
    Item *old = byid(r->id);
    snprintf(s, sizeof s, "Currently    /    %s",
             old ? old->v[1] : "Unassigned");
    text(28, 219, 26, 730, INK, s);
    box(22, 296, 754, 69, FIRE);
    snprintf(s, sizeof s, "File under %s", instrument->v[1]);
    text(35, 312, 32, 726, INK, s);
    text(28, 416, 23, 735, INK,
         "This changes only the label. The backup stays on the Brick.");
    foot = old == instrument ? "A  Keep label       X  Unlink       B  Cancel"
                             : "A  Confirm label       B  Cancel";
  } else {
    if (!nlinks) {
      text(26, 178, 32, 738, INK,
           allBackups ? "No backups yet" : "No backups filed here yet");
      text(27, 259, 25, 735, INK,
           "A backup saves the whole FM-1, including saved music.");
      box(23, 327, 754, 69, FIRE);
      text(42, 343, 31, 704, INK, "X    Create a backup");
      if (!allBackups)
        text(28, 421, 26, 737, INK, "Select    Find an existing backup");
    } else {
      snprintf(s, sizeof s,
               "%d saved    /    Newest first     /     Y checks file and FM-1",
               nlinks);
      text(26, 130, 22, 741, INK, s);
      for (int j = pick / 4 * 4; j < nlinks && j < pick / 4 * 4 + 4; j++) {
        Session *r = &links[j];
        int y = 169 + j % 4 * 77;
        basenameof(sourcefile(j), base);
        box(21, y, 758, 73, j == pick ? FIRE : 0xecd5ae);
        text(32, y + 5, 28, 724, INK, *r->title ? r->title : base);
        Item *old = byid(r->id);
        snprintf(s, sizeof s, "%s   /   %s   /   Unit %s",
                 old ? old->v[1] : "Unassigned",
                 *r->title ? base : "Full backup",
                 *r->shortid ? r->shortid : "unknown");
        text(32, y + 40, 20, 722, INK, s);
      }
    }
    const char *hint =
        instrument
            ? (allBackups
                   ? "A files the selected backup under this cartridge."
                   : "Select shows all backups, including unassigned ones.")
            : "Open a cartridge to file a backup under its name.";
    text(26, 493, 22, 746, INK, *notice ? notice : hint);
    if (!nlinks)
      foot = instrument ? "X  New backup      Select  Switch list      B  Back"
                        : "X  New backup      B  Back";
    else
      foot = !instrument ? "A Rename      X New backup      Y Check      B Back"
             : allBackups
                 ? "A File here   X New   Y Check   Select Mine   B Back"
                 : "A Rename   X New   Y Check   Select All   B Back";
  }
  text(23, 561, 25, 750, PAPER, foot);
}
