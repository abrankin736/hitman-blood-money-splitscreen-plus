// Under which file name the mod is loaded (wish 75). Windows takes these three from the folder of the game first, so one of them
// has
// to be ours: dinput8.dll as always, or, if another mod already sits there, dsound.dll or winmm.dll (the game asks for the first,
// binkw32.dll for the second). It is one and the same file, only its name decides. Whatever is asked of it goes on to the Windows
// file of that name.
// As dinput8.dll the mod starts when the game asks for DirectInput. Under another name that question goes to somebody else, so it
// is caught in the game itself: the one call at 0x44F1A6 (0x6D4462 leads to whichever dinput8.dll there is). Two copies of the
// mod in one folder: the first to start wins.
enum {

#define FORWARD(n) F_##n,
#include "forwards.inc"
#undef FORWARD
    F_COUNT
};

static char g_ownName[32] = "dinput8.dll";

static void* WindowsOwn(const char* name) {
    static HMODULE m;
    if (!m) {
        char p[MAX_PATH];
        GetSystemDirectoryA(p, MAX_PATH);
        strcat_s(p, "\\");
        strcat_s(p, g_ownName);
        m = LoadLibraryA(p);
    }
    return m ? (void*)GetProcAddress(m, name) : 0;
}

static void* __cdecl ForwardTo(int k) {
    static void* f[F_COUNT];
    static const char* const NAME[] = {
#define FORWARD(n) #n,
#include "forwards.inc"
#undef FORWARD
    };
    if (!f[k]) f[k] = WindowsOwn(NAME[k]);
    return f[k];
}

static __declspec(naked) void Forward() {
    __asm {
        push eax
        call ForwardTo
        add esp, 4
        jmp eax
    }
}

// clang-format off
#define FORWARD(n) extern "C" __declspec(naked) void fwd_##n() { __asm { mov eax, F_##n } __asm { jmp Forward } }
#include "forwards.inc"
#undef FORWARD
// clang-format on

static void Install();
typedef HRESULT(WINAPI* InputCreate_t)(HINSTANCE, DWORD, REFIID, void**, IUnknown*);

static HRESULT WINAPI AskedForInput(HINSTANCE h, DWORD v, REFIID r, void** o, IUnknown* u) {
    Install();
    return ((InputCreate_t)0x6D4462)(h, v, r, o, u);
}

static int g_caught = -1;  // 1: caught the call, 0: the program was not there yet, -1: not needed

static void StandIn(HINSTANCE h) {  // from DllMain
    char p[MAX_PATH];
    GetModuleFileNameA(h, p, MAX_PATH);
    const char* n = strrchr(p, '\\') + 1;
    if (strlen(n) >= sizeof g_ownName || !_stricmp(n, g_ownName)) return;
    strcpy_s(g_ownName, n);
    g_caught = PatchCall(0x44F1A6, 0x6D4462, (void*)AskedForInput);
}

static bool OnlyCopy() {
    char t[16], me[16];
    sprintf_s(me, "%lu", GetCurrentProcessId());
    if (GetEnvironmentVariableA("HBM_SPLITSCREEN", t, sizeof t) && !strcmp(t, me)) return false;
    SetEnvironmentVariableA("HBM_SPLITSCREEN", me);
    return true;
}
