// Three players: the fourth part of the screen shows the map all the time (owner, 24 December: "could be good"; option "Empty
// view with 3 players"). It is the game's own map window with a reader that is nobody: number 0 of g_maps (maps.h). Opened
// through player 1, who gets his controls back at once;
// after that everybody can still open his own. Put away for menus, scenes and at the end of a level, back a moment later. It
// shows the floor most players are on, all of them in the picture.
int g_live;
bool g_liveView;  // 0 no, 1 asked for, 2 there; its picture is being drawn

static bool LiveWanted() { return g_n == 3 && g_want == 3 && OptNum(O_LIVEMAP) == 1; }

// before the window closes for good: closing gives player 1 his controls back, so they are taken first (they are counted)
static void LiveEnd() {
    if (!g_live) return;
    bool there = g_live == 2;
    g_live = 0;
    g_maps[0].open = false;
    if (!there || !g_map) return;
    g_mapOf = 1;
    if (!g_maps[1].open)
        AsReader(1, [&] {
            u8* p = P[1].geom;
            (*(void(__fastcall***)(void*, void*, u32))p)[0x650 / 4](p, 0, 1);
        });
    Log("live map: put away");
}

static void LiveTick(bool busy) {  // once a frame
    // somebody else's scene does not put it away (it is opened through player 1)
    static DWORD calm;
    static LONG tried;
    DWORD now = GetTickCount();
    if (!LiveWanted()) {
        if (g_live == 2) MapClose();
        return;
    }
    bool film = FilmOf() ? FilmOf() == 1 : FilmCount() != 0;
    if (g_live == 2 && !film && !busy && !Paused() && g_two) {
        if (!g_mapOf) {
            g_live = 0;
            calm = now;
        }
        return;
    }
    bool quiet = !busy && !Paused() && !FilmCount() && !FilmOf() && g_two;
    if (!quiet) {
        calm = now;
        if (g_live == 2 && film) MapClose();
        return;
    }
    if (g_live == 1) {
        if (g_mapOf == 1 && g_map && !g_mapMany) {
            MapSave(1);
            g_mapMany = true;
            memcpy(&g_maps[0], &g_maps[1], sizeof g_maps[0]);
            g_maps[0].legend = 0;
            g_live = 2;
            MapLeave(1);
            g_mapOf = 1;
            Log("live map: open");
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
    if (g_mapOf || now - calm < 1500 || tried == g_changes || Looking(P[1].geom) > 2 || Gone(1) || State(P[1].geom) > 7 || !Osd())
        return;
    g_live = 1;
    calm = now;
    g_mapOf = 0;
    int was = SwitchTo(1);
    oShowMap(Osd(), 0, 1);
    SwitchTo(was);
}

static void LiveFrame() {  // the reader's turn: everybody in the picture
    if (g_live != 2) return;
    g_mapQuiet = true;
    int was = g_mapOf;
    AsReader(1, [&] {
        MapLoad(0);
        g_map[0x2A0] = g_map[0x2A1] = 0;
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
    });
    g_mapQuiet = false;
    if (g_mapOf) g_mapOf = was;
}
