// Test (leftovers=1): what still points at the people and things of a level after it has been cleared? Before: every pointer the
// mod holds and every object of every player is noted. When the next level is there: which of these notes are still the same,
// and where in the whole program does something still name an object of a player that is gone. Player 1 is the comparison: what
// names him is the game's own habit.
static bool Leftovers() {
    static int on = Ini("leftovers", 0);
    return on != 0;
}

static struct {
    u32 v[160];
    int n;
} g_leftOf[MAXP + 1];

static u32* g_leftCopy;
static u32 g_leftAt, g_leftLen;
static LONG g_leftFor = -1;

static void ModData(u32& at, u32& len) {
    HMODULE m = 0;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (char*)&g_leftAt,
                       &m);
    auto* nt = (IMAGE_NT_HEADERS*)((u8*)m + ((IMAGE_DOS_HEADER*)m)->e_lfanew);
    auto* s = IMAGE_FIRST_SECTION(nt);
    for (int k = 0; k < nt->FileHeader.NumberOfSections; k++)
        if (!memcmp(s[k].Name, ".data", 6)) at = (u32)m + s[k].VirtualAddress, len = s[k].Misc.VirtualSize;
}

static void LeftBefore() {  // the players are still there
    if (!Leftovers() || !g_n) return;
    typedef void(__fastcall * Next_t)(void*, void*, u8**);
    memset(g_leftOf, 0, sizeof g_leftOf);
    for (int i = 1; i <= g_n; i++) {
        auto& q = g_leftOf[i];
        auto add = [&](void* p) {
            if (p && q.n < 160) q.v[q.n++] = (u32)p;
        };
        add(P[i].geom);
        add(P[i].grp);
        add(*(void**)(P[i].geom + 4));
        u8* grp = P[i].grp;
        if (!grp) continue;
        add(*(void**)(grp + 4));
        for (u8* it = *(u8**)(grp + 4); it; (*(Next_t**)grp)[0x80 / 4](grp, 0, &it)) {
            add(it);
            add(*(void**)(it + 0x60));
        }
    }
    g_leftFor = g_changes;
}

static void LeftCopy() {  // the mod has let go: what does it still hold?
    if (!Leftovers() || g_leftFor != g_changes) return;
    ModData(g_leftAt, g_leftLen);
    if (!g_leftCopy) g_leftCopy = (u32*)VirtualAlloc(0, g_leftLen + 4096, MEM_COMMIT, PAGE_READWRITE);
    u32* d = (u32*)g_leftAt;
    for (u32 k = 0; k < g_leftLen / 4; k++) {
        u32 v = d[k];
        g_leftCopy[k] = v > 0x1000000 && !(v & 3) && !(v - g_leftAt < g_leftLen) && Asked((void*)v, 4) ? v : 0;
    }
}

static void LeftAfter() {  // the next level is loaded, the others are about to appear
    if (!Leftovers() || g_leftFor != g_changes || !g_leftCopy) return;
    g_leftFor = -1;
    u32* d = (u32*)g_leftAt;
    int n = 0;
    for (u32 k = 0; k < g_leftLen / 4; k++)
        if (u32 v = g_leftCopy[k])
            if (d[k] == v) {
                MEMORY_BASIC_INFORMATION m = {};
                VirtualQuery((void*)v, &m, sizeof m);
                if (m.State == MEM_COMMIT && m.Type == MEM_IMAGE) continue;
                if (n++ < 400)
                    Log("left: mod +%lx still holds %lx (%s)", k * 4, v,
                        m.State != MEM_COMMIT ? "memory is GONE" : "memory is there");
            }
    Log("left: %d pointers of the mod unchanged", n);
    int hits[MAXP + 1] = {}, fixed[MAXP + 1] = {};
    static u32 seen[MAXP + 1][24];
    MEMORY_BASIC_INFORMATION m;
    char w[120];
    u32 here = (u32)&m;
    for (u32 a = 0x10000; a < 0xFFFE0000 && VirtualQuery((void*)a, &m, sizeof m); a = (u32)m.BaseAddress + m.RegionSize) {
        if ((u32)m.BaseAddress + m.RegionSize < a) break;
        if (m.State != MEM_COMMIT || !(m.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE)) ||
            (m.Protect & PAGE_GUARD) || m.Type == MEM_MAPPED)
            continue;
        u32 b = (u32)m.BaseAddress;
        if (here - b < m.RegionSize || (g_leftAt - b < m.RegionSize) || (b - g_leftAt < g_leftLen) || (u32)g_leftCopy == b)
            continue;
        bool img = m.Type == MEM_IMAGE;
        __try {
            for (u32 *p = (u32*)b, *e = (u32*)(b + m.RegionSize); p < e; p++) {
                u32 v = *p;
                if (v < 0x1000000) continue;
                for (int i = 1; i <= MAXP; i++)
                    for (int k = 0; k < min(4, g_leftOf[i].n); k++)
                        if (g_leftOf[i].v[k] == v) {
                            hits[i]++;
                            if (img) {
                                if (fixed[i]++ < 40) {
                                    WhereIs((u32)p, w, sizeof w);
                                    Log("left: player %d's %s (%lx) is still named at %08lx, %s", i,
                                        k == 0   ? "47"
                                        : k == 1 ? "group"
                                        : k == 2 ? "47's base"
                                                 : "group's base",
                                        v, p, w);
                                }
                            } else if (hits[i] - fixed[i] <= 24)
                                seen[i][hits[i] - fixed[i] - 1] = (u32)p;
                        }
            }
        } __except (1) {}
    }
    for (int i = 1; i <= MAXP; i++)
        if (g_leftOf[i].n) {
            Log("left: player %d (%d objects): named %d times, %d of them in fixed places", i, g_leftOf[i].n, hits[i], fixed[i]);
            for (int k = 0; k < min(24, hits[i] - fixed[i]); k++) {
                u32 p = seen[i][k];
                const char* c = "-";
                int back = 0;
                for (; back < 0x1800; back += 4) {
                    u32 q = p - back;
                    if (!Asked((void*)q, 4)) break;
                    u32 v = *(u32*)q;
                    if (v >= 0x750000 && v < 0x7B0000 && !(v & 3) && *(u32*)v >= 0x401000 && *(u32*)v < 0x750000) {
                        static char name[60];
                        __try {
                            strncpy_s(name, ClassName((void*)q), _TRUNCATE);
                            c = name;
                        } __except (1) { c = "?"; }
                        break;
                    }
                }
                Log("left:    %08lx = %s +%x", p, c, back);
            }
        }
}
