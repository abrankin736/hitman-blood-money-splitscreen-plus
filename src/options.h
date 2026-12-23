// What the players can switch on and off themselves (menu.h). Kept in options.ini beside the dll, because splitscreen.ini is written anew at every start; a test run can force one with its key in splitscreen.ini.
enum { O_WARN, O_SHARE, O_SLOW, O_REVIVE, O_INV, O_N };
static struct Option { const char *key, *text; int on; } g_opt[O_N] = {
    { "warn", "A warning guard for every player", 1 },
    { "share", "Guards share out the players", 1 },
    { "slowmo", "Slow motion when somebody is dying", 0 },
    { "revive", "Dying players can be saved", 1 },
    { "owninv", "Inventory in your own part of the screen", 1 } };
static bool Opt(int k) { return g_opt[k].on != 0; }
static void OptFile(char* p) { sprintf_s(p, MAX_PATH, "%s\\%s", g_dir, Ini("bot", 0) ? "options_test.ini" : "options.ini"); }      // a test run never touches the players' own choice
static void OptLoad() { char p[MAX_PATH]; OptFile(p); if (Ini("bot", 0) && !Ini("keepopt", 0)) DeleteFileA(p); for (auto& o : g_opt) { o.on = Ini(o.key, GetPrivateProfileIntA("options", o.key, o.on, p)) != 0; Log("option %s: %s", o.key, o.on ? "on" : "off"); } }
static void OptSet(int k, bool on) { char p[MAX_PATH]; OptFile(p); g_opt[k].on = on; WritePrivateProfileStringA("options", g_opt[k].key, on ? "1" : "0", p); Log("option %s: %s", g_opt[k].key, on ? "on" : "off"); }
