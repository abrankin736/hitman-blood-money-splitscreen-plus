// Requiem with more than one player (wish of the owner, 30 December, report 186): player 1 lies on the table, the others on the
// floor around it, and all get up at the same time with the game's own movement for it (guide: ZHM3MovementOnTable; PC table
// 0x7943FC; +0x4D4 whose, +0x4D8 the table, +0x4DC the level, +0x4E0 the animation, +0x4E4 done, +0x4E5 is getting up, +0x4E6 can
// be seen by others, +0x4E7 takes the priest as a shield). Before, they stood there when he was up. The bar is filled by the
// sticks of all (input.h). wakeup=0: as before
static float g_layAt[MAXP + 1];  // the floor under each of the others while he gets up

static u8* TableOf(u8* p) {
    for (int o = 0x5C0; p && o < 0x658; o += 4)
        if (u8* mv = *(u8**)(p + o))
            if (Readable(mv, 0x4E8) && WordAt(mv) == 0x7943FC) return mv;
    return 0;
}

static bool WakesUp() {
    static bool on = Ini("wakeup", 1) != 0;
    return on;
}

// player 1 has begun to get up
static bool Waking(u8* p1) {
    u8* mv = WakesUp() && g_want > 1 ? TableOf(p1) : 0;
    return mv && mv[0x4E5] && !mv[0x4E4];
}

typedef void(__fastcall* LayMove_t)(u8*, void*, const float*, const float*, float*, float*, float*);
static LayMove_t oLayMove;

// The movement takes him down from the table; whoever lies on the floor stays at its height. Its places are
// those of the hips, 100 above the feet (measured, run wk4; with the height of the feet all three went through the floor)
static void __fastcall hLayMove(u8* mv, void* e, const float* m0, const float* p0, float* m1, float* p1, float* speed) {
    oLayMove(mv, e, m0, p0, m1, p1, speed);
    for (int i = 2; i <= g_n; i++)
        if (P[i].geom && *(u8**)(mv + 0x4D4) == P[i].geom) p1[1] = g_layAt[i] + 100, speed[1] = 0;
}

// the copy c of player 1 has not been set up yet: does he get up, or is he up already?
static void WakeSet(u8* c, u8* first) {
    u8 *mv = TableOf(c), *of = TableOf(first);
    if (!mv) return;
    mv[0x4E4] = 1;
    if (!of || !Waking(first)) return;
    static bool tried;
    if (!tried) {
        tried = true;
        void** slot = (void**)(0x7943FC + 18 * 4);
        if ((u32)*slot == 0x61C4E0) oLayMove = (LayMove_t)PatchSlot(slot, hLayMove);
        Log("requiem: getting up together %s", oLayMove ? "ready" : "not possible, code differs");
    }
    if (!oLayMove) return;
    memcpy(mv + 0x4D8, of + 0x4D8, 12);  // table, level and animation
    mv[0x4E4] = mv[0x4E5] = mv[0x4E7] = 0;
    mv[0x4E6] = 1;  // the guards know him from the start, like every other player
}

// Where he lies: beside the table on the side player 1 gets down on, in line with him. The movement carries everybody 46 and 119
// units that way (measured, run wk1); on the other side it took two of them through the table into the cellar. There has to be
// floor of the church where he lies and where he comes to stand, and nothing in between
static bool WakePlace(int who, u8* first, float* to) {
    static const float GO[2] = { -.36f, -.93f }, PLACE[][2] = { { 110, 0 },   { 110, 200 },  { 110, -200 }, { 230, 0 },
                                                                { 230, 200 }, { 230, -200 }, { 340, 0 } };
    if (!Waking(first) || !oLayMove) return false;
    float a[3];
    WorldPos(first, a);
    for (auto& q : PLACE) {
        const float x = a[0] + GO[0] * q[0] - GO[1] * q[1], z = a[2] + GO[1] * q[0] + GO[0] * q[1];
        float lies, stands;
        bool free = FloorAt(x, a[1], z, &lies) && FloorAt(x - 46, a[1], z - 119, &stands) && fabsf(lies - stands) < 25 &&
                    a[1] - lies < 160;
        for (int i = 2; i <= g_n && free; i++) {
            float b[3];
            WorldPos(P[i].geom, b);
            if (i != who && fabsf(b[0] - x) + fabsf(b[2] - z) < 90) free = false;
        }
        float f[3] = { x, lies + 50, z };
        if (!free || Blocked(f, -46 * 1.2f, 0, -119 * 1.2f, 0x40u, 0)) continue;
        to[0] = x, to[1] = lies + 2, to[2] = z;
        return true;
    }
    Log("requiem: no place on the floor for player %d", who);
    return false;
}

static void WakeStart(int i) {  // he is there: now he gets up
    u8* mv = TableOf(P[i].geom);
    if (!mv || mv[0x4E4] || !oLayMove) return;
    float p[3];
    WorldPos(P[i].geom, p);
    g_layAt[i] = p[1];
    ((void(__fastcall*)(void*, void*))0x6268E0)(mv, 0);  // StartGetUp
    mv[0x4E7] = 0;  // the priest is player 1's
    Log("requiem: player %d gets up at %.0f %.0f %.0f", i, p[0], p[1], p[2]);
}
