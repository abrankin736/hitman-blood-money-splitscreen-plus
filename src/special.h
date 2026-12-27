// Contracts: special rounds (wish of the owner, 27 December). Every so many rounds, or after a random number of them, one with a
// rule of its own. Each kind can be switched off (page "Special rounds").
// Which one comes next is drawn while the round before is still shown (C_SHOW, rounds.h), otherwise when the mission loads
// (hKitList,
// kit.h: the weapons are handed out there, so it has to be known by then). A special round always has a fresh map and is followed
// by
// one, also with "Keep the map": zombies do not turn back.
static const struct {
    const char *name, *rule;
} SPECIAL[SR_N] = { { "", "" },
                    { "Zombies", "Everyone is a zombie" },
                    { "Double points", "Everything counts twice" },
                    { "Lucky dip", "Random weapons for everyone" },
                    { "One hit", "Any hit takes a player down" },
                    { "Silent", "The kill only counts if no witness sees it" },
                    { "Blackout", "No map, no names, no marker" },
                    { "Identical", "All players look the same" },
                    { "No guns", "Kills with guns do not count" },
                    { "Open season", "Taking down a player brings a point" } };

static struct {
    int kind, last, count, left;
    bool ready;  // drawn, the mission has not loaded yet
    int noteFor;
    DWORD noteAt;
    char note[80];
} g_sp;

static bool Special(int kind) { return g_sp.kind == kind && kind && g_want > 1 && Opt(O_CONTRACT); }

static int SpecialNow() { return Special(g_sp.kind) ? g_sp.kind : 0; }

static u32 SpRand(u32 below) {
    static u32 s = Ini("seed", 0) ? Ini("seed", 0) * 77 : GetTickCount() * 31;
    s = s * 1664525 + 1013904223;
    return (s >> 16) % below;
}

static void SpecialDraw() {
    static const int EVERY[] = { 0, 0, 1, 2, 3, 5 };
    int how = OptNum(O_SPECIAL);
    g_sp.kind = 0;
    int test = Ini("special", 0);  // test: this kind, every round
    if ((!how && !test) || !Opt(O_CONTRACT) || g_want < 2) return;
    bool now;
    g_sp.count++;
    if (how == 1) {
        if (g_sp.left <= 0) g_sp.left = 1 + SpRand(4);
        now = --g_sp.left <= 0;
    } else
        now = how && g_sp.count % EVERY[min(5, how)] == 0;
    if (test) now = true;
    if (!now) return;
    int can[SR_N], n = 0;
    for (int k = 1; k < SR_N; k++)
        if (Opt(O_SP + k - 1)) can[n++] = k;
    if (n > 1)  // not the same one twice in a row
        for (int k = 0; k < n; k++)
            if (can[k] == g_sp.last) {
                can[k] = can[--n];
                break;
            }
    if (!n && !test) return;
    g_sp.kind = g_sp.last = test ? min(test, SR_N - 1) : can[SpRand(n)];
    Log("contract: special round: %s", SPECIAL[g_sp.kind].name);
}

static void SpecialLoad(bool race) {  // the mission loads
    if (!race)
        g_sp.kind = 0;
    else if (!g_sp.ready)
        SpecialDraw();
    g_sp.ready = false;
    g_sp.noteAt = 0;
}

static int Twice(int points) { return points > 0 && Special(SR_DOUBLE) ? points * 2 : points; }

static bool AnyWay() { return Opt(O_ANYWAY) || Special(SR_ZOMBIES) || Special(SR_BLADES); }

// "Silent": whoever sees it is noted a moment later, so the target is only settled then. k: whose target
static bool SilentWait(int k, u8* t, DWORD now) {
    static struct {
        u8* t;
        DWORD at;
    } dead[MAXP + 1];

    if (!Special(SR_SILENT)) return false;
    if (dead[k].t != t || now - dead[k].at > 60000) dead[k] = { t, now };
    return now - dead[k].at < 1500;
}

static bool SeenJustNow(int i, DWORD now) {  // by a witness who is still alive
    if (g_seenOf != g_changes || i < 1) return false;
    for (int k = 0; k < g_seenN; k++) {
        u8* g = now - g_seen[k].at[i] < 6500 ? GeomOf(g_seen[k].ref) : 0;
        if (g && Readable(g, 8) && !Dead_(g)) return true;
    }
    return false;
}

// a kill the round does not count, and why; 0: it counts
static const char* SpecialNo(int by, bool gun, DWORD now) {
    if (Special(SR_BLADES) && gun) return "Guns do not count";
    if (Special(SR_SILENT) && SeenJustNow(by, now)) return "Seen by a witness";
    return 0;
}

static u8* ClothesFor(u32 zone);  // deeds.h
static u32 g_dressed;
static LONG g_dressedOf = -1;

static void SpecialDress() {  // "Identical": all in the same clothes of the mission
    if (!Special(SR_SAME)) return;
    u8* c = ClothesFor(0);
    if (!c) return;
    u32 ref = IdOf(*(u8**)(c + 4));
    for (int i = 1; i <= g_n; i++) {
        int was = SwitchTo(i);
        Dress(i, ref, false, 0, 0);
        SwitchTo(was);
    }
    g_dressedOf = g_changes;
    g_dressed = ~0u;
    Log("contract: everybody wears '%s'", Suit(1));
}
