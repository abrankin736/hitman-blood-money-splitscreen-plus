// The templates all models are built from (points, corners, bones) lie in ordinary memory; the game names every piece by a number
// (table 0x8C2E08, 0xA000 entries, filled in 0x469200; the first [0x8EAE0C] are from the file and never change, the rest are made
// while playing: lamps, paths, sounds). Reported by the owner: a thin line from the mouth of every 47 at once, always in the same
// direction,
// not from anybody else: one point of a shared template pulled far away would look just like that. So a copy of all of it is made
// when the players appear, and a thread of our own compares it round and round, about 40 MB a second.
// meshwatch=0: off, 1 (usual): says what changed, 2: also puts it back. meshtest=1: changes one number after 12 s, to see that it
// is noticed.
static const u32 PIECES = 0xA000;

static struct Span {
    u8 *at, *was;
    u32 len;
} g_span[96];

static volatile int g_spans;
static CRITICAL_SECTION g_meshCs;
static bool g_meshReady;
static u32 g_meshSet;
static int g_meshRound;

static struct MeshName {
    u8* at;
    u32 id;
} g_named[PIECES];

static int g_namedN;

static struct {
    u8 *at, *was;
    u32 now;
    DWORD since;
} g_meshDoubt[64];

static int g_meshDoubts;
static u32 g_meshLive[64];
static int g_meshLiveN;

static void MeshForget() {
    if (!g_meshReady) return;
    EnterCriticalSection(&g_meshCs);
    for (int k = 0; k < g_spans; k++) VirtualFree(g_span[k].was, 0, MEM_RELEASE);
    if (g_spans) Log("templates: let go after %d rounds", g_meshRound);
    g_spans = g_meshDoubts = g_meshLiveN = 0;
    g_meshSet = 0;
    LeaveCriticalSection(&g_meshCs);
}

static int MeshPiece(u8* at) {
    int a = 0, b = g_namedN - 1;
    while (a < b) {
        int m = (a + b + 1) / 2;
        if (g_named[m].at <= at)
            a = m;
        else
            b = m - 1;
    }
    return a;
}

// nobody knows where the last piece ends: what lies behind it belongs to something else (fin5, ex2)
static void MeshSay(u8* at, u8* was) {
    static int said;
    int a = MeshPiece(at);
    if (a + 1 >= g_namedN || said++ > 80) return;
    MeshName& n = g_named[a];
    u32* h = (u32*)n.at;
    Log("TEMPLATE CHANGED: piece %lx +%lx (%lu bytes): %08lx -> %08lx, as numbers %g -> %g; the piece starts %08lx %08lx %08lx %08lx",
        n.id, (u32)(at - n.at), a + 1 < g_namedN ? (u32)(g_named[a + 1].at - n.at) : 0, *(u32*)was, *(u32*)at, *(float*)was,
        *(float*)at, h[0], h[1], h[2], h[3]);
}

// Some pieces are alive (blinking lamps, moving points). Damage stays: only what is still changed in the same way after four
// seconds is reported; a piece whose numbers go on changing or change back is left alone from then on. So are colours (both
// numbers opaque and light): small pictures of the display.

static bool MeshIsLive(u32 id) {
    for (int k = 0; k < g_meshLiveN; k++)
        if (g_meshLive[k] == id) return true;
    return false;
}

static void MeshAlive(u32 id) {
    if (g_meshLiveN < 64 && !MeshIsLive(id)) {
        g_meshLive[g_meshLiveN++] = id;
        Log("templates: piece %lx is alive, not watched", id);
    }
}

static void MeshDiffers(u8* at, u8* was, int on) {
    u32 id = g_named[MeshPiece(at)].id, now = *(u32*)at;
    if (MeshIsLive(id)) {
        *(u32*)was = now;
        return;
    }
    float old = fabsf(*(float*)was);
    if ((now >> 24 >= 0x80 && *(u32*)was >> 24 >= 0x80 && (now & 0xFFFFFF) >= 0x808080) || ((now ^ *(u32*)was) & 0xFFFFFF) == 0 ||
        !(old > 1e-5f && old < 1e7f)) {
        MeshAlive(id);
        *(u32*)was = now;
        return;
    }
    for (int k = 0; k < g_meshDoubts; k++) {
        auto& d = g_meshDoubt[k];
        if (d.at != at) continue;
        if (d.now != now) {
            MeshAlive(id);
            *(u32*)was = now;
            d = g_meshDoubt[--g_meshDoubts];
            return;
        }
        if (GetTickCount() - d.since < 4000) return;
        MeshSay(at, was);
        if (on == 2)
            *(u32*)at = *(u32*)was;
        else
            *(u32*)was = now;
        d = g_meshDoubt[--g_meshDoubts];
        return;
    }
    if (g_meshDoubts < 64) g_meshDoubt[g_meshDoubts++] = { at, was, now, GetTickCount() };
}

static bool MeshCompare(Span& s, u32 o, u32 l, int on) {
    __try {
        if (!memcmp(s.at + o, s.was + o, l)) return true;
        for (u32 k = o; k + 4 <= o + l; k += 4)
            if (*(u32*)(s.at + k) != *(u32*)(s.was + k)) MeshDiffers(s.at + k, s.was + k, on);
        return true;
    } __except (1) { return false; }
}

static void MeshBack() {
    __try {
        for (int k = 0; k < g_meshDoubts; k++)
            if (*(u32*)g_meshDoubt[k].at == *(u32*)g_meshDoubt[k].was) {
                MeshAlive(g_named[MeshPiece(g_meshDoubt[k].at)].id);
                g_meshDoubt[k--] = g_meshDoubt[--g_meshDoubts];
            }
    } __except (1) { g_meshDoubts = 0; }
}

static DWORD WINAPI MeshThread(void* v) {
    int on = (int)v;
    for (int k = 0;; Sleep(6)) {
        EnterCriticalSection(&g_meshCs);
        static u32 from;
        if (k >= g_spans) {
            k = 0, from = 0, g_meshRound++;
            MeshBack();
        }
        if (g_spans) {
            Span& s = g_span[k];
            u32 l = min(s.len - from, 262144u);
            if (!MeshCompare(s, from, l, on))
                s.len = from;
            else
                from += l;
            if (from >= s.len) k++, from = 0;
        }
        LeaveCriticalSection(&g_meshCs);
    }
}

static void MeshTake() {
    static u8* p[PIECES];
    int n = 0;
    u32 top = min(*(u32*)0x8EAE0C, PIECES);
    for (u32 i = 1; i < top; i++) {
        u8* q = ((u8**)0x8C2E08)[i];
        if ((u32)q > 0x10000 && (u32)q < 0xFFF00000 && !((u32)q & 3)) g_named[n++] = { q, i };
    }
    g_namedN = n;
    if (n < 10) return;
    qsort(g_named, n, sizeof *g_named, [](const void* a, const void* b) {
        u8 *x = ((MeshName*)a)->at, *y = ((MeshName*)b)->at;
        return x < y ? -1 : x > y;
    });
    u32 bytes = 0;
    int spans = 0, bad = 0;
    for (int i = 0; i < n && spans < 96;) {
        MEMORY_BASIC_INFORMATION m;
        u8* a = g_named[i].at;
        if (!VirtualQuery(a, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
            bad++;
            i++;
            continue;
        }
        u8* end = (u8*)m.BaseAddress + m.RegionSize;
        int j = i;
        while (j + 1 < n && g_named[j + 1].at < end && g_named[j + 1].at - g_named[j].at < 0x200000) j++;
        u32 len = (u32)((j + 1 < n && g_named[j + 1].at < end ? g_named[j].at + 64 : min(end, g_named[j].at + 4096)) - a) & ~3;
        if (bytes + len > 160 << 20) break;
        u8* c = (u8*)VirtualAlloc(0, len, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!c) break;
        memcpy(c, a, len);
        g_span[spans++] = { a, c, len };
        bytes += len;
        if (len > 1 << 20) Log("templates: %lu KB at %p, %d pieces", len >> 10, a, j - i + 1);
        i = j + 1;
    }
    g_spans = spans;
    Log("templates: %d pieces, %d areas, %lu KB are watched, %d not readable", n, spans, bytes >> 10, bad);
}

static void MeshWatch() {  // once a frame
    static int on = Ini("meshwatch", 1), test = Ini("meshtest", 0), since;
    if (!on || g_n < 2 || !g_draw) {
        since = 0;
        return;
    }
    if (++since < 60) return;
    if (!g_meshReady) {
        InitializeCriticalSection(&g_meshCs);
        g_meshReady = true;
        CreateThread(0, 0, MeshThread, (void*)on, 0, 0);
    }
    if (!g_meshSet) {
        g_meshSet = 1;
        EnterCriticalSection(&g_meshCs);
        MeshTake();
        LeaveCriticalSection(&g_meshCs);
    }
    if (test && g_spans && GetTickCount() - g_botStart > 12000) {
        test = 0;
        Span& w = g_span[0];
        u32 o = w.len / 2 & ~3;
        Log("templates: test, a number is changed after %d rounds", g_meshRound);
        *(float*)(w.at + o) += 1;
    }
}
