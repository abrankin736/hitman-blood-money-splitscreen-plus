// Addresses, reading the game's memory safely, pictures for tests.

// ---- addresses, valid for this build only (checked in CheckBuild) ----
static const char* BUILD = (const char*)0x7552C0;
static void** VT_DrawFrame = (void**)(0x764F14 + 16 * 4);  // ZRenderDrawD3D[16](renderer)
static void** VT_SetViewport = (void**)(0x7628EC + 65 * 4);  // ZRenderWintelD3D[65](x,y,w,h)
static u32* P_DeviceHolder = (u32*)0x909F0C;  // -> object, device at +4

// The objects everything hangs on, by the names of the guide
static u8* Sys() { return *(u8**)0x81F820; }  // g_pSysInterface

static int ScreenW() { return *(int*)(Sys() + 0x84); }  // the picture's size in dots

static int ScreenH() { return *(int*)(Sys() + 0x88); }

// the game's own time, 1024 a second, still in the pause (its results page reads it as 1000)
static int GameMs() { return *(int*)(Sys() + 0x48); }

static u8* Drawer() { return *(u8**)(Sys() + 0x97C); }  // what draws the picture

static u8* Engine() { return *(u8**)(Sys() + 0xB8); }  // g_pEngineData

static u8* RootGroup() { return *(u8**)(Engine() + 0x90); }  // m_pRoot: everything there is stands in it

// Asking Windows is slow, and it is asked for every key of every player: 3 % of the time. A page that could be read counts as
// readable for the rest of the same frame (and of the same 16 ms).
static int g_abOld;  // test ab=: see AbTest

static bool Asked(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION m;
    if (!VirtualQuery(p, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return (u8*)p + n <= (u8*)m.BaseAddress + m.RegionSize;
}

static bool Readable(const void* p, size_t n) {
    static __declspec(thread) struct {
        u32 page;
        LONG frame;
        DWORD tick;
    } known[256];

    static int keep = -1;
    if (keep < 0) {
        char f[MAX_PATH];
        sprintf_s(f, "%s\\splitscreen.ini", g_dir);
        keep = GetPrivateProfileIntA("test", "askonce", 1, f);
    }
    u32 page = (u32)p >> 12;
    if (!keep || (g_abOld & 8) || !n || ((u32)p + n - 1) >> 12 != page) return Asked(p, n);
    auto& k = known[(page ^ page >> 8) & 255];
    DWORD t = GetTickCount();
    if (k.page == page && k.frame == g_frame && k.tick == t) return true;
    if (!Asked(p, n)) return false;
    k.page = page;
    k.frame = g_frame;
    k.tick = t;
    return true;
}

// The first word of what may be an object. Between Readable's yes (which holds for 16 ms) and the reading, another thread can
// give the
// page back: a crash in Murder of Crows on 31 December, where 150.0 was taken for an address (report 306). 0: nothing there
static u32 WordAt(const void* p) {
    __try {
        return *(volatile const u32*)p;
    } __except (1) { return 0; }
}

static const char* ClassName(void* o) {  // MSVC RTTI name of an object
    __try {
        u32 vt = *(u32*)o;
        if (vt < 0x750000 || vt > 0x9C0000) return "?";
        u32 col = *(u32*)(vt - 4), td = *(u32*)(col + 12);
        return (const char*)(td + 8);
    } __except (1) { return "?"; }
}

static void* PatchSlot(void** s, void* f) {
    DWORD o;
    void* old = *s;
    VirtualProtect(s, 4, PAGE_READWRITE, &o);
    *s = f;
    VirtualProtect(s, 4, o, &o);
    return old;
}

static IDirect3DDevice9* Device() {
    u32 h = *P_DeviceHolder;
    return h && Readable((void*)h, 8) ? *(IDirect3DDevice9**)(h + 4) : 0;
}

static void LogStack(void* top) {  // return addresses on the stack that follow a call instruction
    u32* s = (u32*)top;
    char b[700] = "";
    int n = 0, c = 0;
    for (int i = 0; i < 30000 && c < 22; i++) {
        if (!(i & 63) && !Readable(s + i, 256)) break;
        u32 v = s[i];
        if (v < 0x401010 || v >= 0x750000) continue;
        u8* p = (u8*)v;
        bool call = p[-5] == 0xE8 || (p[-2] == 0xFF && (p[-1] & 0xF8) == 0xD0) || (p[-3] == 0xFF && (p[-2] & 0xF8) == 0x50) ||
                    (p[-6] == 0xFF && (p[-5] & 0xF8) == 0x90);
        if (call) {
            n += sprintf_s(b + n, sizeof b - n, " %x", v);
            c++;
        }
    }
    Log("   stack:%s", b);
}

// compare=1: after every picture four ordinary one-view frames, the last one saved as 'plain'
static int g_viewPics, g_plain, g_compare;
static bool g_saved;  // this picture already shows the finished screen

static void SaveSurf(IDirect3DSurface9* f, const char* tag) {
    typedef HRESULT(WINAPI * Save)(LPCSTR, int, IDirect3DSurface9*, const void*, const RECT*);
    HMODULE x = GetModuleHandleA("d3dx9_27.dll");
    Save save = x ? (Save)GetProcAddress(x, "D3DXSaveSurfaceToFileA") : 0;
    if (!save || !f) return;
    char p[MAX_PATH];
    sprintf_s(p, "%s\\shot_%02d_%s.bmp", g_dir, g_shotNo, tag);
    HRESULT h = save(p, 0, f, 0, 0);
    if (FAILED(h)) Log("save %s failed %lx", tag, h);
}

static bool g_verbose;
typedef void(__fastcall* SetViewport_t)(void*, void*, float, float, float, float);
static SetViewport_t oSetViewport;

static void __fastcall hSetViewport(void* t, void* e, float x, float y, float w, float h) {
    if (g_verbose) Log("  SetViewport %.0f,%.0f %.0fx%.0f from %p", x, y, w, h, _ReturnAddress());
    oSetViewport(t, e, x, y, w, h);
}

typedef void(__fastcall* DrawFrame_t)(void*, void*, void*);
static DrawFrame_t oDrawFrame;

static void DumpDraw(u8* draw, u8* rend) {  // what the draw object holds this frame
    u32 n = *(u32*)(draw + 0x88);
    Log(" view list: %lu", n);
    for (u32 i = 0; i < n && i < 32; i++) {
        u8* v = *(u8**)(draw + 0x8C + i * 4);
        Log("  view %lu %p %s owner=%p geoms=%lu", i, v, ClassName(v), *(void**)(v + 0x34), *(u32*)(v + 0x60));
    }
    u32 m = *(u32*)(draw + 0x27F84);
    Log(" entry list: %lu", m);
    for (u32 i = 0; i < m && i < 400; i++) {
        u8* v = *(u8**)(draw + 0x27F88 + i * 4);
        const char* c = ClassName(v);
        if (!strstr(c, "Camera")) continue;
        Log("  entry %lu %p %s", i, v, c);
        char q[MAX_PATH];
        sprintf_s(q, "%s\\cam_%p_%02d.bin", g_dir, v, g_shotNo);
        FILE* f;
        if (Readable(v, 0x600) && !fopen_s(&f, q, "wb")) {
            fwrite(v, 1, 0x600, f);
            fclose(f);
        }
    }
}

// ---- small functions of the game, by what they do
static u8* GeomOf(u32 ref) { return ref ? ((u8 * (__cdecl*)(u32))0x4E5110)(ref) : 0; }  // the thing with this number

static u32 RefOf(void* geom) { return geom ? ((u32(__fastcall*)(void*, void*))0x4E50F0)(geom, 0) : 0; }  // and its number

// from the list of all
static u8* EntityAt(u32 nr) { return ((u8 * (__fastcall*)(void*, void*, u32))0x462AD0)(*(void**)0x8B90C0, 0, nr); }

static u32 Entities() { return *(u32*)(*(u8**)(*(u8**)0x8B90C0 + 0xC) + 8); }  // how many the list has

static bool InZone(void* zone, void* geom) { return ((bool(__fastcall*)(void*, void*, void*))0x5D44A0)(zone, 0, geom); }

static const char* ItemName(int type) { return ((const char*(__cdecl*)(int))0x648CA0)(type); }

// Which way a thing is turned (9 numbers) and where it is in the world. Asked at its entity: slot 0x550 is another function for a
// 47
typedef void(__fastcall* GetXf_t)(void*, void*, float*, float*);

static void GetXf(void* geom, float* turn, float* at) { ((GetXf_t)0x4335B0)(*(void**)((u8*)geom + 4), 0, turn, at); }
