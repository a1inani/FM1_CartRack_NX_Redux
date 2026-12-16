// Separate shelf membership from navigation and from saved files.
enum ShelfDialog { CLOSED, MANAGE, CONFIRM_REMOVE, ADD_BACK };
static enum ShelfDialog dialog;
static Item *managed, *missing[MAX];
static int choice, available;

static void addToShelf(Item *x) {
  x->own = 1;
  rebuild();
  for (int j = 0; j < n; ++j)
    if (local[j] == x) a = j;
}

static void addBackMenu(void) {
  available = choice = 0;
  // Starter items already come first in data. No Discover filter applies here.
  for (int j = 0; j < count; j++) {
    Item *x = data + j;
    if (!x->own && (x->art >= 0 || x->removed || info[j].stored || x->fav))
      missing[available++] = x;
  }
  dialog = ADD_BACK;
}

static void shelfKeys(char k) {
  if (k == 'b') {
    dialog = dialog == CONFIRM_REMOVE ? MANAGE : CLOSED;
    choice = 0;
    return;
  }
  if (dialog == ADD_BACK) {
    if (!available) return;
    if (k == 'u' && choice) choice--;
    if (k == 'd' && choice + 1 < available) choice++;
    if (k == 'a') {
      addToShelf(missing[choice]);
      dialog = CLOSED;
    }
    return;
  }
  if (dialog == MANAGE) {
    if (k == 'u' && choice) choice--;
    if (k == 'd' && choice < 2) choice++;
    if (k == 'a') {
      if (choice == 2) dialog = CONFIRM_REMOVE;
      else {
        dialog = CLOSED;
        if (choice == 1) download(managed);
      }
      choice = 0;
    }
    return;
  }
  if (k == '<') choice = 0;
  if (k == '>') choice = 1;
  if (k == 'a') {
    if (choice && !job && managed == current() && managed->own) {
      managed->own = 0;
      managed->removed = 1;
      rebuild();
      detail = 0;
    }
    dialog = CLOSED;
    choice = 0;
  }
}

static void shelfDialog(void) {
  char line[420];
  box(0,65,800,536,DARK);
  if (dialog == ADD_BACK) {
    text(26,78,41,740,PAPER,"Add back to Library");
    text(28,137,23,746,MUTED,"Starters, removed cartridges, downloads and favorites");
    if (!available) text(28,260,27,738,PAPER,"Nothing missing here. Browse more in Discover.");
    for (int i=choice/4*4;i<available && i<choice/4*4+4;i++) {
      int y=183+i%4*87;
      Item *x=missing[i];
      box(22,y,756,82,i==choice?FIRE:PAPER);
      cart(x,31,y+6,70,0);
      text(121,y+7,33,626,INK,x->v[1]);
      text(122,y+47,21,621,INK,x->v[2]);
    }
    text(26,559,26,749,PAPER,"A  Add to shelf       B  Back");
    return;
  }
  cart(managed,24,125,275,0);
  text(26,430,27,270,PAPER,managed->v[1]);
  if (dialog==MANAGE) {
    text(330,102,39,435,PAPER,"Manage cartridge");
    const char *labels[]={"Back to cartridge","Download package","Remove from shelf..."};
    for(int j=0;j<3;j++){
      box(329,179+83*j,446,69,j==choice?FIRE:PAPER);
      text(344,196+83*j,28,410,INK,labels[j]);
    }
    text(332,448,22,435,MUTED,"Removing only hides the cartridge.");
    text(28,559,26,742,PAPER,"Up / Down  Choose       A  Select       B  Back");
  } else {
    text(330,108,39,435,PAPER,"Remove from shelf?");
    snprintf(line,sizeof line,"Hide %s from Library?",managed->v[1]);
    text(330,178,26,437,PAPER,line);
    text(330,237,24,436,MUTED,"Backups, sessions, favorites and");
    text(330,270,24,436,MUTED,"downloads will stay on the Brick.");
    for(int j=0;j<2;j++){
      box(329+228*j,343,212,67,j==choice?FIRE:PAPER);
      text(355+228*j,358,31,168,INK,j?"Remove":"Keep");
    }
    text(330,448,22,434,GOLD,"Select on the shelf adds it back.");
    text(26,559,26,747,PAPER,"Left / Right  Choose       A  Confirm       B  Cancel");
  }
}

