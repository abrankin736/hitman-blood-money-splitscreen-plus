// What the players can switch on and off themselves, on three pages of the game's own Options menu (menu.h). Kept in options.ini beside the dll, because splitscreen.ini is written anew by every test run; a test can force one with its key in splitscreen.ini.
// steps: empty = a box to tick; * = something that is done when it is chosen (a name to type); otherwise a slider with a word for every step (at most eight). Words that begin with a digit are the value itself ("150 %" = 150), otherwise the value is the place in the list.
enum { PG_SPLIT, PG_RACE, PG_EXTRA, PG_NAMES, PG_WAYS, PG_N }; static const char* const PAGE[PG_N] = { "Split screen", "Contracts", "Enhancements", "Names and colours", "Allowed ways to kill" };
static const int UNDER[PG_N] = { -1, -1, -1, PG_SPLIT, PG_RACE };      // opened from which page (-1: from the game's own options). At most eight boxes on one page is what was tried: the game has only so many pictures of them (menu.h, hPicture)
enum { O_PLAYERS, O_PAD1, O_REVIVE, O_SLOW, O_EXIT, O_HURT, O_WARN, O_SHARE, O_CONTRACT, O_POINTS, O_SAMEMAP, O_TIME, O_FINE, O_WAY, O_WAYLAST = O_WAY + 7, O_INV, O_FILMS, O_TURN, O_INVERT, O_SLIM, O_LOD, O_NAME, O_NAMELAST = O_NAME + 3, O_COLOUR, O_COLOURLAST = O_COLOUR + 3, O_TAGS, O_RECORDS, O_N };
#define COLOURWORDS "Blue|Green|Yellow|Orange|Purple|Pink|White|Red"
static int g_naming; static void NameStart(int i), NamesLoad();      // names.h: whose name is being changed
static struct Option { int page; const char *key, *text; int on; const char* steps; } g_opt[O_N] = {
    { PG_SPLIT, "players", "Players (from the next start of a mission)", 4, "1|2|3|4" },
    { PG_SPLIT, "pad1", "Player 1 plays with", 0, "Keyboard and mouse|Controller" },
    { PG_SPLIT, "revive", "Dying players can be saved", 1, "" },
    { PG_SPLIT, "slowmo", "Slow motion when somebody is dying", 0, "" },
    { PG_SPLIT, "together", "Everybody must be at the exit to leave", 0, "" },
    { PG_SPLIT, "hurt", "Players can hurt each other", 1, "" },
    { PG_SPLIT, "warn", "A warning guard for every player", 1, "" },
    { PG_SPLIT, "share", "Guards share out the players", 1, "" },
    { PG_RACE, "contracts", "Race for random targets", 0, "" },
    { PG_RACE, "racepoints", "Points to win", 5, "1|2|3|5|7|10|15|20" },
    { PG_RACE, "samemap", "Next target on the same map", 0, "" },
    { PG_RACE, "racetime", "After this time any way counts", 5, "1 minute|2 minutes|3 minutes|5 minutes|10 minutes|20 minutes" },
    { PG_RACE, "racefine", "The wrong way costs a point", 0, "" },
    { PG_WAYS, "way1", "Gun", 1, "" }, { PG_WAYS, "way2", "Shot to the head", 1, "" }, { PG_WAYS, "way3", "Fiber wire", 1, "" }, { PG_WAYS, "way4", "Poison syringe", 1, "" },
    { PG_WAYS, "way5", "Knife or tool in the hand", 1, "" }, { PG_WAYS, "way6", "Something thrown", 1, "" }, { PG_WAYS, "way7", "Accident", 1, "" }, { PG_WAYS, "way8", "Bomb", 1, "" },
    { PG_EXTRA, "owninv", "Inventory without pausing the game", 1, "" },
    { PG_EXTRA, "skip", "Skip films and cut scenes", 0, "" },
    { PG_EXTRA, "turn", "Look speed of the controllers", 100, "50 %|75 %|100 %|125 %|150 %|200 %" },
    { PG_EXTRA, "inverty", "Look up and down inverted (controllers)", 0, "" },
    { PG_EXTRA, "slim", "Faster: simpler shadows when it gets slow", 0, "" },
    { PG_EXTRA, "lod", "Faster: simpler distant models", 0, "" },
    { PG_NAMES, "name1", "Name of player 1", 0, "*" }, { PG_NAMES, "name2", "Name of player 2", 0, "*" }, { PG_NAMES, "name3", "Name of player 3", 0, "*" }, { PG_NAMES, "name4", "Name of player 4", 0, "*" },
    { PG_NAMES, "colour1", "Colour of player 1", 0, COLOURWORDS }, { PG_NAMES, "colour2", "Colour of player 2", 1, COLOURWORDS }, { PG_NAMES, "colour3", "Colour of player 3", 2, COLOURWORDS }, { PG_NAMES, "colour4", "Colour of player 4", 3, COLOURWORDS },
    { PG_NAMES, "tags", "Names over the other players", 1, "" },
    { PG_SPLIT, "records", "Statistics of the players", 0, "!" } };      // "!": opens something
static bool Opt(int k) { return g_opt[k].on != 0; } static int OptNum(int k) { return g_opt[k].on; }
static int OptWord(const Option& o, int step, char* w = 0, int size = 0) {      // the word of a step and its value; -1: there is no such step
    const char* p = o.steps; if (*p == '*' || *p == '!') return -1; for (int i = 0; i < step && p; i++) if ((p = strchr(p, '|')) != 0) p++; if (!p || !*p) return -1; const char* e = strchr(p, '|'); if (w) { int n = min(size - 1, e ? (int)(e - p) : (int)strlen(p)); memcpy(w, p, n); w[n] = 0; } return *o.steps >= '0' && *o.steps <= '9' ? atoi(p) : step; }
static int OptSteps(const Option& o) { int n = 0; while (OptWord(o, n) >= 0) n++; return n; }
static int OptStep(const Option& o) { int s = 0; for (int i = 0, v; (v = OptWord(o, i)) >= 0; i++) if (v <= o.on) s = i; return s; }      // where the slider stands
static void OptFile(char* p) { sprintf_s(p, MAX_PATH, "%s\\%s", g_dir, Ini("bot", 0) ? "options_test.ini" : "options.ini"); }      // a test run never touches the players' own choice
static void OptSay(const Option& o) { char w[40] = ""; if (*o.steps == '*' || *o.steps == '!') return; if (*o.steps) OptWord(o, OptStep(o), w, 40); Log("option %s: %s", o.key, *o.steps ? w : o.on ? "on" : "off"); }
static void OptLoad() { char p[MAX_PATH]; OptFile(p); if (Ini("bot", 0) && !Ini("keepopt", 0)) DeleteFileA(p); NamesLoad(); for (auto& o : g_opt) { if (*o.steps == '*' || *o.steps == '!') continue; o.on = Ini(o.key, GetPrivateProfileIntA("options", o.key, o.on, p)); if (!*o.steps) o.on = o.on != 0; OptSay(o); } }
static void PadsWant(), PlayersWant(); static void OptSet(int k, int v) { char p[MAX_PATH], t[12]; OptFile(p); g_opt[k].on = v; sprintf_s(t, "%d", v); WritePrivateProfileStringA("options", g_opt[k].key, t, p); OptSay(g_opt[k]); if (k == O_PLAYERS && g_n < 1) PlayersWant(); else if (k == O_PAD1 || k == O_PLAYERS) PadsWant(); }
