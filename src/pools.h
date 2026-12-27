// The game has six stores of a fixed size for small things that come and go (guide: ZPoolAllocator, poolallocator.h; list
// 0x8ABB10, how many 0x8ABB08): events to come (16 KB), controllers of sounds (17 KB), who is in which room (32 KB), moves being
// played (32 KB), items (96 KB), marks in animations (34 KB).
// They were measured out for one 47. When one is full the game gets nothing and works on with it. +0 used, +4 most ever used, +8
// name, +0xC memory, +0x10 size, +0x14 list of the free pieces (at the end of the memory). 0x44C430 takes, 0x44C5C0 gives back,
// 0x44C600 empties all when a level is left.
struct Pool {
    u32 used, most;
    const char* name;
    u8* mem;
    u32 size;
    u8* free_;
};

typedef void*(__fastcall* PoolTake_t)(Pool*, void*, u32);
static PoolTake_t oPoolTake;
static int g_poolFull[32];

static int PoolCount() { return min(32, *(u8*)0x8ABB08); }

static Pool* PoolAt(int k) { return ((Pool**)0x8ABB10)[k]; }

static const char* PoolName(Pool* p) {
    const char* c = Readable(p->name, 8) ? strstr(p->name, "::") : 0;
    return c ? p->name : "?";
}

static void* __fastcall hPoolTake(Pool* p, void* e, u32 n) {
    void* r = oPoolTake(p, e, n);
    if (!r)
        for (int k = 0; k < PoolCount(); k++)
            if (PoolAt(k) == p && g_poolFull[k]++ < 20) {
                Log("STORE FULL: %s, %lu of %lu bytes used, %lu wanted", PoolName(p), p->used, p->size, n);
                LogStack(&r);
            }
    return r;
}

// free pieces: how long, where. Together with what is used that has to be everything (-2: the list is broken)
static int PoolFree(Pool* p, int& pieces) {
    int sum = 0;
    pieces = 0;
    u32* end = (u32*)(p->mem + p->size);
    for (u32* f = (u32*)p->free_; f < end && pieces < 4000; f += 2) {
        if (!Readable(f, 8)) return -1;
        if (f[1] < (u32)p->mem || f[1] + f[0] > (u32)end) return -2;
        sum += f[0];
        pieces++;
    }
    return sum;
}

static void PoolLine(const char* when) {
    char t[700] = "";
    for (int k = 0; k < PoolCount(); k++)
        if (Pool* p = PoolAt(k)) {
            char n[24];
            strncpy_s(n, PoolName(p), 15);
            int pieces, left = PoolFree(p, pieces);
            sprintf_s(t + strlen(t), sizeof t - strlen(t), "%s%s %lu/%lu of %lu, free %d in %d%s%s", k ? " | " : "", n, p->used,
                      p->most, p->size, left, pieces,
                      p->size && (left < 0 || left + p->used + pieces * 8 != p->size) ? " DOES NOT ADD UP" : "",
                      g_poolFull[k] ? " (WAS FULL)" : "");
        }
    Log("stores %s: %s", when, t);
}

static void PoolFrame() {
    static DWORD at;
    DWORD now = GetTickCount();
    if (now - at < 5000) return;
    at = now;
    static u32 told[32];
    bool more = false;
    for (int k = 0; k < PoolCount(); k++)
        if (Pool* p = PoolAt(k))
            if (p->most > told[k] + p->size / 20)
                more = true, told[k] = p->most;
            else if (p->most < told[k])
                told[k] = p->most;
    if (more) PoolLine("now");
}

// With four players there are four times the items and moves, and the items store was already 78 % full in the opera with one
// weapon each. So each gets three times the room, at the one moment when the game itself empties them all: when a level is left
// (call at 0x45E3B6).
// A piece given back later than that belongs to the store as it was before: it is dropped, because the game would enter it in the
// new list as free.
typedef void(__fastcall* PoolGive_t)(Pool*, void*, u8*);
static PoolGive_t oPoolGive;
static int g_poolLate;

static void __fastcall hPoolGive(Pool* p, void* e, u8* at) {
    if (at && (at <= p->mem || at >= p->mem + p->size)) {
        if (g_poolLate++ < 40) {
            Log("stores: a piece comes back too late: %p, %s", at, PoolName(p));
            LogStack(&at);
        }
        return;
    }
    oPoolGive(p, e, at);
}

static bool PoolGrow() {
    static bool done;
    if (done || !Ini("stores", 1)) return false;
    done = true;
    for (int k = 0; k < PoolCount(); k++)
        if (Pool* p = PoolAt(k)) {
            u8* m = (u8*)VirtualAlloc(0, p->size * 3, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (m) p->mem = m, p->size *= 3;
        }
    Log("stores: three times the room");
    return true;
}

static void __cdecl hPoolReset() {
    PoolGrow();
    ((void(__cdecl*)())0x44C600)();
}

// The very first level, when the game is started straight into one (tests, a shortcut with a mission): nothing is in the stores
// yet. A Dance with the Devil with four rifle cases filled the small one and crashed (run list_M11).
static void PoolFirst() {
    if (!PoolCount()) return;
    for (int k = 0; k < PoolCount(); k++)
        if (Pool* p = PoolAt(k))
            if (p->used || !p->size) return;
    if (PoolGrow()) ((void(__cdecl*)())0x44C600)();
}

static void PoolHook() {
    static const u8 back[] = { 0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0 };
    bool a = Detour(0x44C5C0, back, 6, (void*)hPoolGive, (void**)&oPoolGive),
         b = a && PatchCall(0x45E3B6, 0x44C600, (void*)hPoolReset);
    Log("stores: enlarged when a level is left: %s, late pieces dropped: %s", b ? "yes" : "NO", a ? "yes" : "NO");
    static const u8 want[] = { 0x8B, 0x41, 0x10, 0x56, 0x8B, 0x74, 0x24, 0x08 };
    Log("stores: watched: %s", Detour(0x44C430, want, 8, (void*)hPoolTake, (void**)&oPoolTake) ? "yes" : "NO");
}

// Copies with leftovers of the old level in them (report 23, the crash after a restart). The other players are copies of player
// 1, and with him the game copies the things attached to him, called events: his marker on the map and others (guide:
// ZGEOM::CopyEvent, CopyData; PC 0x4E8080, slot 0x48).
// For most of them "copy the values" does nothing (PC 0x57B600): in the original nobody ever copies a 47, and what comes from the
// mission file is filled in by the loader. So the copy keeps what lay in that memory before (guide: ZEventBuffer::AllocEventRam;
// PC 0x4610C0). At the first start that is nothing.
// After a restart it is whatever was there in the level before: a number of a map sign that does not exist (0x6633F8), a
// reference to nobody (0x57C81D). Found with heapcheck=2 (hh2, hh3). Now this memory is always empty. eventzero=0: as before.
typedef u8*(__fastcall* EventRam_t)(void*, void*, u32);
static EventRam_t oEventRam;

// +0x22: its size, just entered by the function itself
static u8* __fastcall hEventRam(void* t, void* e, u32 size) {
    u8* p = oEventRam(t, e, size);
    static int zero = Ini("eventzero", 1);
    unsigned short head = *(unsigned short*)(p + 0x22);
    if (g_copying) {
        g_eventsNew++;
        bool dirty = false;
        for (u32 k = 0; k + 4 <= size && !dirty; k += 4) dirty = (k == 0x20 ? *(unsigned short*)(p + k) : *(u32*)(p + k)) != 0;
        if (dirty) g_eventsDirty++;
    }
    if (zero) {
        memset(p, 0, (size + 3) & ~3);
        *(unsigned short*)(p + 0x22) = head;
    }
    return p;
}

static void EventRamHook() {
    static const u8 want[] = { 0x53, 0x56, 0x8B, 0x74, 0x24, 0x0C };
    Log("events: empty memory: %s", Detour(0x4610C0, want, 6, (void*)hEventRam, (void**)&oEventRam) ? "yes" : "NO");
}

// Test (eventlog=1, best with eventzero=0): what kind of sign a copied marker on the map would have been. The game has a table of
// a few dozen kinds; anything else reads far beside it.
static Void1_t oMapMark;

static void __fastcall hMapMark(u8* t, void* e) {
    if (g_copying)
        Log("map marker %p of a copy: kind %lx%s", t, *(u32*)(t + 0x38),
            *(u32*)(t + 0x38) > 200 ? "  WOULD READ FAR OUTSIDE THE TABLE" : "");
    oMapMark(t, e);
}

static void MapMarkHook() {
    void** s = (void**)(0x79F834 + 0x3C);
    if (Ini("eventlog", 0) && (u32)*s == 0x6638F0) oMapMark = (Void1_t)PatchSlot(s, hMapMark);
}
