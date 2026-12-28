// Making a player.

static void* g_supplyWas[3];
static u32 g_snap[0x1A80];
static int g_badSpawn;

static bool Spawn(int who) {
    Log("---- player %d", who);
    ScanGameData("before", 0);
    u8* g_p1 = P[1].geom;
    if (!g_p1) {
        Log("no 47 found");
        return false;
    }
    g_links = P[who].links;
    char hero[16];
    sprintf_s(hero, "Hero%d", who);
    // where he appears: times dx, dz
    static const int PLACE[MAXP + 1][2] = { { 0, 0 }, { 0, 0 }, { 1, 0 }, { 0, -1 }, { 1, -1 } };
    u8* g = GameData();
    u32* snap = g_snap;
    memcpy(snap, g, sizeof g_snap);
    typedef void*(__fastcall * Parent_t)(void*, void*);
    void* parent = ((Parent_t)0x4326B0)(*(void**)(g_p1 + 4), 0);
    float m[9], pos[3], w[3];
    ((GetXf_t)0x4E5370)(g_p1, 0, m, pos);
    WorldPos(g_p1, w);
    Cur was = Current();
    Log("current 47 %p, id %lx", was.ptr, was.ref);
    Log("47 %p parent %p %s local %.0f %.0f %.0f world %.0f %.0f %.0f", g_p1, parent, parent ? ClassName(parent) : "-", pos[0],
        pos[1], pos[2], w[0], w[1], w[2]);
    // The engine has four player slots (game data +0xA20); a 47 registers himself in the one named by his player number (+0x408).
    if (!parent) return false;
    u8* pg = (u8*)parent;
    void* top = ((Parent_t)0x4326B0)(*(void**)(pg + 4), 0);
    Log("player number %d, group's parent %p %s", *(int*)(g_p1 + 0x408), top, top ? ClassName(top) : "-");
    ListGroup("player 1's group", pg);
    typedef u8*(__fastcall * Create_t)(void*, void*, void*, const char*, int);
    typedef bool(__fastcall * Init_t)(void*, void*);
    typedef void(__fastcall * SetXf_t)(void*, void*, float*, float*);
    typedef void(__fastcall * Start_t)(void*, void*);
    // 47 is moved by moving the group he sits in ("Hero"), so copy the whole group: that brings a 47, his tie and his collision
    // planes.
    // Leave out the tie (a cloth simulation): its data only comes from the mission file, and copying it breaks player 1's own tie
    // (crash at 0x473530).
    void** tieCreate = (void**)(0x7818CC + 100 * 4);
    bool noTie = Ini("notie", 0) && *tieCreate == (void*)0x4E5B30;
    if (noTie) PatchSlot(tieCreate, NoTie);
    void* supply[3];
    for (int k = 0; k < 3; k++) g_supplyWas[k] = supply[k] = PatchSlot((void**)(SUPPLY[k] + 100 * 4), NoTie);
    u8* grp = (*(Create_t**)pg)[100](pg, 0, top, hero, 1);
    if (noTie) PatchSlot(tieCreate, (void*)0x4E5B30);
    for (int k = 0; k < 3; k++) PatchSlot((void**)(SUPPLY[k] + 100 * 4), supply[k]), g_supplyWas[k] = 0;
    if (!grp) {
        Log("no group");
        return false;
    }
    ListGroup("his group", grp);
    u8* c = 0;
    typedef void(__fastcall * Next_t)(void*, void*, u8**);
    for (u8* it = *(u8**)(grp + 4); it && !c; (*(Next_t**)grp)[0x80 / 4](grp, 0, &it)) {
        u8* o = *(u8**)(it + 0x60);
        if (o && *(u32*)o == VT_HITMAN) c = o;
    }
    if (!c || c == g_p1) {
        Log("no 47 in the copied group");
        return false;
    }
    // "Already in the list of moved objects" (0x20000000; guide: ZEngineGeomControl::GeomMoved) is copied along when player 1 is
    // just moving. The copy is not in that list, so the engine never noticed that he moves: he stayed
    // in the room where he appeared and was not drawn anywhere else (last mission, on the grass), nor was his light worked out
    // again. The game drops this flag itself when it loads (guide: ZGEOM::LoadObject).
    {
        int n = 0, kept = 0;
        for (u8* it = *(u8**)(grp + 4); it; (*(Next_t**)grp)[0x80 / 4](grp, 0, &it))
            if (*(u32*)(it + 0x3C) & 0x20000000) {
                u8* list = (u8*)0x7F4AA8;
                bool on = false;
                for (u32 k = 0, m = min(128u, *(u32*)(list + 0x204)); k < m && !on; k++)
                    on = ((u8 * (__fastcall*)(void*, void*, u32))0x462AD0)(*(void**)0x8B90C0, 0, *(u32*)(list + 4 + k * 4)) == it;
                if (on) {
                    kept++;
                    continue;
                }
                *(u32*)(it + 0x3C) &= ~0x20000000;
                n++;
            }
        Log("inherited 'has moved' notes removed: %d, right ones: %d", n, kept);
    }
    // copies lose flag 0x1000, which the collision parts and 47 himself carry
    {
        typedef void(__fastcall * Flags_t)(void*, void*, u32, u32);
        u8 *i0 = *(u8**)(pg + 4), *i1 = *(u8**)(grp + 4);
        int n = 0;
        while (i0 && i1) {
            u8* o0 = *(u8**)(i0 + 0x60);
            if (Borrowed(o0)) {
                u8* top = i0;
                while (i0 && Inside(i0, top)) (*(Next_t**)pg)[0x80 / 4](pg, 0, &i0);
                continue;
            }
            if (noTie && o0 && *(u32*)o0 == 0x7818CC) {
                (*(Next_t**)pg)[0x80 / 4](pg, 0, &i0);
                continue;
            }
            if ((*(u32*)(i0 + 0x3C) & 0x1000) && !(*(u32*)(i1 + 0x3C) & 0x1000)) {
                ((Flags_t)0x434030)(i1, 0, 0x1000, 0);
                n++;
            }
            (*(Next_t**)pg)[0x80 / 4](pg, 0, &i0);
            (*(Next_t**)grp)[0x80 / 4](grp, 0, &i1);
        }
        Log("flag 0x1000 restored on %d parts", n);
    }
    // Without its data the copied tie must stay inactive: mark it as already set up.
    bool tied = !noTie && GiveTie(pg, grp);
    if (!tied)
        for (u8* it = *(u8**)(grp + 4); it; (*(Next_t**)grp)[0x80 / 4](grp, 0, &it)) {
            u8* o = *(u8**)(it + 0x60);
            const char* n = o ? ClassName(o) : 0;
            if (!n) continue;
            bool tie = strstr(n, "ZTie@") != 0;
            if (tie) o[0xE] = 5;
            if (tie || !strncmp(GeomName(o), "Tie", 3)) {
                typedef void(__fastcall * Flags_t)(void*, void*, u32, u32);
                ((Flags_t)0x434030)(it, 0, 0x1000, 0);
                Log("%s hidden", GeomName(o));
            }
        }
    *(int*)(c + 0x408) = who - 1;
    g_new = c;
    // The scene loader calls slot 0xC (0x5268D0) before setup; it makes the movement handlers. Copies miss it, so do the same two
    // calls here.
    typedef void(__fastcall * Int_t)(void*, void*, int);
    typedef void(__fastcall * Void_t)(void*, void*);
    (*(Int_t**)c)[0x3BC / 4](c, 0, 0);
    (*(Void_t**)c)[0x614 / 4](c, 0);
    Log("handlers made: highest %d, %p %p %p", *(int*)(c + 0x658), *(void**)(c + 0x5D4), *(void**)(c + 0x5D8),
        *(void**)(c + 0x5EC));
    // he does not have to get up from the table of the last mission (guide: ZHM3MovementOnTable::m_bDone)
    for (int o = 0x5C0; o < 0x658; o += 4)
        if (u8* mv = *(u8**)(c + o))
            if (Readable(mv, 4) && *(u32*)mv == 0x7943FC) mv[0x4E4] = 1;
    MatchEvents(g_p1, c);
    // only where there is floor and nothing in between: in mission 9 two of them fell off the map
    float gp[3];
    ((GetXf_t)0x4335B0)(*(void**)(pg + 4), 0, m, gp);
    {
        float to[3];
        Beside(who, PLACE[who][0] * (float)Ini("dx", 120), PLACE[who][1] * (float)Ini("dz", 120), to);
        for (int k = 0; k < 3; k++) gp[k] += to[k] - w[k];
    }
    ((GetXf_t)0x4E5E40)(top, 0, m, gp);
    // the level comes from a save: where he was then
    if (int at = Ini("at", 0)) NearSomebody(at * (who - 1), gp);
    float own[12];
    bool kept = KeptPlace(who, m, gp, own);
    if (kept) ((GetXf_t)0x4E5E40)(top, 0, m, gp);
    (*(SetXf_t**)grp)[37](grp, 0, m, gp);
    if (kept) (*(SetXf_t**)c)[37](c, 0, own, own + 9);
    bool ok = (*(Init_t**)grp)[16](grp, 0);
    WorldPos(c, w);
    Log("setup returned %d, 47 stage %d, camera %p, at %.0f %.0f %.0f", ok, c[0xE], *(void**)(c + 0xB50), w[0], w[1], w[2]);
    ScanGameData("after setup", 0);
    if (!ok) return false;
    // Borrowed camera until he has his own. After setup, not before: setup points the linked camera at its new owner.
    if (!*(void**)(c + 0xB50)) *(void**)(c + 0xB50) = *(void**)(g_p1 + 0xB50);
    if (g_badSpawn == 1 && who == 3) {
        g_badSpawn = 2;
        Log("test: this copy goes wrong on purpose");
        *(volatile int*)16 = 1;
    }
    (*(Start_t**)grp)[23](grp, 0);
    (*(Start_t**)c)[23](c, 0);
    Log("started");
    if (tied) TieStarted(grp, c);
    Owners(g_p1, c, true);
    ListGroup("his group now", grp);
    int fixed = 0;
    for (u32 i = 0; i < 0x1A80; i++)
        if (((u32*)g)[i] == (u32)c && snap[i] == (u32)g_p1) {
            ((u32*)g)[i] = snap[i];
            Log("  game data +%lx given back to player 1", i * 4);
            fixed++;
        }
    if (Current().ref != was.ref) {
        Log("  current id %lx given back: %lx", Current().ref, was.ref);
        Current() = was;
    }
    WorldPos(c, w);
    Log("player %d at %.0f %.0f %.0f, %d pointers given back; may be controlled (+0x779): player 1 %d, he %d", who, w[0], w[1],
        w[2], fixed, g_p1[0x779], c[0x779]);
    // What can be combined with what (poison and food ...) is entered in player 1's list when the level starts (guide:
    // ZHM3CombineItems::ClassInit2, ZHitman3::RegisterCombineItemInstance: number +0x1058, ten entries of 12 bytes).
    if (!*(int*)(c + 0x1058) && *(u32*)(g_p1 + 0x1058) <= 10) {
        memcpy(c + 0x1058, g_p1 + 0x1058, 4 + 10 * 12);
        Log("things to combine: %d", *(int*)(c + 0x1058));
    }
    if (Ini("gaps", 0)) {
        char l[4000] = "";
        int n = 0;
        for (int o = 0x300; o < 0x1400; o += 4)
            if (*(u32*)(g_p1 + o) && !*(u32*)(c + o) && strlen(l) < 3900) {
                sprintf_s(l + strlen(l), sizeof l - strlen(l), " +%x=%lx", o, *(u32*)(g_p1 + o));
                n++;
            }
        Log("filled in for player 1, empty for player %d: %d%s", who, n, l);
    }
    Player& p = P[who];
    p.geom = c;
    p.grp = grp;
    p.ref = IdOf(*(u8**)(c + 4));
    p.nLinks = g_nLinks;
    P[1].grp = pg;
    P[1].ref = IdOf(*(u8**)(g_p1 + 4));
    EmptyBox(p.box);
    g_n = who;
    g_new = 0;
    return true;
}

// ZRenderWintelD3D[44], before the frame is built
typedef void(__fastcall* RenderFrame_t)(void*, void*);
static RenderFrame_t oRenderFrame;
static void** VT_RenderFrame = (void**)(0x7628EC + 44 * 4);
// pools.h: the copying of a 47, and what lay in the memory his parts were given
static int g_copying, g_eventsNew, g_eventsDirty;

// If it ever goes wrong half way, a half-made 47 is left behind, and the game stumbles over him within a moment (runs hh2, hh3,
// load9). So what he entered is taken back and the level is started again, twice at most.
// extras.h
enum {
    X_LETTERS, X_ASK, X_NAMES, X_DYING, X_EXIT, X_RANK, X_CONTRACT, X_POINT, X_MINE, X_WACKY, X_PADS, X_INV, X_PANEL, X_PAUSE,
    X_STATS, X_SHARE, X_FAIL, X_VERSION, X_UPDATE, X_POOR, X_LIVE, X_SHAKE, X_CLOCK, X_BRIEF, X_SHEETS, X_RESULTS, X_MUSIC,
    X_BUTTONS, X_WINDOWS, X_MAP, X_CORNER, X_EVENT, X_NEWS, X_N
};

static bool Extra(int k, void (*f)(int, int), int a = 0, int b = 0);
static void LevelAgain();
static int g_spawnFails;

static bool TrySpawn(int who) {
    bool ok = false;
    Cur was = Current();
    void* slot = g_slot0 ? Slot0() : 0;
    u32 *guide = (u32*)0x9AFB24, climbs[2] = { guide[0], guide[1] };
    g_copying = 1;
    g_eventsNew = g_eventsDirty = 0;
    __try {
        ok = Spawn(who);
    } __except (1) {
        Log("spawn failed with an exception");
        for (int k = 0; k < 3; k++)
            if (g_supplyWas[k]) PatchSlot((void**)(SUPPLY[k] + 100 * 4), g_supplyWas[k]), g_supplyWas[k] = 0;
        u32* g = (u32*)GameData();
        u32 half = (u32)g_new;
        for (u32 i = 0; half && i < 0x1A80; i++)
            if (g[i] == half) g[i] = g_snap[i];
        Current() = was;
        if (slot) Slot0() = (decltype(Slot0()))slot;
        g_new = 0;
        if (g_spawnFails++ < 2 && g_load < 0) LevelAgain();
    }
    g_copying = 0;
    if (climbs[0] || climbs[1]) {
        Log("player 1 was climbing (%lx %lx, now %lx %lx): given back", climbs[0], climbs[1], guide[0], guide[1]);
        guide[0] = climbs[0];
        guide[1] = climbs[1];
    }
    if (ok) g_spawnFails = 0;
    Log("player %d: %d attached things copied, %d of them into memory with something old in it", who, g_eventsNew, g_eventsDirty);
    return ok;
}

static void TurnSet(), PlayerLines(), BundlesFrame(), LeapFrame();
static void BotMeasure();
extern int g_bot;
static void ContractFrame();
static void DyingFrame(), InvFrame(), TurnHook(), UpgradesHook(), MusicHook(), MenuHooks(),
    Overlay(IDirect3DDevice9*, IDirect3DSurface9*, int, int), TestOrders(), TestArm(), TestGive(), Errand();
