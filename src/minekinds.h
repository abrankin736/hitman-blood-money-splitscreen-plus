// New kinds of mine (wish of the owner, 27 December): trip wire, 10, 30 or 60 seconds, and one that goes off when somebody comes
// near. Bought and brought along like the other equipment (packs.h). With the mine in hand the reload button chooses the kind;
// placing it is the original's. The detonator still works on all of them.
// The trip wire is cut content: the original's code for it is complete, only its switch (0x9AF898, guide: g_iEnableTripWireBomb)
// is never on (ZHitman3::StartActionPlaceTripwireBomb, PC 0x5F28D0): on a wall, a line of up to 5 m straight away from it that
// wakes up after 3 s and goes off when somebody crosses it, one of the 47s as well. The other two are ours. They go off by the
// order the wire uses ("HM3ExplodeBombNoDelay", number at 0x9B03EC).
enum {
    MINE_REMOTE, MINE_WIRE, MINE_10, MINE_30, MINE_60, MINE_NEAR, MINE_HOLE, MINE_BOUNCY, MINE_FREEZE, MINE_PARTY, MINE_DUCK,
    MINE_N
};

static const char* const MINE_NAME[] = { "Remote",     "Trip wire", "10 seconds", "30 seconds", "60 seconds", "Proximity",
                                         "Black hole", "Bouncy",    "Freeze",     "Party",      "Rubber duck" };
static int g_mineKind[MAXP + 1];
static DWORD g_mineKey[MAXP + 1], g_mineWall[MAXP + 1];

static struct LaidMine {
    u8* bomb;
    int kind, who;
    float from, lies;  // seconds of the game: when it was placed, since when it has left his hand
    float before;  // from a loaded save: how long it had been lying there already
    bool there;  // it has left his hand
} g_laid[32];

static u8* g_mineHeld[MAXP + 1];  // the mine in his hand a moment ago
static float GameSeconds();  // gear.h
static int __fastcall hBombMsg(u8* t, void* e, u32 msg, void* data);  // bombs.h

static void HolePull(u8* bomb, float age);  // wacky.h
static void MineTrick(u8* bomb, int who, bool freeze), MineHop(u8* bomb), DuckTurn(u8* bomb);  // wackyhits.h

static bool MineHas(int i, int kind) {
    if (kind >= MINE_HOLE)
        return WackyHas(i, kind == MINE_HOLE ? W_HOLE : kind == MINE_DUCK ? W_DUCK : W_BOUNCY + kind - MINE_BOUNCY);
    return kind == MINE_REMOTE || GearHas(i, kind == MINE_WIRE ? OG_TRIP : kind == MINE_NEAR ? OG_NEAR : OG_TIMED);
}

static int MineKind(int i) { return MineHas(i, g_mineKind[i]) ? g_mineKind[i] : MINE_REMOTE; }

static bool MineInHand(int i) {
    void* has = InHand(i);
    if (!has || TypeOf(has) != 8) return false;
    return MineHas(i, MINE_WIRE) || MineHas(i, MINE_10) || MineHas(i, MINE_NEAR) || MineHas(i, MINE_HOLE) ||
           MineHas(i, MINE_BOUNCY) || MineHas(i, MINE_FREEZE) || MineHas(i, MINE_PARTY) || MineHas(i, MINE_DUCK);
}

static bool MineKey(int i) {  // from the reload button (input.h)
    if (i < 1 || i > g_n || !MineInHand(i)) return false;
    const DWORD now = GetTickCount();
    if (now - g_mineKey[i] > 250) {
        int k = MineKind(i);
        do k = (k + 1) % MINE_N;
        while (!MineHas(i, k));
        g_mineKind[i] = k;
        g_mineWall[i] = 0;
        Log("mine: player %d chooses '%s'", i, MINE_NAME[k]);
    }
    g_mineKey[i] = now;
    return true;
}

static void* ItemOwner(void* item) { return (*(void*(__fastcall***)(void*, void*))item)[0x280 / 4](item, 0); }

static void LayMine(int i, u8* bomb, int kind, const char* how) {
    LaidMine* m = 0;
    for (auto& o : g_laid)
        if (o.bomb == bomb || (!o.bomb && !m)) m = &o;
    if (!m) return;
    *m = { bomb, kind, i, GameSeconds(), 0, 0, false };
    Log("mine: player %d %s %p, '%s'", i, how, bomb, MINE_NAME[kind]);
}

typedef void(__fastcall* PlaceMine_t)(u8*, void*, u8*);

static void __fastcall hPlaceMine(u8* h, void* e, u8* bomb) {
    const int i = IndexOf(h);
    int kind = i ? MineKind(i) : MINE_REMOTE;
    int& wire = *(int*)0x9AF898;
    const int was = wire;
    if (kind == MINE_WIRE) {  // the original's own condition: the surface stands upright
        const float* n = ((float*(__fastcall*)(void*, void*))0x65A870)(*(u8**)(h + 0x814), 0);
        const float l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        if (l > 0 && fabsf(n[1] / l) < 0.1f)
            wire = 1;
        else {
            g_mineWall[i] = GetTickCount();
            return;  // he keeps it in his hand
        }
    }
    ((PlaceMine_t)0x5F28D0)(h, 0, bomb);
    wire = was;
    if (kind != MINE_REMOTE) LayMine(i, bomb, kind, "places");
}

static void WireOff(u8* bomb) {  // whoever takes it off the wall takes the wire with it
    u8* eng = *(u8**)(*(u8**)0x81F820 + 0xB8);
    const u32 msg = ((u32(__fastcall*)(void*, void*, const char*, int, const char*, int))(*(void***)eng)[0x78 / 4])(
                        eng, 0, "RemoveTriggerLine", 0, "minekinds.h", 1) &
                    0xFFFF;
    ((void(__fastcall*)(void*, void*, u32, void*, void*))(*(void***)bomb)[0x120 / 4])(bomb, 0, msg, 0, 0);
}

static bool SomebodyNear(u8* bomb, u8* in) {  // people only: the 47s do not set it off, nor does whoever has it in his pocket
    float at[3], p[3];
    WorldPos(in ? in : bomb, at);
    for (auto& g : g_guard) {
        if (!g.geom || g.geom == in || !Readable(g.geom, 0x908) || *(u32*)g.geom != 0x795334 || Dead_(g.geom)) continue;
        WorldPos(g.geom, p);
        const float dx = p[0] - at[0], dz = p[2] - at[2], up = at[1] - p[1];
        if (dx * dx + dz * dz < 150 * 150 && up > -120 && up < 250) return true;
    }
    return false;
}

// Placed with the trigger it comes from hPlaceMine; dropped, put into a box or slipped into a pocket it just leaves his hand.
static void MineDropped(u8* t, int by) {
    if (by && InHand(by) == t) {
        g_mineHeld[by] = t;
        return;
    }
    for (int i = 1; i <= g_n; i++) {
        if (g_mineHeld[i] != t) continue;
        g_mineHeld[i] = 0;
        const int kind = MineKind(i);
        if (by || Dying(i) || Gone(i) || kind == MINE_REMOTE || kind == MINE_WIRE) continue;  // a wire needs its wall
        bool known = false;
        for (auto& o : g_laid) known |= o.bomb == t;
        if (!known) LayMine(i, t, kind, "drops");
    }
}

static void MineTurn(u8* t) {  // the turn of a bomb (bombs.h)
    u8* in = (u8*)ItemOwner(t);
    const int by = IndexOf(in);
    MineDropped(t, by);
    LaidMine* m = 0;
    for (auto& o : g_laid)
        if (o.bomb == t) m = &o;
    if (!m) return;
    if (t[0x15C] || t[0x15D] || t[0x15E]) {  // it goes off already
        m->bomb = 0;
        return;
    }
    const float now = GameSeconds();
    if (by) {
        if (!m->there && now - m->from < 8 && now >= m->from) return;  // he is still putting it there
        if (m->kind == MINE_WIRE) WireOff(t);
        Log("mine: %p is taken back", t);
        m->bomb = 0;
        return;
    }
    if (!m->there || now < m->lies) {
        m->there = true;
        m->lies = now - m->before;
        Log("mine: %p is in place", t);
    }
    const float age = now - m->lies;
    static const float SECS[] = { 0, 0, 10, 30, 60, 0, 7, 6, 0, 0, 30 };
    bool go = SECS[m->kind] > 0 && age >= SECS[m->kind];
    if (m->kind == MINE_NEAR && age >= 3) go = SomebodyNear(t, in);
    if (m->kind == MINE_HOLE && age >= 3 && !in) HolePull(t, age);
    if (m->kind == MINE_DUCK && age >= 2 && !in) DuckTurn(t);
    if (m->kind == MINE_DUCK && age >= 10 && SomebodyNear(t, in)) go = true;
    if (m->kind == MINE_BOUNCY && age >= 1 && !in) MineHop(t);
    // it stays there and can be used again
    if ((m->kind == MINE_FREEZE || m->kind == MINE_PARTY) && age >= 3 && SomebodyNear(t, in)) {
        MineTrick(t, m->who, m->kind == MINE_FREEZE);
        m->bomb = 0;
        return;
    }
    if (!go) return;
    Log("mine: %p goes off after %.1f s, '%s' of player %d", t, age, MINE_NAME[m->kind], m->who);
    m->bomb = 0;
    // in a box or a pocket: the detonator's order, which takes it out first and has a short delay
    if (in) OutOfList(m->who, t);
    hBombMsg(t, 0, *(u32*)(in ? 0x9B03E0 : 0x9B03EC), 0);
}

// For the saves (saves.h): the original keeps the bomb, and a trip wire with it, but not what we added. The bombs are new objects
// after loading, so each is found again in its owner's list by the place where it lies.
static struct MineSaved {
    int who, kind;
    float at[3], age;
} g_mineSaved[8][12];

static void MinesKeep(int slot) {
    memset(g_mineSaved[slot], 0, sizeof g_mineSaved[slot]);
    int k = 0;
    for (auto& o : g_laid) {
        if (!o.bomb || !o.there || k >= 12 || !Readable(o.bomb, 0x160)) continue;
        auto& x = g_mineSaved[slot][k++];
        x.who = o.who;
        x.kind = o.kind;
        x.age = GameSeconds() - o.lies;
        WorldPos(o.bomb, x.at);
        Log("save: a mine of player %d, '%s', for %.1f s", x.who, MINE_NAME[x.kind], x.age);
    }
}

static void MinesBack(int slot) {
    for (auto& x : g_mineSaved[slot]) {
        if (!x.kind || x.who < 1 || x.who > g_n) continue;
        u32* n = (u32*)(P[x.who].geom + 0x12B8);
        u8* best = 0;
        float least = 200;
        for (u32 j = 0; *n <= 3 && j < *n; j++) {
            u8* b = ((u8**)(n + 1))[j];
            if (!b || !Readable(b, 0x160)) continue;
            bool had = false;
            for (auto& o : g_laid) had |= o.bomb == b;
            float w[3];
            WorldPos(b, w);
            const float d = sqrtf((w[0] - x.at[0]) * (w[0] - x.at[0]) + (w[1] - x.at[1]) * (w[1] - x.at[1]) +
                                  (w[2] - x.at[2]) * (w[2] - x.at[2]));
            if (!had && d < least) least = d, best = b;
        }
        if (!best) {
            Log("load: a mine of player %d, '%s', was not found", x.who, MINE_NAME[x.kind]);
            continue;
        }
        LayMine(x.who, best, x.kind, "has after loading");
        for (auto& o : g_laid)
            if (o.bomb == best) o.before = x.age;
    }
}

static void MineText(int W, int H) {  // what the mine in his hand will do
    if (Paused()) return;
    const float s = OvScale(H) * 0.85f;
    for (int v = 1; v <= g_n; v++) {
        if (InvOpen(v) || HasMap(v) || Watching(v) || !MineInHand(v)) continue;
        RECT r = PartOf(v, W, H);
        char t[80];
        if (g_mineWall[v] && GetTickCount() - g_mineWall[v] < 3000)
            strcpy_s(t, "A trip wire needs a wall");
        else
            sprintf_s(t, "%s   (Reload: change)", MINE_NAME[MineKind(v)]);
        const float w = OvWidth(F_MENU, t, s), x = (r.left + r.right - w) / 2, y = r.top + (r.bottom - r.top) * 0.80f;
        OvLine(F_MENU, x + s, y + s, s, t, 0xC0000000);
        OvLine(F_MENU, x, y, s, t, 0xFFFFFFFF);
    }
}

static void MinesForget() {
    memset(g_laid, 0, sizeof g_laid);
    memset(g_mineHeld, 0, sizeof g_mineHeld);
}

static void MineHook() {
    if (!PatchCall(0x62F91D, 0x5F28D0, (void*)hPlaceMine)) Log("mines: code differs");
}
