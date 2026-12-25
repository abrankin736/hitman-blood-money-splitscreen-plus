#include <timeapi.h>
#pragma comment(lib, "winmm.lib")
extern "C" IMAGE_DOS_HEADER __ImageBase;
// Where does the time go? prof=1 (from second proffrom= on, for profsec= seconds): a thread of its own stops the game a thousand
// times a second and notes where it is and everything on its stack that looks like a place in a program. tools/prof.py makes a
// table of it.
// Each note: what the game was doing (0 other, 1 a character's turn, 2 to 5 drawing view 1 to 4), place, up to 60 stack entries.
static volatile LONG g_doing;
static HANDLE g_profOf;
static u32 g_dllFrom, g_dllTo;

static void StackOf(u32* s, u32* v, int most) {
    __try {
        for (u32* to = s + 1500; s < to && most; s++)
            if ((*s >= 0x401000 && *s < 0x750000) || (*s >= g_dllFrom && *s < g_dllTo)) *v++ = *s, most--;
    } __except (1) {}
}

static DWORD WINAPI Profile(void*) {
    static const int N = 62;

    struct Note {
        u32 v[N];
    };

    const int MOST = 40000;
    static Note* all = (Note*)VirtualAlloc(0, MOST * sizeof(Note), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    int n = 0;
    Sleep(Ini("proffrom", 15) * 1000);
    DWORD end = GetTickCount() + Ini("profsec", 15) * 1000;
    timeBeginPeriod(1);
    while (GetTickCount() < end && n < MOST) {
        Sleep(1);
        if (SuspendThread(g_profOf) == (DWORD)-1) break;
        CONTEXT c;
        c.ContextFlags = CONTEXT_CONTROL;
        Note& t = all[n];
        memset(&t, 0, sizeof t);
        bool ok = GetThreadContext(g_profOf, &c) != 0;
        if (ok) {
            t.v[0] = g_doing ? 1 : g_pass ? 1 + g_pass : 0;
            t.v[1] = c.Eip;
            StackOf((u32*)c.Esp, t.v + 2, N - 2);
        }
        ResumeThread(g_profOf);
        n += ok;
    }
    timeEndPeriod(1);
    char f[MAX_PATH];
    sprintf_s(f, "%s\\cam_prof.bin", g_dir);
    HANDLE h = CreateFileA(f, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    DWORD w;
    WriteFile(h, &g_dllFrom, 4, &w, 0);
    WriteFile(h, all, n * sizeof(Note), &w, 0);
    CloseHandle(h);
    Log("profile: %d notes", n);
    return 0;
}

static void ProfileStart() {
    if (!Ini("prof", 0)) return;
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &g_profOf, 0, FALSE, DUPLICATE_SAME_ACCESS);
    MODULEINFO m;
    GetModuleInformation(GetCurrentProcess(), (HMODULE)&__ImageBase, &m, sizeof m);
    g_dllFrom = (u32)m.lpBaseOfDll;
    g_dllTo = g_dllFrom + m.SizeOfImage;
    CloseHandle(CreateThread(0, 0, Profile, 0, 0, 0));
    Log("profile: mod at %lx to %lx", g_dllFrom, g_dllTo);
}
