enum Swap {
  IDLE,
  PREPARE,
  COPYING,
  REVIEW,
  ARMED,
  RECHECK,
  SERVING,
  COMPARING,
  COMPARED,
  FINISHED,
  STOPPED
};
static enum Swap swapState;
static Item *targetCart;
static Byte packageBytes[LIMIT];
static size_t packageLen;
static char original[256], unitAtCopy[65], chipAtCopy[16], loaderAtCopy[64],
    swapInfo[180];
static unsigned long served;
static int keepCopy = 1, compareOnly, logSaved;
static unsigned requests, lastAddr, lastLen;
static const char *transferError;
#include "cassette.h"
#include "normal.h"
static int chooseRoute;
static int transportFail(const char *why) {
  transferError = why;
  return -1;
}
static void reportTransfer(const char *status) {
  char buf[1024];
  if (restoring) {
    snprintf(buf, sizeof buf,
             "CartRack " RELEASE
             "\nrestore=%s\nloader=%.63s\nchip=%s\nchanged_sectors=%"
             "d\nrequests=%u\nbytes_sent=%lu\nlast_offset=0x%08X\nlast_length=%"
             "u\nreceive=%s\nerrno=%d\n",
             status, loaderAtCopy, chipAtCopy, changedSectors, requests, served,
             lastAddr, lastLen, rxStatus, rxErr);
    logSaved = atomictext("Last-Restore.txt", buf);
    return;
  }
  snprintf(
      buf, sizeof buf,
      "CartRack " RELEASE
      "\nstatus=%s\nloader=%.63s\nchip=%s\npackage_sha256=%s\nraw_size=%"
      "zu\nlogical_size=%zu\nbackup=%s\nrequests=%u\nbytes_sent=%lu\nlast_"
      "offset=0x%08X\nlast_length=%u\nlast_command=%d\nreceive=%s\nerrno=%d\n",
      status, loaderAtCopy, chipAtCopy, info[targetCart - data].sha,
      packageLen + 20, packageLen, keepCopy ? "yes" : "no", requests, served,
      lastAddr, lastLen, rxCmd, rxStatus, rxErr);
  logSaved = atomictext("Last-Install.txt", buf);
}
static int eligible(const char *chip, const char *tag, const char *loader) {
  if (strncmp(loader, "2.4", 3) || (loader[3] && loader[3] != '-'))
    return 0;
  int old = !strcmp(chip, "0x856014"), modern = !strcmp(chip, "0xB36014");
  if (!old && !modern)
    return 0;
  return !strcmp(tag, "new") || !strcmp(tag, "any") ||
         (old && !strcmp(tag, "old"));
}
static int packageLoad(Item *x) {
  Info *meta = info + (x - data);
  packageLen = 0;
  if (strlen(meta->sha) != 64 || strncmp(meta->product, "FM-1_", 5))
    return 0;
  for (int i = 0; i < 64; i++)
    if (!isxdigit((unsigned char)meta->sha[i]))
      return 0;
  char path[120], hash[65], id[32];
  snprintf(path, sizeof path, "packages/%s.fwsc", meta->sha);
  int fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0)
    return 0;
  struct stat s;
  int ok = !fstat(fd, &s) && S_ISREG(s.st_mode) && s.st_size >= 960 &&
           s.st_size <= LIMIT && s.st_size == atoi(x->v[10]);
  size_t n = 0;
  while (ok && n < (size_t)s.st_size) {
    ssize_t z = read(fd, packageBytes + n, s.st_size - n);
    if (z <= 0)
      ok = 0;
    else
      n += z;
  }
  close(fd);
  if (!ok || !identity(packageBytes, id) || strcmp(meta->product, id))
    return 0;
  SHA256_CTX ctx;
  Byte sum[32];
  sha256_init(&ctx);
  sha256_update(&ctx, packageBytes, n);
  sha256_final(&ctx, sum);
  for (int j = 0; j < 32; j++)
    sprintf(hash + j * 2, "%02x", sum[j]);
  if (strcmp(hash, meta->sha))
    return 0;
  // FWSC is a storage wrapper. The loader addresses the logical image.
  // Verify the raw file above, then strip only its interleaved ID bytes.
  size_t dst = 0;
  for (size_t src = 0; src < n; src++) {
    if (src < 960 && src % 48 == 47)
      continue;
    packageBytes[dst++] = packageBytes[src];
  }
  packageLen = dst;
  return 1;
}
static int journal(const char *status) {
  char path[300], *buf = NULL;
  size_t size = 0;
  snprintf(path, sizeof path, "%s.install.json", original);
  if (!keepCopy)
    strcpy(path, restoring ? "Last-Unbacked-Restore.json" : "Last-Unbacked-Install.json");
  FILE *f = open_memstream(&buf, &size);
  if (!f)
    return 0;
  if (restoring) {
    header(f, "restore");
    bootJSON(f);
    fprintf(f,
            ",\"source_sha256\":\"%s\",\"state\":\"%s\",\"changed_sectors\":%d",
            tapeHash, status, changedSectors);
    return finishJSON(f, &buf, path);
  }
  header(f, "install");
  if (direct) {
    fputs(",\"transport\":\"normal\",\"running_id\":", f);
    js(f,runningID);
  } else bootJSON(f);
  catalogJSON(f, targetCart);
  fprintf(f,
          ",\"package_sha256\":\"%s\",\"state\":\"%s\",\"boot_verified\":false",
          info[targetCart - data].sha, status);
  return finishJSON(f, &buf, path);
}
static void stopSwap(const char *why) {
  if (reader >= 0)
    close(reader);
  reader = -1;
  ready = 0;
  snprintf(swapInfo, sizeof swapInfo, "%s", why);
  swapState = STOPPED;
}
static void openSwap(Item *x) {
  direct = OFFLINE_INSTALL;
  chooseRoute = 1;
  restoring = 0;
  targetCart = x;
  panel = 5;
  swapState = PREPARE;
  original[0] = lastCapture[0] = swapInfo[0] = 0;
  ready = 0;
  served = requests = lastAddr = lastLen = 0;
  keepCopy = 1;
  logSaved = 0;
  transferError = NULL;
  suggestTitle();
  if (job || !packageLoad(x))
    stopSwap("Missing or changed package. Download it again.");
}
static void openTape(void) {
  if (job || !nlinks || pick < 0 || pick >= nlinks)
    return;
  snprintf(tapePath, sizeof tapePath, "%s", sourcefile(pick));
  if (*links[pick].title)
    snprintf(tapeTitle, sizeof tapeTitle, "%s", links[pick].title);
  else
    basenameof(tapePath, tapeTitle);
  direct = OFFLINE_INSTALL;
  chooseRoute = 0;
  restoring = 1;
  panel = 5;
  swapState = PREPARE;
  targetCart = NULL;
  keepCopy = compareOnly = 0;
  packageLen = 0;
  ready = 0;
  changedSectors = 0;
  transferError = NULL;
  served = requests = lastAddr = lastLen = logSaved = 0;
  original[0] = lastCapture[0] = swapInfo[0] = 0;
  suggestTitle();
  if (!readCassette(1))
    stopSwap("Cannot validate file, source ID or FM-1 application record.");
}
static void leaveTape(void) {
  int previous = pick;
  refresh(allBackups);
  pick = previous < nlinks ? previous : 0;
  for (int i = 0; i < nlinks; i++)
    if (!strcmp(sourcefile(i), tapePath))
      pick = i;
  panel = 4;
  restoring = 0;
  packageLen = 0;
  memset(cassette, 0, sizeof cassette);
  memset(packageBytes, 0, sizeof packageBytes);
}
static int sameBackup(void) {
  char id[65], hex[65];
  Byte sum[32];
  SHA256_CTX ctx;
  sha256_init(&ctx);
  sha256_update(&ctx, imagebuf, CAP);
  sha256_final(&ctx, sum);
  for (int i = 0; i < 32; i++)
    sprintf(hex + i * 2, "%02x", sum[i]);
  char disk[65];
  return verifyfile(original) && getunit(original, id) &&
         !strcmp(id, unitAtCopy) && digest(original, disk) &&
         !strcmp(hex, disk);
}
static void swapKeys(char k) {
  if (swapState == SERVING)
    return;
  if (k == 'b') {
    if (reader >= 0)
      endread("Cancelled before installation.");
    if (restoring)
      leaveTape();
    else
      panel = 0;
    swapState = IDLE;
    ready = 0;
    lastCapture[0] = 0;
    return;
  }
  if (chooseRoute && swapState == PREPARE) {
    if (k == 'x') {
      chooseRoute = 0;
      return;
    }
    if (k != 'a') return;
    if (!normalPackage()) {
      strcpy(swapInfo, "Unsupported package. X opens M-Bootloader options.");
      return;
    }
    if (!normalOpen()) {
      stopSwap("Need one normally running FM-1 with a valid reply.");
      return;
    }
    chooseRoute = keepCopy = 0;
    direct = APP_CHECK;
    strcpy(chipAtCopy,"unknown");
    strcpy(loaderAtCopy,runningID);
    swapState = REVIEW;
    return;
  }
  if (!restoring && swapState == PREPARE) {
    if (k == '<')
      keepCopy = 1;
    if (k == '>')
      keepCopy = 0;
    if (k == 'y' && keepCopy)
      suggestTitle();
  }
  if (swapState == PREPARE && (k == 'a' || (restoring && (k == 'x' || k == 'y')))) {
    if (restoring) { keepCopy = k == 'x'; compareOnly = k == 'y'; }
    probe(0);
    if (!ready) {
      snprintf(swapInfo, sizeof swapInfo, "%s", note);
      return;
    }
    if (strlen(checked) != 64 ||
        !eligible(flashModel, restoring ? "any" : targetCart->v[12],
                  bootVersion)) {
      stopSwap("Need a known chip, unit ID, compatible tag and MBOOT 2.4.");
      return;
    }
    if (restoring && strcmp(tapeUnit, checked)) {
      ready = 0;
      stopSwap("Different FM-1. Use the unit that recorded this cassette.");
      return;
    }
    strcpy(unitAtCopy, checked);
    strcpy(chipAtCopy, flashModel);
    strcpy(loaderAtCopy, bootVersion);
    if (!keepCopy && !restoring) {
      ready = 0;
      swapState = REVIEW;
      return;
    }
    slot = restoring ? 5 : 4;
    probe(1);
    if (reader < 0 || strcmp(chipAtCopy, flashModel) ||
        strcmp(loaderAtCopy, bootVersion)) {
      stopSwap("Device changed or disconnected. No installation.");
      return;
    }
    if (restoring && !keepCopy) {
      blockno = 0;
      swapState = COMPARING;
      return;
    }
    swapState = COPYING;
    return;
  }
  if (swapState == REVIEW && k == '>') {
    swapState = ARMED;
    return;
  }
  if (swapState == ARMED && k == '<') {
    swapState = REVIEW;
    return;
  }
  if (swapState == ARMED && k == 'x') {
    if ((keepCopy && !sameBackup()) ||
        (restoring ? (!readCassette(0) || !prepareMember() || !changedSectors)
                   : !packageLoad(targetCart))) {
      stopSwap("Package or backup changed. No installation.");
      return;
    }
    if (direct == APP_CHECK) {
      if (!normalPackage() || !stillRunning()) {
        stopSwap("FM-1 or package changed. Nothing sent.");
        return;
      }
      swapState = RECHECK;
      return;
    }
    probe(1);
    if (reader < 0 || strcmp(seen, unitAtCopy) ||
        strcmp(chipAtCopy, flashModel) || strcmp(loaderAtCopy, bootVersion)) {
      stopSwap("Reconnect the same device and start over.");
      return;
    }
    blockno = (restoring || keepCopy) ? 2048 : 4096;
    swapState = RECHECK;
  }
}
// Answer only bounded package requests. No data from the backup goes to USB.
static int serveBlock(int fd) {
  Byte req[520], raw[527] = {0, 89, 48}, out[640];
  int received = response(fd, 48, req);
  if (received != 8)
    return transportFail(received < 0 ? rxStatus : "bad request length");
  U addr = req[1] | (U)req[2] << 8 | (U)req[3] << 16 | (U)req[4] << 24;
  U len = req[5] | (U)req[6] << 8 | (U)req[7] << 16;
  requests++;
  lastAddr = addr;
  lastLen = len;
  int finish = addr == (direct == APP_CHECK ? 0xe0000000u : 0xf0000000u);
  if ((!finish && !len) || len > 512)
    return transportFail("invalid block length");
  memcpy(raw + 6, req, 8);
  if (finish) {
    if (direct == APP_CHECK ? !served : served < (restoring ? APP_END : 16384))
      return transportFail("early finish");
    len = 8;
    raw[6] = 0;
    raw[11] = 8;
    raw[12] = raw[13] = 0;
    memcpy(raw + 14, "success", 8);
  } else {
    if (addr >= packageLen || len > packageLen - addr)
      return transportFail("outside logical image");
    memcpy(raw + 14, packageBytes + addr, len);
  }
  raw[3] = (len + 8) & 255;
  raw[4] = (len + 8) >> 8;
  Byte sum = 0;
  for (U i = 6; i < 14 + len; i++)
    sum += raw[i];
  raw[14 + len] = ~sum;
  int n = pack7(raw, len + 15, out);
  if (direct && !finish) Delay(10);
  for (int done = 0; done < n;) {
    struct pollfd p = {fd, POLLOUT, 0};
    if (poll(&p, 1, 1200) != 1 || !(p.revents & POLLOUT))
      return transportFail("MIDI output timeout");
    ssize_t z = write(fd, out + done, n - done);
    if (z < 0 && errno == EINTR)
      continue;
    if (z < 0)
      rxErr = errno;
    if (z <= 0)
      return transportFail("MIDI write failed");
    done += z;
  }
  served += len;
  return finish;
}
static int durableCopy(void) {
  int fd = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
  if (fd < 0)
    return 0;
  int ok = syncfs(fd) == 0;
  close(fd);
  return ok;
}
static void swapTick(void) {
  if (swapState == COMPARING) {
    U begin = GetTicks();
    do {
      if (!chunk(reader, blockno++)) {
        stopSwap("Could not finish reading. No comparison result.");
        return;
      }
      if (blockno == 2048) {
        endread("Readback complete.");
        if (!readCassette(0)) {
          stopSwap("Source changed during comparison.");
          return;
        }
        if (!prepareMember()) {
          stopSwap("Boot or key sector differs. Restore blocked.");
          return;
        }
        if (!compareOnly && changedSectors) { swapState = REVIEW; return; }
        packageLen = 0;
        swapState = COMPARED;
        return;
      }
    } while (GetTicks() - begin < 24);
    return;
  }
  if (swapState == COPYING) {
    stepread();
    if (reader >= 0)
      return;
    if (!*lastCapture) {
      stopSwap(note);
      return;
    }
    strcpy(original, lastCapture);
    lastCapture[0] = 0;
    if (!sameBackup() || !sessionRecord(original, NULL) ||
        !attachTitle(original, NULL)) {
      stopSwap("Could not verify safety copy and metadata.");
      return;
    }
    if (restoring) {
      if (!readCassette(0) || !prepareMember()) {
        stopSwap("Source changed or protected regions differ. No write.");
        return;
      }
      if (!changedSectors) {
        swapState = COMPARED;
        return;
      }
    }
    swapState = REVIEW;
    return;
  }
  U t = GetTicks();
  if (swapState == RECHECK && direct == APP_CHECK) {
    if (!journal("checking") || !durableCopy() || !beginClassic()) {
      stopSwap("Could not start normal installation.");
      return;
    }
    swapState = SERVING;
    return;
  }
  if (swapState == RECHECK) {
    do {
      if ((restoring || keepCopy) && !chunk(reader, blockno++)) {
        stopSwap("Live data changed or read failed. No installation.");
        return;
      }
      if (blockno == 4096) {
        char version[64];
        if (!hello(reader, version) || strcmp(unitAtCopy, seen) ||
            strcmp(chipAtCopy, flashModel) || strcmp(loaderAtCopy, version) ||
            (keepCopy && !sameBackup()) || !journal("attempted") ||
            !durableCopy()) {
          stopSwap("Final check failed. No installation.");
          return;
        }
        reportTransfer("starting");
        const Byte begin[] = {240, 34, 36, 53, 127, 247};
        if (write(reader, begin, sizeof begin) != sizeof begin) {
          reportTransfer("start write failed");
          stopSwap("Could not send install start.");
          return;
        }
        swapState = SERVING;
        return;
      }
    } while (GetTicks() - t < 24);
    return;
  }
  if (swapState == SERVING && direct == WAIT_UPDATE) {
    if (t-waitStart > 33000) {
      transferError="No compatible updater on original USB port.";
    } else if (t-waitStart < nextProbe) {
      Delay(15);
      return;
    } else {
      nextProbe=t-waitStart+650;
      char node[160], again[160], id[28];
      if (updateNode(node)!=1) return;
      reader=open(node,O_RDWR|O_NONBLOCK|O_CLOEXEC);
      if (reader<0) return;
      Delay(300);
      if (!askModel(reader,id,1) || updateNode(again)!=1 || strcmp(node,again)) {
        close(reader);
        reader=-1;
        return;
      }
      strcpy(loaderAtCopy,id);
      if (journal("attempted") && durableCopy() && beginClassic()) {
        direct=APP_WRITE;
        requests=served=lastAddr=lastLen=0;
        return;
      }
      transferError="Could not start updater transfer.";
    }
    reportTransfer(transferError);
    journal("interrupted");
    stopSwap(transferError);
    return;
  }
  if (swapState == SERVING) {
    do {
      int result = serveBlock(reader);
      if (result < 0) {
        char error[150];
        snprintf(error, sizeof error, "%s   /   %u requests   /   %lu B sent",
                 transferError, requests, served);
        reportTransfer(transferError);
        journal("interrupted");
        stopSwap(error);
        return;
      }
      if (result) {
        Delay(250);
        close(reader);
        reader = -1;
        if (direct == APP_CHECK) {
          direct=WAIT_UPDATE;
          waitStart=GetTicks();
          nextProbe=3000;
          reportTransfer("waiting for updater");
          return;
        }
        reportTransfer("loader finish received");
        int logged = journal("loader_finish_received");
        snprintf(
            swapInfo, sizeof swapInfo, "%s",
            logged
                ? "Loader reported completion. Check the synth after restart."
                : "Loader finished. History update failed. Check the synth.");
        swapState = FINISHED;
        return;
      }
    } while (GetTicks() - t < 24);
  }
}
static void swapDraw(void) {
  box(0, 64, 800, 477, PAPER);
  box(0, 541, 800, 59, DARK);
  char s[512];
  if (restoring)
    snprintf(s, sizeof s, "Restore   /   %s", tapeTitle);
  else
    snprintf(s, sizeof s, "Install   /   %s   %s", targetCart->v[1],
             targetCart->v[4]);
  text(28, 82, 36, 740, INK, s);
  const char *foot = "B   Back";
  const char *a = "", *b = "", *c = "", *d = "";
  if (restoring && swapState == PREPARE) {
    a = "Use the original FM-1 in MIDI MODE.";
    b = "A   Review without saving the current session";
    c = "X   Save the current session first, then review";
    d = *swapInfo ? swapInfo : "Nothing is replaced until you confirm.";
    foot = "A  Review    X  Save first    Y  Compare only    B  Back";
  } else if (swapState == COMPARING || swapState == COMPARED) {
    a = swapState == COMPARED
            ? (changedSectors ? "Saved and live bytes differ"
                              : "Exact match. No write needed.")
            : "Comparing all 1 MiB";
    b = swapState==COMPARED?"Compared the full 1 MiB with this cassette.":"Reading the entire FM-1. Keep USB connected.";
    if (swapState == COMPARING)
      snprintf(s, sizeof s, "%d%% read", blockno * 100 / 2048);
    else if (changedSectors)
      snprintf(s, sizeof s,
               "%d of 251 writable sectors differ. Protected areas match.",
               changedSectors);
    else
      strcpy(s, "All bytes matched at the time of this read.");
    c = s;
    d = *original ? "Rollback saved on Brick. Nothing written to FM-1."
                  : "Read only. No firmware sent.";
  } else if (swapState == PREPARE && chooseRoute) {
    a = "How is the FM-1 connected?";
    b = "A   Normal boot   /   Review without a backup";
    c = "X   M-Bootloader   /   Backup and install options";
    d = *swapInfo ? swapInfo : "Normal boot is experimental. Current music may be lost.";
    foot = "A  Normal boot     X  M-Bootloader     B  Back";
  } else if (swapState == PREPARE) {
    a = "Save the current FM-1 before installing?";
    b = "Save your work on the synth. Connect in M-Bootloader 2.4 MIDI MODE.";
    snprintf(s, sizeof s, "Cassette   /   %s", tapeName);
    c = *swapInfo  ? swapInfo
        : keepCopy ? s
                   : "No backup. Your current music may be lost permanently.";
    d = keepCopy ? "[ Save first ]        Without saving  >"
                 : "<  Save first        [ Without saving ]";
    foot = keepCopy ? "A  Save and review    Y  New title    B  Cancel"
                    : "A  Review without saving     B  Cancel";
  } else if (swapState == COPYING || swapState == RECHECK) {
    a = !keepCopy              ? "Checking device and package"
        : swapState == COPYING ? "Saving current FM-1"
                               : "Checking all live bytes again";
    b = swapState == COPYING ? "Two reads must match. Keep USB connected."
                             : "If anything changed, installation will stop.";
    c = swapState == COPYING
            ? note
            : "Writing begins automatically when this check passes.";
    foot = "B   Cancel before installation";
  } else if (swapState == REVIEW || swapState == ARMED) {
    a = "Replace firmware and saved work?";
    snprintf(s, sizeof s, "Current FM-1   %.12s   /   %s   /   Backup verified",
             unitAtCopy, chipAtCopy);
    b = keepCopy ? s : "NO BACKUP. Current music may be lost permanently.";
    static char review[200];
    snprintf(review, sizeof review, "%d sectors differ. Rollback cassette: %s",
             changedSectors, tapeName);
    if (restoring && !keepCopy) snprintf(review, sizeof review, "%d sectors differ. No new cassette will be saved.", changedSectors);
    c = restoring ? review : "Experimental. Verify the result on the FM-1.";
    if (direct) {
      snprintf(review,sizeof review,"%s   /   Chip unknown. Keep this FM-1 connected.",runningID);
      c=review;
    }
    d = swapState == ARMED ? (restoring ? "X   Restore now      <   Disarm"
                                        : "X   Install now      <   Disarm")
                           : "B to cancel. Right enables writing.";
    foot = !keepCopy ? "B   Cancel       A   No action" : "B   Leave with backup       A   No action";
  } else if (swapState == SERVING) {
    a = restoring ? "Restoring. Keep power and USB connected."
                  : "Installing. Keep power and USB connected.";
    snprintf(s, sizeof s, "%lu KiB sent to the bootloader", served / 1024);
    b = s;
    c = "The loader may request the same bytes more than once.";
    if (direct == APP_CHECK) {
      a="FM-1 checking package";
      snprintf(s,sizeof s,"%lu KiB sent to running firmware",served/1024);
      c="The FM-1 may restart. Keep power and USB connected.";
    } else if (direct == WAIT_UPDATE) {
      a="Waiting for the FM-1 updater";
      b="The display may go blank during restart.";
      c="Keep power and USB connected.";
    }
    foot = "Wait for the FM-1 to finish.";
  } else {
    a = swapState == FINISHED ? "Transfer complete" : "Stopped";
    b = swapInfo;
    c = *original ? "Safety copy in Tools > All sessions"
                  : "No verified safety copy made here.";
    if (transferError)
      c = logSaved ? (restoring ? "Report: saves/cartrack/Last-Restore.txt"
                                : "Report: saves/cartrack/Last-Install.txt")
                   : "Could not save report. Photograph this screen.";
    d = swapState == FINISHED
            ? (restoring ? "Verify music after boot. Reopen Restore to compare."
                         : "Boot has not been verified.")
            : "Check device status before trying again.";
  }
  text(28, 159, 32, 744, INK, a);
  text(28, 235, 24, 744, INK, b);
  text(28, 305, 24, 744, INK, c);
  box(24, 384, 752, 89,
      (swapState == ARMED || (!restoring && !keepCopy && swapState == PREPARE)) ? FIRE : INK);
  text(39, 411, 27, 716,
       (swapState == ARMED || (!restoring && !keepCopy && swapState == PREPARE)) ? INK
                                                                   : PAPER,
       d);
  text(22, 558, 25, 754, PAPER, foot);
}
