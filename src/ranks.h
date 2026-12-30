// Contracts and rank display: the rank a player's own work would get
// the game's own words (text NewsPaper/Statistics/Rating, violence x noise); during a mission they are not loaded
static const char* const RANK[7][7] = {
    { "Silent Assassin", "Professional", "Hired Killer", "Murderer", "Mugger", "Messy Murderer", "Exhibitionist" },
    { "Hitman", "Specialist", "Contract Killer", "Gangster", "Perpetrator", "Fierce Offender", "Clumsy Killer" },
    { "Stalker", "The Ghost", "Hoodlum", "The Cleaner", "Thug", "Violent Thug", "Assailant" },
    { "Shadow Killer", "Phantom Killer", "The Eraser", "Killer", "Lunatic", "Madman", "Maniac" },
    { "Invisible killer", "The Undertaker", "Lean Killer", "Killer", "Loose Cannon", "Mad Butcher", "Berserker" },
    { "Serial Killer", "Serial Killer", "Deranged Slayer", "Terrorist", "Armed Madman", "Psychopath", "Psychopath" },
    { "Sociopath", "Serial Killer", "Deranged Slayer", "Terrorist", "Psychopath", "Psychopath", "Mass Murderer" }
};

// Bodies found (0x6AC650, guide: IncBodiesFound) count for the rank of the one who left them there: he who hurt them last. For
// the drugged and knocked out (0x9B2610) the script does not say who it was: at most as many as he has drugged.
static struct {
    int other, target;
} g_found[MAXP + 1];

static LONG g_foundOf;
typedef void(__fastcall* Found_t)(void*, void*, void*);

static void __fastcall hFound(void* lc, void* e, void* actor) {
    int *s = (int*)0x9B2538, a = s[0xD0 / 4], b = s[0xD4 / 4];
    ((Found_t)0x6AC650)(lc, e, actor);
    if (g_foundOf != g_changes) g_foundOf = g_changes, memset(g_found, 0, sizeof g_found);
    int by = actor ? HurtBy(actor) : 0;
    if (g_n < 2) by = 1;
    g_found[by].other += s[0xD0 / 4] - a;
    g_found[by].target += s[0xD4 / 4] - b;
    if (s[0xD0 / 4] != a || s[0xD4 / 4] != b) Log("body found: left by player %d", by);
}

static bool OnTape(int i);  // left.h

static int SeenBy(int i) {
    int seen = 0;
    if (g_seenOf == g_changes)
        for (int k = 0; k < g_seenN; k++)
            if (!i || (g_seen[k].of >> i & 1)) {
                u8* g = GeomOf(g_seen[k].ref);
                if (g && Readable(g, 8) && !Dead_(g)) seen++;
            }
    return seen;
}

// the game's table with only his deeds in it; gives back how many others than the targets he has killed
static int Deeds(int i, int* st) {
    int others = 0;
    for (int k = 0; k < COUNTERS; k++) {
        st[COUNTER[k].at / 4] = g_did[i][k];
        if (COUNTER[k].at == 0x40 || COUNTER[k].at == 0x50 || COUNTER[k].at == 0x58) others += g_did[i][k];
    }
    bool now = g_foundOf == g_changes;
    st[0x3C / 4] = SeenBy(i);
    st[0xD0 / 4] = now ? g_found[i].other : 0;
    st[0xD4 / 4] = now ? g_found[i].target : 0;
    st[0xD8 / 4] = min(st[0xD8 / 4], Drugged(i));
    // one player on the camera's tape lowered the rank everybody was shown (report 102)
    if (!OnTape(i)) st[0xEC / 4] = 0;
    return others;
}

static void BehindNow(int i, int* st);  // left.h

static int g_rankOf[MAXP + 1][0x120 / 4];  // what the rank was worked out from (contracttext.h, RankWhy)

static const char* RankOf(int i, bool* top = 0, bool log = false) {  // i = 0: the team's, as the results page will show it
    CountFor(0, 0);
    int st[0x120 / 4];
    memcpy(st, (void*)0x9B2538, 0x10C);
    int others = i ? Deeds(i, st) : 0, seen = i ? st[0x3C / 4] : SeenBy(0);
    st[0x3C / 4] = seen;
    BehindNow(i, st);
    static const int test = Ini("rankdiff", -1);  // test: rated as on this difficulty
    int& diff = *(int*)(GameData() + 0x6664);
    const int real = diff;
    if (test >= 0) diff = test;
    ((void(__fastcall*)(void*, void*, int*))0x6CFE80)(0, 0, st);
    diff = real;
    memcpy(g_rankOf[i], st, 0x10C);
    int v = max(0, min(6, st[2])), q = max(0, min(6, st[1]));
    const char* name = RANK[v][q];
    if (top) *top = !v && q <= 1;
    if (log)
        Log("rank of player %d: %s (noise %d, violence %d; %d witnesses, %d others killed, %d covers blown, %d bodies found, camera %d)",
            i, name, st[4], st[5], seen, others, st[0xDC / 4], st[0xD0 / 4], st[0xEC / 4]);
    return name;
}
