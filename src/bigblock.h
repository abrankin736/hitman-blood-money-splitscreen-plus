// The two big pieces of a level always find room.

// Whenever a level starts, also after a restart, the game takes two blocks in one piece each: the whole zip of the mission (up to
// 52 MB, M00; 0x42A999) and all its textures (up to 96 MB, M11; guide: ZEngineDataBase::InstallTextureBuffer).
// 0x44D28F takes them, 0x44D322 gives them back, and nobody looks whether there was any memory. A 32-bit program has 2 GB of
// addresses. After a while hundreds of MB are free, but in pieces, and the block does not fit any more. Then the game writes to
// address 4 and is gone (run key_contracts of 25 December, M06: 93 MB wanted, largest piece 126 MB before the level was left).
// So the room for both is set aside when the program starts, while the addresses are still in one piece, and nobody else gets it.
// Both are given back about a second later; the room stays ours, 160 MB of addresses but no memory. Off: bigblock=0.
static const u32 BIG_FROM = 28 << 20;  // the largest .PRM, the next in size, has 23.9 MB (M09)

static struct {
    u32 size;
    u8* at;
    volatile LONG used;
} g_big[2] = { { 56 << 20 }, { 104 << 20 } };

static void BigReserve() {  // from DllMain: before anything else spreads out
    for (auto& b : g_big) b.at = (u8*)VirtualAlloc(0, b.size, MEM_RESERVE | MEM_TOP_DOWN, PAGE_READWRITE);
}

static u32 LargestFree() {
    MEMORY_BASIC_INFORMATION m;
    SIZE_T most = 0;
    for (u8* a = 0; VirtualQuery(a, &m, sizeof m) == sizeof m && a + m.RegionSize > a; a += m.RegionSize)
        if (m.State == MEM_FREE && m.RegionSize > most) most = m.RegionSize;
    return (u32)most;
}

// Test bigsplit=N: from the second level on no free piece is larger than N MB. With 88 in M06 and bigblock=0 that is the crash.
static void BigSplit() {
    static int mb = Ini("bigsplit", 0), n;
    if (!mb || n++ < 2) return;
    int cuts = 0;
    MEMORY_BASIC_INFORMATION m;
    for (u8* a = 0; cuts < 200 && VirtualQuery(a, &m, sizeof m) == sizeof m && a + m.RegionSize > a;) {
        if (m.State == MEM_FREE && m.RegionSize > (SIZE_T)mb << 20) {
            u8* cut = (u8*)(((u32)m.BaseAddress + ((u32)(mb - 1) << 20)) & ~0xFFFF);
            if (VirtualAlloc(cut, 0x10000, MEM_RESERVE, PAGE_NOACCESS)) {
                cuts++;
                a = cut;
                continue;
            }
        }
        a += m.RegionSize;
    }
    Log("big block: test, free memory cut in %d places", cuts);
}

static void* __stdcall hBigTake(HANDLE heap, DWORD flags, SIZE_T n) {
    if (n < BIG_FROM) return HeapAlloc(heap, flags, n);
    static int on = Ini("bigblock", 1);
    BigSplit();
    u32 most = LargestFree();
    void* p = 0;
    for (auto& b : g_big) {
        if (p || !on || !b.at || n > b.size || InterlockedExchange(&b.used, 1)) continue;
        p = VirtualAlloc(b.at, n, MEM_COMMIT, PAGE_READWRITE);
        if (!p) InterlockedExchange(&b.used, 0);
    }
    bool own = p != 0;
    if (!p) p = HeapAlloc(heap, flags, n);
    Log("big block: %lu KB wanted, largest free piece %lu KB: %s", (u32)(n >> 10), most >> 10,
        !p    ? "NOT THERE, the game will crash"
        : own ? "from the room set aside"
              : "from the game's memory");
    return p;
}

static BOOL __stdcall hBigGive(HANDLE heap, DWORD flags, void* p) {
    for (auto& b : g_big)
        if (p && p == b.at) {
            VirtualFree(b.at, b.size, MEM_DECOMMIT);
            InterlockedExchange(&b.used, 0);
            Log("big block: %lu MB room is free again", b.size >> 20);
            return TRUE;
        }
    return HeapFree(heap, flags, p);
}

static void BigHook() {
    static const u8 take[] = { 0xFF, 0x15, 0x40, 0x10, 0x75, 0 }, give[] = { 0xFF, 0x15, 0x44, 0x10, 0x75, 0 };
    u8 *a = (u8*)0x44D28F, *b = (u8*)0x44D322;
    bool ok = !memcmp(a, take, 6) && !memcmp(b, give, 6);
    if (ok) {
        auto put = [](u8* at, void* f) {
            DWORD o;
            VirtualProtect(at, 6, PAGE_EXECUTE_READWRITE, &o);
            at[0] = 0xE8;
            *(u32*)(at + 1) = (u32)f - (u32)at - 5;
            at[5] = 0x90;
            VirtualProtect(at, 6, o, &o);
            FlushInstructionCache(GetCurrentProcess(), at, 6);
        };
        put(b, (void*)hBigGive);
        put(a, (void*)hBigTake);
    }
    Log("big block: room set aside: %s and %s, hooks: %s", g_big[0].at ? "yes" : "NO", g_big[1].at ? "yes" : "NO",
        ok ? "yes" : "NO");
}
