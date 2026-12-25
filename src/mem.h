// Memory at every start of a level (wish of the players: "check for memory leaks on restart"): the same moment every time, so
// that the lines can be compared. What only grows from restart to restart is a leak.
static bool Paused();
static void HeapAll(const char* when);

static void MemLine(const char* when) {
    HeapAll(when);

    struct Counters {
        DWORD cb, faults;
        SIZE_T peakSet, set, q[4], commit, peakCommit;
    } c = { sizeof c };

    typedef BOOL(WINAPI * Mem_t)(HANDLE, void*, DWORD);
    static Mem_t get = (Mem_t)GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32GetProcessMemoryInfo");
    if (get) get(GetCurrentProcess(), &c, sizeof c);
    SIZE_T room = 0, most = 0, used[3] = {};
    MEMORY_BASIC_INFORMATION m;
    for (u8* a = 0; VirtualQuery(a, &m, sizeof m) == sizeof m && a + m.RegionSize > a; a += m.RegionSize) {
        if (m.State == MEM_FREE) {
            room += m.RegionSize;
            if (m.RegionSize > most) most = m.RegionSize;
        } else
            used[m.Type == MEM_PRIVATE ? 0 : m.Type == MEM_MAPPED ? 1 : 2] += m.RegionSize;
    }
    DWORD handles = 0;
    GetProcessHandleCount(GetCurrentProcess(), &handles);
    int live = 0;
    u32 top = 0;
    if (u8* mgr = *(u8**)0x8B90C0)
        if (u8* t = *(u8**)(mgr + 0xC)) {
            top = *(u32*)(t + 8);
            for (u32 k = 0; k < top; k++) live += ((u8 * (__fastcall*)(void*, void*, u32))0x462AD0)(mgr, 0, k + 1) != 0;
        }
    IDirect3DDevice9* d = Device();
    static int n;
    Log("memory %d, %s: in use %lu KB, largest free block %lu MB of %lu MB free, own/mapped/programs %lu/%lu/%lu MB, windows and GDI objects %lu/%lu, handles %lu, game objects %d (list %lu), graphics memory free %lu MB",
        ++n, when, (u32)(c.commit >> 10), (u32)(most >> 20), (u32)(room >> 20), (u32)(used[0] >> 20), (u32)(used[1] >> 20),
        (u32)(used[2] >> 20), GetGuiResources(GetCurrentProcess(), 1), GetGuiResources(GetCurrentProcess(), 0), handles, live,
        top, d ? d->GetAvailableTextureMem() >> 20 : 0);
}

static bool g_memDue;

static void MemFrame() {
    static DWORD since;
    if (!g_memDue || g_n < max(1, g_want) || Paused()) {
        since = 0;
        return;
    }
    DWORD t = GetTickCount();
    if (!since) since = t;
    if (t - since < 3000) return;
    g_memDue = false;
    MemLine("3 s into the mission");
}
