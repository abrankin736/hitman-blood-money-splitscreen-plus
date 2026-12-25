// What single missions note about "Hitman" in one place, although there are up to four of him (audit of all level scripts and
// level controls, 25 December). Off: levels=0.
//  M09, M10: "what he wears" is a set of marks in the mission's script (value 1 behind its general ones), written for whoever
//      changed clothes last (guide: M09_M09_Levelcontrol, M10_M10_Levelcontrol, on_hitmanchangeclothes). Now one set for each
//      player.
//   M09: who guards a door or talks reads the marks of the player he deals with. The mission itself (show "perform ceremony") and
//       everybody in M10 (check in, the waitress) ask whether anybody wears the right thing.
//  M04: the same in the level control (guide: ZHM3LevelControlM04::m_disguise, PC +0x778), asked through script functions.
//  M05: "does Hitman have the bottle?" compares with a fixed name, player 1's: rigging the barbecue or the underwear did nothing
//      for the others.
//  M12: the controls are locked at the start of High Noon and unlocked at its end, each time for the 47 whose turn it is. If the
//      albino meanwhile dealt with somebody else, the first one stayed locked for good.
static bool LevelsOn() {
    static int on = Ini("levels", 1);
    return on && g_n > 1;
}

static struct {
    LONG of;
    int want;
    void* ev;
    u32* var;
    u32 mask, is[MAXP + 1];
    bool each;
} g_lv;

static const char* ScriptName(void* ev, u32** var) {
    u8* in = *(u8**)((u8*)ev + 0x28);
    u32** st = in ? *(u32***)(in + 0x10) : 0;
    u32* root = st ? *st : 0;
    if (!root || !root[1]) return 0;
    const char* n = *(const char**)root[1];
    *var = *(u32**)root;
    return n && Readable((void*)n, 8) ? n : 0;
}

static u32 Worn() {
    u32 all = 0;
    for (int i = 1; i <= g_n; i++)
        if (!Gone(i)) all |= g_lv.is[i];
    return all;
}

static void WornSet(u32 v) { g_lv.var[1] = (g_lv.var[1] & ~g_lv.mask) | v; }

// What each one is dressed as, per save: the game's own mark is that of the last one only.
static struct {
    LONG of;
    u32 is[MAXP + 1];
    u8 as[MAXP + 1];
    bool lv, m4;
} g_wornKept[8], g_wornBack;

// guide: ZMSG_HitmanChangeClothes, a fixed number; the PC program sends it at 0x6AC174
static u32 ClothesMsg() { return 0x81F; }

static void LevelIn(void* t, bool person, int who, bool msg) {  // before a script gets its turn or a message
    if (g_lv.of != g_changes) {
        memset(&g_lv, 0, sizeof g_lv);
        g_lv.of = g_changes;
        g_lv.want = !LevelsOn()                 ? 0
                    : strstr(g_scene, "\\M05_") ? 5
                    : strstr(g_scene, "\\M09_") ? 9
                    : strstr(g_scene, "\\M10_") ? 10
                                                : 0;
    }
    if (!g_lv.want) return;
    if (!g_lv.ev) {
        if (person) return;
        u32* v;
        const char* n = ScriptName(t, &v);
        size_t l = n ? strlen(n) : 0;
        if (l < 16 || _stricmp(n + l - 13, "_Levelcontrol") || !v) return;
        g_lv.ev = t;
        g_lv.var = v;
        g_lv.mask = g_lv.want == 9 ? 0xF00 : g_lv.want == 10 ? 0x1F0 : 0;
        g_lv.each = g_lv.want == 9;
        for (auto& i : g_lv.is) i = v[1] & g_lv.mask;
        if (g_wornBack.of == g_changes && g_wornBack.lv) {
            memcpy(g_lv.is, g_wornBack.is, sizeof g_lv.is);
            Log("level: dressed as when it was saved: %lx %lx %lx %lx", g_lv.is[1], g_lv.is[2], g_lv.is[3], g_lv.is[4]);
        }
        Log("level: script '%s', marks %lx%s", n, v[1],
            g_lv.want == 5 ? v[0x44 / 4] == P[1].ref ? ", the bottles have to be player 1's"
                                                     : ", the bottles have to be somebody's we do not know"
                           : "");
    }
    g_lvAsks = g_lv.want == 5 && t == g_lv.ev && g_lv.var[0x44 / 4] == P[1].ref;
    if (!g_lv.mask) return;
    int i = IndexOf(Current().ptr);
    WornSet(t == g_lv.ev                                    ? msg && i ? g_lv.is[i] : Worn()
                                               : person && g_lv.each && who >= 1 && who <= g_n ? g_lv.is[who]
                                                            : Worn());
}

static void LevelOut(void* t, bool msg) {
    g_lvAsks = false;
    if (!g_lv.want || !g_lv.mask || t != g_lv.ev || g_lv.of != g_changes) return;
    if (msg)
        if (int i = IndexOf(Current().ptr)) {
            u32 now = g_lv.var[1] & g_lv.mask;
            if (now != g_lv.is[i])
                Log("level: player %d is dressed as %lx (was %lx), all together %lx", i, now, g_lv.is[i], Worn() | now);
            g_lv.is[i] = now;
        }
    WornSet(Worn());
}

// the ceremony is offered as soon as anybody is dressed as the priest: only he can do it
static bool LevelMay(int i, u8* act) {
    if (g_lv.want != 9 || !g_lv.ev || g_lv.of != g_changes || RefOf(*(u8**)(act + 0x24)) != g_lv.var[0x2C / 4] ||
        g_lv.is[i] & 0x400)
        return true;
    Log("level: player %d is not dressed for the ceremony", i);
    return false;
}

// M04
static struct {
    LONG of;
    u8 is[MAXP + 1];
} g_as;

static Command_t oCmd04;

static void As04(u8* lc) {
    if (g_as.of != g_changes) {
        g_as.of = g_changes;
        for (auto& v : g_as.is) v = lc[0x778];
        if (g_wornBack.of == g_changes && g_wornBack.m4) memcpy(g_as.is, g_wornBack.as, sizeof g_as.is);
    }
}

static void LevelKeep(int s) {
    auto& k = g_wornKept[s];
    memset(&k, 0, sizeof k);
    k.lv = g_lv.ev && g_lv.mask && g_lv.of == g_changes;
    k.m4 = g_as.of == g_changes;
    memcpy(k.is, g_lv.is, sizeof k.is);
    memcpy(k.as, g_as.is, sizeof k.as);
}

static void LevelBack(int s) {
    memset(&g_wornBack, 0, sizeof g_wornBack);
    if (s < 0 || s >= 8) return;
    g_wornBack = g_wornKept[s];
    g_wornBack.of = g_changes;
    if (g_wornBack.lv && g_lv.ev && g_lv.of == g_changes) memcpy(g_lv.is, g_wornBack.is, sizeof g_lv.is);
    if (g_wornBack.m4 && g_as.of == g_changes) memcpy(g_as.is, g_wornBack.as, sizeof g_as.is);
}

static int __fastcall hCmd04(u8* lc, void* e, u32 msg, void* data) {
    int i = LevelsOn() ? IndexOf(Current().ptr) : 0;
    if (!i) return oCmd04(lc, e, msg, data);
    As04(lc);
    u8 was = lc[0x778] = g_as.is[i];
    int r = oCmd04(lc, e, msg, data);
    g_as.is[i] = lc[0x778];
    if (was != lc[0x778]) Log("level: player %d is dressed as %x (was %x)", i, lc[0x778], was);
    return r;
}

template<int BIT> static u32 __cdecl hAs04() {
    u8* lc = *(u8**)(GameData() + 0xA48);
    if (!lc) return 0;
    int i = LevelsOn() ? IndexOf(Current().ptr) : 0;
    if (i) As04(lc);
    return (i ? g_as.is[i] : lc[0x778]) >> BIT & 1;
}

// M12
static u32 g_frozen;
static LONG g_frozenOf;
typedef void(__cdecl* Freeze_t)(u32);

static void __cdecl hFreeze(u32 on) {
    if (!LevelsOn()) {
        ((Freeze_t)0x6AB830)(on);
        return;
    }
    if (g_frozenOf != g_changes) g_frozenOf = g_changes, g_frozen = 0;
    int i = IndexOf(Current().ptr);
    if (on & 0xFF) {
        Log("level: player %d is locked for the showdown", i);
        g_frozen |= 1u << i;
        ((Freeze_t)0x6AB830)(on);
        return;
    }
    if (!g_frozen) {
        ((Freeze_t)0x6AB830)(on);
        return;
    }
    for (int k = 1; k <= g_n; k++)
        if (g_frozen >> k & 1) {
            Log("level: player %d is free again (turn of %d)", k, i);
            About a(k);
            ((Freeze_t)0x6AB830)(on);
        }
    g_frozen = 0;
}

static void LevelHook() {
    if (*(u32*)(0x7AD9EC + 0x70) == 0x6BBD70)
        oCmd04 = (Command_t)PatchSlot((void**)(0x7AD9EC + 0x70), hCmd04);
    else
        Log("M04 code differs");

    struct {
        u32 slot, want;
        void* to;
    } H[] = { { 0x7F25A0, 0x6AB380, hAs04<0> }, { 0x7F25A4, 0x6AB3A0, hAs04<1> }, { 0x7F25A8, 0x6AB3C0, hAs04<2> },
              { 0x7F25AC, 0x6AB3E0, hAs04<3> }, { 0x7F25B0, 0x6AB400, hAs04<4> }, { 0x7F25B4, 0x6AB420, hAs04<5> },
              { 0x7F2608, 0x6AB830, hFreeze } };

    for (auto& h : H)
        if (*(u32*)h.slot == h.want)
            PatchSlot((void**)h.slot, h.to);
        else
            Log("script function at %lx differs", h.slot);
}
