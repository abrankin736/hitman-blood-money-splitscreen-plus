// Leaning out (cut content, wish of the owner, 29 December; option "Lean around corners", off at first). The level files still
// have 47's two movements for it, and the program still reads Z and C, but nobody asks for them (docs/NOTES.md, "Leaning out").
// Where the game chooses the pose of a standing 47 (guide: ZHM3MovementPrimaryMove::GetActiveAnim, PC 0x62A530) it gets that
// movement instead, forward as far as he is bent furthest, held there, and backward again at the movement's own speed. The game
// blends poses by itself. Guards look at his head (guide: GetVisionPos), so they see him as soon as his head is out, no sooner.
// The point both cameras follow (guide: GetFocalPoint, PC 0x50BBD0, asked by nobody else) goes along with his head.
// Hold Z or C; on the controller hold LB and push the left stick to that side.
static struct {
    float u;  // 0 upright, 1 as far as it goes
    int side;  // -1 left, 1 right: which way he is bent
    float left[3];  // his left, level with the ground
    LONG frame;
    int time;
    bool calm;  // he stood when LB went down: then it leans at once, else it may become a tap (the map)
    float off;  // how far he still has to turn to face the way he looks
} g_lean[MAXP + 1];

static u8* g_leanAnim[2];
static LONG g_leanOf = -1;
static const float LEAN_ON = 0.4f;  // so far the stick has to go

// he drags somebody, is dead, holds on to something, or sneaks
static bool LeanNever(u8* geom) {
    return (*(u32*)(geom + 0x3D8) & (0x800 | 0x400 | 0x60200)) || geom[0x7C0] ||
           ((bool(__fastcall*)(void*, void*, int))0x5EC8E0)(geom, 0, 1);
}

static bool LeanMay(int i) {
    return Opt(O_LEAN) && i >= 1 && i <= g_n && P[i].geom && !g_naming && !Paused() && !InvOpen(i) && !HasMap(i) && !InMove(i) &&
           Fit(i) && !(*(u32*)(P[i].geom + 0x3D8) & 0x200) && !LeanNever(P[i].geom);  // 0x200: controls are locked
}

static bool LeanButton(int i) {  // LB held; a tap is the map
    Pad& p = PadOf(i);
    const u32 b = Mine(p, P_LB);
    if (!p.on || !(p.now & b)) return false;
    for (int k = 0; k < 18; k++)
        if ((b & 1u << k) && (g_lean[i].calm || GetTickCount() - p.since[k] >= 250)) return true;
    return false;
}

static int LeanWant(int i) {
    if (!LeanMay(i)) return 0;
    if (LeanButton(i)) {
        const float x = PadOf(i).lx;
        if (fabsf(x) > LEAN_ON) return x < 0 ? -1 : 1;
    }
    if (i == 1 && KeysHere()) {
        const bool l = (GetAsyncKeyState('Z') & 0x8000) != 0, r = (GetAsyncKeyState('C') & 0x8000) != 0;
        if (l != r) return l ? -1 : 1;
    }
    return 0;
}

// input.h: he stands still meanwhile, the stick only says which way
static bool LeanStill(int i) { return LeanMay(i) && (LeanButton(i) || LeanWant(i)); }

static void LeanFind() {
    if (g_leanOf == g_changes) return;
    g_leanOf = g_changes;
    g_leanAnim[0] = g_leanAnim[1] = 0;
    u8* m = *(u8**)0x9AB398;  // guide: Animation::Manager; number of movements at +4
    if (!m || !Readable(m, 8)) return;
    for (int i = 0, n = *(int*)(m + 4); i < n; i++) {
        u8* q = ((u8 * (__cdecl*)(int))0x588FA0)(i);
        if (!q || !Readable(q, 0x40)) break;
        const char* w = *(const char**)(q + 0x3C);
        if (!Readable((void*)w, 32)) continue;
        if (!strcmp(w, "anim:Hero/Hero#Lean_Out_Left")) g_leanAnim[0] = q;
        if (!strcmp(w, "anim:Hero/Hero#Lean_Out_Right")) g_leanAnim[1] = q;
    }
    Log("lean: movements %p and %p", g_leanAnim[0], g_leanAnim[1]);
}

// How far his head goes to the side and down, every third frame of the movement (measured on his head bone, run le1, M04).
// Furthest in frame 36; after 60 he comes up again.
static const float LEAN_PEAK = 36;

static float LeanAt(const float* t, float u) {
    const float x = min(1.0f, max(0.0f, u)) * 12;
    const int k = min(11, (int)x);
    return t[k] + (t[k + 1] - t[k]) * (x - k);
}

static float LeanSide(float u) {
    static const float T[13] = { 0, 1.5f, 4.8f, 10, 17, 21, 23.4f, 26.5f, 29.2f, 31.3f, 32.7f, 33.2f, 33.4f };
    return LeanAt(T, u);
}

static float LeanDown(float u) {
    static const float T[13] = { 0, .6f, 1.9f, 4.6f, 10, 13, 15.4f, 18.1f, 20.8f, 23.1f, 24.6f, 25.3f, 25.8f };
    return LeanAt(T, u);
}

// how far there is room for his head: 1 as far as he likes
static float LeanRoom(int i, int side) {
    float at[3], hit[3], most = 1;
    WorldPos(P[i].geom, at);
    at[1] += 150;
    const float *l = g_lean[i].left, full = LeanSide(1), way = (full + 25) * -side;
    for (u32 mask : { 0x40u, 0x20u })
        if (Blocked(at, l[0] * way, 0, l[2] * way, mask, hit)) {
            const float d = sqrtf((hit[0] - at[0]) * (hit[0] - at[0]) + (hit[2] - at[2]) * (hit[2] - at[2]));
            most = min(most, max(0.0f, (d - 25) / full));
        }
    return most;
}

// He faces the way he looks before he leans, or "left" would be some other side: with a controller his body stays turned the
// way he walked last. Done where the game works out his next place and direction (guide: ZHM3MovementPrimaryMove::Move, PC
// 0x62A790).
typedef void(__fastcall* LeanMove_t)(u8*, void*, const float*, const float*, float*, float*, float*);
static LeanMove_t oLeanMove;

static void __fastcall hLeanMove(u8* t, void* e, const float* m0, const float* p0, float* m1, float* p1, float* speed) {
    oLeanMove(t, e, m0, p0, m1, p1, speed);
    if (!Opt(O_LEAN)) return;
    u8* geom = *(u8**)(t + 0x38);
    const int i = IndexOf(geom);
    if (!i) return;
    auto& L = g_lean[i];
    const Pad& p = PadOf(i);
    if (!p.on || !(p.now & Mine(PadOf(i), P_LB))) L.calm = !(*(u32*)(geom + 0x3D8) & 0x1E01F);
    L.off = 0;
    if (!LeanWant(i)) return;
    const float* c = CamXf(i);  // rows: along the view, up, right; his own first row points behind him
    if (c[0] * c[0] + c[2] * c[2] < 0.01f) return;
    float a = atan2f(-c[2], -c[0]) - atan2f(m1[2], m1[0]);
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    const float most = 12 * max(0.0f, min(0.1f, (*(int*)(*(u8**)0x81F820 + 0x48) - L.time) / 1024.0f)),
                turn = max(-most, min(most, a)), co = cosf(turn), si = sinf(turn);
    L.off = a - turn;
    for (int k = 0; k < 9; k += 3) {
        const float x = m1[k], z = m1[k + 2];
        m1[k] = x * co - z * si;
        m1[k + 2] = x * si + z * co;
    }
}

typedef float(__fastcall* Pose_t)(u8*, void*, u8**, const float*, const float*, const float*, const float*, int*);
static Pose_t oPose;

static float __fastcall hPose(u8* t, void* e, u8** anim, const float* m0, const float* p0, const float* m1, const float* p1,
                              int* ctl) {
    const float r = oPose(t, e, anim, m0, p0, m1, p1, ctl);
    if (!Opt(O_LEAN)) return r;
    u8* geom = *(u8**)(t + 0x38);
    const int i = IndexOf(geom);
    if (!i) return r;
    LeanFind();
    auto& L = g_lean[i];
    const int now = *(int*)(*(u8**)0x81F820 + 0x48);
    const float dt = max(0.0f, min(0.1f, (now - L.time) / 1024.0f));
    if (g_frame - L.frame > 3) L.u = 0;  // he did something else meanwhile
    L.frame = g_frame;
    L.time = now;
    const bool other = (*(u32*)(geom + 0x3D8) & 0x1E01F) || LeanNever(geom);  // or walks
    int want = other ? 0 : LeanWant(i);
    L.left[0] = m1[6], L.left[1] = 0, L.left[2] = m1[8];
    if (want && L.u <= 0) {
        L.side = want;
        static int said;
        if (fabsf(L.off) <= 0.5f && said++ < 40)
            Log("lean: player %d to the %s, room %.2f", i, want < 0 ? "left" : "right", LeanRoom(i, want));
    }
    float to = want && want == L.side ? LeanRoom(i, want) : 0;
    if (to < 0.25f || fabsf(L.off) > 0.5f) to = 0;
    u8* q = g_leanAnim[L.side > 0];
    if (!q) return r;
    const int frames = *(short*)(q + 4) - 1;
    if (frames < LEAN_PEAK) return r;
    const float step = dt * 25 / LEAN_PEAK;
    L.u = L.u < to ? min(to, L.u + step) : max(to, L.u - step);
    if (other) L.u = 0;
    if (L.u <= 0) return r;
    *anim = q;
    *ctl &= ~0x8000;  // guide: ANIMCON_Mirror, set after a shot with a long weapon (GetActiveAnimStand)
    static const int log = Ini("leanlog", 0);
    if (log) {
        int n;
        float at[3];
        float* b = BonesOf(geom, n);
        if (b && n > HEAD)
            WorldPos(geom, at),
                Log("lean: p%d bent %.2f, frame %.1f, head %.1f %.1f %.1f, left %.2f %.2f", i, L.u, L.u * LEAN_PEAK,
                    b[HEAD * 12 + 9], b[HEAD * 12 + 10], b[HEAD * 12 + 11], L.left[0], L.left[2]);
    }
    return L.u * LEAN_PEAK / frames;
}

typedef void(__fastcall* Focal_t)(u8*, void*, float*);
static Focal_t oFocal;

static void __fastcall hFocal(u8* geom, void* e, float* p) {
    oFocal(geom, e, p);
    const int i = Opt(O_LEAN) ? IndexOf(geom) : 0;
    if (!i) return;
    const auto& L = g_lean[i];
    if (L.u <= 0 || g_frame - L.frame > 3) return;
    const float s = LeanSide(L.u) * -L.side;
    p[0] += L.left[0] * s;
    p[2] += L.left[2] * s;
    if (((bool(__fastcall*)(void*, void*))(*(void***)geom)[0x540 / 4])(geom, 0)) p[1] -= LeanDown(L.u);  // first person
}

static void LeanHook() {
    void **a = (void**)0x7932CC, **b = (void**)(VT_HITMAN + 0x31C), **c = (void**)0x7932BC;
    const bool ok = (u32)*a == 0x62A530 && (u32)*c == 0x62A790 && (u32)*b == 0x50BBD0;
    if (ok)
        oPose = (Pose_t)PatchSlot(a, hPose), oFocal = (Focal_t)PatchSlot(b, hFocal),
        oLeanMove = (LeanMove_t)PatchSlot(c, hLeanMove);
    Log("lean: %s", ok ? "ready" : "the game's functions differ");
}
