// What is left when the game crashes or freezes: a folder "crash reports" beside the mod with the whole log of that evening, what
// happened last, and a small memory picture (.dmp). Unlike splitscreen.log it is never overwritten by the next start.
// The recorder (recorder.h) sees every fault first, also those a program deals with by itself; this here is only asked when
// nobody did. Test steps: "crash", "freeze 5".
#include <tlhelp32.h>
#include <dbghelp.h>
static DWORD g_mainThread;
static volatile LONG g_reported;
static LPTOP_LEVEL_EXCEPTION_FILTER g_filterBefore;

static void WhereIs(u32 a, char* t, int size) {
    HMODULE m = 0;
    char n[MAX_PATH] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (char*)a, &m))
        GetModuleFileNameA(m, n, MAX_PATH);
    const char* s = strrchr(n, '\\');
    sprintf_s(t, size, "%s +%lx", s ? s + 1 : n, a - (u32)m);
}

// every address on the stack that lies in a program and follows a call, with the program's name: also DXVK, SDL, Steam's overlay
// and ourselves
static void AllStack(u32 top) {
    u32* s = (u32*)top;
    int c = 0;
    char w[120];
    for (int i = 0; i < 6000 && c < 48; i++) {
        if (!(i & 15) && !Readable(s + i, 64)) break;
        u32 v = s[i];
        if (v < 0x401010 || !Asked((void*)(v - 8), 8)) continue;
        MEMORY_BASIC_INFORMATION m;
        if (!VirtualQuery((void*)v, &m, sizeof m) || m.Type != MEM_IMAGE || !(m.Protect & 0xF0)) continue;
        u8* p = (u8*)v;
        if (p[-5] != 0xE8 && !(p[-2] == 0xFF && (p[-1] & 0xF8) == 0xD0) && !(p[-3] == 0xFF && (p[-2] & 0xF8) == 0x50) &&
            !(p[-6] == 0xFF && ((p[-5] & 0xF8) == 0x90 || p[-5] == 0x15)))
            continue;
        WhereIs(v, w, sizeof w);
        Log("   from %08lx  %s", v, w);
        c++;
    }
}

static void CrashPlayers() {
    Log("   level '%.60s', %d players, loading %d, view %d, turn of player %d, paused %d, map of %d", g_scene + 2, g_n, g_loading,
        g_side, g_player, g_n && Paused(), g_mapOf);
    for (int i = 1; i <= g_n; i++)
        if (u8* m = P[i].geom)
            if (Readable(m, 0x1400) && *(u32*)m == VT_HITMAN)
                Log("   player %d: state %d, health %.0f, inventory %s", i, State(m), Health(m), InvOpen(i) ? "open" : "closed");
}

static void CrashSave(EXCEPTION_POINTERS* x, DWORD thread) {
    char d[MAX_PATH], f[MAX_PATH], o[MAX_PATH];
    SYSTEMTIME t;
    GetLocalTime(&t);
    sprintf_s(d, "%s\\crash reports", g_dir);
    CreateDirectoryA(d, 0);
    sprintf_s(f, "%s\\%04d-%02d-%02d %02d.%02d.%02d", d, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, GetCurrentProcessId());
    if (s != INVALID_HANDLE_VALUE) {
        MODULEENTRY32 m = { sizeof m };
        Log("programs loaded:");
        for (BOOL k = Module32First(s, &m); k; k = Module32Next(s, &m))
            Log("   %p %6lu KB  %s", m.modBaseAddr, m.modBaseSize / 1024, m.szModule);
        CloseHandle(s);
    }
    typedef BOOL(WINAPI * Dump_t)(HANDLE, DWORD, HANDLE, MINIDUMP_TYPE, PMINIDUMP_EXCEPTION_INFORMATION,
                                  PMINIDUMP_USER_STREAM_INFORMATION, PMINIDUMP_CALLBACK_INFORMATION);
    HMODULE h = LoadLibraryA("dbghelp.dll");
    if (Dump_t dump = h ? (Dump_t)GetProcAddress(h, "MiniDumpWriteDump") : 0) {
        sprintf_s(o, "%s.dmp", f);
        HANDLE w = CreateFileA(o, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (w != INVALID_HANDLE_VALUE) {
            MINIDUMP_EXCEPTION_INFORMATION e = { thread, x, FALSE };
            dump(GetCurrentProcess(), GetCurrentProcessId(), w,
                 (MINIDUMP_TYPE)(MiniDumpNormal | MiniDumpWithIndirectlyReferencedMemory), x ? &e : 0, 0, 0);
            CloseHandle(w);
        }
    }
    Log("report written: %s", f);
    if (g_log) fflush(g_log);
    char p[MAX_PATH];
    sprintf_s(p, "%s\\splitscreen.log", g_dir);
    sprintf_s(o, "%s.txt", f);
    CopyFileA(p, o, FALSE);
}

static void CrashTell(const char* what, EXCEPTION_POINTERS* x, CONTEXT* c) {
    char w[120];
    WhereIs(c->Eip, w, sizeof w);
    Log("==== %s at %08lx, %s ==== (version %s)", what, c->Eip, w, Version());
    if (x) {
        auto* r = x->ExceptionRecord;
        Log("   code %lx, %s %lx", r->ExceptionCode,
            r->NumberParameters > 1 ? r->ExceptionInformation[0] ? "writing" : "reading" : "-",
            r->NumberParameters > 1 ? (u32)r->ExceptionInformation[1] : 0);
    }
    Log("   eax %lx ebx %lx ecx %lx edx %lx esi %lx edi %lx ebp %lx esp %lx", c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi,
        c->Ebp, c->Esp);
    __try {
        if (Readable((void*)c->Ecx, 4) && Readable(*(void**)c->Ecx, 4)) Log("   ecx is %s", ClassName((void*)c->Ecx));
        if (Readable((void*)c->Esi, 4) && Readable(*(void**)c->Esi, 4)) Log("   esi is %s", ClassName((void*)c->Esi));
    } __except (1) {}
    __try {
        HeapCrash(c);
    } __except (1) {}
    __try {
        AllStack(c->Esp);
    } __except (1) { Log("   stack unreadable"); }
    __try {
        CrashPlayers();
    } __except (1) { Log("   players unreadable"); }
    __try {
        PoolLine("then");
    } __except (1) {}
}

// The usual way (SetUnhandledExceptionFilter) is not enough: after a fault in the game's main loop Windows stumbles over a second
// one inside USER32 and the process is gone without anybody being asked (war1, crsh1). So the recorder writes the report at the
// first fault, unless one of our own __try blocks is waiting for it.
static u32 TryHandler() {
    __try {
        return *(u32*)(__readfsdword(0) + 4);
    } __except (1) { return 0; }
}

static bool WeCatch(u32 esp) {
    static u32 h = TryHandler();
    u32* r = (u32*)__readfsdword(0);
    for (int k = 0; k < 200 && r != (u32*)-1 && Asked(r, 16); k++, r = (u32*)r[0])
        if ((u32)r >= esp && r[1] == h && (int)r[3] >= 0) return true;
    return false;
}

// three at most: if the game should survive one after all, it goes on
static void CrashFirst(EXCEPTION_POINTERS* x) {
    static LONG busy;
    static int n;
    static DWORD at;
    if (g_reported || n >= 3 || (n && GetTickCount() - at < 5000) || WeCatch(x->ContextRecord->Esp) ||
        InterlockedExchange(&busy, 1))
        return;
    n++;
    __try {
        CrashTell("CRASH", x, x->ContextRecord);
        CrashSave(x, GetCurrentThreadId());
    } __except (1) {}
    at = GetTickCount();
    busy = 0;
}

static LONG WINAPI CrashFilter(EXCEPTION_POINTERS* x) {
    if (!InterlockedExchange(&g_reported, 1)) {
        __try {
            CrashTell("CRASH", x, x->ContextRecord);
            CrashSave(x, GetCurrentThreadId());
        } __except (1) {}
    }
    return g_filterBefore ? g_filterBefore(x) : EXCEPTION_CONTINUE_SEARCH;
}

// A text too long for its place (strcpy_s, sprintf_s): without this the runtime ends the whole game at once and nobody is asked,
// so
// not even a report is left. With it the place stays empty, the log says where, and the game goes on.
static void __cdecl TextTooLong(const wchar_t*, const wchar_t*, const wchar_t*, unsigned, uintptr_t) {
    static bool in;
    static int said;
    if (in || said++ > 20) return;
    in = true;
    void* from[8] = {};
    const int n = CaptureStackBackTrace(1, 8, from, 0);
    Log("a text did not fit or a call was wrong, called from:");
    for (int k = 0; k < n; k++) {
        char w[120];
        WhereIs((u32)from[k], w, sizeof w);
        Log("   %s", w);
    }
    in = false;
}

// others may put theirs in its place, so once more at every change of level
static void CrashAgain() {
    _set_invalid_parameter_handler(TextTooLong);
    auto was = SetUnhandledExceptionFilter(CrashFilter);
    if (was != CrashFilter) g_filterBefore = was;
}

// a program that catches its own fault and leaves never gets to the filter
static void CrashEnd() {
    if (g_faultAt && GetTickCount() - g_faultAt < 4000 && !InterlockedExchange(&g_reported, 1)) {
        Log("==== the game ends right after a fault ====");
        __try {
            CrashSave(0, 0);
        } __except (1) {}
    } else if (!g_reported)
        Log("the game ends");
}

// Frozen: no new picture for 45 s although the game's window is in front. Tells once where the game stands.
static DWORD WINAPI Watchdog(void*) {
    LONG frame = -1;
    int still = 0;
    const int most = Ini("freezeafter", 45);
    for (;; Sleep(1000)) {
        DWORD who = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &who);
        if (g_frame != frame || (who != GetCurrentProcessId() && !Ini("background", 0)) || g_frame < 60 || g_reported) {
            frame = g_frame;
            still = 0;
            continue;
        }
        if (++still != most) continue;
        HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, g_mainThread);
        if (!t) continue;
        CONTEXT c = {};
        c.ContextFlags = CONTEXT_FULL;
        if (SuspendThread(t) != (DWORD)-1) {
            GetThreadContext(t, &c);
            ResumeThread(t);
            char w[80];
            sprintf_s(w, "FROZEN for %d s", most);
            CrashTell(w, 0, &c);
            CrashSave(0, 0);
        }
        CloseHandle(t);
    }
}

static void CrashStart() {
    g_mainThread = GetCurrentThreadId();
    CrashAgain();
    CloseHandle(CreateThread(0, 0, Watchdog, 0, 0, 0));
}
