// What the players can switch on and off themselves (menu.h). Kept in options.ini beside the dll, because splitscreen.ini is written anew at every start; a test run can force one with its key in splitscreen.ini.
enum { O_WARN, O_SHARE, O_SLOW, O_REVIVE, O_INV, O_EXIT, O_CONTRACT, O_SAMEMAP, O_POINTS, O_N };
static struct Option { const char *key, *text; int on; } g_opt[O_N] = {
    { "warn", "A warning guard for every player", 1 },
    { "share", "Guards share out the players", 1 },
    { "slowmo", "Slow motion when somebody is dying", 0 },
    { "revive", "Dying players can be saved", 1 },
    { "owninv", "Inventory in your own part of the screen", 1 },
    { "together", "Everybody must be at the exit to leave", 0 },
    { "contracts", "Contracts: race for random targets", 0 },
    { "samemap", "Contracts: next target on the same map", 0 },
    { "racepoints", "Contracts: points to win", 5 } };
static bool Opt(int k) { return g_opt[k].on != 0; } static int OptNum(int k) { return g_opt[k].on; }
static void OptFile(char* p) { sprintf_s(p, MAX_PATH, "%s\\%s", g_dir, Ini("bot", 0) ? "options_test.ini" : "options.ini"); }      // a test run never touches the players' own choice
static void OptLoad() { char p[MAX_PATH]; OptFile(p); if (Ini("bot", 0) && !Ini("keepopt", 0)) DeleteFileA(p); for (auto& o : g_opt) { bool num = &o == &g_opt[O_POINTS]; o.on = Ini(o.key, GetPrivateProfileIntA("options", o.key, o.on, p)); if (!num) o.on = o.on != 0; if (num) Log("option %s: %d", o.key, o.on); else Log("option %s: %s", o.key, o.on ? "on" : "off"); } }
static void OptSet(int k, int v) { char p[MAX_PATH], t[12]; OptFile(p); g_opt[k].on = v; sprintf_s(t, "%d", v); WritePrivateProfileStringA("options", g_opt[k].key, t, p); Log("option %s: %s", g_opt[k].key, k == O_POINTS ? t : v ? "on" : "off"); }
static const int RACEPOINTS[] = { 1, 2, 3, 5, 7, 10, 15, 20 }; static int PointStep(int points) { int s = 0; for (int i = 0; i < 8; i++) if (RACEPOINTS[i] <= points) s = i; return s; }      // the slider in the menu has eight places (guide: ZGUISliderText)
