// Test only (heapcheck=, off unless set in splitscreen.ini): makes faults with memory show at once instead of now and then. All
// memory of the game comes from one place (0x446510) and goes back through one place (0x4465E0; resized only at 0x4602BC, by
// 0x446840).
// heapcheck=1: what is given back is filled with DD and kept for a while. Whoever still uses it stumbles over the address
// DDDDDDDD, whoever writes to it is told when it really goes. Behind every piece stand 8 bytes that nobody may touch.
// heapcheck=2: fresh memory is filled with CD. At the first start fresh memory is empty, after a restart it holds what was there
// before. 3: both. heaphold=: how many MB are kept (160).
struct HeapLive {
    u8* p;
    u32 size, made[4];
};

struct HeapGone {
    u8* p;
    u32 size, made[4], gone[10];
    DWORD at;
    LONG frame;
};

static const u32 HLIVE = 1 << 20, HGONE = 1 << 18, HTAIL = 0xFDFDFDFD;
static HeapLive* g_hl;
static HeapGone* g_hg;
static u32 g_hgIn, g_hgOut, g_hgBytes, g_hlN, g_heapMode, g_heapMax, g_heapUnknown, g_heapLate, g_heapPast, g_heapTwice;
static CRITICAL_SECTION g_heapLock;
static u32 g_modFrom, g_modTo;
typedef void*(__cdecl* HeapNew_t)(u32, u32);
typedef void(__cdecl* HeapDel_t)(void*);
typedef void(__fastcall* HeapSize_t)(void*, void*, void*, u32);
static HeapNew_t oHeapNew;
static HeapDel_t oHeapDel;
static HeapSize_t oHeapSize;

static u32 HeapHash(void* p) {
    u32 h = (u32)p >> 3;
    h ^= h >> 15;
    h *= 0x9E3779B1;
    return (h ^ h >> 13) & (HLIVE - 1);
}

static HeapLive* HeapFind(void* p) {
    for (u32 k = HeapHash(p); g_hl[k].p; k = (k + 1) & (HLIVE - 1))
        if (g_hl[k].p == p) return &g_hl[k];
    return 0;
}

static void HeapDrop(HeapLive* e) {
    u32 k = (u32)(e - g_hl), j = k;
    for (;;) {
        g_hl[k].p = 0;
        for (;;) {
            j = (j + 1) & (HLIVE - 1);
            if (!g_hl[j].p) {
                g_hlN--;
                return;
            }
            u32 h = HeapHash(g_hl[j].p);
            if (k <= j ? (k < h && h <= j) : (k < h || h <= j)) continue;
            break;
        }
        g_hl[k] = g_hl[j];
        k = j;
    }
}

static void HeapFrom(u32* s, u32* to, int n) {
    int c = 0;
    NT_TIB* t = (NT_TIB*)NtCurrentTeb();
    for (int i = 0; i < 260 && c < n && s + i < (u32*)t->StackBase; i++) {
        u32 v = s[i];
        if (!(v >= 0x401010 && v < 0x750000) && !(v >= g_modFrom + 16 && v < g_modTo)) continue;
        u8* p = (u8*)v;
        if (p[-5] == 0xE8 || (p[-2] == 0xFF && (p[-1] & 0xF8) == 0xD0) || (p[-3] == 0xFF && (p[-2] & 0xF8) == 0x50) ||
            (p[-6] == 0xFF && (p[-5] & 0xF8) == 0x90))
            to[c++] = v;
    }
    while (c < n) to[c++] = 0;
}

static void HeapText(char* t, int size, const u32* v, int n) {
    *t = 0;
    for (int i = 0; i < n && v[i]; i++)
        sprintf_s(t + strlen(t), size - strlen(t), v[i] >= g_modFrom && v[i] < g_modTo ? " mod+%lx" : " %lx",
                  v[i] >= g_modFrom && v[i] < g_modTo ? v[i] - g_modFrom : v[i]);
}

static void HeapTold(const char* what, u8* p, u32 size, const u32* made, const u32* gone, u32 off, u32 val) {
    char a[120], b[200];
    HeapText(a, sizeof a, made, 4);
    HeapText(b, sizeof b, gone, 10);
    Log("HEAP %s: piece %p, %lu bytes, at +%lx stands %lx. Made by%s. Given back by%s", what, p, size, off, val, a, b);
}

static void HeapTail(HeapLive* e, const u32* gone) {
    u32* t = (u32*)(e->p + e->size);
    for (int k = 0; k < 2; k++) {
        u32 v;
        memcpy(&v, (u8*)t + k * 4, 4);
        if (v != HTAIL) {
            if (g_heapPast++ < 40) HeapTold("WRITTEN PAST THE END", e->p, e->size, e->made, gone, e->size + k * 4, v);
            memcpy((u8*)t + k * 4, &HTAIL, 4);
            return;
        }
    }
}

static void HeapOut() {
    HeapGone& g = g_hg[g_hgOut++ & (HGONE - 1)];
    g_hgBytes -= g.size;
    if (g_heapMode & 1) {
        u32 *d = (u32*)g.p, n = g.size / 4;
        for (u32 k = 0; k < n; k++)
            if (d[k] != 0xDDDDDDDD) {
                if (g_heapLate++ < 60) {
                    HeapTold("WRITTEN AFTER IT WAS GIVEN BACK", g.p, g.size, g.made, g.gone, k * 4, d[k]);
                    Log("   given back in frame %ld, %lu ms ago", g.frame, GetTickCount() - g.at);
                }
                break;
            }
    }
    oHeapDel(g.p);
}

static void* __cdecl hHeapNew(u32 size, u32 kind) {
    if (size > 0x30000000) return oHeapNew(size, kind);
    EnterCriticalSection(&g_heapLock);
    while (g_hgBytes > g_heapMax || (size > 0x400000 && g_hgBytes > g_heapMax / 2)) HeapOut();
    u8* p = (u8*)oHeapNew(size + 8, kind);
    if (p) {
        if (g_heapMode & 2) memset(p, 0xCD, size);
        memcpy(p + size, &HTAIL, 4);
        memcpy(p + size + 4, &HTAIL, 4);
        HeapLive* e = HeapFind(p);
        if (!e && g_hlN < HLIVE * 3 / 4) {
            u32 k = HeapHash(p);
            while (g_hl[k].p) k = (k + 1) & (HLIVE - 1);
            e = &g_hl[k];
            g_hlN++;
        }
        if (e) {
            e->p = p;
            e->size = size;
            HeapFrom((u32*)_AddressOfReturnAddress(), e->made, 4);
        }
    }
    LeaveCriticalSection(&g_heapLock);
    return p;
}

static HeapGone* HeapHeld(u32 a) {
    if (!g_hg) return 0;
    for (u32 k = g_hgIn; k != g_hgOut; k--) {
        HeapGone& g = g_hg[(k - 1) & (HGONE - 1)];
        if (a - (u32)g.p < g.size + 8) return &g;
    }
    return 0;
}

static void __cdecl hHeapDel(void* p) {
    if (!p) return;
    EnterCriticalSection(&g_heapLock);
    HeapLive* e = HeapFind(p);
    if (!e) {
        g_heapUnknown++;
        HeapGone* g = (g_heapMode & 1) && Asked(p, 4) && *(u32*)p == 0xDDDDDDDD ? HeapHeld((u32)p) : 0;
        if (g && g->p == p) {
            if (g_heapTwice++ < 40) {
                u32 now[10];
                HeapFrom((u32*)_AddressOfReturnAddress(), now, 10);
                HeapTold("GIVEN BACK TWICE", g->p, g->size, g->made, g->gone, 0, 0);
                HeapTold("   the second time", g->p, g->size, g->made, now, 0, 0);
            }
            LeaveCriticalSection(&g_heapLock);
            return;
        }
        LeaveCriticalSection(&g_heapLock);
        oHeapDel(p);
        return;
    }
    HeapLive was = *e;
    u32 by[10];
    HeapFrom((u32*)_AddressOfReturnAddress(), by, 10);
    HeapTail(&was, by);
    HeapDrop(e);
    if (!(g_heapMode & 1)) {
        LeaveCriticalSection(&g_heapLock);
        oHeapDel(p);
        return;
    }
    memset(p, 0xDD, was.size);
    if (g_hgIn - g_hgOut >= HGONE) HeapOut();
    HeapGone& g = g_hg[g_hgIn++ & (HGONE - 1)];
    g.p = was.p;
    g.size = was.size;
    memcpy(g.made, was.made, 16);
    memcpy(g.gone, by, 40);
    g.at = GetTickCount();
    g.frame = g_frame;
    g_hgBytes += g.size;
    while (g_hgBytes > g_heapMax && g_hgIn - g_hgOut > 1) HeapOut();
    LeaveCriticalSection(&g_heapLock);
}

// a resized piece is no longer watched
static void __fastcall hHeapSize(void* m, void* d, void* p, u32 size) {
    EnterCriticalSection(&g_heapLock);
    if (HeapLive* e = HeapFind(p)) HeapDrop(e);
    LeaveCriticalSection(&g_heapLock);
    oHeapSize(m, d, p, size);
}

static void HeapAll(const char* when) {
    if (!g_heapMode) return;
    EnterCriticalSection(&g_heapLock);
    u32 none[10] = {};
    for (u32 k = 0; k < HLIVE; k++)
        if (g_hl[k].p) HeapTail(&g_hl[k], none);
    Log("heap %s: %lu pieces in use, %lu kept back (%lu MB), %lu not ours; past the end %lu, after giving back %lu, twice %lu",
        when, g_hlN, g_hgIn - g_hgOut, g_hgBytes >> 20, g_heapUnknown, g_heapPast, g_heapLate, g_heapTwice);
    LeaveCriticalSection(&g_heapLock);
}

static void HeapWhere(const char* reg, u32 a) {
    if (!g_heapMode) return;
    if (HeapGone* g = HeapHeld(a)) {
        HeapTold("the crash:", g->p, g->size, g->made, g->gone, a - (u32)g->p, 0);
        Log("   %s points there; given back in frame %ld, %lu ms ago", reg, g->frame, GetTickCount() - g->at);
        return;
    }
    for (u32 k = 0; k < HLIVE; k++)
        if (g_hl[k].p && a - (u32)g_hl[k].p < g_hl[k].size) {
            char t[120];
            HeapText(t, sizeof t, g_hl[k].made, 4);
            Log("   %s: +%lx in a piece of %lu bytes in use, made by%s", reg, a - (u32)g_hl[k].p, g_hl[k].size, t);
            return;
        }
}

static void HeapCrash(CONTEXT* c) {
    if (!g_heapMode) return;

    const struct {
        const char* n;
        u32 v;
    } r[] = { { "eax", c->Eax }, { "ebx", c->Ebx }, { "ecx", c->Ecx }, { "edx", c->Edx },
              { "esi", c->Esi }, { "edi", c->Edi }, { "ebp", c->Ebp } };

    for (auto& x : r) HeapWhere(x.n, x.v);
}

// The makers' own recorder of what is pressed (RecordFile in the game's ini) sets 500 MB aside at its first picture (0x45231D),
// which is more than there is beside us. recblock=30: only so many MB.
// Slot 0x130 of the system object: (what, how long, number, source file, line). One caller of the finished game has no file name.
typedef int(__fastcall* Recorder_t)(void*, void*, void*, int, int, const char*, int);
static Recorder_t oRecorder;

static int __fastcall hRecorder(void* t, void* e, void* what, int n, int kind, const char* file, int line) {
    static LONG many[32];
    static DWORD first;
    const DWORD me = GetCurrentThreadId();
    if (!first) first = me;
    if (me != first) return 0;  // it was not made for two at once; the clock is asked from a second thread as well
    if (kind >= 0 && kind < 32 && !many[kind]++)
        Log("test: recorder, number %d: %d bytes, %s %d", kind, n, file ? file : "-", line);
    u32 &from = *(u32*)((u8*)t + 0x1654), &to = *(u32*)((u8*)t + 0x1658);
    const u32 was = from ? to - from : 0;
    const int r = oRecorder(t, e, what, n, kind, file ? file : "", line);
    // SaveRecordRuntime leaves out how long each entry is, so nothing can read its file. Written here as at the end of a game
    static FILE* out;
    if (Ini("reckeep", 0) && !out) fopen_s(&out, "rec_kept.rec", "wb");
    if (out && from && to > from + was) fwrite((void*)(from + was), 1, to - from - was, out), fflush(out);
    return r;
}

static void RecorderRoom() {
    const u32 mb = (u32)Ini("recblock", 0);
    if (!mb) return;
    for (u32 at : { 0x45231Eu, 0x45233Cu }) {
        DWORD was;
        if (*(u32*)at != 500000000 || !VirtualProtect((void*)at, 4, PAGE_EXECUTE_READWRITE, &was)) return;
        *(u32*)at = mb << 20;
        VirtualProtect((void*)at, 4, was, &was);
    }
    oRecorder = (Recorder_t)PatchSlot((void**)0x75EEDC, (void*)hRecorder);
    Log("test: the recorder gets %lu MB", mb);
}

static void HeapHook() {
    RecorderRoom();
    g_heapMode = Ini("heapcheck", 0);
    if (!g_heapMode) return;
    g_heapMax = Ini("heaphold", 160) << 20;
    InitializeCriticalSection(&g_heapLock);
    g_hl = (HeapLive*)VirtualAlloc(0, HLIVE * sizeof(HeapLive), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    g_hg = (HeapGone*)VirtualAlloc(0, HGONE * sizeof(HeapGone), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!g_hl || !g_hg) {
        g_heapMode = 0;
        Log("heap check: NO room");
        return;
    }
    auto* nt = (IMAGE_NT_HEADERS*)((u8*)g_self + ((IMAGE_DOS_HEADER*)g_self)->e_lfanew);
    g_modFrom = (u32)g_self + nt->OptionalHeader.BaseOfCode;
    g_modTo = g_modFrom + nt->OptionalHeader.SizeOfCode;
    static const u8 mk[] = { 0x53, 0x56, 0x8B, 0x74, 0x24, 0x0C }, dl[] = { 0x8B, 0x0D, 0xC8, 0xF8, 0x81, 0x00 },
                    sz[] = { 0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0 };
    bool c = Detour(0x446840, sz, 6, (void*)hHeapSize, (void**)&oHeapSize),
         a = c && Detour(0x446510, mk, 6, (void*)hHeapNew, (void**)&oHeapNew),
         b = a && Detour(0x4465E0, dl, 6, (void*)hHeapDel, (void**)&oHeapDel);
    Log("heap check %lu: %s, %lu MB kept back", g_heapMode, b ? "on" : "FAILED", g_heapMax >> 20);
}
