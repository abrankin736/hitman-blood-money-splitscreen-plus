// Wacky upgrades (wishes of the owner, 27 December): free, never written into the profile, each with a box of its own on a page
// under Cheats. With "Own loadout for each player" they stand in purple on the page before a mission and everybody can leave them
// at home, otherwise everybody has them. "Surprise me": at every start of a mission each player gets one of them by chance.
//   big push        a shove: he flies along an arc, the shove's own animation does the falling and getting up
//   lucky bullets   every hit has an effect by chance on top
//   black hole      a mine: 3 s after it was placed it pulls everybody in for 4 s, then goes off
//   coin rain       one throw, twenty coins
//   big heads       everybody's, in every view
// The rest: wackylist.h (names), wackyhits.h (rounds, coins that land, frozen people), minekinds.h.
// Test: wacky1=31 (player 1, one bit each, hexadecimal with 0x), luck=2 (always that effect).
static int g_wackyDraw[MAXP + 1];  // "Surprise me": what this player drew, counted from 1

static bool WackyBox(int k) { return Opt(O_WALL) || Opt(O_W + k); }

static bool WackyAny() {
    static bool test = Ini("wacky1", 0) || Ini("wacky2", 0) || Ini("wackyb1", 0) || Ini("wackyb2", 0);
    if (test) return true;
    for (int k = 0; k < W_N; k++)
        if (WackyBox(k)) return true;
    return Opt(O_WSURPRISE);
}

static bool WackyTame(int i, int k) { return g_pack[i].tame[k / 32] >> k % 32 & 1; }

static bool WackyHas(int i, int k) {
    static int test[] = { 0, Ini("wacky1", 0), Ini("wacky2", 0), Ini("wacky3", 0), Ini("wacky4", 0) };
    static int more[] = { 0, Ini("wackyb1", 0), Ini("wackyb2", 0), Ini("wackyb3", 0), Ini("wackyb4", 0) };  // from the 33rd on
    if (i < 1 || i > MAXP) return false;
    if ((k < 32 ? test : more)[i] >> k % 32 & 1) return true;
    if (Opt(O_WSURPRISE)) return g_wackyDraw[i] == k + 1;
    return WackyBox(k) && !(g_armsOn && !g_kitOn && WackyTame(i, k));
}

static void WackyStart() {  // a mission begins (not a saved game)
    memset(g_wackyDraw, 0, sizeof g_wackyDraw);
    if (!Opt(O_WSURPRISE)) return;
    int from[W_N], n = 0;
    for (int pass = 0; pass < 2 && !n; pass++)  // from those that are ticked, or from all
        for (int k = 0; k < W_N; k++)
            if (pass || WackyBox(k)) from[n++] = k;
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    srand(t.LowPart);
    for (int i = 1; i <= g_n; i++) {
        g_wackyDraw[i] = from[rand() % n] + 1;
        Log("wacky: player %d draws '%s'", i, WACKY[g_wackyDraw[i] - 1].name);
    }
}

// ---- people
static bool Human(u8* g) {  // alive, a person and no 47 (+0xA48: the kind, 0 human)
    return g && Readable(g, 0xA4C) && *(u32*)g == 0x795334 && !*(u32*)(g + 0xA48) && !Dead_(g);
}

static void RootOf(u8* g, float* m, float* p) { (*(void(__fastcall***)(void*, void*, float*, float*))g)[0x550 / 4](g, 0, m, p); }

static void RootTo(u8* g, const float* m, const float* p) {
    (*(void(__fastcall***)(void*, void*, const float*, const float*))g)[0x548 / 4](g, 0, m, p);
}

// ---- the big push
static struct Flight {
    u8* who;
    float from[3], dir[2], at;  // seconds of the game
    float far_;  // how far he gets: less when a wall is in the way
    float high;
} g_flight[16];

static const float FLY_SECS = 0.8f;

static void Fly(u8* g, int by, float far_, float high, bool pull) {  // pull: towards him
    float a[3], m[9];
    Flight* f = &g_flight[0];
    for (auto& o : g_flight)
        if (!o.who || GameSeconds() - o.at > 3) f = &o;
    WorldPos(P[by].geom, a);
    RootOf(g, m, f->from);
    float x = f->from[0] - a[0], z = f->from[2] - a[2], l = sqrtf(x * x + z * z);
    if (l < 1) x = 1, z = 0, l = 1;
    if (pull) l = -l;
    x /= l, z /= l;
    float chest[3] = { f->from[0], f->from[1] + 90, f->from[2] }, hit[3];
    if (Blocked(chest, x * far_, 0, z * far_, 0x40, hit)) {
        const float dx = hit[0] - chest[0], dz = hit[2] - chest[2];
        far_ = max(0.0f, sqrtf(dx * dx + dz * dz) - 50);
    }
    f->dir[0] = x, f->dir[1] = z, f->far_ = far_, f->high = high, f->at = GameSeconds(), f->who = g;
    Log("wacky: player %d sends %p flying, %.0f far", by, g, far_);
}

typedef bool(__fastcall* PushTurn_t)(u8*, void*);
static PushTurn_t oPushTurn;

static bool __fastcall hPushTurn(u8* a, void* e) {  // guide: ZHM3ActorActionPushed::Update; +0x10 whom
    u8* g = *(u8**)(a + 0x10);
    Flight* f = 0;
    for (auto& o : g_flight)
        if (o.who && o.who == g) f = &o;
    if (!f) return oPushTurn(a, e);
    a[0x2C] = 1;  // "falls far": the original does not press him down to the floor in every frame
    const bool more = oPushTurn(a, e);
    a[0x2C] = 0;
    const float t = min(1.0f, (GameSeconds() - f->at) / FLY_SECS);
    float m[9], p[3], hit[3];
    RootOf(g, m, p);
    p[0] = f->from[0] + f->dir[0] * f->far_ * t;
    p[1] = f->from[1] + 4 * f->high * t * (1 - t);
    p[2] = f->from[2] + f->dir[1] * f->far_ * t;
    if (t >= 1 || !more) {  // down to whatever is below him
        float over[3] = { p[0], p[1] + 60, p[2] };
        if (Blocked(over, 0, -3000, 0, 0x40, hit)) p[1] = hit[1];
        f->who = 0;
    }
    RootTo(g, m, p);
    return more;
}

static void Shoved(int i, u8* g) {  // the contact of a shove (shove.h)
    if (WackyHas(i, W_PUSH) && Human(g)) Fly(g, i, 700, 160, false);
}

// ---- coins
static int g_coinsMade;

// a thing gets a push of its own, the way a throw ends (guide: ZHitmanActionThrowItem::ReleaseItem, PC 0x60EA00)
static u32 MsgOf(const char* name) {
    u8* eng = *(u8**)(*(u8**)0x81F820 + 0xB8);
    return ((u32(__fastcall*)(void*, void*, const char*, int, const char*, int))(*(void***)eng)[0x78 / 4])(eng, 0, name, 0,
                                                                                                           "wacky.h", 1) &
           0xFFFF;
}

static void Toss(u8* item, const float* v) {
    u8* ev = (*(u8 * (__fastcall***)(void*, void*, const char*)) item)[0x108 / 4](item, 0, "ZGEOM_QRigidBody");
    if (!ev) return;
    auto call = [&](void* data, const char* msg) {
        ((void(__fastcall*)(void*, void*, u32, void*, u32))0x4E0490)(ev, 0, 0x20, data, MsgOf(msg));
    };

    struct {  // guide: SRigidBodyVelocity; the speed is the way from the old place to the new one
        float old[9], m[9], from[3], v[3], time;
    } s = {};

    for (int k = 0; k < 9; k += 4) s.old[k] = s.m[k] = 1;
    memcpy(s.v, v, 12);
    call(0, "Activate");
    call(&s, "SetVelocity");
    u8* tmpl = (*(u8 * (__fastcall***)(void*, void*)) item)[0x274 / 4](item, 0);
    u32 stuff = (*(u32(__fastcall***)(void*, void*))tmpl)[0x294 / 4](tmpl, 0);
    call(&stuff, "SetMaterial");
}

static u8* TemplateOf(int type);  // wackyhits.h
static u8* MakeThing(u8* tmpl, const float* at);

static void Coins(int n, const float* at, const float* v, float spread) {
    u8* tmpl = TemplateOf(300);
    int made = 0;
    for (; tmpl && made < n && g_coinsMade < 200; made++, g_coinsMade++) {  // more would fill the game's lists
        auto r = [&] { return (rand() % 2001 - 1000) / 1000.0f; };
        const float p[3] = { at[0] + 6 * r(), at[1] + 6 * r(), at[2] + 6 * r() },
                    w[3] = { v[0] + spread * r(), v[1] + spread * r(), v[2] + spread * r() };
        u8* c = MakeThing(tmpl, p);
        if (!c) break;
        Toss(c, w);
    }
    Log("wacky: %d coins, %d in this mission%s", made, g_coinsMade, tmpl ? "" : ": this mission has none");
}

static void WatchCoin(int i, u8* coin);  // wackyhits.h

// the moment a thrown thing gets its speed (call at 0x60EAE3)
static void Thrown(u8* ev, const float* data) {
    const int i = g_player;
    u8* item = *(u8**)(ev + 0x24);  // whose event it is
    if (!item || i < 1 || !WackyAny() || TypeOf(item) != 300) return;
    WatchCoin(i, item);
    if (!WackyHas(i, W_COINS)) return;
    float at[3];
    WorldPos(item, at);
    const float v[3] = { data[21] - data[18], data[22] - data[19], data[23] - data[20] };
    Log("wacky: player %d throws a coin, speed %.1f %.1f %.1f", i, v[0], v[1], v[2]);
    Coins(19, at, v, 0.25f * sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]));
}

static void __fastcall hThrown(u8* ev, void* e, u32 kind, float* data, u32 msg) {
    ((void(__fastcall*)(void*, void*, u32, void*, u32))0x4E0490)(ev, 0, kind, data, msg);
    static int faults;
    if (faults > 2) return;
    __try {
        Thrown(ev, data);
    } __except (1) { Log("wacky: a throw failed"), faults++; }
}

// ---- lucky bullets
static u8* g_ownHead[32];  // heads that grew by a hit
static int g_ownHeads;

static void WackyPush(u8* g, int by, float far_, float high, bool pull), WackyPlaces(int i, u8* g);  // wackyhits.h

static void Lucky(int i, u8* g) {
    static int always = Ini("luck", -1);
    static const char* const WHAT[] = { "flies", "falls asleep", "health for the shooter", "they swap places",
                                        "coins", "a bigger head" };
    int what = always >= 0 ? always : rand() % 6;
    if (Dead_(g) && (what < 2 || what == 3)) what = 4;
    float a[3];
    Log("wacky: player %d hits %p: %s", i, g, WHAT[what]);
    if (what == 0) WackyPush(g, i, 900, 220, false);
    if (what == 1) (*(void(__fastcall***)(void*, void*, u32, void*, void*))g)[0x120 / 4](g, 0, 0x92D, 0, 0);
    if (what == 2) ((void(__fastcall*)(void*, void*, float, bool))0x5FB880)(P[i].geom, 0, 25, false);
    if (what == 3) WackyPlaces(i, g);
    if (what == 4) {
        const float up[3] = { 0, 5, 0 };
        WorldPos(g, a);
        a[1] += 120;
        Coins(6, a, up, 3);
    }
    if (what == 5) g_ownHead[g_ownHeads++ % 32] = g;
}

// ---- the black hole
static void HolePull(u8* bomb, float age) {  // once a frame, 3 to 7 s after it was placed
    static LONG frame;
    static float last;
    float at[3], p[3], m[9];
    const float now = GameSeconds(), step = min(0.1f, now - last);
    if (frame == g_frame) return;
    frame = g_frame;
    last = now;
    if (step <= 0) return;
    WorldPos(bomb, at);
    auto pull = [&](const float* from, float* to) {  // false: too far away, or there already
        const float x = at[0] - from[0], z = at[2] - from[2], l = sqrtf(x * x + z * z);
        if (l > 1500 || l < 70 || fabsf(at[1] - from[1]) > 300) return false;
        const float go = min(l - 60, (150 + 60 * (age - 3) * (age - 3) * (1 + 600 / l)) * step);
        const float knee[3] = { from[0], from[1] + 50, from[2] };
        if (Blocked(knee, x / l * (go + 30), 0, z / l * (go + 30), 0x40, 0)) return false;
        to[0] = from[0] + x / l * go, to[1] = from[1], to[2] = from[2] + z / l * go;
        float over[3] = { to[0], to[1] + 60, to[2] }, hit[3];
        if (Blocked(over, 0, -160, 0, 0x40, hit)) to[1] = hit[1];
        return true;
    };
    for (auto& g : g_guard) {
        if (!g.geom || !Human(g.geom)) continue;
        RootOf(g.geom, m, p);
        float to[3];
        if (pull(p, to)) RootTo(g.geom, m, to);
    }
    for (int i = 1; i <= g_n; i++) {
        float to[3];
        if (Gone(i)) continue;
        WorldPos(P[i].geom, p);
        if (pull(p, to)) MovePlayer(i, to);
    }
}

// ---- big heads: the bones of a body have just been worked out (first_person.h)
static bool g_bigHeads;
static int Viewer();  // enter_view.h
static float* BonesOf(u8* geom, int& n);  // first_person.h

static bool g_tiny;

// all bones about the place where he stands; once for each time they are worked out
static void Tiny(u8* geom, float* b, int n) {
    const float SIZE = 0.55f;
    const float* v = b + 12;
    if (sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) < 0.8f) return;
    float at[3];
    WorldPos(geom, at);
    if (fabsf(b[9] - at[0]) + fabsf(b[11] - at[2]) > 300) at[0] = at[1] = at[2] = 0;  // they are counted from him already
    for (int k = 0; k < n; k++) {
        for (int q = 0; q < 9; q++) b[k * 12 + q] *= SIZE;
        for (int q = 0; q < 3; q++) b[k * 12 + 9 + q] = at[q] + (b[k * 12 + 9 + q] - at[q]) * SIZE;
    }
}

static void BigHead(u8* geom) {
    bool big = g_bigHeads;
    for (auto g : g_ownHead) big |= g && g == geom;
    if ((!big && !g_tiny) || !geom || !Readable(geom, 0x70)) return;
    const int i = IndexOf(geom);
    if (!i && (!big || *(u32*)geom != 0x795334)) return;
    if (i && (Viewer() == i || g_n < 2) && geom[0x104C]) return;  // he looks out of it
    int n;
    float* b = BonesOf(geom, n);
    if (!b) return;
    if (i && g_tiny) Tiny(geom, b, n);
    if (!big) return;
    const int k = (*(int(__fastcall***)(void*, void*))geom)[0x344 / 4](geom, 0);
    if (k < 1 || k >= n) return;
    const float size = i && g_tiny ? 1 : 1.8f;
    for (int r = 0; r < 3; r++) {
        float *v = b + k * 12 + r * 3, l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (l > 0.01f)  // to this length, whatever it was: nothing adds up when a body is not worked out anew
            for (int q = 0; q < 3; q++) v[q] *= size / l;
    }
}

static void WackyTurn(), WackyHitsForget(), AmmoForget();  // wackyhits.h, ammo.h

static void WackyFrame() {
    WackyTurn();
    g_bigHeads = g_tiny = false;
    for (int i = 1; i <= g_n; i++) g_bigHeads |= WackyHas(i, W_HEADS), g_tiny |= WackyHas(i, W_TINY);
}

static void WackyForget() {
    WackyHitsForget();
    AmmoForget();
    memset(g_flight, 0, sizeof g_flight);
    memset(g_ownHead, 0, sizeof g_ownHead);
    g_coinsMade = g_ownHeads = 0;
    g_bigHeads = g_tiny = false;
}

static void XrayText(int W, int H), AmmoText(int W, int H);  // xray.h, ammo.h

static void WackyText(int W, int H) {  // what he drew, for the first seconds
    AmmoText(W, H);
    XrayText(W, H);
    if (!Opt(O_WSURPRISE) || Paused() || GetTickCount() - g_botStart > 10000) return;
    const float s = OvScale(H);
    for (int v = 1; v <= g_n; v++) {
        if (!g_wackyDraw[v] || HasMap(v) || InvOpen(v)) continue;
        RECT r = PartOf(v, W, H);
        char t[100];
        const auto& w = WACKY[g_wackyDraw[v] - 1];
        sprintf_s(t, "%s: %s", w.name, w.does);
        const float x = (r.left + r.right - OvWidth(F_MENU, t, s)) / 2, y = r.top + (r.bottom - r.top) * 0.2f;
        OvLine(F_MENU, x + s, y + s, s, t, 0xC0000000);
        OvLine(F_MENU, x, y, s, t, 0xFFC792FF);
    }
}

static void WackyHitsHook(), AmmoHook();  // wackyhits.h, ammo.h

static void WackyHook() {
    WackyHitsHook();
    AmmoHook();
    if (*(u32*)0x796384 == 0x642FF0)
        oPushTurn = (PushTurn_t)PatchSlot((void**)0x796384, hPushTurn);
    else
        Log("wacky: a shove works in another way");
    if (!PatchCall(0x60EAE3, 0x4E0490, (void*)hThrown)) Log("wacky: a throw works in another way");
}
