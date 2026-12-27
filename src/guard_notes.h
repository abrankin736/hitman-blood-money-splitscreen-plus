// What a guard knows about each player; clothes.

// ---- everything that happens to a player from outside (hits, bites, orders) must find him as the current 47 ----
// ZHitman3 slot 0x164 (ClassCommand)
typedef int(__fastcall* Command_t)(void*, void*, u32, void*);
static Command_t oCommand;
static float Health(u8* p);

// ---- guards ----
// The engine tells a guard which 47 he sees, but his code then works with "the current 47" and his scripts with one saved name
// (Alllevels_Perceptionconverter_savedHitman, ..Actor and
// Alllevels_Baseboid_savedHitman): always player 1. So others were ignored (the distance was measured to player 1: guide
// ZHM3Actor::VerifyPlayerVisible) and player 1 was blamed.
// Here every guard has one player he deals with, and that player is "the current 47" and the saved name while the guard's code
// and scripts run.
// Every person's own notes about "Hitman" (guide: ZHM3Actor, m_tBeganSeeingHitman .. hitmanTrackingFlags; PC +0x99C and +0x9D8):
// since when he sees him, sees him run, he is in a gate, sees him sneak (1024 = 1 s); and marks: too long running (8),
// too long sneaking (0x10), near (0x20), armed, picking a lock. There is room for one 47. And his script notes whom he fights:
// one man in one suit (guide: Alllevels_Perceptionconverter, target and dress; PC: value 0x13 and 6 of the script);
// who fits both is attacked on sight, also when everything has long been quiet again. With several players each of these was
// overwritten by the next one. Here everybody has them for every player; they change places in Turn2.
// ABOUT47: the marks that are about 47 and not about the person himself; memory=0: as it was before (test)
struct Track {
    int t[4];
    unsigned short marks;
};

static const unsigned short ABOUT47 = 0x37B;
static bool g_memory = true;

// known: the clothes in which he fought him; worst: grudge of the players he does not deal with now; var: values of his script;
// fights: whom the script fought when last looked at; wants: it has chosen this player by itself      // since: when he took up
// with his player      // grudge: the worst he has seen his player do
struct Guard {
    u8* geom;
    int who, sees, grudge, mad, talks;
    float alarm;
    DWORD last[MAXP + 1], look, since, hush, lives;
    bool civil;
    u32 known[MAXP + 1];
    int worst[MAXP + 1];
    Track track[MAXP + 1];
    u32* var;
    DWORD varAt;
    u32 fights;
    int wants;
    int scan, scanNext;  // metal detector (guards.h, ScanTurn)
    bool scanned;
    DWORD scanAt, scanOf[MAXP + 1];
};

// How long a guard stays after one player is the game's own rule (guide: Alllevels_Human, HuntTargetState and StandDownState;
// times in its DifficultySettings.xml): out of sight he knows for 5 s where his man is (HuntTargetTrackTime, the same on
// every difficulty), then he searches the hiding places near there, then he stands on alert for 20/30/45/60 s (StandDownTime),
// and going back to his routine sets his alarm to 0 (Alllevels_Guard_EnterIdle: SetAlertLevel(Neutral)).
// So nothing is timed here: mad = the player who made him tense, until his own script has calmed down. (gate5: he searched player
// 3, lost him, and three seconds later shot at player 1, who had done nothing.)
static const DWORD TRACK = 5000;
static Guard g_guard[1024];
static int g_guards, g_guardFix;
static u32* g_names47[16];
static int g_nNames47;

static Guard* GuardOf(u8* geom) {
    u32 h = ((u32)geom >> 4) * 2654435761u >> 22;
    for (int k = 0; k < 1024; k++, h = (h + 1) & 1023) {
        if (g_guard[h].geom == geom) return &g_guard[h];
        if (!g_guard[h].geom) {
            if (g_guards > 900) return 0;
            g_guards++;
            g_guard[h].geom = geom;
            g_guard[h].who = 1;
            return &g_guard[h];
        }
    }
    return 0;
}

// Who warns a trespasser is one value for the whole level (guide: Alllevels_Guard_savedTrespassResponder, and
// _savedLastTrespassCheckTime beside it): with several players only one of them ever got a warning. Here every player has his own
// (option O_WARN).
// g_ownOf: whose values are in place
static struct Own {
    u32* at;
    u32 of[MAXP + 1];
    bool guard, always;
} g_own[8];

static int g_owns, g_ownOf = 1;

static void OwnSwap(int i) {
    if (i == g_ownOf) return;
    for (int k = 0; k < g_owns; k++) {
        if (!g_own[k].always && !Opt(O_WARN)) continue;
        g_own[k].of[g_ownOf] = *g_own[k].at;
        *g_own[k].at = g_own[k].of[i];
    }
    g_ownOf = i;
}

// he changes over in the middle of a warning: his script will clear the new player's place at its end, so the old one's has to be
// cleared here
static void Unwarn(u32 guard, int from, int to) {
    if (!Opt(O_WARN)) return;
    for (int k = 0; k < g_owns; k++) {
        if (!g_own[k].guard) continue;
        u32 &a = from == g_ownOf ? *g_own[k].at : g_own[k].of[from], &b = to == g_ownOf ? *g_own[k].at : g_own[k].of[to];
        if (a == guard) {
            a = 0;
            if (!b) b = guard;
        }
    }
}

static u8* GeomOf(u32 ref);
static int BombOf(u8* bomb);
static float Away(Guard* g, int i);

static int ByRef(u32 ref) {
    for (int i = 1; i <= g_n; i++)
        if (P[i].ref == ref) return i;
    return 0;
}

// while this exists, everything is about player i. During his own turn he already is the current 47, but the scripts' saved name
// is not his yet.
struct About {
    int own;
    Cur was;
    u8* first;
    u32 saved[16];
    bool on;

    About(int i) {
        on = i >= 1 && i <= g_n &&
             (Current().ptr != P[i].geom || (g_slot0 && Slot0() != P[i].geom) || (g_nNames47 && *g_names47[0] != P[i].ref) ||
              (g_owns && g_ownOf != i));
        if (!on) return;
        own = g_ownOf;
        OwnSwap(i);
        was = Current();
        first = Slot0();
        if (g_slot0) Slot0() = P[i].geom;
        Current().ptr = P[i].geom;
        Current().ref = P[i].ref;
        for (int k = 0; k < g_nNames47; k++) {
            saved[k] = *g_names47[k];
            *g_names47[k] = P[i].ref;
        }
    }

    ~About() {
        if (!on) return;
        OwnSwap(own);
        Current() = was;
        Slot0() = first;
        for (int k = 0; k < g_nNames47; k++) *g_names47[k] = saved[k];
    }
};

static void RangeAs(int i, u8* a, void* e, void* who) {
    static int on = Ini("rangeas", 1);
    About me(on ? i : 0);
    oRange(a, e, who);
}

// suspicion bar; worn: how far somebody has seen through his clothes; seen: the tension that makes
static struct Bar {
    float goal, tense, value, worn, mine, felt, seen;
} g_bar[MAXP + 1];

// Clothes (guide: ZClothTracker): the game keeps one list of who is inspecting "Hitman's" clothes (game data +0x699C), measures
// the distance to the current 47 and reports him. So a disguised player 2 was
// judged by where player 1 stood, and player 1 was blamed. Now every player has his own list: the game makes one when the place
// is empty.
static u8* g_cloth[MAXP + 1];
typedef void(__fastcall* Inspect_t)(void*, void*, u32);
static Inspect_t oInspect[3];
static Void1_t oCloth;

static u8*& ClothSlot() { return *(u8**)(GameData() + 0x699C); }

// K: 0 begins, 1 ends, 2 sees through it at once
template<int K> static void __fastcall hInspect(void* t, void* e, u32 actor) {
    int i = g_n > 1 && g_guardFix ? IndexOf(t) : 0;
    if (i < 2) {
        oInspect[K](t, e, actor);
        return;
    }
    u8* first = ClothSlot();
    ClothSlot() = g_cloth[i];
    {
        About a(i);
        oInspect[K](t, e, actor);
    }
    if (!g_cloth[i] && ClothSlot()) Log("clothes of player %d: own list %p (player 1: %p)", i, ClothSlot(), first);
    g_cloth[i] = ClothSlot();
    ClothSlot() = first;
}

// test (inspectlog=1): who looks through whose clothes (guide: SInspector; PC list at +0x4C, how many +0x64)
static void ClothLog(u8* t, int i) {
    static int on = Ini("inspectlog", 0);
    static DWORD at[MAXP + 1];
    if (!on || GetTickCount() - at[i] < 1000) return;
    at[i] = GetTickCount();
    u32* a = (u32*)(t + 0x4C);
    float me[3], his[3];
    WorldPos(P[i].geom, me);
    for (u32 k = 0; k < a[6] && k < 20; k++) {
        u8* q = ((u8**)a[5])[k >> a[2]] + (k & a[3]) * a[1];
        u8* g = ((u8 * (__cdecl*)(u32))0x4E5110)(*(u32*)q);
        if (!g) continue;
        WorldPos(g, his);
        Log("inspects: player %d by %p, left %.3f, flags %x, own values %p, distance %.0f", i, g, *(float*)(q + 4), q[0xD],
            *(void**)(q + 8),
            sqrtf((me[0] - his[0]) * (me[0] - his[0]) + (me[1] - his[1]) * (me[1] - his[1]) +
                  (me[2] - his[2]) * (me[2] - his[2])));
    }
}

static void __fastcall hCloth(void* t, void* e) {
    int i = 0;
    if (g_n > 1 && g_guardFix) {
        i = t == ClothSlot() ? 1 : 0;
        for (int k = 2; k <= g_n; k++)
            if (t == g_cloth[k]) i = k;
    }
    u8* o = i ? *(u8**)(GameData() + 0xA4C) : 0;
    if (!o) {
        oCloth(t, e);
        return;
    }
    // "covers blown" is counted in there (0x5BDB53)
    float &w = *(float*)(o + 0x188), &goal = *(float*)(o + 0x168), g = goal;
    w = g_bar[i].worn;
    goal = 0;
    {
        int turn = g_inTurn ? g_player : 0;
        CountFor(turn, turn);
        About a(i);
        ClothLog((u8*)t, i);
        oCloth(t, e);
        CountFor(i, i);
    }
    g_bar[i].worn = w;
    g_bar[i].seen = max(g_bar[i].seen, goal);
    w = g_bar[1].worn;
    goal = g;
}

// test (notoriety=80): sets that number in memory and writes down which one each player's list works with (guide:
// ZClothTracker::CalculateNotorietyModifiers; PC 0x5BC9A0, +0x78 number, +0x7C speed, +0x80 distance), and the camera's tape
// nobody looks: only so that his list exists
static void NotorFrame() {
    static int first = Ini("notoriety", -1), then = Ini("notoriety2", -1), levels = 0;
    static bool in = false;
    if (first < 0) return;
    if ((g_n > 0) != in) {
        in = g_n > 0;
        if (in) levels++;
    }
    int want = then >= 0 && levels + (in ? 0 : 1) > 1 ? then : first;
    u8* g = GameData();
    if (!g || !Readable(g, 0x6A00)) return;
    u32& v = *(u32*)(g + 0xAD8 + *(u32*)(g + 0x6664) * 0x16F0);
    if (v != (u32)want) {
        Log("notoriety: was %lu, now %d", v, want);
        v = want;
    }
    if (g_n < 1) return;
    for (int i = 2; i <= g_n; i++)
        if (!g_cloth[i] && P[i].geom) hInspect<0>(P[i].geom, 0, 0);
    static DWORD at;
    if (GetTickCount() - at < 2000) return;
    at = GetTickCount();
    char b[200] = "";
    for (int i = 1; i <= g_n; i++) {
        u8* t = i == 1 ? ClothSlot() : g_cloth[i];
        if (t && Readable(t, 0x88))
            sprintf_s(b + strlen(b), sizeof b - strlen(b), " | p%d %lu speed %.2f distance %.2f", i, *(u32*)(t + 0x78),
                      *(float*)(t + 0x7C), *(float*)(t + 0x80));
        else
            sprintf_s(b + strlen(b), sizeof b - strlen(b), " | p%d nobody looked yet", i);
    }
    u8* lc = *(u8**)(g + 0xA48);
    Log("notoriety %lu%s | tape %d, stolen %d", v, b, ((int*)0x9B2538)[0xEC / 4], lc ? lc[0x1B0] : -1);
}
