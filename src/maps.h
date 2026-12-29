// The map. The game runs on while it is open. It belongs to the player who opened it: his controls are off, it is centred on him
// and only his view shows it.
// Guide: CIngameMap (PC table 0x79F8E4: 0xB8 opened, 0xBC closed, 0x6C every frame); it is drawn by cameras of its own while 47's
// camera is off.
typedef bool(__fastcall* Win_t)(void*, void*, u32, u32);
static Win_t oMapOpen, oMapDone;
static Void1_t oMapFrame;

template<class F> static void AsReader(int who, F f) {
    int was = g_player, ui = g_uiOf;
    if (who < 1 || who > g_n) who = 1;
    if (g_n > 1) {
        UiSwap(who);
        SwitchTo(who);
    }
    f();
    if (g_n > 1) {
        UiSwap(ui);
        SwitchTo(was);
    }
}

template<class F> static void AsMapOwner(F f) { AsReader(g_mapOf ? g_mapOf : 1, f); }

// ---- several at once ---- (players: "only one player can be in the map at a time")
// There is one map object with one place, size and floor. What belongs to a reader is what lies between +0x20C and +0x2B4 (guide:
// from m_v2MapPosition to m_pLastMap), where its cameras stand, and which floor they look at. Each reader has a copy, which is
// put in place for his turn and for his view.
// The first one opens it and the last one closes it the game's way. Who comes in between only gets what opening does to him
// himself (OnWindowOpen: controls off, what he looks through put away, the floor he is on, centred on him), and the other way
// round when he leaves.
static u8* MapCam(u32 at) { return GeomOf(*(u32*)(g_map + at)); }

static u32 g_floorNow;
static int g_legendNow;

static float MapSize() {
    u8* d = *(u8**)(g_map + 0x1D0);
    return d ? *(float*)(d + 0x4BA8) : 1;
}

static void MapSave(int i) {
    auto& m = g_maps[i];
    memcpy(m.keep, g_map + 0x20C, sizeof m.keep);
    if (u8* c = MapCam(0xC4)) GetXf(c, m.cam);
    m.size = MapSize();
    m.legend = g_legendNow = g_map[0x299];
    g_floorNow = *(u32*)(g_map + 0x2AC);
}

static void MapLoad(int i) {
    // these three belong to the window, not to a reader
    auto& m = g_maps[i];
    u8 scope = g_map[0x29A], cut = g_map[0x29F];
    u32 wait = *(u32*)(g_map + 0x2A8);
    memcpy(g_map + 0x20C, m.keep, sizeof m.keep);
    g_map[0x29A] = scope;
    g_map[0x29F] = cut;
    *(u32*)(g_map + 0x2A8) = wait;
    for (u32 k : { 0xC4u, 0xCCu, 0xD4u })
        if (k != 0xD4 || *(u32*)(g_map + 0x1AC))
            if (u8* c = MapCam(k)) {
                SetXf(c, m.cam);
                if (u8* e = EntryOf(c)) memcpy(e + 0x48, m.cam, sizeof m.cam);
            }
    u32* floor = *(u32**)(g_map + 0x2AC);
    if (floor && (u32)floor != g_floorNow) {
        g_floorNow = (u32)floor;
        if (u8* c = floor[1] ? MapCam(0xC4) : 0) (*(void(__fastcall***)(void*, void*, u32))c)[0x244 / 4](c, 0, floor[1]);
        if (u8* t = MapCam(0xF0))
            (*(void(__fastcall***)(void*, void*, const char*, u32))t)[0x244 / 4](t, 0, (const char*)0x751515, floor[2]);
    }
    if (m.legend != g_legendNow) {
        g_legendNow = m.legend;
        if (u8* b = MapCam(0xF4)) {
            void* words = *(void**)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0x98);
            const char* t = (**(const char*(__fastcall***)(void*, void*, const char*, const char*))words)(
                words, 0, (const char*)0x79FDC0, (const char*)(m.legend ? 0x79FDDC : 0x79FDD0));
            ((void(__cdecl*)(void*, const char*))0x6672D0)(b, t);
        }
    }
}

// through what: 3 scope, 4 keyhole, 5 out of a closet, 9 binoculars
static int Looking(u8* p) {
    u8* c = *(u8**)(p + 0xB50);
    return c ? *(int*)(c + 0xD0) : 0;
}

static void MenuSays(u32 open) {
    u8* gui = *(u8**)(GameData() + 0xA50);
    ((void(__fastcall*)(void*, void*, u32, u32))0x670830)(gui, 0, open, 3);
}

static void MapPeople(u8* map);
extern int g_live;
extern bool g_liveView;
static void LiveEnd(), LiveFrame(), FilmKeepsView();
static bool LiveAsked(), LiveShut();
// our own map (ownmap.h)
static bool MapNew(), OwnMapCloses(int i);
static void OwnMapOpen(int i), MapGround(bool on), MapWant(int i, int), MapTake(int i, int);

// "Map updated": for some seconds the map opens at what has changed (guide: CIngameMap::OnWindowOpen, m_rHintObject)
static u8* MapHint() {
    const u32 ref = *(u32*)(g_map + 0x2BC);
    return ref && *(int*)(*(u8**)0x81F820 + 0x48) < *(int*)(g_map + 0x2C0) ? GeomOf(ref) : 0;
}

static bool MapJoin(int i) {  // somebody reads it already
    // the second camera of a scope is switched off and on by the window itself
    u8* p = P[i].geom;
    if (!g_map || g_maps[i].open || !p) return false;
    for (int k = 1; k <= g_n; k++)
        if ((k == i || g_maps[k].open) && Looking(P[k].geom) == 3) {
            Log("map: player %d has to wait, player %d looks through a scope", i, k);
            return false;
        }
    // the list of floors is one for all: put away
    if (!g_mapMany) {
        MapSave(g_mapOf);
        g_mapMany = true;
    }
    int host = g_mapOf;
    if (g_map[0x298]) {
        AsReader(host, [&] {
            MapLoad(host);
            ((void(__fastcall*)(void*, void*))0x6630F0)(g_map, 0);
            MapSave(host);
        });
    }
    u8* hint = MapHint();
    *(u32*)(g_map + 0x2BC) = 0;
    g_mapOf = i;
    g_maps[i].open = true;
    g_maps[i].hint = hint != 0;
    OwnMapOpen(i);
    AsReader(i, [&] {
        ((void(__fastcall*)(void*, void*))0x62DE60)(p + 0x7CC, 0);
        (*(void(__fastcall***)(void*, void*, u32))p)[0x650 / 4](p, 0, 1);
        int look = Looking(p);
        if (look == 4 || look == 5 || look == 9) ((void(__fastcall*)(void*, void*))0x5DE680)(*(u8**)(p + 0xB50), 0);
        MenuSays(1);
        *(u32*)(g_map + 0x2A4) = 0;
        *(u32*)(g_map + 0x294) = 0;
        for (u32 k : { 0x298u, 0x29Bu, 0x29Cu, 0x29Du, 0x29Eu, 0x2A0u, 0x2A1u }) g_map[k] = 0;
        u32* floor = ((u32 * (__fastcall*)(void*, void*, void*))0x6651A0)(g_map, 0, hint ? hint : p);
        bool legend = false;
        if (!floor) floor = (*(u32 * (__fastcall***)(void*, void*, u32))(g_map + 0x1B0))[0x38 / 4](g_map + 0x1B0, 0, 0);
        if (!floor) floor = *(u32**)(g_map + 0x1A8), legend = true;
        if (floor) ((void(__fastcall*)(void*, void*, void*, u32))0x6673E0)(g_map, 0, floor, legend);
        float at[3];
        WorldPos(hint ? hint : p, at);
        ((void(__fastcall*)(void*, void*, float, float, float, u32))0x664C40)(g_map, 0, at[0], at[2], 10000, 1);
        *(float*)(g_map + 0x27C) = 0.9999f;
        ((void(__fastcall*)(void*, void*))0x667050)(g_map, 0);
    });
    MapSave(i);
    Log("player %d opens the map too, %d read it now", i, Maps());
    return true;
}

static void MapLeave(int i) {  // others read on
    // ends the noise of moving
    auto& m = g_maps[i];
    if (!m.open || !P[i].geom) return;
    AsReader(i, [&] {
        MapLoad(i);
        u8* p = P[i].geom;
        if (*(u32*)(g_map + 0x2A4)) {
            g_map[0x2A0] = g_map[0x2A1] = 0;
            ((void(__fastcall*)(void*, void*, float, float, float, u32))0x664C40)(
                g_map, 0, *(float*)(g_map + 0x20C), *(float*)(g_map + 0x210), *(float*)(g_map + 0x278), 1);
        }
        (*(void(__fastcall***)(void*, void*))p)[0x314 / 4](p, 0);
        u8* c = *(u8**)(p + 0xB50);
        int look = Looking(p), what = look == 5 ? 4 : look == 9 ? 2 : look == 4 ? 3 : 0;
        if (what) {
            ((void(__fastcall*)(void*, void*, u32))0x5DE640)(c, 0, what);
            p[0x779] = 1;
        }
        MenuSays(0);
    });
    m.open = false;
    if (g_mapOf == i || !g_maps[g_mapOf].open)
        for (int k = 1; k <= g_n; k++)
            if (g_maps[k].open) g_mapOf = k;
    Log("player %d closes the map, %d still read it", i, Maps());
}

static bool __fastcall hMapOpen(void* t, void* e, u32 prev, u32 push) {
    if (push & 255) {
        g_mapOf = g_player;
        g_map = (u8*)t;
        memset(g_maps, 0, sizeof g_maps);
        g_mapMany = false;
        g_maps[g_mapOf].open = true;
        OwnMapOpen(0);
        Log("player %d opens the map", g_mapOf);
        MapPeople(g_map);
    }
    bool r = false;
    const bool nobody = (push & 255) && LiveAsked();
    u32 hint[2] = {};
    if ((push & 255) && MapHint()) {
        memcpy(hint, g_map + 0x2BC, 8);
        g_maps[g_mapOf].hint = !nobody;
    }
    g_mapMute = nobody;
    AsMapOwner([&] { r = oMapOpen(t, e, prev, push); });
    g_mapMute = false;
    if (nobody && hint[0]) memcpy(g_map + 0x2BC, hint, 8);  // kept for whoever opens it next
    return r;
}

static bool __fastcall hMapDone(void* t, void* e, u32 prev, u32 pop) {
    if ((pop & 255) && g_mapMany) {
        for (int i = 1; i <= g_n; i++)
            if (i != g_mapOf) MapLeave(i);
        if (g_mapOf) AsMapOwner([&] { MapLoad(g_mapOf); });
    }
    bool r = false;
    g_mapMute = (pop & 255) && LiveShut();
    AsMapOwner([&] { r = oMapDone(t, e, prev, pop); });
    g_mapMute = false;
    if (pop & 255) FilmKeepsView();
    if (pop & 255) {
        Log("player %d closes the map", g_mapOf);
        g_mapOf = 0;
        memset(g_maps, 0, sizeof g_maps);
        g_mapMany = false;
    }
    return r;
}

static void MapPointer(bool on);  // mouse.h

static void __fastcall hMapFrame(void* t, void* e) {  // +0x7B: "uses a controller", the map then listens to sticks
    if (!g_mapOf || (g_n < 2 && !MapNew() && !g_live)) return oMapFrame(t, e);
    auto want = [] { g_mapTurn = MapNew() && Extra(X_MAP, MapWant, g_mapOf) ? OwnMapCloses(g_mapOf) ? 2 : 1 : 0; };
    auto frame = [&] {
        u8& pad = *(*(u8**)0x81F820 + 0x7B);
        const u8 was = pad;
        const int turn = g_mapTurn, who = g_mapOf;
        if (turn || PadOf(g_mapOf).on) pad = 1;  // ours: the window's own mouse stays out of it
        oMapFrame(t, e);
        pad = was;
        g_mapTurn = 0;
        if (turn && g_mapOf) Extra(X_MAP, MapTake, who);
        // With that mark set the game also puts the pointer to rest (0x551C00). Player 1's own map wants it moved; the game's
        // arrow is not seen, its camera is off (MapView).
        if (turn && who == 1) MapPointer(g_mapOf != 0);
    };
    // the game asks for these two only while player 1 plays
    if (HasMap(1))
        for (int i = 2; i <= g_n; i++) {
            Pad& q = PadOf(i);
            if (q.on && !HasMap(i))
                for (const char* n : { "IngameMenu", "Briefing" })
                    if (PadButton(q, n)) MenuLater(n);
        }
    if (!g_mapMany) {
        AsMapOwner([&] { want(), frame(); });
        return;
    }
    for (int i = g_n; i >= 1; i--) {
        if (!g_maps[i].open) continue;
        bool gone = false;
        g_mapOf = i;
        AsReader(i, [&] {
            MapLoad(i);
            want();
            auto down = [&](u32 at) { return ((bool(__fastcall*)(void*, void*))0x44B020)(g_map + at, 0); };
            if (Maps() > 1 && (down(0xA8) || down(0xB4)))
                gone = true, g_mapTurn = 0;
            else
                frame();
        });
        if (gone)
            MapLeave(i);
        else if (!g_mapOf)
            return;
        else
            MapSave(i);
    }
    if (g_mapOf && !g_maps[g_mapOf].open) g_mapOf = 1;
    Extra(X_LIVE, [](int, int) { LiveFrame(); });
}

// ZOSD::ShowMap: the map button, a hit and death
typedef void(__fastcall* ShowMap_t)(void*, void*, u32);
static ShowMap_t oShowMap;

static void __fastcall hShowMap(void* t, void* e, u32 show) {
    if ((show & 255) && FilmAll()) return;
    if ((g_n > 1 || g_live == 2) && g_mapOf) {
        if (show & 255) {
            MapJoin(g_player);
            return;
        }
        if (g_live == 2) {
            MapLeave(g_player);
            return;
        }
        if (Maps() > 1) {
            MapLeave(g_player);
            return;
        }
    }
    oShowMap(t, e, show);
}

static void MapClose() {
    if (!g_mapOf || !Osd()) return;
    LiveEnd();
    for (int i = 1; i <= g_n && Maps() > 1; i++) MapLeave(i);
    ((void(__fastcall*)(void*, void*, u32))0x660430)(Osd(), 0, 0);
}

static void MapView(int side) {  // side 0: after the view, everything as the game left it

    static struct {
        u8* cam;
        u32 on;
    } c[8];

    static int n;
    static u8 osd;
    u8* o = Osd();
    for (int i = 0; i < n; i++) *(u32*)(c[i].cam + 0x2C) = (*(u32*)(c[i].cam + 0x2C) & ~0x20u) | c[i].on;
    if (n && o) o[0x12] = osd;
    n = 0;
    MapGround(false);
    if (!side || !g_mapOf || !g_map || !o) return;
    osd = o[0x12];
    // Below, the player's camera is switched on for whoever reads no map. In a scene for everybody it would lie over the scene.
    if (FilmAll()) {
        u32& f = *(u32*)(CamGeom() + 0x2C);
        c[n++] = { CamGeom(), f & 0x20 };
        f &= ~0x20u;
        o[0x12] = 1;
        return;
    }
    bool mine = g_liveView || HasMap(side);
    const int reader = g_liveView ? 0 : side;
    if (g_n > 1 || g_mapMany) o[0x12] = !mine;
    auto put = [&](u8* cam, bool on) {
        if (!cam || n > 7) return;
        u32& f = *(u32*)(cam + 0x2C);
        c[n++] = { cam, f & 0x20 };
        f = on ? f | 0x20 : f & ~0x20u;
    };
    u8* const solo = SoloCam();
    if (solo ? g_mapMany : g_cam != 0) put(solo ? *(u8**)(solo + 0x24) : CamGeom(), !mine);
    if (mine && g_mapMany) {
        MapLoad(reader);
        if (*(u32*)(g_map + 0x1AC)) put(MapCam(0xD4), !g_maps[reader].legend);
        ((void(__fastcall*)(void*, void*, float))0x666C90)(g_map, 0, g_maps[reader].size);
    }
    // title, compass and what the buttons do: nobody holds this map
    const bool ours = mine && MapNew();
    if (ours) put(MapCam(0xC8), false), put(MapCam(0xCC), false), MapGround(true);
    if (g_liveView || ours) {
        u8* sys = ((u8 * (__fastcall*)(void*, void*))(*(u32**)g_map)[0x90 / 4])(g_map, 0);
        if (sys) put(*(u8**)(sys + 0x58), false);
    }
    if (mine) return;
    for (u32 k : { 0xC0u, 0xC4u, 0xC8u, 0xCCu }) put(MapCam(k), false);
    if (*(u32*)(g_map + 0x1AC)) put(MapCam(0xD4), false);
    u8* sys = ((u8 * (__fastcall*)(void*, void*))(*(u32**)g_map)[0x90 / 4])(g_map, 0);
    if (sys) put(*(u8**)(sys + 0x58), false);
}
