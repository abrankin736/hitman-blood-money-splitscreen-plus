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
    if (test || RandBox(O_RWACKY) || RandBox(O_RLEVEL)) return true;
    for (int k = 0; k < W_N; k++)
        if (WackyBox(k)) return true;
    return Opt(O_WSURPRISE);
}

static bool WackyTame(int i, int k) { return PackOf(i).tame[k / 32] >> k % 32 & 1; }

static int RandWacky(int i), RandOdd(int i), RandLevel();  // packs.h

static bool WackyHas(int i, int k) {
    static int test[] = { 0, Ini("wacky1", 0), Ini("wacky2", 0), Ini("wacky3", 0), Ini("wacky4", 0) };
    static int more[] = { 0, Ini("wackyb1", 0), Ini("wackyb2", 0), Ini("wackyb3", 0), Ini("wackyb4", 0) };  // from the 33rd on
    if (i < 1 || i > MAXP) return false;
    if ((k < 32 ? test : more)[i] >> k % 32 & 1) return true;
    if (RandBox(O_RWACKY) && (RandWacky(i) == k || RandOdd(i) == k)) return true;
    if (RandLevel() == k) return true;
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
    return g && Readable(g, 0xA4C) && WordAt(g) == 0x795334 && !*(u32*)(g + 0xA48) && !Dead_(g);
}

static void RootOf(u8* g, float* m, float* p) { (*(void(__fastcall***)(void*, void*, float*, float*))g)[0x550 / 4](g, 0, m, p); }

static void RootTo(u8* g, const float* m, const float* p) {
    (*(void(__fastcall***)(void*, void*, const float*, const float*))g)[0x548 / 4](g, 0, m, p);
}

// The place of a person is that of his marker for walking (guide: ZActor::UpdatePosition, m_pkBoid->m_Tracker): the game puts the
// body back there in every frame. The scripts' own function moves both (0x5A0D50, as in "bring" of the tests).
static void PersonTo(u8* g, const float* to) {
    ((void(__cdecl*)(u32, float, float, float))0x5A0D50)(IdOf(*(u8**)(g + 4)), to[0], to[1], to[2]);
}

static void LimpHook(), LimpPose(u8* g, bool fallen);  // limp.h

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
        RootTo(g, m, p);
        PersonTo(g, p);  // or he slides back to where he stood (report 232)
        return more;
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
    u8* eng = Engine();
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
static void CannonHook();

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
// The mine's turn only says that it pulls; WackyFrame does it, once a frame for everybody.
static struct {
    u8* bomb;
    float age;
    int who;
} g_hole[8];

static void HoleWants(u8* bomb, float age, int who) {
    for (auto& h : g_hole)
        if (!h.bomb || h.bomb == bomb) return (void)(h.bomb = bomb, h.age = age, h.who = who);
}

static struct {
    float to[3], at;  // seconds of the game
} g_holeOwn[MAXP + 1];

static void HolePull(u8* bomb, float age, int who, float step) {  // once a frame, 3 to 7 s after it was placed
    float at[3], p[3], m[9];
    const float now = GameSeconds();
    WorldPos(bomb, at);
    static const bool tell = Ini("holelog", 0) != 0;  // test: once a second, who is how far away and what stops him
    static float told;
    const bool say = tell && (now - told >= 1 || now < told);
    if (say) told = now;
    int pl = 0;
    auto pull = [&](const float* from, float* to) {  // false: too far away, or there already
        const float x = at[0] - from[0], z = at[2] - from[2], l = sqrtf(x * x + z * z);
        if (l > 2500 || l < 70 || fabsf(at[1] - from[1]) > 300) return false;  // 25 m, wish of the owner (it was 15)
        const float go = min(l - 60, (150 + 60 * (age - 3) * (age - 3) * (1 + 600 / l)) * step);
        const float knee[3] = { from[0], from[1] + 50, from[2] };
        float stop[3] = {};
        const bool no = Blocked(knee, x / l * (go + 30), 0, z / l * (go + 30), 0x40, stop);
        if (say)
            Log("mine: %s %d at %.0f %.0f %.0f, %.0f away, step %.1f%s, hit %.0f %.0f %.0f", pl ? "player" : "person", pl,
                from[0], from[1], from[2], l, go, no ? ", BLOCKED" : "", stop[0], stop[1], stop[2]);
        if (no) return false;
        to[0] = from[0] + x / l * go, to[1] = from[1], to[2] = from[2] + z / l * go;
        float over[3] = { to[0], to[1] + 60, to[2] }, hit[3];
        if (Blocked(over, 0, -160, 0, 0x40, hit)) to[1] = hit[1];
        return true;
    };
    int pulled = 0;
    for (auto& g : g_guard) {
        if (!g.geom || !Human(g.geom) || NotHere(g.geom)) continue;
        RootOf(g.geom, m, p);
        float to[3];
        if (pull(p, to)) PersonTo(g.geom, to), pulled++;
    }
    static u8* said;
    static float until;
    if (said != bomb || now > until || now < until - 10)
        if (pulled) said = bomb, until = now + 10, Log("mine: the black hole %p pulls %d people", bomb, pulled);
    for (int i = 1; i <= g_n; i++) {
        float to[3];
        if (Gone(i) || i == who) continue;  // whoever placed it could not get away from it any more
        // a 47 is put back after a small step, but not after a large one: so it goes on from where he was pulled to, not from
        // where the game shows him
        auto& own = g_holeOwn[i];
        WorldPos(P[i].geom, p);
        if (now - own.at < 0.3f && now >= own.at) memcpy(p, own.to, 12);
        pl = i;
        if (!pull(p, to)) continue;
        MovePlayer(i, to);
        memcpy(own.to, to, 12), own.at = now;
    }
}

static void HoleFrame() {
    static float last;
    const float now = GameSeconds(), step = min(0.1f, now - last);
    last = now;
    for (auto& h : g_hole) {
        if (h.bomb && step > 0) HolePull(h.bomb, h.age, h.who, step);
        h.bomb = 0;
    }
}

// ---- big heads: the bones of a body have just been worked out (first_person.h)
static bool g_bigHeads;
static int Viewer();  // enter_view.h
static float* BonesOf(u8* geom, int& n);  // first_person.h
static const int HEAD = 7;  // guide: eBoneID (zbonemodifybase.h), not Animation::EBoneID; PC 0x50B560 pushes 7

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

// headlog=1: whose head changes between large and usual, and why
static void HeadSays(u8* geom, const char* how, int n) {
    static const int log = Ini("headlog", 0);

    static struct {
        u8* g;
        const char* how;
        int n;
    } was[509];

    if (!log) return;
    int at = (u32)geom / 4 % 509;
    if (was[at].g == geom && was[at].how == how && was[at].n == n) return;
    static int said;
    if (said++ < 600)
        Log("head: '%s' (%p, player %d): %s, %d bones, before %s", WhoIs(geom), geom, IndexOf(geom), how, n,
            was[at].g == geom ? was[at].how : "-");
    was[at] = { geom, how, n };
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
    if (!b) return HeadSays(geom, "no bones", 0);
    if (i && g_tiny) Tiny(geom, b, n);
    if (!big) return;
    auto nr = [&](int id) { return ((int(__fastcall*)(void*, void*, int))(*(void***)geom)[0x274 / 4])(geom, 0, id); };
    const int k = nr(HEAD), neck = nr(HEAD - 1), chest = nr(HEAD - 2);
    if (k < 1 || k >= n) {
        HeadSays(geom, "no head", n);
        static int none;
        if (none++ < 6) Log("wacky: no head to grow on %p (player %d): bone %d of %d", geom, i, k, n);
        return;
    }
    float size = i && g_tiny ? 1 / 0.55f : 1.8f;
    const float *h = b + k * 12, at[3] = { h[9], h[10], h[11] };
    // grown already, not worked out anew
    if (h[0] * h[0] + h[1] * h[1] + h[2] * h[2] > (i && g_tiny ? 0.33f : 1.05f)) return HeadSays(geom, "large already", n);
    // Pressed close behind him the camera would see nothing but his head: it shrinks bit by bit over the last stretch. It used to
    // jump back to its usual size at 130, which happens at every wall (report 257). headnear=130: as before.
    if (i && Viewer() == i) {
        float at47[3];
        WorldPos(geom, at47);
        const float *c = CamXf(i), x = c[9] - at47[0], y = c[10] - at47[1] - 165, z = c[11] - at47[2];
        static const int wide = Ini("headnear", 80);
        const float d = sqrtf(x * x + y * y + z * z), f = wide >= 130 ? d >= wide : max(0.0f, min(1.0f, (d - 40) / (wide - 40)));
        static const int log = Ini("headlog", 0);
        static LONG last;
        if (log && g_frame - last >= 15)
            last = g_frame, Log("head: player %d, camera %.0f away, size %.2f", i, d, 1 + (size - 1) * f);
        size = 1 + (size - 1) * f;
        if (size < 1.03f) return;
    }
    const int hand[2] = { nr(20), nr(25) };
    // from the neck to the head: what lies back towards the neck are his shoulders, which swelled instead (report 225)
    float up[3] = { 0, 1, 0 };
    if (neck > 0 && neck < n) {
        const float* o = b + neck * 12;
        const float x = at[0] - o[9], y = at[1] - o[10], z = at[2] - o[11], l = sqrtf(x * x + y * y + z * z);
        if (l > 1) up[0] = x / l, up[1] = y / l, up[2] = z / l;
    }
    int grown = 0;
    static const int dump = Ini("headdump", 0);
    static int dumped;
    if (dump && !i && n < 60 && dumped++ < 3) {
        Log("head: '%s' has %d bones: head %d, neck %d, chest %d, hands %d %d", WhoIs(geom), n, k, neck, chest, hand[0], hand[1]);
        for (int j = 0; j < n; j++) {
            const float* v = b + j * 12;
            Log("  bone %d at %.1f %.1f %.1f, length %.2f", j, v[9] - at[0], v[10] - at[1], v[11] - at[2],
                sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]));
        }
    }
    for (int j = 1; j < n; j++) {  // the face hangs on small bones of its own round the head: all of them, away from its middle
        float *v = b + j * 12, x = v[9] - at[0], y = v[10] - at[1], z = v[11] - at[2];
        if (j == neck || j == chest || x * x + y * y + z * z > (i && g_tiny ? 14 * 14 : 25 * 25)) continue;
        if (j != k && x * up[0] + y * up[1] + z * up[2] < -6) continue;
        bool arm = false;  // a hand held up to the face is no part of it
        for (int m : hand) {
            const float* o = b + max(m, 0) * 12;
            const float hx = v[9] - o[9], hy = v[10] - o[10], hz = v[11] - o[11];
            arm |= m > 0 && m < n && hx * hx + hy * hy + hz * hz < x * x + y * y + z * z;
        }
        if (arm) continue;
        for (int q = 0; q < 9; q++) v[q] *= size;
        v[9] = at[0] + x * size, v[10] = at[1] + y * size, v[11] = at[2] + z * size;
        grown++;
    }
    HeadSays(geom, grown < 2 ? "only the head bone" : "large", n);
    static int said[2];
    if (said[i > 0]++ < 6) Log("wacky: big head of %p (player %d): bone %d of %d, %d grow", geom, i, k, n, grown);
}

static void WackyTurn(), WackyHitsForget(), AmmoForget();  // wackyhits.h, ammo.h

static void WackyFrame() {
    HoleFrame();
    WackyTurn();
    PortTurn();  // port.h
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

static void EnergyText(int W, int H);  // wackyhits.h

static void WackyText(int W, int H) {  // what he drew, for the first seconds
    AmmoText(W, H);
    XrayText(W, H);
    EnergyText(W, H);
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

// The call for a finished body (first_person.h) is made for a 47 only. This place, a few steps on, is passed by everybody.
static void* oBodyDone;

static void __cdecl OthersHead(u8* geom) {
    if (IndexOf(geom)) return;
    LimpPose(geom, false);
    BigHead(geom);
}

static __declspec(naked) void hBodyDone() {
    __asm { pushad }
    __asm { push esi }
    __asm { call OthersHead }
    __asm { add esp, 4 }
    __asm { popad }
    __asm { jmp oBodyDone }
}

// Two more ways a body is finished, both without a movement of its own: its bones come from the physics (whoever falls or lies
// there, 0x475B1C) or from a pose that was worked out before (0x4759CC). Heads were small there (report 257). headfall=0: as
// before.
static void *oBodyFell, *oBodyKept;

static void __cdecl FallenHead(u8* geom) {
    LimpPose(geom, true);
    BigHead(geom);
}

static __declspec(naked) void hBodyFell() {
    __asm { pushad }
    __asm { push esi }
    __asm { call FallenHead }
    __asm { add esp, 4 }
    __asm { popad }
    __asm { jmp oBodyFell }
}

static __declspec(naked) void hBodyKept() {
    __asm { pushad }
    __asm { push esi }
    __asm { call FallenHead }
    __asm { add esp, 4 }
    __asm { popad }
    __asm { jmp oBodyKept }
}

static void WackyHook() {
    WackyHitsHook();
    AmmoHook();
    if (*(u32*)0x796384 == 0x642FF0)
        oPushTurn = (PushTurn_t)PatchSlot((void**)0x796384, hPushTurn);
    else
        Log("wacky: a shove works in another way");
    LimpHook();
    const u8 done[] = { 0x8B, 0x16, 0x8B, 0xCE, 0xFF, 0x92, 0x88, 0x02, 0x00, 0x00 };
    if (!Detour(0x475988, done, 10, (void*)hBodyDone, &oBodyDone)) Log("wacky: heads of other people stay as they are");
    const u8 fell[] = { 0x8B, 0x44, 0x24, 0x2C, 0x8B, 0x4C, 0x24, 0x34 },
             kept[] = { 0x8B, 0x54, 0x24, 0x2C, 0x8B, 0x4C, 0x24, 0x34 };
    if (Ini("headfall", 1) &&
        (!Detour(0x475B3B, fell, 8, (void*)hBodyFell, &oBodyFell) || !Detour(0x475AED, kept, 8, (void*)hBodyKept, &oBodyKept)))
        Log("wacky: heads of those who fall stay as they are");
    if (!PatchCall(0x60EAE3, 0x4E0490, (void*)hThrown)) Log("wacky: a throw works in another way");
    CannonHook();
}
