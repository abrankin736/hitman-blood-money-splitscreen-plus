// Who is near an item, door or switch.

// ---- who is near an item, door or switch ----
// Every action (guide: ZAction) is checked against up to four 47s, but notes only two of them as near (+0x5C) and has one mark
// "out of range" (+0x48, bit 1) for everybody: the 47 who was checked last decides.
// So every player gets marks of his own in the unused top bits of +0x48: near = 1 << (23 + player), out of range = 1 << (27 +
// player). The shared ones are his while he is checked and while it is his turn.
static u32& Marks(u8* action) { return *(u32*)(action + 0x48); }

static void MarkFor(u8* action, int i) {
    u32& m = Marks(action);
    m = (m & ~2u) | (m >> (27 + i) & 1) << 1;
}

typedef void(__fastcall* Range_t)(u8*, void*, void*);
static Range_t oRange;  // 0x52BDA0 ZAction::FrameUpdate(who)
// Some things have a rule of the mission's own (guide: CanHitmanOperateGenericAction: M02, M04, M05, M11, M13), and that asks
// where "the" 47 stands and what he has on him. So the check runs as the player it is about; before, the gas bottle
// and Agent Smith in M04 were offered to players 2-4 by where player 1 stood: never. rangeas=0: the old fault back.
static void RangeAs(int i, u8* a, void* e, void* who);

static void __fastcall hRange(u8* a, void* e, void* who) {
    // [0x4C]: the item's first action, which holds the list of all of them (+0x70: number, then pointers)
    int i = g_n > 1 ? IndexOf(who) : 0;
    if (!i || !a[0x4C]) {
        oRange(a, e, who);
        return;
    }
    u32* near_ = (u32*)(a + 0x5C);
    u32 n = *(u32*)(a + 0x70), *list = (u32*)(a + 0x74);
    if (n > 32) n = 32;
    for (u32 k = 0; k < n; k++)
        if (list[k]) MarkFor((u8*)list[k], i);
    near_[0] = Marks(a) >> (23 + i) & 1;
    near_[1] = P[i].ref;
    RangeAs(i, a, e, who);
    bool in = false;
    for (u32 k = 0; k < near_[0] && k < 2; k++) in |= near_[1 + k] == P[i].ref;
    n = *(u32*)(a + 0x70);
    for (u32 k = 0; k < n && k < 32; k++)
        if (u8* x = (u8*)list[k]) Marks(x) = (Marks(x) & ~(1u << (27 + i))) | (Marks(x) >> 1 & 1) << (27 + i);
    // the game tells these two when the action goes away
    Marks(a) = (Marks(a) & ~(1u << (23 + i))) | (u32)in << (23 + i);
    near_[0] = 0;
    for (int p = 1; p <= g_n && near_[0] < 2; p++)
        if (Marks(a) >> (23 + p) & 1) near_[1 + near_[0]++] = P[p].ref;
    for (u32 k = 0; k < n && k < 32; k++)
        if (list[k]) MarkFor((u8*)list[k], g_player);
    static bool told[MAXP + 1];
    if (!told[i]) {
        told[i] = true;
        Log("items are checked against player %d", i);
    }
}

static void MarksFor(int i) {  // the start of a player's turn: the shared marks of everything near him are his
    if (g_n < 2 || !oRange) return;
    u8* g = P[i].geom;
    void* tab = ((void*(__fastcall*)(void*, void*))(*(u32**)g)[0x4EC / 4])(g, 0);
    if (!tab) return;
    u32* vt = *(u32**)tab;
    u32 run[8] = {};
    typedef u32(__fastcall * Run_t)(void*, void*, void*);
    ((Run_t)vt[0x50 / 4])(tab, 0, run);
    u32 ref = ((Run_t)vt[0x60 / 4])(tab, 0, run);
    for (int k = 0; run[0] && k < 200; k++, ref = ((Run_t)vt[0x60 / 4])(tab, 0, run)) {
        u8* o = ((u8 * (__cdecl*)(u32))0x4E5110)(ref);
        if (!o) continue;
        u32* acts = 0;
        ((int(__fastcall*)(void*, void*, u32, void*, void*))(*(u32**)o)[0x120 / 4])(o, 0, *(unsigned short*)0x99B7A8, &acts, g);
        if (acts)
            for (u32 a = 0; a < acts[0] && a < 32; a++)
                if (acts[1 + a]) MarkFor((u8*)acts[1 + a], i);
    }
}

// test (looksbad=player, from=seconds): he looks as if he were attacking (0x1000000, visibly armed 0x800), told to everybody who
// sees him with the game's own message (0x5EB150)
static u32 g_pretend[MAXP + 1];  // acts= (hunt.h): what he seems to do

// looksbad2=, from2=, until2=, how2= the same for a second player; how: 1 attacks, 2 armed, 3 off limits
static void LooksBad(int i) {
    static struct {
        int who, from, until, how;
    } T[2] = { { Ini("looksbad", 0), Ini("from", 5), Ini("until", 9999), Ini("how", 1) },
               { Ini("looksbad2", 0), Ini("from2", 5), Ini("until2", 9999), Ini("how2", 1) } };

    static bool on[2];
    static DWORD last[2];
    // tells everybody who sees him, as the game does when something changes
    static u32 did[MAXP + 1];
    if (g_pretend[i] || did[i]) {
        *(u32*)(P[i].geom + 0xB7C) |= g_pretend[i];
        static DWORD told[MAXP + 1];
        if (g_pretend[i] != did[i] || (g_pretend[i] & 0x1000000 && GetTickCount() - told[i] > 500)) {
            did[i] = g_pretend[i];
            told[i] = GetTickCount();
            ((void(__fastcall*)(void*, void*))0x5EB150)(P[i].geom, 0);
        }
    }
    for (int k = 0; k < 2; k++) {
        auto& q = T[k];
        if (i != q.who || g_n < i) continue;
        float t = (GetTickCount() - g_botStart) / 1000.0f;
        bool now = t >= q.from && t < q.until;
        if (now != on[k]) {
            on[k] = now;
            Log("test: player %d %s", i,
                !now         ? "is innocent again"
                : q.how == 1 ? "attacks"
                : q.how == 2 ? "is armed"
                             : "is off limits");
            last[k] = 0;
        }
        if (!now) continue;
        if (q.how == 9) continue;
        *(u32*)(P[i].geom + 0xB7C) |= q.how == 1 ? 0x1000800 : q.how == 2 ? 0x800 : 0x8000000;
        if (GetTickCount() - last[k] < 500) continue;
        last[k] = GetTickCount();
        ((void(__fastcall*)(void*, void*))0x5EB150)(P[i].geom, 0);
    }
}

static void __fastcall hUpdate(void* t, void* e) {
    int i = IndexOf(t);
    if ((g_spawnAt || g_n < 2) && t == Current().ptr) {
        u8* cam = *(u8**)((u8*)t + 0xB50);
        u8* geom = cam ? *(u8**)(cam + 0x24) : 0;
        float a[3], x[12];
        bool near_ = false;
        if (geom) {
            WorldPos((u8*)t, a);
            GetXf(geom, x);
            near_ = fabsf(x[9] - a[0]) < 600 && fabsf(x[10] - a[1]) < 600 && fabsf(x[11] - a[2]) < 600;
        }
        g_alive = near_ ? g_alive + 1 : 0;
        if (g_alive == 1) g_aliveAt = GetTickCount();
        if (near_) g_solo = g_frame;
    }
    if (i) P[i].updates++, CountFor(0, 0);
    if (i == 1) g_lastUpd = g_frame;
    if (i < 2) {
        int one = i == 1 && g_n > 1 ? SwitchTo(1) : 0;
        g_inTurn = i == 1 && g_n > 1;
        oUpdate(t, e);
        AimTurn(i);
        if (g_inTurn) LaserTurn(1);
        static bool alone = Ini("bot", 0) == 13;
        if (g_inTurn || (i == 1 && alone)) LooksBad(1);
        if (i) CountFor(1, 1);
        g_inTurn = false;
        if (one > 1) SwitchTo(one);
        return;
    }
    static int own = Ini("owncam", 1);
    if (own && !P[i].own) StartCam(i);
    int was = SwitchTo(i);
    MarksFor(i);
    g_inTurn = true;
    oUpdate(t, e);
    LaserTurn(i);
    AimTurn(i);
    LooksBad(i);
    CountFor(i, i);
    g_inTurn = false;
    SwitchTo(was);
    if (was != i) MarksFor(was);
}
