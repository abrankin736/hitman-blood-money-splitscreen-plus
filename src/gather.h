// A safe place beside player 1, for new players and for the rescue button (F9, or both sticks held in for a second on any
// controller: everybody comes to player 1).
// The line test is the one the game uses before a death scene to see whether the floor is level (guide:
// ZHitman3::IsDeathSequenceAreaGroundLevelPlane; PC 0x5F2D80, slot 0x264 of the root group).
struct Line {
    float from[3], dir[3], hit[3], rest[24];
};  // guide: COLI, 0x68 bytes

// mask (guide: ECollisionMask): 0x40 stops the hero, 0x20 stops sight
static bool Blocked(const float* from, float x, float y, float z, u32 mask, float* hit) {
    Line l;
    memset(&l, 0, sizeof l);
    ((void(__fastcall*)(void*, void*))0x4283F0)(&l, 0);
    memcpy(l.from, from, 12);
    l.dir[0] = x;
    l.dir[1] = y;
    l.dir[2] = z;
    u8* root = *(u8**)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0x90);
    bool r = ((bool(__fastcall*)(void*, void*, Line*, int, u32, u32, int, int))(*(void***)root)[0x264 / 4])(root, 0, &l, 0, mask,
                                                                                                            0x200002, 1, 1);
    if (r && hit) memcpy(hit, l.hit, 12);
    return r;
}

static bool FloorAt(float x, float y, float z, float* h) {  // floor at about this height, also a step to each side
    static const float D[5][2] = { { 0, 0 }, { 30, 0 }, { -30, 0 }, { 0, 30 }, { 0, -30 } };
    for (int k = 0; k < 5; k++) {
        float a[3] = { x + D[k][0], y + 60, z + D[k][1] }, hit[3];
        if (!Blocked(a, 0, -120, 0, 0x40, hit) && !Blocked(a, 0, -120, 0, 0x20, hit)) return false;
        if (!k) *h = hit[1];
    }
    return true;
}

// px, pz: where he would like to stand, seen from player 1 (or from another place). False: no good place, so to = player 1's own
static bool Beside(int who, float px, float pz, float* to, const float* from = 0) {
    float a[3];
    if (from)
        memcpy(a, from, 12);
    else
        WorldPos(P[1].geom, a);
    memcpy(to, a, 12);
    float len = sqrtf(px * px + pz * pz);
    if (len < 40) {
        px = 120;
        pz = 0;
        len = 120;
    }
    for (int k = 0; k < 24; k++) {
        float w = k / 8 * 0.2f + 0.0f, s = 1 - w, t = (k % 8 + 1) / 2 * (k % 2 ? 1 : -1) * 0.785398f,
              x = (px * cosf(t) - pz * sinf(t)) * s, z = (px * sinf(t) + pz * cosf(t)) * s, d = len * s, h;
        bool free = true;
        for (int i = 2; i <= g_n; i++)
            if (i != who) {
                float b[3];
                WorldPos(P[i].geom, b);
                if (fabsf(b[1] - a[1]) < 150 &&
                    (b[0] - a[0] - x) * (b[0] - a[0] - x) + (b[2] - a[2] - z) * (b[2] - a[2] - z) < 55 * 55)
                    free = false;
            }
        if (!free) continue;
        float o = 35 / d;
        for (float up : { 50.0f, 110.0f })
            for (u32 mask : { 0x40u, 0x20u }) {
                float f[3] = { a[0] + x * o, a[1] + up, a[2] + z * o };
                if (Blocked(f, x * (1 - o) * 1.2f, 0, z * (1 - o) * 1.2f, mask, 0)) free = false;
            }
        if (!free || !FloorAt(a[0] + x, a[1], a[2] + z, &h)) continue;
        to[0] = a[0] + x;
        to[1] = h + 2;
        to[2] = a[2] + z;
        if (k) Log("player %d stands elsewhere beside player 1 (try %d)", who, k + 1);
        return true;
    }
    Log("player %d: no room beside player 1, same place", who);
    return false;
}

static volatile int g_call;  // the player who asks for it (0: nobody)
static void MovePlayer(int i, const float* to);
static int State(u8* p);

// the game's window is in front
static bool KeysHere() {
    DWORD id = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &id);
    return id == GetCurrentProcessId();
}

// Where everybody last stood on a floor. The rescue button brought all to where player 1 is, also while he jumped from a balcony
// or hung on a pipe: they appeared in mid-air (audit of 25 December; may be report 66). And who was saved on a ladder came back
// beside it without holding on.
static float g_stood[MAXP + 1][3];
static LONG g_stoodOf[MAXP + 1], LevelNo();

static void StoodFrame() {
    static DWORD last;
    DWORD now = GetTickCount();
    if (now - last < 300 || g_n < 2) return;
    last = now;
    for (int i = 1; i <= g_n; i++) {
        if (State(P[i].geom) > 7) continue;
        float w[3], h;
        WorldPos(P[i].geom, w);
        if (FloorAt(w[0], w[1], w[2], &h) && fabsf(h - w[1]) < 40) memcpy(g_stood[i], w, 12), g_stoodOf[i] = LevelNo();
    }
}

// Out of the level (players, 28 December: the swap coin put them behind the closed gate of M00, they fell without end and had to
// be
// called back by the rescue button). Whoever falls and has nothing at all below him, neither for a 47 nor for the eye, is put
// back to
// where he last stood firmly: for a second at the same height, so not on the floor that let him through. fallback=0: off.
static void FallBack() {
    static int on = Ini("fallback", 1);

    static struct {
        LONG level;
        float was[3], firm[3];
        int still, falls;
    } f[MAXP + 1];

    static DWORD last;
    const DWORD now = GetTickCount();
    if (!on || now - last < 250) return;
    last = now;
    for (int i = 1; i <= g_n; i++) {
        auto& q = f[i];
        float w[3], h;
        WorldPos(P[i].geom, w);
        if (q.level != LevelNo()) memset(&q, 0, sizeof q), q.level = LevelNo();
        const float down = q.was[1] - w[1];
        q.still =
            fabsf(down) < 6 && State(P[i].geom) <= 6 && FloorAt(w[0], w[1], w[2], &h) && fabsf(h - w[1]) < 40 ? q.still + 1 : 0;
        if (q.still >= 4) memcpy(q.firm, w, 12);
        const float top[3] = { w[0], w[1] + 40, w[2] };
        const bool falls = down > 60 && down < 3000 && !Blocked(top, 0, -8000, 0, 0x40, 0) && !Blocked(top, 0, -8000, 0, 0x20, 0);
        q.falls = falls ? q.falls + 1 : 0;
        memcpy(q.was, w, 12);
        if (q.falls < 3 || (!q.firm[0] && !q.firm[2])) continue;
        q.falls = 0;
        Log("player %d falls out of the level at %.0f %.0f %.0f: back to %.0f %.0f %.0f", i, w[0], w[1], w[2], q.firm[0],
            q.firm[1], q.firm[2]);
        const float to[3] = { q.firm[0], q.firm[1] + 2, q.firm[2] };
        MovePlayer(i, to);
        memcpy(q.was, to, 12);
    }
}

// only while he climbs or jumps; else 0
static const float* Stood(int i) { return State(P[i].geom) > 7 && g_stoodOf[i] == LevelNo() ? g_stood[i] : 0; }

static void Gather() {
    // test: drop=s, then rescue=s
    static int drop = Ini("drop", 0);
    if (drop && g_n > 3 && (int)(GetTickCount() - g_botStart) > drop * 1000) {
        drop = 0;
        float a[3];
        WorldPos(P[1].geom, a);
        a[1] -= 1000;
        MovePlayer(4, a);
        Log("test: player 4 is put under the map");
    }
    static int test = Ini("rescue", 0);
    if (test && g_n > 1 && (int)(GetTickCount() - g_botStart) > test * 1000) {
        test = 0;
        g_call = 1;
    }
    static bool down;
    bool now = g_n > 1 && KeysHere() && (GetAsyncKeyState(VK_F9) & 0x8000);
    if (now && !down) g_call = 1;
    down = now;
    if (!g_call) return;
    int by = g_call;
    g_call = 0;
    if (g_n < 2) return;
    Log("player %d calls everybody to player 1", by);
    static const int PLACE[5][2] = { { 0, 0 }, { 0, 0 }, { 1, 0 }, { 0, -1 }, { 1, -1 } };
    // guide: EHM3MovementControllers; up to 7 = walking, falling
    for (int i = 2; i <= g_n; i++) {
        int s = State(P[i].geom);
        float w[3], to[3];
        WorldPos(P[i].geom, w);
        if (s > 7) {
            Log("  player %d is busy (state %d), stays where he is", i, s);
            continue;
        }
        if (const float* a = Stood(1)) {
            if (i == 2)
                Log("  player 1 is climbing (state %d): to where he last stood, %.0f %.0f %.0f", State(P[1].geom), a[0], a[1],
                    a[2]);
            Beside(i, PLACE[i][0] * 100.0f, PLACE[i][1] * 100.0f, to, a);
        } else
            Beside(i, PLACE[i][0] * 100.0f, PLACE[i][1] * 100.0f, to);
        MovePlayer(i, to);
        Log("  player %d from %.0f %.0f %.0f (state %d) to %.0f %.0f %.0f", i, w[0], w[1], w[2], s, to[0], to[1], to[2]);
    }
}
