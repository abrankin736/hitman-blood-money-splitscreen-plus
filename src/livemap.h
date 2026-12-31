// Three players: the fourth part of the screen shows the map all the time (owner, 24 December: "could be good"; option "Empty
// view with 3 players"). It is the game's own map window with a reader that is nobody: number 0 of g_maps (maps.h). Everybody can
// still open his own. Put away for menus, scenes and at the end of a level, back a moment later. It shows the floor most players
// are on, all of them in the picture.
// The window opens in player 1's turn, and the game does to him what it does to whoever opens the map (guide:
// CIngameMap::OnWindowOpen, OnWindowClose): the trigger let go, controls and small menus off, the subtitle wiped, half a second
// without menus afterwards. He got his controls back at once, but whatever he was doing was over, each time the map came or went
// (report 78). So all of that is left out while it opens or closes for nobody (g_mapMute). livemute=0: as before.
int g_live;
bool g_liveView;  // 0 no, 1 asked for, 2 there; its picture is being drawn

static bool g_liveShut;  // it is put away, and player 1 does not read a map himself

static bool LiveMute() { return true; }

static bool LiveAsked() { return g_live == 1 && LiveMute(); }

static bool LiveShut() {
    bool is = g_liveShut;
    g_liveShut = false;
    return is;
}

static bool LiveAlways() { return g_n == 3 && g_want == 3 && OptNum(O_LIVEMAP) == 1 && !Special(SR_BLACKOUT); }

static bool LiveShown() { return g_live == 2 && LiveAlways(); }  // in the fourth view; else it is only open for cornermap.h

static bool CornerWaits(), CornerFrame(), MapPlayers(float* lo, float* hi, u32 plan, bool marks);
static float MapSizeFor(const float* lo, const float* hi, float least);
static void CornerWatch(int, int), OwnMapStays();

static bool LiveWanted() { return LiveAlways() || CornerWaits(); }

// before the window closes for good
static void LiveEnd() {
    if (!g_live) return;
    bool there = g_live == 2;
    g_live = 0;
    g_maps[0].open = false;
    if (!there || !g_map) return;
    g_mapOf = 1;
    g_liveShut = !g_maps[1].open && LiveMute();
    // closing gives player 1 his controls back, so they are taken first (they are counted)
    if (!g_maps[1].open && !LiveMute())
        AsReader(1, [&] {
            u8* p = P[1].geom;
            (*(void(__fastcall***)(void*, void*, u32))p)[0x650 / 4](p, 0, 1);
        });
    Log("live map: put away");
}

static bool LiveTake() {  // the open window becomes the map of nobody
    if (g_mapOf != 1 || !g_map || g_mapMany) return false;
    MapSave(1);
    g_mapMany = true;
    memcpy(&g_maps[0], &g_maps[1], sizeof g_maps[0]);
    g_maps[0].legend = 0;
    g_live = 2;
    if (LiveMute())
        g_maps[1].open = false;  // nothing was taken from him
    else
        MapLeave(1);
    g_mapOf = 1;
    Log("live map: open");
    return true;
}

static bool LiveHandOver() {  // somebody has opened his own meanwhile: the window stays, for him
    for (int i = 1; i <= g_n; i++) {
        if (!g_maps[i].open) continue;
        g_live = 0;
        g_maps[0].open = false;
        if (!g_mapOf || !g_maps[g_mapOf].open) g_mapOf = i;
        Log("live map: put away, player %d still reads", i);
        return true;
    }
    return false;
}

static void LiveTick(bool busy) {  // once a frame
    // somebody else's scene does not put it away (it is opened through player 1)
    static DWORD calm, wait = 1500;
    static LONG tried, had = -1;  // had: the level in which it was open already
    DWORD now = GetTickCount();
    Extra(X_CORNER, CornerWatch);
    if (!LiveWanted()) {
        if (g_live == 2 && !LiveHandOver()) MapClose();
        return;
    }
    // A scene for everybody has switched the map's cameras off itself and switches them on again. Putting the map away during it
    // brought back player 1's camera, in front of the scene (report 82).
    if (FilmAll()) {
        calm = now;
        wait = 1500;
        return;
    }
    bool film = FilmOf() == 1;
    if (g_live == 2 && !film && !busy && !Paused() && (g_two || g_n < 2)) {
        if (!g_mapOf) {
            g_live = 0;
            calm = now;
        }
        had = g_changes;
        return;
    }
    bool quiet = !busy && !Paused() && !FilmCount() && !FilmOf() && (g_two || g_n < 2);
    if (!quiet) {
        calm = now;
        // A menu puts it away (one can save there), and it is back as soon as the menu is closed (report 80)
        wait = !LiveMute() || had != g_changes ? 1500 : busy || Paused() ? 0 : 300;
        if (g_live == 2 && film) MapClose();
        return;
    }
    if (g_live == 1) {
        if (LiveTake()) {
        } else if (now - calm > 6000) {
            Log("live map: the window does not open");
            g_live = 0;
            tried = g_changes;
        }
        return;
    }
    if (g_live == 2) {
        if (!g_mapOf) {
            g_live = 0;
            calm = now;
        }
        return;
    }
    // It was put away because somebody wants a menu, which opens a moment later. Back at once it stood in the way of every menu.
    if (g_frame - g_laterAt < 40) return;
    if (g_mapOf || now - calm < wait || tried == g_changes || !Osd()) return;
    if (!LiveMute() && (CamMode(1) > 2 || Gone(1) || State(P[1].geom) > 7)) return;
    // the window itself switches off the second camera of a scope, whoever looks through it
    for (int i = 1; i <= g_n; i++)
        if (CamMode(i) == 3) return;
    g_live = 1;
    calm = now;
    g_mapOf = 0;
    int was = SwitchTo(1);
    oShowMap(Osd(), 0, 1);
    SwitchTo(was);
    if (LiveMute()) LiveTake();
}

// what opening and closing the map do to the 47 who holds it
typedef void(__fastcall* MapSays_t)(void*, void*, u32, u32);

static void __fastcall hMapSays(void* gui, void* e, u32 open, u32 menu) {
    if (!g_mapMute) ((MapSays_t)0x670830)(gui, 0, open, menu);
}

static void __fastcall hMapTrigger(void* fire, void* e) {
    if (!g_mapMute) ((void(__fastcall*)(void*, void*))0x62DE60)(fire, 0);
}

static void __fastcall hMapSound(void* t, void* e, u32 which) {
    if (!g_mapMute) ((void(__fastcall*)(void*, void*, u32))0x4C3130)(t, 0, which);
}

// The PC's window starts the sound of zooming with every step of the size (0x664E10). A click of the mouse is one step, a stick
// held is one in every picture: a rattle (report 281). So only when nothing was zoomed for a quarter of a second, as the consoles
// do it (guide: CIngameMap::UpdateMapPosition, m_bZoom_Pressed). Another floor plays the same sound and cuts off the one before
// (0x6673E0): not when the map is open for nobody (report 253). mapsound=0: as before
static bool MapSoundOwn() {
    static const bool on = Ini("mapsound", 1) != 0;
    return on;
}

static void __fastcall hMapZoomSound(void* t, void* e, u32 which) {
    static DWORD last;
    static int said, left;
    const DWORD now = GetTickCount();
    const bool again = now - last < 250, no = MapSoundOwn() && (g_mapQuiet || g_mapMute || again);
    last = now;
    if (no) {
        left++;
        return;
    }
    if (said++ < 60) Log("map: sound of zooming or of another floor, %d left out before it", left);
    left = 0;
    ((void(__fastcall*)(void*, void*, u32))0x4C3130)(t, 0, which);
}

static void __fastcall hMapStopSound(void* t, void* e) {
    if (!MapSoundOwn() || !(g_mapQuiet || g_mapMute)) ((void(__fastcall*)(void*, void*))0x4C2F50)(t, 0);
}

// binoculars, keyhole, closet, scope: put away and taken out again
static void __fastcall hMapEyes(void* cam, void* e) {
    if (!g_mapMute) ((void(__fastcall*)(void*, void*))0x5DE680)(cam, 0);
}

static void __fastcall hMapEyesBack(void* cam, void* e, u32 what) {
    if (!g_mapMute) ((void(__fastcall*)(void*, void*, u32))0x5DE640)(cam, 0, what);
}

typedef void(__fastcall* Lock_t)(void*, void*, u32);
static Lock_t oLock;

static void __fastcall hLock(void* t, void* e, u32 but) {
    if (!g_mapMute) oLock(t, 0, but);
}

static void LiveHook() {
    if (!PatchCall(0x664E10, 0x4C3130, (void*)hMapZoomSound) || !PatchCall(0x667406, 0x4C3130, (void*)hMapZoomSound) ||
        !PatchCall(0x6673F3, 0x4C2F50, (void*)hMapStopSound))
        Log("map: its sounds are made in another way");
    void** lock = (void**)(VT_HITMAN + 0x650);
    if (*(u32*)lock != 0x5EEEC0 || !PatchCall(0x667D03, 0x670830, (void*)hMapSays) ||
        !PatchCall(0x66493D, 0x670830, (void*)hMapSays) || !PatchCall(0x667D5C, 0x62DE60, (void*)hMapTrigger) ||
        !PatchCall(0x664816, 0x4C3130, (void*)hMapSound) || !PatchCall(0x667DD6, 0x5DE680, (void*)hMapEyes) ||
        !PatchCall(0x66488A, 0x5DE640, (void*)hMapEyesBack) || !PatchCall(0x6648D2, 0x5DE640, (void*)hMapEyesBack) ||
        !PatchCall(0x6648FD, 0x5DE640, (void*)hMapEyesBack)) {
        Log("live map: the program looks different, it opens through player 1");
        return;
    }
    oLock = (Lock_t)PatchSlot(lock, hLock);
}

static void LiveFrame() {  // the reader's turn: everybody in the picture
    if (g_live != 2) return;
    g_mapQuiet = true;
    int was = g_mapOf;
    AsReader(1, [&] {
        MapLoad(0);
        g_map[0x2A0] = g_map[0x2A1] = 0;
        if (CornerFrame()) {  // the live map's picture stands still meanwhile
            OwnMapStays();
            oMapFrame(g_map, 0);
            MapSave(0);
            return;
        }
        u32* floors[MAXP + 1] = {};
        u32* most = 0;
        int votes = 0;
        float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f };
        for (int i = 1; i <= g_n; i++) {
            if (Gone(i)) continue;
            floors[i] = ((u32 * (__fastcall*)(void*, void*, void*))0x6651A0)(g_map, 0, P[i].geom);
            int n = 0;
            for (int k = 1; k <= i; k++) n += floors[k] && floors[k] == floors[i];
            if (n > votes) votes = n, most = floors[i];
            float w[3];
            WorldPos(P[i].geom, w);
            lo[0] = min(lo[0], w[0]);
            hi[0] = max(hi[0], w[0]);
            lo[1] = min(lo[1], w[2]);
            hi[1] = max(hi[1], w[2]);
        }
        static DWORD at;
        if (most && most != *(u32**)(g_map + 0x2AC) && GetTickCount() - at > 2000) {
            at = GetTickCount();
            ((void(__fastcall*)(void*, void*, void*, u32))0x6673E0)(g_map, 0, most, 0);
        }
        if (hi[0] >= lo[0]) {
            static float each = (float)Ini("livesize", 30) / 10;
            float size = max(7000.0f, max((hi[0] - lo[0]) * 0.6f, hi[1] - lo[1]) * each);
            // the frame takes less room, the marks count too
            if (MapNew() && MapPlayers(lo, hi, 0, true)) size = MapSizeFor(lo, hi, 5500);
            // A new size is a zoom for the game: it plays the sound and brings out the zoom frame, a large see-through sheet,
            // that is only put away when the zoom ends (guide: UpdateMapPosition, PositionUpdate). Here the next step came
            // first, so it stayed and the map flickered between blue and olive (report 74). So the size is set beforehand,
            // within the game's limits (+0x238, +0x244): then it only moves. livezoom=1: the old fault back.
            static int zoom = Ini("livezoom", 0);
            if (!zoom) *(float*)(g_map + 0x278) = min(max(size, *(float*)(g_map + 0x238)), *(float*)(g_map + 0x244));
            ((void(__fastcall*)(void*, void*, float, float, float, u32))0x664C40)(g_map, 0, (lo[0] + hi[0]) / 2,
                                                                                  (lo[1] + hi[1]) / 2, size, 1);
            static int said;
            if (said++ % 600 == 0 && said < 4000)
                Log("live map: %.0f %.0f, asked for %.0f, is %.0f, floor %p", (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, size,
                    *(float*)(g_map + 0x278), most);
        }
        oMapFrame(g_map, 0);
        MapSave(0);
        if (MapNew()) Extra(X_MAP, MapTake, 0);
    });
    g_mapQuiet = false;
    if (g_mapOf) g_mapOf = was;
}
