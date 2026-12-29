// Five places of the original that serve only one 47 (found on 29 December by going through every function of the guide that
// asks for "Hitman"). fourslots=0, liftqueue=0, stepsound=0, clipsnear=0: as before.
//  1. A bullet that passes close to a player is heard whizzing by (guide: ZProjectile::PlayerBulletMissController, PC 0x53FDA0,
//      called at 0x540372). The original's own loop goes through all four player slots, but only the first is ever filled.
//      The others stand in the empty ones for the length of this call.
//  2. A lift remembers one floor that "Hitman" has asked for (guide: CRequestElevatorManager::PlaceHitmanRequest; in the lift
//      +0x328 who, +0x32C which floor, +0x330 direction; written at 0x5C4082, read at 0x5C3E92). A second player who pressed a
//      button elsewhere wiped out the first one's floor, and the lift never came. Now they are served one after the other.
//  3. People's steps sound like the ground under them only near "Hitman" (guide: ZHM3Actor::PlayFootStep, PC 0x63D580: same room,
//      or 200 up and 1000 away), further off like the ground they last touched and without dust. Now near any player.
//  4. The empty magazine a guard drops is only seen within 2000 of "Hitman" (guide:
//      ZHM3ClipParticleControl::SpawnClipAtMatPosSpeed,
//      PC 0x64C7B0, called at 0x64D753 and 0x64E09E). Now within 2000 of any player.
//  5. Players who stand in each other are pushed apart (guide: ZMovementBase::CheckCollision, PC 0x525AE0, in the tables of all
//      ways to move), again for all four slots. An option (key "bump", off at first): a doorway can be blocked then. Whoever is
//      down does not count, so that he can be reached.
typedef void(__fastcall* Whiz_t)(void*, void*, float);

static void __fastcall hWhiz(void* t, void* e, float way) {
    u8** slot = (u8**)(GameData() + 0xA20);
    u8* was[4];
    memcpy(was, slot, sizeof was);
    if (g_n > 1)
        for (int k = 0; k < 4; k++) slot[k] = k < g_n && !Gone(k + 1) ? P[k + 1].geom : 0;
    ((Whiz_t)0x53FDA0)(t, e, way);
    if (g_n > 1) memcpy(slot, was, sizeof was);
}

// ---- lifts
static struct LiftCall {
    u8* lift;
    u32 who, floor;
} g_liftCalls[32];

static int g_liftCallsN;

static void LiftsForget() { g_liftCallsN = 0; }

static Command_t oLiftCmd;

static int __fastcall hLiftCmd(void* t, void* e, u32 msg, void* data) {
    u32* ask = (u32*)((u8*)t + 0x328);  // who, floor, direction
    const u32 who = ask[0], floor = ask[1];
    int r = oLiftCmd(t, e, msg, data);
    // Whoever changes his mind gets his newer floor, as in the original. Somebody else's floor goes first, the new one waits.
    if (g_n < 2 || !floor || !ask[1] || ask[1] == floor || ask[0] == who) return r;
    const u32 who2 = ask[0], floor2 = ask[1];
    ask[0] = who, ask[1] = floor;
    for (int k = 0; k < g_liftCallsN; k++)
        if (g_liftCalls[k].lift == t && (g_liftCalls[k].floor == floor2 || g_liftCalls[k].who == who2)) {
            g_liftCalls[k].floor = floor2;
            return r;
        }
    if (g_liftCallsN < 32) {
        g_liftCalls[g_liftCallsN++] = { (u8*)t, who2, floor2 };
        Log("lift: player %d has to wait for another floor, %d waiting", ByRef(who2), g_liftCallsN);
    }
    return r;
}

typedef char(__fastcall* LiftNext_t)(u8*, void*, u32*);

static char __fastcall hLiftNext(u8* m, void* e, u32* out) {  // m: the lift's list, at +0xC8 of the lift
    char r = ((LiftNext_t)0x5C1640)(m, e, out);
    for (int k = 0; k < g_liftCallsN; k++)
        if (g_liftCalls[k].lift == m - 0xC8) {
            u32* ask = (u32*)(m + 0x260);
            ask[0] = g_liftCalls[k].who, ask[1] = g_liftCalls[k].floor, ask[2] = 0;
            for (g_liftCallsN--; k < g_liftCallsN; k++) g_liftCalls[k] = g_liftCalls[k + 1];
            Log("lift: next is the floor player %d asked for", ByRef(ask[0]));
            break;
        }
    return r;
}

// ---- steps
typedef u32(__fastcall* FootSound_t)(u8*, void*, int);
static FootSound_t oFootSound;

static u32 __fastcall hStepSound(u8* man, void* e, int side) {
    if (g_n < 2) return oFootSound(man, e, side);
    typedef void*(__fastcall * Room_t)(void*);
    auto room = [](u8* g) { return ((Room_t)0x432900)(*(void**)(g + 4)); };
    float turn[9], at[3], his[3];
    GetXf(man, turn, at);
    void* in = room(man);
    u8* near47 = 0;
    for (int i = 1; i <= g_n && !near47; i++) {
        if (Gone(i) || !P[i].geom) continue;
        GetXf(P[i].geom, turn, his);
        const float x = his[0] - at[0], y = his[1] - at[1], z = his[2] - at[2];
        if (room(P[i].geom) == in || (fabsf(y) <= 200 && x * x + y * y + z * z <= 1e6f)) near47 = P[i].geom;
    }
    u8* was = Current().ptr;
    if (near47) Current().ptr = near47;
    static int said;
    if (near47 && near47 != was && said++ < 3) Log("steps: somebody walks near player %d", IndexOf(near47));
    u32 r = oFootSound(man, e, side);
    Current().ptr = was;
    return r;
}

// ---- magazines
typedef void(__fastcall* Clip_t)(void*, void*, void*, void*, void*, u8*, int);

static void __fastcall hClip(void* t, void* e, void* m, void* p, void* v, u8* gun, int six) {
    u8* was = Current().ptr;
    if (g_n > 1 && gun) {
        float turn[9], at[3], his[3], best = 0;
        GetXf(gun, turn, at);
        for (int i = 1; i <= g_n; i++) {
            if (Gone(i) || !P[i].geom) continue;
            GetXf(P[i].geom, turn, his);
            const float x = his[0] - at[0], y = his[1] - at[1], z = his[2] - at[2], d = x * x + y * y + z * z + 1;
            if (!best || d < best) best = d, Current().ptr = P[i].geom;
        }
    }
    ((Clip_t)0x64C7B0)(t, e, m, p, v, gun, six);
    Current().ptr = was;
}

// ---- bumping into each other
typedef bool(__fastcall* Bump_t)(u8*, void*, void*, void*, void*, void*, void*);

static bool __fastcall hBump(u8* t, void* e, void* fromM, void* from, void* toM, void* to, void* speed) {
    const int i = g_n > 1 && Opt(O_BUMP) ? IndexOf(*(u8**)(t + 0x38)) : 0;
    if (!i) return ((Bump_t)0x525AE0)(t, e, fromM, from, toM, to, speed);
    u8** slot = (u8**)(GameData() + 0xA20);  // the first stays whoever's turn it is
    u8* was[4];
    memcpy(was, slot, sizeof was);
    int n = 1;
    for (int k = 1; k <= g_n && n < 4; k++)
        if (k != i && P[k].geom != was[0] && !Gone(k) && !Dying(k)) slot[n++] = P[k].geom;
    while (n < 4) slot[n++] = 0;
    const bool r = ((Bump_t)0x525AE0)(t, e, fromM, from, toM, to, speed);
    memcpy(slot, was, sizeof was);
    return r;
}

static int BumpHook() {
    static const u32 TABLE[] = { 0x775B50, 0x775BF8, 0x775CA0, 0x775D88, 0x775F30, 0x793248, 0x7932F0, 0x7933A8, 0x7934A0,
                                 0x793548, 0x793618, 0x7936E0, 0x7938D0, 0x7939A0, 0x793B10, 0x793C08, 0x793D10, 0x793E18,
                                 0x793F80, 0x794140, 0x7941E8, 0x794288, 0x794338, 0x7943D8, 0x794478, 0x794D80 };
    int n = 0;
    for (u32 s : TABLE)
        if (*(u32*)s == 0x525AE0) PatchSlot((void**)s, (void*)hBump), n++;
    return n;
}

static void FourHook() {
    bool a = !Ini("fourslots", 1) || PatchCall(0x540372, 0x53FDA0, (void*)hWhiz), b = true, c = true;
    if (Ini("liftqueue", 1)) {
        b = *(u32*)0x788FE4 == 0x5C4060 && PatchCall(0x5C3E92, 0x5C1640, (void*)hLiftNext);
        if (b) oLiftCmd = (Command_t)PatchSlot((void**)0x788FE4, (void*)hLiftCmd);
    }
    if (Ini("stepsound", 1)) {
        c = *(u32*)0x795870 == 0x63D580;
        if (c) oFootSound = (FootSound_t)PatchSlot((void**)0x795870, (void*)hStepSound);
    }
    const bool f =
        !Ini("clipsnear", 1) || (PatchCall(0x64D753, 0x64C7B0, (void*)hClip) && PatchCall(0x64E09E, 0x64C7B0, (void*)hClip));
    const int ways = BumpHook();
    Log("four: bullets passing by %s, lifts %s, steps %s, magazines %s, %d ways to move", a ? "yes" : "NO", b ? "yes" : "NO",
        c ? "yes" : "NO", f ? "yes" : "NO", ways);
}
