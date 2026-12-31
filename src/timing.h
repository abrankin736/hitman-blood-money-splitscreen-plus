// The same timing at every frame rate.

// Some things of the original count frames instead of time. The faster the PC, the slower a disguise is seen through, the sooner
// a lock gives way and a guard calms down, and the farther a throw goes. Option "Game timing" (Bug fixes): these things run as
// they do at 30 or at 60 frames a second, whatever the PC manages. At exactly that rate nothing is different from the original.
// The places, each one read in the PC program:
//   0x5BD197  clothes checked ten times a second, but with the length of one frame as the step
//   0x60EECD  picking a lock: one try per frame
//   0x63DF7C  a guard's alarm fades by 0.0002 per frame
//   0x5EB82D  where guards aim follows a running 47 by a fifth per frame
//   0x60E513  a throw: how far the thing moves in its first frame, 30 * length + 0.125. The 0.125 is there however short the
//             frame is, so as a speed it is 30 + 0.125 * frames a second: 34 at 30, 37.5 at 60, 48 at 144 (the guide measured
//             the Steam version at 144 and found just that). Here (30 + 0.125 * rate) * length, and nothing is added
//   0x5F7472  how dark it is around 47 is followed by a tenth per frame (0x5F7539: the same for his noise and posture)
//   0x5BA8F0  things that fall hurt by the distance they moved in one frame
// "Original" puts the game's own bytes back.
// frames: how many frames at the chosen rate the last one was worth
static float g_tick = 1 / 60.0f, g_throwBy = 37.5f, g_nothing = 0, g_calm = .9998f, g_aimBy = .2f, g_darkBy = .1f, g_frames = 1;
static int g_rate;  // 0: as the game does it

static int GameRate() { return g_rate; }

struct Site {
    u32 at;
    int n;
    u8 was[9];
    float* by;  // which number of ours
    // what stands there now: 0 = fld (then room is filled up), 1 = fmul, 2 = not a number: ja becomes jg (fixes.h), 3 = fadd
    int kind;
    bool ok, on;
};

static Site g_site[] = {
    { 0x5BD197, 8, { 0xA1, 0x20, 0xF8, 0x81, 0x00, 0xD9, 0x40, 0x50 }, &g_tick, 0 },
    { 0x63DF7C, 6, { 0xD8, 0x0D, 0x50, 0x5F, 0x79, 0x00 }, &g_calm, 1 },
    { 0x5EB82D, 6, { 0xD8, 0x0D, 0xE8, 0xFE, 0x75, 0x00 }, &g_aimBy, 1 },
    { 0x5EB843, 6, { 0xD8, 0x0D, 0xE8, 0xFE, 0x75, 0x00 }, &g_aimBy, 1 },
    { 0x5EB852, 6, { 0xD8, 0x0D, 0xE8, 0xFE, 0x75, 0x00 }, &g_aimBy, 1 },
    { 0x60E513, 6, { 0xD8, 0x0D, 0x10, 0x88, 0x76, 0x00 }, &g_throwBy, 1 },
    { 0x60E51E, 6, { 0xD8, 0x05, 0x38, 0x8A, 0x76, 0x00 }, &g_nothing, 3 },
    { 0x5F7472, 6, { 0xD8, 0x0D, 0x30, 0x5E, 0x75, 0x00 }, &g_darkBy, 1 },
    { 0x5F7539, 6, { 0xD8, 0x0D, 0x30, 0x5E, 0x75, 0x00 }, &g_darkBy, 1 },
    { 0x6AF099, 2, { 0x77, 0x04 }, 0, 2 },
};

static void SiteTo(Site& s, bool on) {
    if (!s.ok || s.on == on) return;
    u8 b[9];
    memcpy(b, s.was, sizeof b);
    if (on && s.kind == 2)
        b[0] = 0x7F;
    else if (on) {
        memset(b, 0x90, sizeof b);
        b[0] = s.kind ? 0xD8 : 0xD9;
        b[1] = s.kind == 1 ? 0x0D : 0x05;
        *(u32*)(b + 2) = (u32)s.by;
    }
    DWORD o;
    if (!VirtualProtect((void*)s.at, s.n, PAGE_EXECUTE_READWRITE, &o)) return;
    memcpy((void*)s.at, b, s.n);
    VirtualProtect((void*)s.at, s.n, o, &o);
    FlushInstructionCache(GetCurrentProcess(), (void*)s.at, s.n);
    s.on = on;
}

// test (fps=30): no more pictures a second than that
static void TestFps() {
    static const int fps = Ini("fps", 0);
    static LARGE_INTEGER last, f;
    if (fps < 1) return;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER now;
    for (;;) {
        QueryPerformanceCounter(&now);
        const double left = 1000.0 / fps - (now.QuadPart - last.QuadPart) * 1000.0 / f.QuadPart;
        if (left <= 0) break;
        Sleep(left > 3 ? 1 : 0);
    }
    last = now;
}

static void TimingFrame() {  // once a frame
    TestFps();
    static const int RATE[] = { 0, 30, 60 };
    g_rate = RATE[max(0, min(2, OptNum(O_FIXTIME)))];
    for (auto& s : g_site) SiteTo(s, s.kind == 2 ? Opt(O_FIXBEST) : g_rate != 0);
    if (!g_rate) return;
    float dt = *(float*)(Sys() + 0x50);
    if (!(dt >= 0)) dt = 0;
    g_frames = min(4.0f, dt * g_rate);
    g_tick = 1.0f / g_rate;
    g_throwBy = 30 + .125f * g_rate;
    g_calm = powf(.9998f, g_frames);
    g_aimBy = 1 - powf(.8f, g_frames);
    g_darkBy = 1 - powf(.9f, g_frames);
}

// picking a lock: as many tries as the chosen rate has frames, the rest is kept for the next time
static bool __fastcall hPickTry(u8* t, void* e) {
    auto once = (bool(__fastcall*)(u8*, void*))0x606330;
    if (!g_rate) return once(t, 0);
    static float owed[MAXP + 1];
    float& o = owed[IndexOf(*(u8**)(t + 0x10))];
    o = min(4.0f, o + g_frames);
    while (o > .999f) {
        o -= 1;
        if (once(t, 0)) {
            o = 0;
            return true;
        }
    }
    return false;
}

static bool(__fastcall* oFallHurts)(u8*, void*, u8*, u32);

static bool __fastcall hFallHurts(u8* t, void* e, u8* whom, u32 part) {
    float& by = *(float*)(t + 0x40);
    const float was = by;
    if (g_rate && g_frames > .05f) by /= g_frames;
    bool r = oFallHurts(t, 0, whom, part);
    by = was;
    return r;
}

static void TimingHook() {
    int n = 0;
    for (auto& s : g_site) n += s.ok = !memcmp((void*)s.at, s.was, s.n);
    static const u8 fall[] = { 0x81, 0xEC, 0xA0, 0x00, 0x00, 0x00 };
    bool pick = PatchCall(0x60EECD, 0x606330, (void*)hPickTry),
         hurt = Detour(0x5BA8F0, fall, 6, (void*)hFallHurts, (void**)&oFallHurts);
    Log("timing: %d of %d places, lock %s, falling things %s", n, (int)(sizeof g_site / sizeof *g_site), pick ? "yes" : "NO",
        hurt ? "yes" : "NO");
}
