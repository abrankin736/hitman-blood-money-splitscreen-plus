// New models are copied into two buffers shared by everything that is drawn (points and corner numbers). The game reserves a
// piece (0x4714F0, 0x471950) and then locks the WHOLE buffer (0x48FDA0: Lock(0, 0, .., 0)) to fill it. Windows' own Direct3D
// waits for the graphics card
// there, DXVK copies the whole buffer afterwards (0x48FD40: Unlock): with four views 8 % and 26 % of the drawing time. Now only
// the reserved piece is locked, wherever the lock directly follows the reservation. rangelock=0: as before, 1: always, -1
// (usual): with DXVK. locklog=1: a line every 5 s.
// index buffers look the same: Lock, Unlock and GetDesc sit in the same places
struct Vb {
    IDirect3DVertexBuffer9* b;
    u8* at;
    u32 len;
};

static struct {
    Vb* v;
    u32 from, len;
} g_part[8];

static u32 g_newFrom[2], g_newLen[2];
static int g_rangeLock;
static LONG g_vbWritten;  // goes up whenever the game has written into one of them (scopes.h)

static struct {
    double lock, unlock;
    int full, part, again, frees;
    unsigned __int64 bytes;
    u32 from[40];
    int n[40];
} g_ls;

static double Ms();

// Pieces only pay with DXVK (measured in one and the same fight, ab=: 34 -> 52 fps); Windows' own Direct3D charges so much for
// every single lock that it gets slower (26 -> 23 fps). DXVK = a d3d9.dll that does not come from the Windows folder. Under
// Proton (Steam Deck) it does come from there, and some versions copy the whole buffer whatever was asked for. So there it is
// measured: 8 pieces of 4 KB against the whole buffer 8 times.
static bool PiecesPay(IDirect3DVertexBuffer9* like) {
    IDirect3DDevice9* d = 0;
    IDirect3DVertexBuffer9* b = 0;
    if (!like || FAILED(like->GetDevice(&d)) || !d) return false;
    double ms[2] = {};
    if (SUCCEEDED(d->CreateVertexBuffer(8 << 20, D3DUSAGE_WRITEONLY, 0, D3DPOOL_DEFAULT, &b, 0)) && b) {
        for (int k = -2; k < 16; k++) {  // the first two do not count
            const bool part = (k & 1) != 0;
            const double t = Ms();
            void* p = 0;
            if (SUCCEEDED(b->Lock(part ? 4096 * (k + 2) : 0, part ? 4096 : 0, &p, 0))) b->Unlock();
            if (k >= 0) ms[part] += Ms() - t;
        }
        b->Release();
    }
    d->Release();
    Log("Direct3D: 8 pieces take %.2f ms, 8 whole buffers %.2f ms", ms[1], ms[0]);
    return ms[0] > .5 && ms[1] * 4 < ms[0];
}

static bool Dxvk(IDirect3DVertexBuffer9* like) {
    static int is = -1;
    if (is < 0) {
        HMODULE m = GetModuleHandleA("d3d9.dll");
        if (!m) return false;
        char p[MAX_PATH] = "", w[MAX_PATH] = "";
        GetModuleFileNameA(m, p, MAX_PATH);
        GetWindowsDirectoryA(w, MAX_PATH);
        const bool own = _strnicmp(p, w, strlen(w)) != 0;
        const bool proton = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") || Ini("proton", 0);  // 1: test
        is = proton ? PiecesPay(like) : own;
        Log("Direct3D: %s, buffers are filled %s",
            proton ? "Proton's"
            : own  ? "DXVK"
                   : "Windows' own",
            (g_rangeLock < 0 ? is : g_rangeLock) ? "piece by piece" : "as the game does it");
    }
    return is == 1;
}

static int PartAt(Vb* v) {
    for (int k = 0; k < 8; k++)
        if (g_part[k].v == v) return k;
    for (int k = 0; k < 8; k++)
        if (!g_part[k].v || !g_part[k].v->at) {
            g_part[k] = { v, 0, 0 };
            return k;
        }
    return -1;
}

static void VbFree(Vb* v) {
    if (!v->at) return;
    double t = Ms();
    v->at = 0;
    v->b->Unlock();
    g_vbWritten++;
    g_ls.unlock += Ms() - t;
    g_ls.frees++;
}

static u8* VbLock(Vb* v, u32 from, u32 len, u32 who) {
    int k = PartAt(v);
    bool want = (g_rangeLock < 0 ? Dxvk(v->b) : g_rangeLock != 0) && !(g_abOld & 1) && len && k >= 0;
    // locked already: all of it, or the right piece?
    if (v->at) {
        if (k < 0 || !g_part[k].len || (want && from >= g_part[k].from && from + len <= g_part[k].from + g_part[k].len))
            return v->at;
        VbFree(v);
        g_ls.again++;
        static int log = Ini("locklog", 0), said;
        if (log && said++ < 40)
            Log("locks: %lx takes %lu + %lu while %lu + %lu is still held", who, from, len, g_part[max(k, 0)].from,
                g_part[max(k, 0)].len);
    }
    void* p = 0;
    double t = Ms();
    if (FAILED(v->b->Lock(want ? from : 0, want ? len : 0, &p, 0)) || !p) {
        if (want) {
            want = false;
            p = 0;
            v->b->Lock(0, 0, &p, 0);
        }
    }
    g_ls.lock += Ms() - t;
    v->at = p ? (u8*)p - (want ? from : 0) : 0;
    if (k >= 0) {
        g_part[k].from = from;
        g_part[k].len = want ? len : 0;
    }
    (want ? g_ls.part : g_ls.full)++;
    g_ls.bytes += want ? len : v->len;
    for (int j = 0; j < 40; j++)
        if (g_ls.from[j] == who || !g_ls.from[j]) {
            g_ls.from[j] = who;
            g_ls.n[j]++;
            break;
        }
    return v->at;
}

static u8* __fastcall hLockAll(Vb* v, void*) { return VbLock(v, 0, 0, (u32)_ReturnAddress()); }

static void* __fastcall hUnlock3(Vb* v, void*) {
    VbFree(v);
    return v->b;
}  // the callers go on with the buffer itself

static u8* __fastcall hLockV(Vb* v, void*) {
    u32 l = g_newLen[0];
    g_newLen[0] = 0;
    return VbLock(v, g_newFrom[0], l, (u32)_ReturnAddress());
}

static u8* __fastcall hLockI(Vb* v, void*) {
    u32 l = g_newLen[1];
    g_newLen[1] = 0;
    return VbLock(v, g_newFrom[1], l, (u32)_ReturnAddress());
}

// 0x49EDC9: a moving model is put in place again, once a view. Its piece is described right in the object (esi): +0x18 points,
// +0x1C place, +0x20 bytes a point.
// Some models (a 47's tie) have their points and the light on them in two pieces: the game takes the light's piece, writes the
// points and only then the light. The light's piece had been handed over by then, so the card got the light of the step before:
// black ties (report 40).
// Both pieces are now taken together if they lie side by side, otherwise the light's piece is taken again just before it is
// written (0x49EE44, 0x49EE73). tielock=0: the old fault back.
static int g_tieLock = 1;

static u8* __fastcall LockOwn(Vb* v, u8* o) {
    u32 from = *(u32*)(o + 0x1C), end = from + *(u32*)(o + 0x18) * *(u32*)(o + 0x20);
    u8* p = *(u8**)(o + 4);
    if (g_tieLock && !o[0x30] && p && *(u32*)(p + 0x30)) {
        u32 a = *(u32*)(p + 0x34), b = a + *(u32*)(p + 0x30) * *(u32*)(p + 0x38), lo = min(a, from), hi = max(b, end);
        if (hi - lo <= b - a + end - from + 1024) from = lo, end = hi;
    }
    return VbLock(v, from, end - from, 0x49EDCE);
}

typedef void(__fastcall* Corner_t)(u8*, void*, u8*, u8*, u32, u8*, u32, u32, void*);

static u8* LightPiece(u8* o, u8* out) {
    Vb* v = *(Vb**)(*(u8**)0x909F20 + 0xC);
    if (!g_tieLock) return out;
    u8* at = VbLock(v, *(u32*)(o + 0x1C), *(u32*)(o + 0x18) * *(u32*)(o + 0x20), 0x49EE44);
    return at ? at + *(u32*)(o + 0x1C) : out;
}

static void __fastcall hCorner(u8* o, void* e, u8* out, u8* src, u32 count, u8* lights, u32 n, u32 flags, void* use) {
    ((Corner_t)0x49EB00)(o, e, LightPiece(o, out), src, count, lights, n, flags, use);
}

static void __fastcall hCornerPlain(u8* o, void* e, u8* out, u8* src, u32 count, u8* lights, u32 n, u32 flags, void* use) {
    ((Corner_t)0x49D570)(o, e, LightPiece(o, out), src, count, lights, n, flags, use);
}

static __declspec(naked) void hLockOwn() {
    __asm { mov edx, esi
    jmp LockOwn }
}

// 0x49D2AB: the same for another kind (edi): +0x30 points, +0x34 place, +0x38 bytes a point; esi = points it is about to write,
// 0x28 bytes each.
static u8* __fastcall LockOwn2(Vb* v, u8* o, u32 count) {
    u32 len = *(u32*)(o + 0x30) * *(u32*)(o + 0x38);
    return VbLock(v, *(u32*)(o + 0x34), count * 0x28 <= len ? len : 0, 0x49D2B0);
}

static __declspec(naked) void hLockOwn2() {
    __asm { mov edx, edi
    push esi
    call LockOwn2
    ret }
}

static int g_newNow, g_newFrame;

static void WhoMakes() {
    static int log = Ini("locklog", 0), said;
    if (log < 2) return;
    if (g_newFrame != g_frame) {
        g_newFrame = g_frame;
        g_newNow = 0;
    }
    static DWORD at;
    if (++g_newNow > 30 && g_newNow % 7 == 0 && GetTickCount() - at > 300 && said < 90) {
        at = GetTickCount();
        said++;
        Log("model %d of this frame, view %d", g_newNow, g_pass);
        LogStack(_AddressOfReturnAddress());
    }
}

static u32 __fastcall hNewV(u32* a, void* e, u32 count, u32 stride, void* pool, u32 align) {
    u32 r = ((u32(__fastcall*)(u32*, void*, u32, u32, void*, u32))0x4714F0)(a, e, count, stride, pool, align);
    WhoMakes();
    g_newFrom[0] = a[1];
    g_newLen[0] = a[0] * stride;
    return r;
}

static void __fastcall hNewI(u32* a, void* e, void* list, void* pool, u32 x) {
    ((void(__fastcall*)(u32*, void*, void*, void*, u32))0x471950)(a, e, list, pool, x);
    u32 l = a[3] ? a[1] * 2 : 0;
    if (l) g_newFrom[1] = *(u32*)(a[3] + 4) * 2;
    g_newLen[1] = l;
}

static void VbLine() {  // once a frame
    static int log = Ini("locklog", 0);
    static DWORD at;
    static int frames;
    frames++;
    DWORD now = GetTickCount();
    if (!log || now - at < 5000) return;
    at = now;
    char b[700] = "";
    for (int j = 0; j < 40 && g_ls.from[j]; j++)
        if (strlen(b) < 640) sprintf_s(b + strlen(b), sizeof b - strlen(b), " %lx:%.1f", g_ls.from[j], (float)g_ls.n[j] / frames);
    char s[300] = "";
    for (auto& p : g_part)
        if (p.v && p.v->b) {
            D3DVERTEXBUFFER_DESC d = {};
            p.v->b->GetDesc(&d);
            if (strlen(s) < 220)
                sprintf_s(s + strlen(s), sizeof s - strlen(s), " [type %d, use %lx, pool %d, %lu KB]", d.Type, d.Usage, d.Pool,
                          p.v->len >> 10);
        }
    Log("locks a frame: whole %.1f, pieces %.1f, changed over %.1f; lock %.2f ms, unlock %.2f ms, %.0f KB; from%s; buffers%s",
        (float)g_ls.full / frames, (float)g_ls.part / frames, (float)g_ls.again / frames, g_ls.lock / frames,
        g_ls.unlock / frames, g_ls.bytes / 1024.0 / frames, b, s);
    memset(&g_ls, 0, sizeof g_ls);
    frames = 0;
}

static void VbHook() {
    if (!Ini("vbuf", 1)) return;
    g_rangeLock = Ini("rangelock", -1);
    static const u32 NV[] = { 0x498586, 0x498CC6, 0x498FA6, 0x49CF40, 0x49E2F8, 0x49E5B8,
                              0x49F452, 0x49F591, 0x49F6C6, 0x49FE34, 0x4A0562, 0x4A16AD },
                     LV[] = { 0x498597, 0x498CD7, 0x498FB7, 0x49CF6F, 0x49E309, 0x49E5CB,
                              0x49F468, 0x49F5A1, 0x49F6D6, 0x49FE49, 0x4A057B, 0x4A16BE };
    static const u32
        NI[] = { 0x498723, 0x498D20, 0x498FFD, 0x49D11A, 0x49E352, 0x49E611, 0x49F4B6, 0x49F5EA, 0x49F725, 0x49FF53 },
        LI[] = { 0x498732, 0x498D33, 0x499010, 0x49D129, 0x49E365, 0x49E624, 0x49F4C5, 0x49F5F9, 0x49F737, 0x49FF62 };
    static const u8 lk[] = { 0x8B, 0x41, 0x04, 0x85, 0xC0 }, ul[] = { 0x56, 0x8B, 0xF1, 0x8B, 0x46, 0x04 };
    if (memcmp((void*)0x48FDA0, lk, 5) || memcmp((void*)0x48FD40, ul, 6)) {
        Log("buffer code differs");
        return;
    }
    bool ok = true;
    for (u32 a : NV) ok &= PatchCall(a, 0x4714F0, hNewV);
    for (u32 a : LV) ok &= PatchCall(a, 0x48FDA0, hLockV);
    for (u32 a : NI) ok &= PatchCall(a, 0x471950, hNewI);
    for (u32 a : LI) ok &= PatchCall(a, 0x48FDA0, hLockI);
    ok &= PatchCall(0x49EDC9, 0x48FDA0, hLockOwn);
    ok &= PatchCall(0x49D2AB, 0x48FDA0, hLockOwn2);
    g_tieLock = Ini("tielock", 1);
    ok &= PatchCall(0x49EE44, 0x49EB00, hCorner);
    ok &= PatchCall(0x49EE73, 0x49D570, hCornerPlain);
    if (!ok) Log("buffer calls differ");
    void* o;
    ok = Detour(0x48FDA0, lk, 5, hLockAll, &o) && Detour(0x48FD40, ul, 6, hUnlock3, &o);
    if (!ok) Log("buffer code not changed");
}

// Fair comparison: no two fights are alike, so ab=n (bits: 1 locks, 2 people, 4 holes, 8 memory check, 16 all of them, 32 detail
// levels, 64 a no in WhoseScript) switches between the old and the new way every abms= ms (1000) within one run. The first 200
// ms after a change do not count.
static void AbTest() {
    static int bits = Ini("ab", 0), every = Ini("abms", 1000);
    if (!bits || g_views < 2) return;
    static double last, since;
    static double sum[2];
    static int n[2], turns;
    double now = Ms(), d = now - last;
    last = now;
    int s = g_abOld ? 0 : 1;
    static int which = bits & 16 ? 15 : bits;
    if (now - since > 200 && d < 300) sum[s] += d, n[s]++;
    if (now - since > every) {
        since = now;
        g_abOld = g_abOld ? 0 : which;
        if (!(++turns % 10) && n[0] && n[1]) {
            Log("compare %d: old %.2f ms (%.1f fps), new %.2f ms (%.1f fps), %d and %d frames", bits, sum[0] / n[0],
                n[0] * 1000 / sum[0], sum[1] / n[1], n[1] * 1000 / sum[1], n[0], n[1]);
            sum[0] = sum[1] = 0;
            n[0] = n[1] = 0;
        }
    }
}
