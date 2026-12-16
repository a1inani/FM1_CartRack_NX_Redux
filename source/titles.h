// Display titles only. The unique capture directory never depends on these.
static char tapeName[25];
static void suggestTitle(void) {
  static const char *adj[] = {
      "Velvet",   "Quiet",  "Electric", "Plastic", "Golden",   "Gentle",
      "Amber",    "Lonely", "Silver",   "Secret",  "Cinnamon", "Little",
      "Faded",    "Lunar",  "Paper",    "Blue",    "Warm",     "Fuzzy",
      "Midnight", "Honey",  "Distant",  "Slow",    "Analog",   "Copper"};
  static const char *noun[] = {
      "Satellite", "Machine", "Echo",       "Circuit", "Static",  "Sun",
      "Orchard",   "Radio",   "Signal",     "Disco",   "Horizon", "Moon",
      "Snow",      "Rain",    "Television", "Piano",   "Station", "Toaster",
      "Cloud",     "Lake",    "Waltz",      "Comet",   "River",   "Rhythm"};
  static const char *place[] = {
      "Detroit", "Ypsilanti", "Wyandotte", "Milan",  "Neptune",
      "Mars",    "Venus",     "Lake Erie", "Saturn", "Ann Arbor"};
  static int seeded;
  if (!seeded) {
    srand((unsigned)time(NULL) ^ getpid() ^ GetTicks());
    seeded = 1;
  }
  time_t now = time(NULL);
  struct tm *local = localtime(&now);
  int h = local ? local->tm_hour : 12;
  const char *when = h < 5    ? "Midnight"
                     : h < 12 ? "Morning"
                     : h < 17 ? "Afternoon"
                     : h < 21 ? "Evening"
                              : "Night";
  char next[64];
  do {
    int pattern = rand() % 6;
    if (!pattern)
      snprintf(next, sizeof next, "%s Over %s", noun[rand() % 24],
               place[rand() % 10]);
    else
      snprintf(next, sizeof next, "%s %s",
               pattern < 3 ? when : adj[rand() % 24], noun[rand() % 24]);
  } while (strlen(next) > 24 || !strcmp(next, tapeName));
  strcpy(tapeName, next);
}
static int attachTitle(const char *file, Item *x) {
  char path[320], value[340];
  snprintf(path, sizeof path, "%s.session", file);
  snprintf(value, sizeof value, "CR6 %s\n%s\n", x ? x->v[0] : "-", tapeName);
  return atomictext(path, value);
}
