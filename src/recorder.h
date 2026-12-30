// Faults of the game are written down; crash.h makes the report.

// ---- crash recorder; the engine's asserts are bare int3 instructions, which are logged once and stepped over ----
static u8* EntryOf(u8* geom) {
    u32 id = geom ? *(unsigned short*)(*(u8**)(geom + 4) + 0x58) : 0;
    u8* r = (u8*)0;
    if (!id || !g_draw) return r;
    return *(u8**)(g_draw + 0x7F70 + id * 4);
}

static void Lists(const char* who, u8* geom) {  // shadow list and attachments of a body
    u8* e = EntryOf(geom);
    u8* a = geom ? *(u8**)(geom + 0x84) : 0;
    if (!e || !a) return;
    Log("   %s: shadows %d, flags %x; attachments %d and %d", who, *(u32*)(e + 0x14), *(unsigned short*)(e + 0x30),
        *(u32*)(a + 0x14), *(u32*)(a + 0x314));

    struct {
        u32 n;

        struct {
            u8* base;
            u32 x;
        } it[40];
    } out = {};

    typedef void(__fastcall * Enum_t)(void*, void*, void*);
    (*(Enum_t**)e)[0x40 / 4](e, 0, &out);
    for (u32 i = 0; i < out.n && i < 32; i++) {
        u8* b = out.it[i].base;
        u8* g = b ? *(u8**)(b + 0x60) : 0;
        u32 id = b ? *(unsigned short*)(b + 0x58) : 0;
        u8* en = id ? *(u8**)(g_draw + 0x7F70 + id * 4) : 0;
        Log("      draws with it: %p %s '%s' shadows %d", g, g ? ClassName(g) : "-", g ? GeomName(g) : "-",
            en ? *(int*)(en + 0x14) : -1);
    }
    for (u32 i = 0; i < *(u32*)(a + 0x314) && i < 16; i++) {
        u8* g = GeomOf(*(u32*)(a + 0x318 + i * 4));
        Log("      list 2: %x -> %p %s '%s'", *(u32*)(a + 0x318 + i * 4), g, g ? ClassName(g) : "-", g ? GeomName(g) : "-");
    }
}

// find the draw context on the stack: context+8 = part, part+0xC = its record
static void DrawnPart(u32* sp, u8* entry) {
    Log("   view %d, record %p", g_side, entry);
    __try {
        char who[16];
        for (int i = 1; i <= g_n; i++) {
            sprintf_s(who, "player %d", i);
            Log("   %s's record %p", who, EntryOf(P[i].geom));
            Lists(who, P[i].geom);
        }
    } __except (1) { Log("   lists unreadable"); }
    u8* b = *(u8**)(entry + 0x8C);
    if (Readable(b, 0x70)) {
        u8* g = *(u8**)(b + 0x60);
        Log("   belongs to %p %s '%s'", g, g ? ClassName(g) : "-", g ? GeomName(g) : "-");
    }
    for (int i = 0; i < 400; i++) {
        if (!Readable(sp + i, 4)) break;
        u8* c = (u8*)sp[i];
        if ((u32)c < 0x10000 || ((u32)c & 3) || !Readable(c, 0x190)) continue;
        u8* q = *(u8**)(c + 8);
        if ((u32)q < 0x10000 || ((u32)q & 3) || !Readable(q, 0x60) || *(u8**)(q + 0xC) != entry) continue;
        u32* w = (u32*)q;
        Log("   context %p part %p %s light index %x pass %x", c, q, ClassName(q), *(u32*)(c + 0x180), *(u32*)(c + 0x174));
        for (int k = 0; k < 24; k += 8)
            Log("     +%02x: %x %x %x %x  %x %x %x %x", k * 4, w[k], w[k + 1], w[k + 2], w[k + 3], w[k + 4], w[k + 5], w[k + 6],
                w[k + 7]);
        return;
    }
}

static volatile DWORD g_faultAt;
static void CrashAgain(), CrashFirst(EXCEPTION_POINTERS* x);  // crash.h

// which things of the level it was about: every one that an address on the stack points to, with its place
static void CheckWho(u32* sp) {
    u32 had[8] = {};
    for (int i = 0, n = 0; i < 400 && n < 8 && Readable(sp + i, 4); i++) {
        u8* p = (u8*)sp[i];
        if ((u32)p < 0x800000 || ((u32)p & 3) || !Readable(p, 0x40)) continue;
        if (*(u32*)p < 0x755000 || *(u32*)p > 0x7F0000) continue;  // a table of functions of the game
        const char* c = ClassName(p);
        u8* base = *(u8**)(p + 4);
        if (!c || !Readable(base, 0x68) || *(u8**)(base + 0x60) != p) continue;  // geom +4 its base, base +0x60 its geom
        bool old = false;
        for (int k = 0; k < n; k++) old |= had[k] == (u32)p;
        if (old) continue;
        had[n++] = (u32)p;
        const float* f = (float*)base;
        const char* name = GeomName(p);
        Log("   about %p %s '%s' flags %x, base %x %x %x | %.1f %.1f %.1f", p, c, name ? name : "?", *(u32*)(base + 0x3C),
            *(u32*)base, *(u32*)(base + 0xC), *(u32*)(base + 0x18), f[9], f[10], f[11]);
    }
}

static LONG CALLBACK Recorder(EXCEPTION_POINTERS* x) {
    u32 c = x->ExceptionRecord->ExceptionCode, a = x->ContextRecord->Eip;
    static u32 seen[64];
    static int ns;
    bool game = a >= 0x401000 && a < 0x750000;
    if (c == EXCEPTION_BREAKPOINT && game) {
        int i = 0;
        while (i < ns && seen[i] != a) i++;
        if (i == ns && ns < 64) {
            seen[ns++] = a;
            Log("engine check failed at %lx", a);
            LogStack((void*)x->ContextRecord->Esp);
            CheckWho((u32*)x->ContextRecord->Esp);
            u32* o = (u32*)x->ContextRecord->Ecx;
            if (Readable(o, 64)) {
                const char* n = Readable((void*)o[0], 4) ? ClassName(o) : 0;
                if (a == 0x473530) DrawnPart((u32*)x->ContextRecord->Esp, (u8*)o);
                Log("   ecx %p %s: %x %x %x %x  %x %x %x %x  %x %x %x %x", o, n ? n : "-", o[0], o[1], o[2], o[3], o[4], o[5],
                    o[6], o[7], o[8], o[9], o[10], o[11]);
                for (int k = 0; k < 12; k++)
                    if (o[k] > 0x10000 && !(o[k] & 3) && Readable((void*)o[k], 8) && Readable(*(void**)o[k], 4)) {
                        n = ClassName((void*)o[k]);
                        if (n) Log("     +%x -> %s", k * 4, n);
                    }
            }
        }
        x->ContextRecord->Eip++;
        return EXCEPTION_CONTINUE_EXECUTION;
    }

    static struct {
        u32 at;
        int n;
    } was[60];

    bool fault = c == EXCEPTION_ACCESS_VIOLATION || c == EXCEPTION_ILLEGAL_INSTRUCTION || c == EXCEPTION_STACK_OVERFLOW ||
                 c == EXCEPTION_INT_DIVIDE_BY_ZERO || c == EXCEPTION_PRIV_INSTRUCTION || c == EXCEPTION_IN_PAGE_ERROR ||
                 c == 0xC0000374 || c == 0xC0000409;
    int k = 0;
    if (fault) {
        while (k < 60 && was[k].at && was[k].at != a) k++;
        g_faultAt = GetTickCount();
    }
    if (fault && k < 60 && was[k].n < 3) {
        was[k].at = a;
        was[k].n++;
        Log("exception %lx at %lx, address %lx, ecx %lx esi %lx", c, a,
            x->ExceptionRecord->NumberParameters > 1 ? (u32)x->ExceptionRecord->ExceptionInformation[1] : 0,
            x->ContextRecord->Ecx, x->ContextRecord->Esi);
        {
            HMODULE m = 0;
            char n[MAX_PATH] = "?";
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   (char*)a, &m))
                GetModuleFileNameA(m, n, MAX_PATH);
            Log("   in %s +%lx", strrchr(n, '\\') ? strrchr(n, '\\') + 1 : n, a - (u32)m);
        }
        if (a == 0x4B0267) {
            u8* bs = (u8*)x->ContextRecord->Esi;
            u8* g = *(u8**)(bs + 0x60);
            Log("  view %d: camera %p %s '%s' (47's own: %p) has draw id %x, flags %lx", g_side, g, g ? ClassName(g) : "-",
                g ? GeomName(g) : "-", P[1].geom && *(u8**)(P[1].geom + 0xB50) ? *(u8**)(*(u8**)(P[1].geom + 0xB50) + 0x24) : 0,
                *(unsigned short*)(bs + 0x58), *(u32*)(bs + 0x3C));
        }
        if (g_new) Log("  during setup of player %d, stage %d", g_n + 1, g_new[0xE]);
        if (c != EXCEPTION_STACK_OVERFLOW) {
            LogStack((void*)x->ContextRecord->Esp);
            if (a >= 0x527520 && a < 0x527800) LogStack((void*)(x->ContextRecord->Esp + 0x10000));
        }
    }
    if (fault && c != EXCEPTION_STACK_OVERFLOW) CrashFirst(x);
    return EXCEPTION_CONTINUE_SEARCH;
}
