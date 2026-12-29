// The mod's own extras (names, rank, notices, pointing, live map, vibration, tables of our own on the game's pages) may fail
// without taking the game along: a fault inside one of them is caught and written down, that extra stays away until the next
// level, after three faults until the game is started again.
// Only for what the game does not know about. A fault in the game itself, or in what the mod does for it (turns, guards, saving),
// is not hidden: going on with half-done work would only move the crash somewhere else. extras=0: nothing is caught. Test step:
// "break rank".
static const char* const EXTRA[X_N] = { "letters",   "ask",   "names",      "dying",     "exit",      "rank",  "contract",
                                        "point",     "mine",  "wacky",      "pads",      "inventory", "panel", "pause",
                                        "stats",     "share", "fail",       "version",   "update",    "money", "livemap",
                                        "vibration", "clock", "briefing",   "sheets",    "results",   "music", "buttons",
                                        "windows",   "map",   "corner map", "event bar", "newspaper" };

static struct {
    int faults;
    LONG until;
} g_extra[X_N];

static int g_break = -1;
static void CrashTell(const char* what, EXCEPTION_POINTERS* x, CONTEXT* c);
static void ExtraGone(int k);

static int ExtraFault(int k, EXCEPTION_POINTERS* x) {  // asked before anything is unwound
    static LONG busy;
    u32 c = x->ExceptionRecord->ExceptionCode;
    if (c == EXCEPTION_STACK_OVERFLOW || c == EXCEPTION_BREAKPOINT || c == EXCEPTION_SINGLE_STEP || InterlockedExchange(&busy, 1))
        return EXCEPTION_CONTINUE_SEARCH;
    __try {
        char t[80];
        sprintf_s(t, "extra '%s' failed", EXTRA[k]);
        CrashTell(t, x, x->ContextRecord);
    } __except (1) {}
    busy = 0;
    return EXCEPTION_EXECUTE_HANDLER;
}

static bool ExtrasOn() {
    static int on = Ini("extras", 1);
    return on != 0;
}

// off after a fault: until the next level, after the third until the game is started again
static bool ExtraOff(int k) { return g_extra[k].faults >= 3 || (g_extra[k].faults && g_extra[k].until == g_changes); }

static bool Extra(int k, void (*f)(int, int), int a, int b) {  // did it run to its end?
    auto& q = g_extra[k];
    if (!ExtrasOn()) {
        f(a, b);
        return true;
    }
    if (ExtraOff(k)) return false;
    const bool several = g_n > 1;
    Cur cur = {};
    u8* first = 0;
    int was = g_player, ui = g_uiOf;
    if (several) cur = Current(), first = Slot0();
    __try {
        if (g_break == k) {
            g_break = -1;
            *(volatile int*)16 = 1;
        }
        f(a, b);
        return true;
    } __except (ExtraFault(k, GetExceptionInformation())) {}
    q.faults++;
    q.until = g_changes;
    Log("extra '%s' is switched off until %s (fault %d)", EXTRA[k],
        q.faults >= 3 ? "the game is started again" : "the next level", q.faults);
    __try {
        if (several && g_n > 1) {
            UiSwap(ui);
            SwitchTo(was);
            Current() = cur;
            Slot0() = first;
        }
        ExtraGone(k);
    } __except (1) { Log("extra '%s': not everything could be put back", EXTRA[k]); }
    return false;
}
