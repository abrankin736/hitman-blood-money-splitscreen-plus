// More bodies that fall by themselves.

// Who is shot falls as his body is pushed (guide: ZRagdollContainer, src/engine/fysix/ragdoll.cpp). There are only so many of
// these at a time: 4 on the console, 12 in the PC version (0x7FD5C8); in a bigger fight the next ones just play an animation.
// Here up to 20 more are lent out when the game's own are all in use. They are kept apart from the game's list, so nothing of
// it is changed; its size of a body is 0x23C, its constructor 0x5700E0.
// A saved game can hold more of them than the option allows now: loading (0x470DDE) does not ask whether there was one and
// would crash, so it always gets one.
typedef u8*(__fastcall* Fall_t)(u8*, void*, int);
typedef void(__fastcall* FallBack_t)(u8*, void*, u8*);
typedef int(__fastcall* FallCount_t)(u8*, void*);
static Fall_t oFall;
static FallBack_t oFallBack;
static FallCount_t oFallCount;

static const int BODYMORE = 20, BODYSIZE = 0x23C;
alignas(16) static u8 g_bodyMore[BODYMORE][BODYSIZE];
static bool g_bodyUsed[BODYMORE], g_bodyMade;

static int BodyMore() { return max(0, min(BODYMORE, OptNum(O_BODIES) - 12)); }

static u8* __fastcall hFall(u8* t, void* e, int drag) {
    const bool load = (u32)_ReturnAddress() == 0x470DE3;
    u8* b = oFall(t, 0, drag);
    if (b || drag & 0xFF) return b;
    for (int i = 0, n = load ? BODYMORE : BodyMore(); i < n; i++)
        if (!g_bodyUsed[i]) {
            if (!g_bodyMade) {
                for (auto& m : g_bodyMore) ((void(__fastcall*)(u8*, void*, int))0x5700E0)(m, 0, 0);
                g_bodyMade = true;
            }
            g_bodyUsed[i] = true;
            static int most;
            if (i >= most) Log("bodies: %d fall at once", 12 + (most = i + 1));
            return g_bodyMore[i];
        }
    return 0;
}

static void __fastcall hFallBack(u8* t, void* e, u8* b) {
    if (b >= g_bodyMore[0] && b < g_bodyMore[0] + sizeof g_bodyMore)
        g_bodyUsed[(b - g_bodyMore[0]) / BODYSIZE] = false;
    else
        oFallBack(t, 0, b);
}

// how many are free: scripts ask before they let somebody fall
static int __fastcall hFallCount(u8* t, void* e) {
    int n = oFallCount(t, 0);
    for (int i = 0; i < BodyMore(); i++) n += !g_bodyUsed[i];
    return n;
}

static void BodiesHook() {
    static const u8 get[] = { 0x8A, 0x44, 0x24, 0x04, 0x84, 0xC0 }, back[] = { 0x8B, 0x51, 0x04, 0x8B, 0x44, 0x24, 0x04 },
                    count[] = { 0x8B, 0x15, 0xC8, 0xD5, 0x7F, 0x00 };
    // giving back comes first: without it none of ours may be lent out
    bool ok = Detour(0x570020, back, 7, (void*)hFallBack, (void**)&oFallBack) &&
              Detour(0x572650, get, 6, (void*)hFall, (void**)&oFall) &&
              Detour(0x56FFE0, count, 6, (void*)hFallCount, (void**)&oFallCount);
    Log("bodies: more than 12 at once %s", ok ? "possible" : "NOT possible");
}
