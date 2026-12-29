// Test loudlog=1: the volumes of the game's groups of sounds (effects, voices, music ...) whenever one of them changes, and what
// the mission's music really plays at. Group: its own volume +0x24, with its masters' +0x30, name +0x3C. Sound: volume +0x12C,
// two factors +0xE8 and +0xEC, group +0x6C; 0x4C7160 multiplies them all (0 to 100).
static void LoudWatch(u8* t, void* src) {
    static int on = Ini("loudlog", 0);
    static DWORD at;
    if (!on || GetTickCount() - at < 250) return;
    at = GetTickCount();

    static struct {
        u8* g;
        float own, all, pitch;
    } seen[64];

    static float master = -1;
    static u8 *who, *cam;
    u8 *w = *(u8**)(t + 0x5050), *k = *(u8**)(t + 0x5054);
    if (w != who || k != cam) {
        who = w, cam = k;
        int n = 0;
        for (int i = 1; i <= MAXP; i++)
            if (w && P[i].geom == w) n = i;
        const float *L = (float*)(t + 0x5038), *c = CamXf(1) + 9;
        Log("loud: the listener is %p (player %d), camera %p '%s'; he hears from %.0f %.0f %.0f, camera of player 1 %.0f %.0f %.0f",
            w, n, k, k && Readable(k, 64) ? GeomName(k) : "-", L[0], L[1], L[2], c[0], c[1], c[2]);
    }
    if (*(float*)(t + 0x50B4) != master) Log("loud: master %.2f", master = *(float*)(t + 0x50B4));
    typedef u32(__fastcall * Run_t)(void*, void*, void*);
    void** vt = *(void***)src;
    u32 run[8] = {};
    ((Run_t)vt[0x50 / 4])(src, 0, run);
    int all = 0;
    for (u32 ref = ((Run_t)vt[0x60 / 4])(src, 0, run); run[0] && all < 3000; ref = ((Run_t)vt[0x60 / 4])(src, 0, run)) {
        all++;
        u8* s = ((u8 * (__fastcall*)(void*, void*, u32))0x45B1C0)(Engine(), 0, ref);
        u8* g = s ? *(u8**)(s + 0x6C) : 0;
        if (!g || !Readable(g, 0x4C)) continue;
        const float own = *(float*)(g + 0x24), pitch = *(float*)(g + 0x28), sum = *(float*)(g + 0x30);
        for (auto& k : seen) {
            if (k.g && k.g != g) continue;
            if (!k.g || fabsf(k.own - own) > 0.02f || fabsf(k.all - sum) > 0.02f || fabsf(k.pitch - pitch) > 100) {
                const char* name =
                    (const char*)((u8 * (__fastcall*)(void*, void*, u32))(*(void***)t)[0x58 / 4])(t, 0, *(u32*)(g + 0x3C));
                Log("loud: group %p '%.24s' own %.2f, with masters %.2f, pitch %.0f%s", g,
                    name && Readable((u8*)name, 24) ? name : "?", own, sum, pitch, k.g ? "" : " (new)");
                k.g = g, k.own = own, k.all = sum, k.pitch = pitch;
            }
            break;
        }
    }
}

// once for every piece of the mission's music, and what it is played at
static void LoudPiece(u8* c, const char* const* names) {
    static int on = Ini("loudlog", 0);
    static u8* was;
    static LONG level = -1;
    if (!on) return;
    const int piece = *(int*)(c + 0x1ABC);
    u8* s = *(int*)(c + 0x170) == 1 && piece ? ((u8 * (__stdcall*)(u32))0x45B1C0)(*(u32*)(c + 0x160)) : 0;
    if (level != g_changes && g_frame % 60 == 0) {
        int n = 0;
        for (int i = 1; i < 63; i++) {
            const u32 id = *(u32*)(c + 0xA8C + 0x40 * i);  // of its definition, volume +0x27
            void* sys = *(void**)(Sys() + 0xB0C);
            u8* p = id && sys ? ((u8 * (__fastcall*)(void*, void*, u32))(*(void***)sys)[0x58 / 4])(sys, 0, id) : 0;
            if (!p || !Readable(p, 0x2C)) continue;
            Log("loud: piece %d '%s' has volume %d", i, names[i], (int)*(signed char*)(p + 0x27));
            n++;
        }
        if (n) level = g_changes;
    }
    static float loud;
    const float now = s ? ((float(__fastcall*)(void*, void*))0x4C7160)(s, 0) : 0;
    if (!s || (s == was && (fabsf(now - loud) < 0.05f || g_frame % 30))) return;
    was = s, loud = now;
    Log("loud: piece %d '%s' plays at %.1f: volume %d, factors %.2f %.2f", piece, piece > 0 && piece < 63 ? names[piece] : "-",
        now, *(signed char*)(s + 0x12C), *(float*)(s + 0xE8), *(float*)(s + 0xEC));
}
