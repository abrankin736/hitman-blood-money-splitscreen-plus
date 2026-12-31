// Our own map (wish of the owner, 27 December; drafts of 28 December). The game goes on drawing its floor plans, with their
// heights and tones, by its own cameras, and its grid behind them (redrawn sharp, art/mapsigns.py), which now fills the view.
// Everything else is ours: frame, signs (art/mapsigns.py), names, list of floors, legend, the buttons below. So nothing is lost
// at the sides and no letter is blurred. Part of "New display and menus"; ownmap=0, or a fault in here: the game's own look is
// back.
//  Guide: CIngameMap, CMapIconDraw (ingamemap.cpp). Signs: colour, size and movement from s_aIconDefs; the colour is added to the
//      ground as light. Size: (height of the camera ^ 0.65) / 96 * 40, a quarter less with "small", half more with "big".
//  The game's window still does the moving, its sounds and its limits. What is asked of the sticks (0x44B0D0) is answered with
//      MapWant's three numbers, the legend and the list of maps with "no": both are ours.
//  Cameras (MapView, maps.h): background +0xC0, plan +0xC4 and what lies below it +0xD4 stay; frame and lines +0xC8, signs +0xCC,
//      title and captions (window system +0x58) are off.
static const int MAP_SIGNS = 419, MAP_FRAME = 420;

enum { M_SCALE = 1, M_JUMP = 2, M_BIG = 16, M_SMALL = 32 };

struct MapSign {
    u8 col, row;  // its cell on our sheet, 8 x 3; from the third row on two cells wide
    u8 w, h;  // on the game's
    u32 c;
    u8 how;
    bool turns;
};

static const MapSign MAPSIGN[] = {
    { 6, 0, 31, 31, 0xFFFFFF, 0, false },  // the way into the sewer
    { 4, 0, 31, 31, 0xFFFFFF, 0, false },  // ladder
    { 2, 0, 47, 47, 0x905000, M_SCALE, false },  // point of interest
    { 3, 0, 31, 31, 0x21537E, 0, false },  // power switch
    { 5, 0, 31, 31, 0x535353, M_JUMP, false },  // lift
    { 7, 0, 47, 47, 0xFFFFFF, 0, true },  // vehicle
    { 0, 1, 32, 31, 0xFFFFFF, M_BIG, false },  // stairs down and up: the game never shows them
    { 0, 1, 32, 31, 0xFFFFFF, M_BIG, false },
    { 0, 2, 63, 31, 0x5060FF, 0, false },  // exit
    { 2, 2, 63, 31, 0xF2EDAB, M_SMALL, false },  // equipment
    { 0, 0, 63, 63, 0x215321, 0, true },  // 47
    { 0, 0, 63, 63, 0x5B3D01, M_SMALL, true },  // enemy
    { 0, 0, 63, 63, 0x1A2018, M_SMALL, true },  // civilian
    { 0, 0, 63, 63, 0x5E1003, M_SCALE | M_SMALL, true },  // target
    { 3, 1, 31, 31, 0xFF0000, 0, false },
    { 2, 1, 31, 31, 0x5B3D01, M_SMALL, true },  // animal
    { 1, 0, 63, 63, 0x5B3D01, M_SMALL, false },  // the dead
    { 1, 0, 63, 63, 0x1A2018, M_SMALL, false },
    { 1, 0, 63, 63, 0x5E1003, M_SMALL, false },
    { 2, 1, 31, 31, 0x5B3D01, M_SMALL, false },
    { 0, 0, 63, 63, 0x1515F5, M_SMALL, true },  // police
    { 1, 0, 63, 63, 0x1515F5, M_SMALL, true },
    { 4, 2, 64, 35, 0xFFFFFF, M_BIG, false },  // helicopter
    { 0, 0, 63, 63, 0xB8B8B8, M_SMALL, true },  // VIP
    { 3, 1, 31, 31, 0xB8B8B8, M_SMALL, true },
    { 0, 1, 32, 31, 0x606060, M_SMALL, false },  // stairs
    { 2, 2, 63, 31, 0xF2EDAB, M_SMALL, false },  // ICA supplies
    { 1, 1, 31, 31, 0xCCC10F, M_SMALL, false },  // guards' quarters
    { 0, 0, 63, 63, 0x3A200E, M_SCALE | M_SMALL, true },  // optional target
    { 1, 0, 63, 63, 0x3A200E, M_SMALL, false },
};
static const int MAPSIGN_N = sizeof MAPSIGN / sizeof *MAPSIGN;
static const MapSign SIGN_MARK = { 4, 1, 63, 63, 0xFFFFFF, 0, false }, SIGN_DISC = { 3, 1, 31, 31, 0xFFFFFF, 0, false };

// what belongs to one reader; 0: the live map
static struct {
    DWORD since, last, list, moved;  // open since, the turn before, the floors were asked for, the mouse moved
    bool legend, close, first, left, drag;
    u32 keys;
    float at[2], xf[12];  // where the mouse was, the plan's camera
    float box[2], beside;  // right and lower edge of the list of floors, left edge of the legend
    struct MapFloor* floor;
    LONG taken;
    int n, words, hots;

    struct {
        u32 kind, ref;
    } sign[256];

    MapText word[24];

    struct {
        float x0, y0, x1, y1;
        int what;
    } hot[32];  // what can be clicked
} g_ourMap[MAXP + 1];

static LONG g_ownMapBad = -1;  // it failed in this level

static bool MapNew() {
    static int on = Ini("ownmap", 1);
    return on && g_ownMapBad != g_changes && HudNew();
}

static u8* MapObject() {  // also while it is closed
    u8* g = GameData();
    u8* m = g ? *(u8**)(g + 0xA54) : 0;
    return m && Readable(m, 0x2C4) && WordAt(m) == 0x79F8E4 ? m : 0;
}

static float MapAngle() {  // how much the plan's camera sees from left to right
    u8* c = MapCam(0xC4);
    const float a = c ? *(float*)(c + 0x40) : 0;
    return a > .05f && a < 1 ? a : 11.25f * 3.14159265f / 180;
}

// ---- the ground --- The game's is a sheet of 650 x 480 behind the window, 340 away, and its camera sees more than that to the
// sides as soon as the picture is wider than 4:3. Now it sees just so much of it as fills the view.
static void MapGround(bool on) {
    static u8* of;
    static float was;
    if (of) {
        *(float*)(of + 0x40) = was;
        *(u32*)(of + 0x2C) |= 2;
        of = 0;
    }
    u8* c = on ? MapCam(0xC0) : 0;
    if (!c) return;
    const int* s = (int*)(Sys() + 0x84);
    const float half = min(.889f, .68f * s[0] / max(1, s[1]));
    of = c, was = *(float*)(c + 0x40);
    *(float*)(c + 0x40) = 2 * atanf(half);
    *(u32*)(c + 0x2C) |= 2;
}

// ---- floors ---- (guide: SMapGroup: the world's room, the plan, its name, its number; several rooms may share a plan)
struct MapFloor {
    u32 room, plan;
    const char* name;
    int no;
};

static int MapFloors(u8* map, MapFloor** to, int most) {  // in the order of the game's own list
    u8* tab = map + 0x1B0;
    void** f = *(void***)tab;
    u32 run[8] = {};
    MapFloor *all[64], *legend = *(MapFloor**)(map + 0x1A8);
    int n = 0, k = 0;
    ((void(__fastcall*)(void*, void*, u32*))f[0x50 / 4])(tab, 0, run);
    for (MapFloor* q; n < 64 && (q = ((MapFloor * (__fastcall*)(void*, void*, u32*)) f[0x68 / 4])(tab, 0, run)) != 0;)
        if (q != legend && q->plan) all[n++] = q;
    while (n-- > 0 && k < most) {
        bool had = false;
        for (int j = 0; j < k; j++) had |= to[j]->plan == all[n]->plan;
        if (!had) to[k++] = all[n];
    }
    return k;
}

static void MapFloorName(const MapFloor* f, char* t, int size) {
    if (!f || !f->name || !Readable((void*)f->name, 2) || !LocText(f->name, t, size)) *t = 0;
}

static struct {
    u32 plan;
    float y;
} g_floorY[24];  // how high somebody last stood on it

static MapFloor* g_floorOf[MAXP + 1];

static float FloorY(u32 plan, float other) {
    for (auto& f : g_floorY)
        if (f.plan == plan && plan) return f.y;
    return other;
}

static void FloorsSeen(u8* map) {  // which floor everybody is on
    static LONG at = -99, level = -1;
    static u8* of;
    if (level != g_changes || of != map)
        level = g_changes, of = map, at = -99, memset(g_floorY, 0, sizeof g_floorY), memset(g_floorOf, 0, sizeof g_floorOf);
    if (g_frame - at < 10 && g_frame >= at) return;
    at = g_frame;
    for (int i = 1; i <= g_n; i++) {
        MapFloor* now = P[i].geom ? ((MapFloor * (__fastcall*)(void*, void*, void*))0x6651A0)(map, 0, P[i].geom) : 0;
        if (now || !P[i].geom) g_floorOf[i] = now;  // on none for a moment, as in a doorway: he stays on the last one
        if (!now || !Fit(i)) continue;
        float p[3];
        WorldPos(P[i].geom, p);
        for (auto& f : g_floorY)
            if (!f.plan || f.plan == g_floorOf[i]->plan) {
                f.plan = g_floorOf[i]->plan, f.y = p[1];
                break;
            }
    }
}

// ---- marks ---- One for each player, seen by all: on every map, and in the views with the distance (owner, 27 December). Set
// again at the same place it is gone.
static struct {
    LONG level;
    u32 plan;
    float at[3];
} g_mark[MAXP + 1];

static bool Marked(int i) { return g_mark[i].plan && g_mark[i].level == g_changes; }

// ---- where things lie on the screen ----
static struct {
    RECT r;
    float cx, cy, f, u;  // the middle, dots of the screen for something one unit wide one unit away, one dot of ours
} g_look[MAXP + 1];

static void MapLook(int v, const RECT& r, int W) {
    auto& l = g_look[v];
    const float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top);
    l.r = r, l.cx = r.left + w / 2, l.cy = r.top + h / 2;
    l.f = W / 2.0f / tanf(MapAngle() / 2) * (g_two && g_views > 2 ? .5f : 1);
    l.u = min(h / 480, w / 640);
}

static bool MapAt(int v, const float* p, float& x, float& y, float* per = 0) {
    const float* c = g_ourMap[v].xf + 9;
    const float far_ = c[1] - p[1];
    if (far_ < 100) return false;
    x = g_look[v].cx + (p[0] - c[0]) / far_ * g_look[v].f, y = g_look[v].cy - (p[2] - c[2]) / far_ * g_look[v].f;
    if (per) *per = g_look[v].f / far_;
    return true;
}

// ---- moving ----
// to the right, up, closer: what the game's window is told (hAxis), its own unit is a sixtieth of the size
static float g_mapAxis[3];

static float MapAxis(const char* n) {
    return !strcmp(n, "MapCameraRight") ? g_mapAxis[0]
           : !strcmp(n, "MapCameraUp")  ? g_mapAxis[1]
           : !strcmp(n, "MapMoveUp")    ? g_mapAxis[2]
                                        : 0;
}

static float MapSizeFor(const float* lo, const float* hi, float least) {  // so that all this lies well inside the view
    const int* s = (int*)(Sys() + 0x84);
    const float see = 16 * tanf(MapAngle() / 2), x = g_two && g_views == 2 && !Stacked() ? .5f : 1, y = Stacked() ? .5f : 1;
    return max(least, max((hi[0] - lo[0]) / (see * x * .72f), (hi[1] - lo[1]) / (see * y * .66f * s[1] / s[0])));
}

static float MapLimit(float size) { return min(max(size, *(float*)(g_map + 0x238)), *(float*)(g_map + 0x244)); }

static void MapGo(float x, float z, float size) {
    ((void(__fastcall*)(void*, void*, float, float, float, u32))0x664C40)(g_map, 0, x, z, MapLimit(size), 1);
    *(u32*)(g_map + 0x27C) = 0x3F7FFF58;  // at once, as the game does it with a controller
}

static bool MapPlayers(float* lo, float* hi, u32 plan, bool marks) {  // plan 0: whichever floor they are on
    lo[0] = lo[1] = 1e9f, hi[0] = hi[1] = -1e9f;
    auto take = [&](const float* p) {
        lo[0] = min(lo[0], p[0]), hi[0] = max(hi[0], p[0]);
        lo[1] = min(lo[1], p[2]), hi[1] = max(hi[1], p[2]);
    };
    for (int i = 1; i <= g_n; i++) {
        if (marks && Marked(i) && (!plan || g_mark[i].plan == plan)) take(g_mark[i].at);
        if (Gone(i) || (plan && (!g_floorOf[i] || g_floorOf[i]->plan != plan))) continue;
        float p[3];
        WorldPos(P[i].geom, p);
        take(p);
    }
    return hi[0] >= lo[0];
}

static void MapFit(int i, u32 plan) {  // everybody in the picture; if that is too far apart, the reader in the middle
    float lo[2], hi[2];
    if (g_n < 2 || !MapPlayers(lo, hi, plan, false)) return;
    const float size = MapSizeFor(lo, hi, g_two && g_views == 2 ? 10000.0f : 7000.0f);
    if (size <= *(float*)(g_map + 0x244)) return MapGo((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, size);
    if (plan) return;
    float p[3];
    WorldPos(P[i].geom, p);
    MapGo(p[0], p[2], 10000);
}

static void MapFloorGo(int i, int step, int to = -1) {
    MapFloor *all[24], *now = *(MapFloor**)(g_map + 0x2AC);
    const int n = MapFloors(g_map, all, 24);
    g_ourMap[i].list = GetTickCount();
    if (n < 2 || !now) return;
    int k = 0;
    while (k < n && all[k]->plan != now->plan) k++;
    if (to < 0) to = k < n ? (k + step + n) % n : 0;
    if (to >= n || to == k) return;
    ((void(__fastcall*)(void*, void*, void*, u32))0x6673E0)(g_map, 0, all[to], 0);
    MapFit(i, all[to]->plan);  // nobody there: the whole floor, as the game shows it
}

static void MapMark(int i, float x, float y) {  // a place on the screen
    const MapFloor* f = *(MapFloor**)(g_map + 0x2AC);
    const float* c = g_ourMap[i].xf + 9;
    if (!f || !g_look[i].f) return;
    float p[3];
    WorldPos(P[i].geom, p);
    auto& m = g_mark[i];
    const float h = FloorY(f->plan, p[1]), per = g_look[i].f / max(100.0f, c[1] - h);
    float at[3] = { c[0] + (x - g_look[i].cx) / per, h, c[2] - (y - g_look[i].cy) / per };
    const bool off = Marked(i) && m.plan == f->plan && hypotf(m.at[0] - at[0], m.at[2] - at[2]) * per < 14 * g_look[i].u;
    m.level = g_changes, m.plan = off ? 0 : f->plan;
    memcpy(m.at, at, 12);
    MenuSound(5);
    static int said;
    if (said++ < 40) Log("map: player %d %s his mark (%.0f %.0f %.0f)", i, off ? "takes away" : "sets", at[0], at[1], at[2]);
}

enum { MA_NONE, MA_MARK, MA_NEXT, MA_BEFORE, MA_LEGEND, MA_CLOSE, MA_FLOOR };

static void MapDo(int i, int what, float x, float y) {
    auto& m = g_ourMap[i];
    if (what == MA_MARK) MapMark(i, x, y);
    if (what == MA_NEXT || what == MA_BEFORE) MapFloorGo(i, what == MA_NEXT ? 1 : -1);
    if (what >= MA_FLOOR) MapFloorGo(i, 0, what - MA_FLOOR);
    if (what == MA_LEGEND) m.legend = !m.legend, MenuSound(5);
    if (what == MA_CLOSE) m.close = true;
}

static void MapWant(int i, int) {  // before the window's own work: what this reader wants
    auto& m = g_ourMap[i];
    const DWORD now = GetTickCount();
    FloorsSeen(g_map);
    if (!m.since) {
        m.since = m.list = m.last = now ? now : 1;
        g_wheel = 0;
        if (!g_maps[i].hint) MapFit(i, 0);  // else the game shows what has just changed on it
    }
    const float t = min(.1f, (now - m.last) / 1000.0f) * 60, size = *(float*)(g_map + 0x278);
    m.last = now;
    float x = 0, z = 0, in = 0;
    const auto& l = g_look[i];
    const Pad& q = PadOf(i);
    if (q.on) {
        x = q.lx * t, z = q.ly * t;
        in = (q.ry + ((q.now & B_RT) != 0) - ((q.now & B_LT) != 0)) * t;
        if (q.tap & XINPUT_GAMEPAD_A) MapDo(i, MA_MARK, l.cx, l.cy);
        if (q.tap & (XINPUT_GAMEPAD_X | XINPUT_GAMEPAD_DPAD_DOWN | XINPUT_GAMEPAD_DPAD_RIGHT)) MapDo(i, MA_NEXT, 0, 0);
        if (q.tap & (XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_LEFT)) MapDo(i, MA_BEFORE, 0, 0);
        if (q.tap & XINPUT_GAMEPAD_Y) MapDo(i, MA_LEGEND, 0, 0);
    }
    if (i == 1 && MouseHere()) {
        static const int KEY[] = { VK_UP, VK_DOWN, 'L', VK_SPACE, VK_RBUTTON, VK_ESCAPE };
        auto down = [](int k) { return KeysHere() && (GetAsyncKeyState(k) & 0x8000) != 0; };
        float at[2];
        MouseAt(at);
        const bool left = g_windows[0x1DD] != 0;
        if (at[0] != m.at[0] || at[1] != m.at[1]) m.moved = m.at[0] || m.at[1] ? now : m.moved;
        const float dx = at[0] - m.at[0], dy = at[1] - m.at[1];
        memcpy(m.at, at, 8);
        u32 keys = 0;
        for (int k = 0; k < 6; k++) keys |= down(KEY[k]) << k;
        keys |= g_mouseTest.keys;
        for (int k = 0; k < 2; k++)  // the wheel comes as two buttons (guide: MapPrev, MapNext)
            if (g_bot < 2 && oButton(g_map + (k ? 0x9C : 0x90), 0)) g_wheel += k ? -1 : 1;
        const u32 fresh = m.first ? keys & ~m.keys : 0;
        if (fresh & 1) MapDo(1, MA_BEFORE, 0, 0);
        if (fresh & 2) MapDo(1, MA_NEXT, 0, 0);
        if (fresh & 4) MapDo(1, MA_LEGEND, 0, 0);
        if (fresh & 8) MapDo(1, MA_MARK, l.cx, l.cy);
        if (keys & 32) g_mapEsc = now;  // the same key asks for the pause menu when it is let go
        if (fresh & 32) MapDo(1, MA_CLOSE, 0, 0);
        const bool inside = at[0] >= l.r.left && at[0] < l.r.right && at[1] >= l.r.top && at[1] < l.r.bottom;
        if (fresh & 16 && inside) MapDo(1, MA_MARK, at[0], at[1]);
        x += (down('D') - down('A')) * t, z += (down('W') - down('S')) * t;
        in +=
            ((down(VK_ADD) || down(VK_OEM_PLUS) || down(VK_PRIOR)) - (down(VK_SUBTRACT) || down(VK_OEM_MINUS) || down(VK_NEXT))) *
            t;
        // dots of the screen for one unit
        const float per = l.f / max(100.0f, m.xf[10] - FloorY(m.floor ? m.floor->plan : 0, 0));
        if (left && !m.left && m.first) {
            int what = 0;
            for (int k = 0; k < m.hots; k++)
                if (at[0] >= m.hot[k].x0 && at[0] < m.hot[k].x1 && at[1] >= m.hot[k].y0 && at[1] < m.hot[k].y1)
                    what = m.hot[k].what;
            if (what)
                MapDo(1, what, l.cx, l.cy);
            else
                m.drag = inside;
        } else if (left && m.drag && per > 0)
            x -= dx / per * 60 / size, z += dy / per * 60 / size;
        if (!left) m.drag = false;
        if (g_wheel && inside && per > 0) {  // what lies under the pointer stays there
            const float to = MapLimit(size * powf(.8f, (float)g_wheel)), k = 1 - to / size;
            x += (at[0] - l.cx) / per * k * 60 / size, z -= (at[1] - l.cy) / per * k * 60 / size, in += k * 60;
        }
        g_wheel = 0;
        m.left = left, m.keys = keys, m.first = true;
    }
    // the floor or the size may just have been changed: then the hand's way counts from the next picture on
    if (*(float*)(g_map + 0x278) != size) x = z = in = 0;
    g_mapAxis[0] = x, g_mapAxis[1] = z, g_mapAxis[2] = in;
}

static void MapTake(int i, int) {  // after it: what there is to draw for this reader (0: the live map)
    auto& m = g_ourMap[i];
    u8 *d = *(u8**)(g_map + 0x1D0), *c = MapCam(0xC4);
    if (!d || !c) return;
    if (!i) FloorsSeen(g_map);
    m.n = m.words = 0;
    for (int k = 0; k < min(256, *(int*)(d + 0x10)); k++) {
        const u32* e = (u32*)(d + 0x14 + k * 0x38);
        if (e[0] < (u32)MAPSIGN_N && !IndexOf(GeomOf(e[1]))) m.sign[m.n].kind = e[0], m.sign[m.n++].ref = e[1];
    }
    for (int k = 0; k < min(32, *(int*)(d + 0x3814)) && m.words < 24; k++) {
        const MapText* q = (MapText*)(d + 0x3818 + k * sizeof(MapText));
        if (!IndexOf(GeomOf(q->ref))) m.word[m.words++] = *q;
    }
    GetXf(c, m.xf);
    m.floor = *(MapFloor**)(g_map + 0x2AC);
    m.taken = g_frame;
}

// ---- drawing ----
static void MapShine(bool on) {  // the colour is added to what is there, as light
    OvFlush();
    g_ovDev->SetRenderState(D3DRS_DESTBLEND, on ? D3DBLEND_ONE : D3DBLEND_INVSRCALPHA);
}

static void MapCut(const RECT* r) {  // nothing reaches into the view beside it
    OvFlush();
    g_ovDev->SetRenderState(D3DRS_SCISSORTESTENABLE, r != 0);
    if (r) g_ovDev->SetScissorRect(r);
}

static void MapPut(const MapSign& s, float x, float y, float wide, D3DCOLOR c, float fx = 0, float fz = 1) {
    IDirect3DTexture9* t = g_mapSigns = Sign(MAP_SIGNS);
    if (!t) return;
    OvTex(t);
    const float len = max(1e-6f, hypotf(fx, fz)), cs = fz / len, sn = fx / len, w = wide / 2, h = wide * s.h / s.w / 2,
                u0 = (s.col * 256 + 16) / 2048.0f, u1 = ((s.col + (s.row > 1 ? 2 : 1)) * 256 - 16) / 2048.0f,
                v0 = (s.row * 256 + 16) / 768.0f, v1 = (s.row * 256 + 240) / 768.0f;
    const float q[4][4] = { { -w, -h, u0, v0 }, { w, -h, u1, v0 }, { -w, h, u0, v1 }, { w, h, u1, v1 } };
    for (int k : { 0, 1, 2, 2, 1, 3 })
        g_vert.push_back(
            { x + q[k][0] * cs - q[k][1] * sn - .5f, y + q[k][0] * sn + q[k][1] * cs - .5f, 0, 1, c, q[k][2], q[k][3] });
}

static float MapWave(float lo, float hi, float each) {  // guide: GetAnimTime
    return (sinf(fmodf(GetTickCount() / 1000.0f, each) * 6.2831855f / each) + 1) * (hi - lo) * .5f + lo;
}

static float MapUnits(float high) { return powf(high, .65f) / 96; }  // guide: PositionUpdate, m_fScale

static bool MapFacing(u8* g, float* p, float& fx, float& fz) {  // where it is and which way it looks (guide: CreateUV)
    float m[9];
    if (!g || !Readable(g, 8)) return false;
    GetXf(g, m, p);  // not RootOf: that place in the table is another function for a 47 (xray.h)
    fx = -m[0], fz = -m[2];
    return true;
}

static D3DCOLOR MapColour(int i) { return g_n > 1 ? ColourOf(i) : 0xFF68D068; }  // alone: the game's green

static const char* MapName(int i) { return g_n > 1 || *g_name[i] ? Who(i) : "47"; }

// the signs of things and people, as they lie on this floor; by: 1, or less on the small map in the corner
static void MapThings(int v, float by) {
    auto& m = g_ourMap[v];
    const float one = MapUnits(m.xf[10]);
    const RECT& r = g_look[v].r;
    MapShine(true);
    for (int kind = 0; kind < MAPSIGN_N; kind++)  // the game's order
        for (int k = 0; k < m.n; k++) {
            if ((int)m.sign[k].kind != kind) continue;
            const MapSign& s = MAPSIGN[kind];
            float p[3], fx, fz, x, y, per, z = one * 40;
            if (!MapFacing(GeomOf(m.sign[k].ref), p, fx, fz) || !MapAt(v, p, x, y, &per)) continue;
            if (s.how & M_SCALE) z *= MapWave(.75f, 1.25f, .6f);
            if (s.how & M_BIG) z *= 1.5f;
            if (s.how & M_SMALL) z *= .75f;
            if (s.how & M_JUMP) y -= MapWave(0, one * 10, .7f) * per;
            z *= per * by;
            if (x + z < r.left || x - z > r.right || y + z < r.top || y - z > r.bottom) continue;
            MapPut(s, x, y, z, 0xFF000000 | s.c, s.turns ? fx : 0, s.turns ? fz : 1);
        }
    MapShine(false);
}

static void MapWords(int v) {  // what the level itself writes on its plan (guide: DrawText)
    auto& m = g_ourMap[v];
    for (int k = 0; k < m.words; k++) {
        const MapText& q = m.word[k];
        u8* g = GeomOf(q.ref);
        float p[3], fx, fz, x, y, per;
        char t[140] = "";
        if (!MapFacing(g, p, fx, fz) || !MapAt(v, p, x, y, &per)) continue;
        if (*q.text == '%')
            strcpy_s(t, q.text + 1);
        else if (!LocText(q.text, t, sizeof t))
            continue;
        // 1.17: as wide as the original writes them (measured in Flatline)
        const float s = max(1.17f * MapUnits(m.xf[10]) * q.size * per, .62f * g_look[v].u);
        float w = 0, down = y - 4 * s;
        char *line[4] = {}, *rest = 0;
        int lines = 0;
        for (char* l = strtok_s(t, "\r\n", &rest); l && lines < 4; l = strtok_s(0, "\r\n", &rest))
            line[lines++] = l, w = max(w, OvWordWide(l, s));
        x = q.side == 0 || q.side > 2 ? x - w / 2 : q.side == 2 ? x - w : x;
        // "Salsa / Bar" in M06
        // none behind the row of buttons at the lower edge
        const float last = v ? g_look[v].r.bottom - 28 * g_look[v].u : 1e9f;
        if (down + 21 * s * (lines - 1) + 9 * s > last) continue;
        for (int j = 0; j < lines; j++, down += 21 * s) OvWord(x, down, s, line[j], 0xFF000000 | q.colour);
    }
}

// The light on the glass before the map: it belongs to the game's layer with the lines, which ours leaves out. Measured on the
// original: 30 at the corners, 80 in the middle, added to the plan and to the ground beside it alike
static void MapLight(const RECT& r) {
    const int X = 12, Y = 8;
    auto at = [&](int i, int j) {
        const float a = 2.0f * i / X - 1, b = 2.0f * j / Y - 1, v = 30 + 52 * expf(-1.7f * a * a - 1.1f * b * b);
        const int g = (int)(v + .5f), e = (int)(v * .92f + .5f);
        return Vert{ r.left + (r.right - r.left) * (float)i / X - .5f,
                     r.top + (r.bottom - r.top) * (float)j / Y - .5f,
                     0,
                     1,
                     (D3DCOLOR)(0xFF000000 | e << 16 | g << 8 | e),
                     0,
                     0 };
    };
    OvTex(0);
    MapShine(true);
    for (int j = 0; j < Y; j++)
        for (int i = 0; i < X; i++) {
            const Vert q[4] = { at(i, j), at(i + 1, j), at(i, j + 1), at(i + 1, j + 1) };
            for (int k : { 0, 1, 2, 2, 1, 3 }) g_vert.push_back(q[k]);
        }
    MapShine(false);
}

static void MapFrame(const RECT& r, float u) {
    IDirect3DTexture9* t = Sign(MAP_FRAME);
    if (!t) return;
    OvTex(t);
    const float e = floorf(32 * u + .5f), a = 127.5f / 128, x[4] = { (float)r.left, r.left + e, r.right - e, (float)r.right },
                y[4] = { (float)r.top, r.top + e, r.bottom - e, (float)r.bottom }, c[4] = { 0, a, a, 0 };
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            if (i != 1 || j != 1) OvQuad(x[i], y[j], x[i + 1], y[j + 1], c[i], c[j], c[i + 1], c[j + 1], 0xFFFFFFFF);
}

static void MapRound(float x, float y, float radius, D3DCOLOR c) { MapPut(SIGN_DISC, x, y, radius * 2 * 31 / 24, c); }

struct MapTag {  // a name beside a sign
    float x, y, s;
    char t[2][64];
    D3DCOLOR c;
    int side;
    float wide;
};

static void MapTags(MapTag* q, int n, float u) {
    for (int k = 0; k < n; k++)
        q[k].wide = max(OvWordWide(q[k].t[0], q[k].s), *q[k].t[1] ? OvWordWide(q[k].t[1], q[k].s * .7f) : 0);
    std::sort(q, q + n, [](const MapTag& a, const MapTag& b) { return a.y < b.y; });
    if (Opt(O_APART))  // names that would lie on each other move down (report 77)
        for (int k = 1; k < n; k++)
            for (int j = 0; j < k; j++) {
                auto left = [](const MapTag& a) { return a.side < 0 ? a.x - a.wide : a.x; };
                const float high = (*q[j].t[1] ? 23 : 13) * q[j].s;
                if (left(q[k]) < left(q[j]) + q[j].wide && left(q[j]) < left(q[k]) + q[k].wide && q[k].y - q[j].y < high)
                    q[k].y = q[j].y + high;
            }
    for (int k = 0; k < n; k++) {
        const MapTag& a = q[k];
        OvWord(a.side < 0 ? a.x - OvWordWide(a.t[0], a.s) : a.x, a.y, a.s, a.t[0], a.c);
        if (*a.t[1])
            OvWord(a.side < 0 ? a.x - OvWordWide(a.t[1], a.s * .7f) : a.x, a.y + 10.5f * a.s, a.s * .7f, a.t[1], 0xFFC8D0CE);
    }
}

// Players and their marks. Whoever is outside the picture stands at its edge. A map somebody has opened shows only who is on the
// floor he looks at, as in the original, 47 himself as well (guide: CIngameMap::IsIconVisible; report 163); the list of floors
// has
// a dot for each player. The live map and the one in the corner cannot be turned to another floor: there whoever is on another
// one
// is faint, with an arrow up or down and the name of the floor. mapfloor=0: that on every map, as before.
static void MapFolk(int v, float by, float text, float low) {
    auto& m = g_ourMap[v];
    const auto& l = g_look[v];
    const u32 plan = m.floor ? m.floor->plan : 0;
    const bool names = text > 0 && g_n > 1 && Opt(O_MAPNAMES);  // alone: only the sign, as in the original
    static const bool own = Ini("mapfloor", 1) != 0;
    const bool only = own && v && by == 1;
    MapTag tag[2 * MAXP];
    int n = 0;
    auto place = [&](const float* p, float& x, float& y, float& z) {
        float per;
        if (!MapAt(v, p, x, y, &per)) return false;
        z = MapUnits(m.xf[10]) * 40 * per * by;
        // a map somebody has opened: where he is, also under the list or the buttons, as in the original. He used to be moved to
        // their edge and stood in the wrong place
        if (only && x > l.r.left && x < l.r.right && y > l.r.top && y < l.r.bottom) return true;
        const float e = z * .5f + 7 * l.u * min(1.0f, by + .2f), a = x, b = y;
        const float right = by == 1 && m.legend && m.beside > 0 ? min(m.beside, (float)l.r.right) : l.r.right;
        if (x < l.r.left + e || x > l.r.right - e || y < l.r.top + e || y > l.r.bottom - e - low) {
            x = max(l.r.left + e, min(right - e, x)), y = max(l.r.top + e, min(l.r.bottom - e - low, y));
            // at the edge, but not under the name of the floor and the list
            if (by == 1 && x < m.box[0] + e && y < m.box[1] + e) (a < l.r.left + e ? y : x) = m.box[a < l.r.left + e] + e;
        }
        return fabsf(a - x) + fabsf(b - y) < 1;
    };
    auto say = [&](float x, float y, float z, const char* t, const char* under, float s, D3DCOLOR c) {
        MapTag& q = tag[n++];
        q.s = s, q.c = c, q.y = y, strncpy_s(q.t[0], t, _TRUNCATE), strncpy_s(q.t[1], under, _TRUNCATE);
        q.side = x + z * .5f + OvWordWide(t, s) + 10 * l.u > l.r.right ? -1 : 1;
        q.x = x + q.side * (z * .5f + 1.5f * l.u);
    };
    for (int i = 1; i <= g_n; i++) {
        if (!Marked(i)) continue;
        const bool here = g_mark[i].plan == plan;
        if (only && !here) continue;
        float x, y, z;
        const bool in = place(g_mark[i].at, x, y, z);
        if (!in && only && g_n < 2) continue;
        const D3DCOLOR c = Fainter(MapColour(i), here ? in ? 1 : .75f : .4f);
        MapPut(SIGN_MARK, x, y, z * 1.05f, c);
        if (names && g_n > 1 && i != v) say(x, y, z, MapName(i), "", text * .8f, c);
    }
    for (int k = 1; k <= g_n; k++) {
        const int i = k == g_n ? (v ? v : k) : k == v ? g_n : k;  // the reader last, on top
        if (!P[i].geom || Gone(i)) continue;
        const MapFloor* f = g_floorOf[i];
        const bool here = !f || f->plan == plan;
        if (only && !here) continue;
        float p[3], fx, fz, x, y, z;
        if (!MapFacing(P[i].geom, p, fx, fz)) continue;
        const bool in = place(p, x, y, z);
        if (!in && only && g_n < 2) continue;  // alone: not in the picture, not drawn, as in the original
        const D3DCOLOR c = Fainter(MapColour(i), here ? in ? 1 : .7f : .5f);
        MapPut(MAPSIGN[10], x, y, z, c, fx, fz);
        char floor[64] = "";
        if (!here) {
            MapFloorName(f, floor, sizeof floor);
            const float mine = FloorY(plan, p[1]);
            if (fabsf(p[1] - mine) > 60) {
                const float up = p[1] > mine ? -1.0f : 1.0f, w = 4.5f * l.u * min(1.0f, by + .3f), a = y + up * z * .56f;
                OvTex(0);
                const float t[3][2] = { { x - w, a }, { x + w, a }, { x, a + up * w * 1.5f } };
                for (auto& q : t) g_vert.push_back({ q[0] - .5f, q[1] - .5f, 0, 1, c, 0, 0 });
            }
        }
        if (names) say(x, y, z, MapName(i), floor, text, c);
    }
    MapTags(tag, n, l.u);
}

static const char* MapLoc(const char* key, const char* ours) {
    static char b[8][64];
    static int k;
    char* t = b[k++ & 7];
    char path[80];
    sprintf_s(path, "AllLevels/Map/%s", key);
    if (!LocText(path, t, 64)) strcpy_s(t, 64, ours);
    return t;
}

static void MapHot(int v, float x0, float y0, float x1, float y1, int what) {
    auto& m = g_ourMap[v];
    if (v == 1 && m.hots < 32) m.hot[m.hots++] = { x0, y0, x1, y1, what };
}

static void MapLegend(int v, float s) {  // the words are the game's (its language file, AllLevels/Map/Icons)

    static const struct {
        int sign;
        const char *key, *ours;
    } ROW[] = { { 10, "Icons/Hitman", "Agent 47" },
                { 11, "Icons/Enemy", "Enemy" },
                { 12, "Icons/Neutral", "Civilian" },
                { 20, "Icons/Police", "Police" },
                { 13, "Icons/Target", "Target" },
                { 28, "Icons/OptionalTarget", "Optional target" },
                { 23, "Icons/VIP", "VIP" },
                { 15, "Icons/Animal", "Animal" },
                { 16, 0, "Dead" },
                { -1, 0, "Mark" },
                { 8, "Icons/ExitPoint", "Exit location" },
                { 25, "Icons/Staircase", "Stairs" },
                { 1, "Icons/Ladder", "Ladder" },
                { 4, "Icons/Elevator", "Elevator" },
                { 0, "Icons/SewerHole", "Sewer hole" },
                { 3, "Icons/PowerSwitch", "Power switch" },
                { 2, "Icons/InterestPoint", "Interest point" },
                { 5, "Icons/Vehicle", "Vehicle" },
                { 26, "Icons/ICA", "ICA supplies" },
                { 27, "Icons/GuardQuarters", "Guard quarters" } };

    static const int N = sizeof ROW / sizeof *ROW;
    const auto& l = g_look[v];
    const float u = l.u, step = 18.2f * u, x1 = l.r.right - 15 * u, y0 = l.r.top + 47 * u;
    const char* t[N];
    char all[N][64];
    float wide = 0;
    for (int k = 0; k < N; k++) {
        strcpy_s(all[k], ROW[k].key && (k || g_n < 2) ? MapLoc(ROW[k].key, ROW[k].ours) : k ? ROW[k].ours : "Players");
        t[k] = all[k];
        wide = max(wide, OvWordWide(t[k], s));
    }
    const float x0 = x1 - wide - 56 * u, h = N * step + 25 * u;
    g_ourMap[v].beside = x0;
    OvBox(x0, y0, x1 - x0, h, 0xCC121A18);
    OvBox(x0, y0, x1 - x0, max(1.0f, floorf(.7f * u)), 0xFF7A8682);
    OvWord(x0 + 12 * u, y0 + 11 * u, s * 1.05f, MapLoc("Legend_PC", "Legend"), 0xFFECF0F0);
    for (int k = 0; k < N; k++) {
        const float y = y0 + 29 * u + k * step;
        const MapSign& q = ROW[k].sign < 0 ? SIGN_MARK : MAPSIGN[ROW[k].sign];
        u32 c = 0;
        for (int b = 0; b < 24; b += 8) c |= min(255u, (q.c >> b & 255) + (0x7A8782u >> b & 255)) << b;  // as it looks on a floor
        if (k == 0 || ROW[k].sign < 0) c = MapColour(v ? v : 1);
        MapPut(q, x0 + 25 * u, y, (q.w > q.h * 1.4f ? 24 : 17) * u, 0xFF000000 | c);
        OvWord(x0 + 46 * u, y, s, t[k], 0xFFECF0F0);
    }
}

static void MapList(int v, float s) {  // the floors, and who is where
    MapFloor* all[24];
    auto& m = g_ourMap[v];
    const auto& l = g_look[v];
    const int n = MapFloors(g_map, all, 24);
    const DWORD now = GetTickCount();
    m.box[0] = l.r.left + 150 * l.u, m.box[1] = l.r.top + 32 * l.u;  // the name above it
    // some seconds after opening, after a change of floor and while the mouse is moved: it covers a part of the plan
    if (n < 2 || (now - m.list > 6000 && now - m.moved > 4000)) return;
    char t[24][64];
    float wide = 90 * l.u;
    for (int k = 0; k < n; k++) MapFloorName(all[k], t[k], 64), wide = max(wide, OvWordWide(t[k], s) + (16 + 8 * g_n) * l.u);
    const float x = l.r.left + 15 * l.u, y = l.r.top + 34 * l.u, step = min(17 * l.u, (l.r.bottom - y - 34 * l.u) / n);
    OvBox(x, y, wide, step * n + 6 * l.u, 0xB8121A18);
    m.box[0] = x + wide, m.box[1] = y + step * n + 6 * l.u;
    for (int k = 0; k < n; k++) {
        const float mid = y + 3 * l.u + (k + .5f) * step;
        const bool on = m.floor && m.floor->plan == all[k]->plan;
        if (on) OvBox(x, mid - step * .48f, wide, step * .96f, 0xF258625E);
        OvWord(x + 8 * l.u, mid, s * min(1.0f, step / (17 * l.u)), t[k], on ? 0xFFECF0F0 : 0xFFBCC6C2);
        float at = x + wide - 8 * l.u;
        for (int i = g_n; i >= 1; i--)
            if (g_floorOf[i] && g_floorOf[i]->plan == all[k]->plan && !Gone(i))
                MapRound(at, mid, 3.4f * l.u, MapColour(i)), at -= 8 * l.u;
        MapHot(v, x, mid - step / 2, x + wide, mid + step / 2, MA_FLOOR + k);
    }
}

static void MapFoot(int v, float s) {  // what the buttons do: the signs of what this player touched last

    struct Item {
        int a, b;  // their places in BTN_NAME
        const char *key, *text;
        int what;
    } q[8];

    MapFloor* all[24];
    auto& m = g_ourMap[v];
    const auto& l = g_look[v];
    const int make = HandOf(v), floors = MapFloors(g_map, all, 24);
    int n = 0;
    if (!ButtonsReady()) return;
    q[n++] = { 2, 0, "WHEEL", "Zoom", 0 };
    q[n++] = { 8, -1, "DRAG", "Move", 0 };
    q[n++] = { 4, -1, "RIGHT CLICK", "Mark", MA_MARK };
    if (floors > 1 && make) q[n++] = { 6, -1, 0, "Floor", MA_NEXT };
    if (floors > 1 && !make) q[n++] = { 0, -1, "UP", "Floor up", MA_BEFORE }, q[n++] = { 0, -1, "DOWN", "Floor down", MA_NEXT };
    q[n++] = { 7, -1, "L", m.legend ? "Close legend" : MapLoc("Legend_PC", "Legend"), MA_LEGEND };
    q[n++] = { 5, -1, "ESC", "Close", MA_CLOSE };
    float k = 1, wide = 0, size[8];
    for (int pass = 0; pass < 2; pass++) {  // smaller if they do not fit
        wide = -13 * l.u * k;
        for (int j = 0; j < n; j++) {
            const float sign = make ? (q[j].b < 0 ? 1.0f : 2.1f) * 13 * l.u * k : KeyWidth(q[j].key, 12 * l.u * k);
            size[j] = sign + 4 * l.u * k + OvWordWide(q[j].text, s * k), wide += size[j] + 13 * l.u * k;
        }
        const float most = l.r.right - l.r.left - 26 * l.u;
        if (pass || wide <= most) break;
        k = most / wide;
    }
    const float mid = l.r.bottom - 17 * l.u, e = 7 * l.u;
    OvBox(l.r.left + e, mid - 9 * l.u, l.r.right - l.r.left - 2 * e, 18 * l.u, 0x6B121A18);
    float x = floorf((l.r.left + l.r.right - wide) / 2);
    for (int j = 0; j < n; j++) {
        float at = x;
        if (make) {
            const float b = 13 * l.u * k;
            ButtonAt(make, q[j].a, at + b / 2, mid, b, 0xFFFFFFFF), at += b;
            if (q[j].b >= 0) ButtonAt(make, q[j].b, at + b * .6f, mid, b, 0xFFFFFFFF), at += b * 1.1f;
        } else
            at += KeyAt(q[j].key, at, mid, 12 * l.u * k, 0xFFFFFFFF);
        OvWord(at + 4 * l.u * k, mid, s * k, q[j].text, 0xFFECF0F0);
        if (q[j].what) MapHot(v, x, mid - 9 * l.u, x + size[j], mid + 9 * l.u, q[j].what);
        x += size[j] + 13 * l.u * k;
    }
}

// The original's compass (report 189): the ring, the star with the emblem cut into it and the letters around, sizes, places and
// tones measured on its page at 1280x720. There it stands at a fixed place of the page, here in the corner of the view
static void MapCompass(const RECT& r, float u, bool live) {
    const float d = u / (live ? 2.1f : 1.5f), x = r.right - 60 * d, y = r.top + 58 * d, in = 32 * d;
    if (IDirect3DTexture9* t = Sign(372)) {
        OvTex(t);
        OvQuad(x - in, y - in, x + in, y + in, 0, 0, 1, 1, 0xFFFFFFFF);
    }
    const float s = .92f * d;
    const D3DCOLOR c = 0xFF8D938E;
    OvWord(x, y - 37 * d, s, MapLoc("North", "N"), c, true);
    OvWord(x + 38 * d, y, s, MapLoc("East", "E"), c, true);
    OvWord(x, y + 38 * d, s, MapLoc("South", "S"), c, true);
    OvWord(x - 38 * d, y, s, MapLoc("West", "W"), c, true);
}

static void MapPage(int v, const RECT& r, int W, int H) {
    auto& m = g_ourMap[v];
    MapLook(v, r, W);
    const auto& l = g_look[v];
    const float s = (g_two ? 1.05f : .9f) * l.u, foot = v ? 20 * l.u : 0;
    m.hots = 0;
    MapCut(&r);
    MapLight(r);
    MapThings(v, 1);
    MapWords(v);
    MapFolk(v, 1, s, foot);
    MapFrame(r, l.u);
    char t[200] = "", floor[64];
    MapFloorName(m.floor, floor, sizeof floor);
    if (!g_two && v) {
        char lev[8], path[80];
        strncpy_s(lev, g_scene, 3);
        sprintf_s(path, "AllLevels/Interface/LevelNames/%s", lev);
        if (LocText(path, t, 120) && *floor) strcat_s(t, ", ");
    }
    strcat_s(t, floor);
    OvWord(r.left + 20 * l.u, r.top + 20 * l.u, s * 1.1f, t, 0xFFECF0F0);
    MapCompass(r, l.u, !v);
    if (v) {
        const bool mouse = v == 1 && m.moved && GetTickCount() - m.moved < 4000;
        if (!mouse) {  // where a mark would be set
            const float a = 5 * l.u, w = max(1.0f, floorf(.8f * l.u));
            OvBox(floorf(l.cx - a), floorf(l.cy - w / 2), 2 * a, w, 0x96ECF0F0);
            OvBox(floorf(l.cx - w / 2), floorf(l.cy - a), w, 2 * a, 0x96ECF0F0);
        }
        MapList(v, s * .9f);
        if (m.legend) MapLegend(v, s * .88f);
        MapFoot(v, s * .9f);
        if (mouse || (v == 1 && m.drag)) MouseArrow(m.at, H);
    }
    MapCut(0);
}

static bool MapSeen(int v) {
    if (!g_mapOf || !g_map || !MapNew() || g_frame - g_ourMap[v].taken > 2 || !g_ourMap[v].floor || Paused() || FilmAll())
        return false;
    return v ? HasMap(v) && !Watching(v) : LiveShown() && g_two;
}

static bool MarksSeen() {
    if (Paused() || (g_n > 1 && !g_two) || !MapNew()) return false;
    for (int i = 1; i <= g_n; i++)
        if (Marked(i)) return true;
    return false;
}

static bool MapsSeen() {
    for (int v = 0; v <= g_n; v++)
        if (MapSeen(v)) return true;
    return MarksSeen();
}

// the marks in the views of those who read no map: the sign and how far it is, at the edge when it lies outside
static void MarksText(int W, int H) {
    for (int v = 1; v <= g_n; v++) {
        if (HasMap(v) || InvOpen(v) || Watching(v) || !HudTop(g_n > 1 ? v : 0) || !P[v].geom) continue;
        const RECT r = PartOf(v, W, H);
        const float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top), d = HudDots();
        for (int i = 1; i <= g_n; i++) {
            if (!Marked(i)) continue;
            float me[3], q[3], f, rt, up, nx = 9, ny = 0;
            WorldPos(P[v].geom, me);
            const float c[3] = { g_mark[i].at[0] - me[0], g_mark[i].at[1] - me[1], g_mark[i].at[2] - me[2] };
            const float* x = CamXf(v);
            for (int k = 0; k < 3; k++) q[k] = g_mark[i].at[k] + (k == 1 ? 90 : 0) - x[9 + k];
            FromCamera(v, q, f, rt, up);
            if (rt < 0) nx = -9;
            if (f > 1) Spot(v, f, rt, up, w, h, nx, ny);
            const float px = r.left + w / 2 + max(-.45f, min(.45f, nx / 2)) * w,
                        py = r.top + h / 2 - max(-.34f, min(.4f, ny / 2)) * h,
                        far_ = sqrtf(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]) / 100;
            const bool off = f <= 1 || fabsf(nx) > .9f || fabsf(ny) > .8f;
            if (far_ < 3) continue;  // he stands on it
            char t[24];
            sprintf_s(t, "%.0f m", far_);
            const D3DCOLOR col = Fainter(MapColour(i), off ? .6f : .95f);
            MapPut(SIGN_MARK, px + d, py + d, 24 * d, Fainter(0xFF000000, off ? .3f : .55f));
            MapPut(SIGN_MARK, px, py, 24 * d, col);
            OvWord(px, py + 18 * d, .78f * d, t, col, true);
        }
    }
}

static void MapText_(int W, int H) {
    if (MapSeen(0) && g_views == 4) MapPage(0, PartOf(4, W, H), W, H);
    for (int v = 1; v <= g_n; v++)
        if (MapSeen(v)) MapPage(v, PartOf(v, W, H), W, H);
    if (MarksSeen()) MarksText(W, H);
}

static void OwnMapGone() {  // a fault: the game's own look for the rest of this level
    g_ownMapBad = g_changes;
    if (g_ovDev) MapShine(false), MapCut(0);
}

static void OwnMapStays() { g_ourMap[0].taken = g_frame; }

static void OwnMapOpen(int i) {  // 0: the window opens, nobody has read it yet
    for (int k = 0; k <= MAXP; k++)
        if (!i || k == i) memset(&g_ourMap[k], 0, sizeof g_ourMap[k]);
}

static bool OwnMapCloses(int i) {
    const bool is = g_ourMap[i].close;
    g_ourMap[i].close = false;
    return is;
}

// The game's own buttons lie where nobody sees them any more: neither they nor its clicks count
typedef bool(__fastcall* MapKey_t)(void*, void*, u32);
static MapKey_t oMapKey[3];

template<int K> static bool __fastcall hMapKey(void* t, void* e, u32 what) { return MapNew() ? K > 0 : oMapKey[K](t, e, what); }

static void OwnMapHook() {
    void** m = (void**)0x79F8E4;
    if ((u32)m[0x98 / 4] != 0x6684E0 || (u32)m[0xA0 / 4] != 0x666710 || (u32)m[0xA4 / 4] != 0x666610) {
        Log("own map: the program looks different");
        return;
    }
    oMapKey[0] = (MapKey_t)PatchSlot(m + 0x98 / 4, (void*)hMapKey<0>);
    oMapKey[1] = (MapKey_t)PatchSlot(m + 0xA0 / 4, (void*)hMapKey<1>);
    oMapKey[2] = (MapKey_t)PatchSlot(m + 0xA4 / 4, (void*)hMapKey<2>);
}
