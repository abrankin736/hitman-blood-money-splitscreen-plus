// 47 dances when he stands still long enough in the right place. The game has one clock and one dancer, "the" 47. dance=0: as
// before. dancesoon=1 (tests only): after 5 seconds instead of 30 or 60.
//  M06 (guide: ZHM3LevelControlM06::TimeUpdate and FrameUpdate, PC 0x6C0570 and 0x6BFDE0): 30 s without moving, in one of four
//      rooms, hands empty. +0x7B8 when he last moved (1024 a second), +0x7C8 dancing, +0x888 his room,
//      +0x5D8 is the rifle in his room. Every player has his own now, and the game's own test runs for each.
//  M09 (guide: ZHM3LevelControlM09::FrameUpdate and Command, PC 0x6C2CD0 and 0x6C2400): 60 s, then the nearest dancer within 999
//      is asked (+0x634 the dancers, +0x650 allowed, +0x651 dancing, +0x654 the clock, 999 = asked).
//      There is one square dance, so one player at a time: whoever has stood still longest near a dancer.
typedef void(__fastcall* LevelFrame_t)(u8*, void*);
static LevelFrame_t oTime06, oFrame06, oFrame09;
static Command_t oCmd09;

static struct {
    u8* of;
    int level;
    int last[MAXP + 1];
    u8 on[MAXP + 1];
    void* room[MAXP + 1];
    u8 gun[MAXP + 1];
} g_d6;

static struct {
    u8* of;
    int level, who;
    DWORD still[MAXP + 1], clock0;
} g_d9;

static bool DanceOn() {
    static int on = Ini("dance", 1);
    return on && g_n > 1;
}

static bool Moves(int i) {
    u8* p = P[i].geom;
    return (*(u32*)(p + 0x3D8) & 0x1E07F) || ((int(__fastcall*)(void*, void*))(*(void***)p)[0x394 / 4])(p, 0);
}

static void Dance6(u8* t) {
    int now = *(int*)(*(u8**)0x81F820 + 0x48);
    if (g_d6.of == t && g_d6.level == g_changes) return;
    memset(&g_d6, 0, sizeof g_d6);
    g_d6.of = t;
    g_d6.level = g_changes;
    for (int i = 1; i <= MAXP; i++) g_d6.last[i] = now;
}

static void __fastcall hTime06(u8* t, void* e) {
    oTime06(t, e);
    if (!DanceOn()) return;
    Dance6(t);
    int &last = *(int*)(t + 0x7B8), keep = last;
    u8 &on = t[0x7C8], &gun = t[0x5D8], on1 = on, gun1 = gun;
    void*& room = *(void**)(t + 0x888);
    void* room1 = room;
    int cur = IndexOf(Current().ptr);
    for (int i = 1; i <= g_n; i++) {
        if (i == cur || Gone(i)) continue;
        last = g_d6.last[i];
        on = g_d6.on[i];
        room = g_d6.room[i];
        gun = g_d6.gun[i];
        {
            About a(i);
            oTime06(t, e);
        }
        if (on && !g_d6.on[i]) Log("dance: player %d dances in '%s'", i, room && Readable(room, 8) ? GeomName((u8*)room) : "-");
        g_d6.last[i] = last;
        g_d6.on[i] = on;
        g_d6.room[i] = room;
        g_d6.gun[i] = gun;
    }
    last = keep;
    on = on1;
    room = room1;
    gun = gun1;
}

static void __fastcall hFrame06(u8* t, void* e) {
    oFrame06(t, e);
    if (!DanceOn()) return;
    Dance6(t);
    int now = *(int*)(*(u8**)0x81F820 + 0x48), cur = IndexOf(Current().ptr);
    static int soon = Ini("dancesoon", 0);
    static u8* told;
    if (soon && told != t) {
        told = t;
        for (int k = 0; k < 4; k++)
            if (u8* r = GeomOf(*(u32*)(t + 0x76C + 4 * k))) {
                float w[3];
                WorldPos(r, w);
                Log("dance: room %d is '%s' at %.0f %.0f %.0f", k, GeomName(r), w[0], w[1], w[2]);
            }
    }
    if (soon && !t[0x7C8] && now - *(int*)(t + 0x7B8) > 5 * 1024) *(int*)(t + 0x7B8) = now - 0x7801;
    for (int i = 1; i <= g_n; i++) {
        if (i == cur) continue;
        if (Gone(i)) {
            g_d6.on[i] = 0;
            g_d6.last[i] = now;
            continue;
        }
        if (soon && !g_d6.on[i] && now - g_d6.last[i] > 5 * 1024) g_d6.last[i] = now - 0x7801;
        if (!Moves(i)) continue;
        g_d6.last[i] = now;
        if (g_d6.on[i]) {
            g_d6.on[i] = 0;
            About a(i);
            u8* p = P[i].geom;
            ((void(__fastcall*)(void*, void*, int))(*(void***)p)[0x1E4 / 4])(p, 0, 1);
            Log("dance: player %d stops", i);
        }
    }
}

static u8* g_nearDancer;

static float NearDancer(u8* t, int i, bool tell = false) {  // the way 0x6C2E34 goes through the list
    float a[3], b[3], least = 999;
    g_nearDancer = 0;
    WorldPos(P[i].geom, a);
    u8* list = t + 0x634;
    void** f = *(void***)list;
    u32 run[16] = { 0 };
    ((void(__fastcall*)(void*, void*, u32*))f[0x50 / 4])(list, 0, run);
    for (int k = 0; k < 64; k++) {
        u32 ref = ((u32(__fastcall*)(void*, void*, u32*))f[0x60 / 4])(list, 0, run);
        if (!run[0]) break;
        u8* g = GeomOf(ref);
        if (!g) continue;
        WorldPos(g, b);
        if (tell) Log("dance: dancer %d is '%s' at %.0f %.0f %.0f", k, GeomName(g), b[0], b[1], b[2]);
        float d = sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
        if (d < least) {
            least = d;
            g_nearDancer = g;
        }
    }
    return least;
}

static void __fastcall hFrame09(u8* t, void* e) {
    if (!DanceOn()) {
        oFrame09(t, e);
        return;
    }
    DWORD now = GetTickCount();
    if (g_d9.of != t || g_d9.level != g_changes) {
        memset(&g_d9, 0, sizeof g_d9);
        g_d9.of = t;
        g_d9.level = g_changes;
        if (Ini("dancesoon", 0)) NearDancer(t, 1, true);
    }
    {
        static u8 may;
        if (may != t[0x650]) {
            may = t[0x650];
            Log("dance: M09 %s", may ? "allowed here" : "not allowed");
        }
    }
    for (int i = 1; i <= g_n; i++)
        if (!g_d9.still[i] || Gone(i) || Moves(i)) g_d9.still[i] = now;
    bool busy = t[0x651] || *(float*)(t + 0x654) == 999;
    int k = g_d9.who;
    if (t[0x650] && !busy) {
        if (k && (now - g_d9.still[k] < 100 || NearDancer(t, k) >= 999)) k = 0;
        if (!k)
            for (int i = 1; i <= g_n; i++)
                if (now - g_d9.still[i] >= 100 && NearDancer(t, i) < 999 && (!k || now - g_d9.still[i] > now - g_d9.still[k]))
                    k = i;
        if (k != g_d9.who) *(float*)(t + 0x654) = 0;
        g_d9.who = k;
    }
    // nobody stands near a dancer: the clock does not run. After a minute the game would look for a dancer near player 1 and stop
    // at an int3 if there is none (0x6C2F1C)
    if (!k && t[0x650] && !busy) *(float*)(t + 0x654) = 0;
    static int soon = Ini("dancesoon", 0);
    if (soon && k && t[0x650] && !busy && now - g_d9.still[k] > 5000 && now - g_d9.clock0 > 5000) *(float*)(t + 0x654) = 60;
    bool was = t[0x651] != 0;
    float clock = *(float*)(t + 0x654);
    if (*(float*)(t + 0x654) == 0) g_d9.clock0 = now;
    if (k && !busy && *(float*)(t + 0x654) >= 60) {
        NearDancer(t, k);
        g_danceWith = g_nearDancer;
        g_danceFor = k;
        if (Guard* g = GuardOf(g_nearDancer))
            if (g->who != k) Turn2(g, k, 0);
    }
    {
        About a(k);
        oFrame09(t, e);
    }
    if (*(float*)(t + 0x654) != 999 && !t[0x651]) g_danceFor = 0;
    if (clock != 999 && *(float*)(t + 0x654) == 999) Log("dance: player %d has stood still, a dancer is asked", k);
    if (was && !t[0x651]) Log("dance: player %d stops", k);
}

static int __fastcall hCmd09(u8* t, void* e, u32 msg, void* data) {
    unsigned short m = (unsigned short)msg;
    bool his = DanceOn() && (m == 0x8EC || m == 0x8ED) && g_d9.of == t && g_d9.who;
    if (!his) return oCmd09(t, e, msg, data);
    bool was = t[0x651] != 0;
    int r;
    if (Ini("dancesoon", 0)) {
        if (m == 0x8ED) g_d9.clock0 = GetTickCount();
        Log("dance: message %x, clock %.0f", m, *(float*)(t + 0x654));
    }
    {
        About a(g_d9.who);
        r = oCmd09(t, e, msg, data);
    }
    if (was != (t[0x651] != 0)) Log("dance: player %d %s", g_d9.who, was ? "stops" : "dances");
    return r;
}

static void DanceHook() {
    u8 *a = (u8*)0x7AE13C, *b = (u8*)0x7AE97C;
    if (*(u32*)(a + 0x68) == 0x6C0570 && *(u32*)(a + 0x6C) == 0x6BFDE0) {
        oTime06 = (LevelFrame_t)PatchSlot((void**)(a + 0x68), hTime06);
        oFrame06 = (LevelFrame_t)PatchSlot((void**)(a + 0x6C), hFrame06);
    } else
        Log("dance: M06 looks different");
    if (*(u32*)(b + 0x6C) == 0x6C2CD0 && *(u32*)(b + 0x70) == 0x6C2400) {
        oFrame09 = (LevelFrame_t)PatchSlot((void**)(b + 0x6C), hFrame09);
        oCmd09 = (Command_t)PatchSlot((void**)(b + 0x70), hCmd09);
    } else
        Log("dance: M09 looks different");
}
