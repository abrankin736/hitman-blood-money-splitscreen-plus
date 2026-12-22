// Hitman: Blood Money split screen - stand-in dinput8.dll (32-bit). Build blood-build3-20060601-26089 only.
#define WIN32_LEAN_AND_MEAN
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <d3d9.h>
#include <intrin.h>
#include <stdio.h>
#include <share.h>
#include <stdarg.h>
#include <math.h>
typedef unsigned char u8; typedef DWORD u32;

static HMODULE g_self; static char g_dir[MAX_PATH]; static FILE* g_log; static DWORD g_t0;
static int g_mode, g_shotMs, g_logFrames; static volatile LONG g_frame; static DWORD g_lastShot; static int g_shotNo;
static void Log(const char* f, ...) {
    if (!g_log) { char p[MAX_PATH]; sprintf_s(p, "%s\\splitscreen.log", g_dir); g_log = _fsopen(p, "w", _SH_DENYNO); if (!g_log) return; }
    va_list a; va_start(a, f); fprintf(g_log, "[%7lu f%ld] ", GetTickCount() - g_t0, g_frame); vfprintf(g_log, f, a); fputc('\n', g_log); fflush(g_log); va_end(a);
}
static int Ini(const char* k, int d) { char p[MAX_PATH]; sprintf_s(p, "%s\\splitscreen.ini", g_dir); return GetPrivateProfileIntA("test", k, d, p); }

// ---- addresses, valid for this build only (checked in CheckBuild) ----
static const char* BUILD = (const char*)0x7552C0;
static void** VT_DrawFrame = (void**)(0x764F14 + 16 * 4);       // ZRenderDrawD3D[16](renderer)
static void** VT_SetViewport = (void**)(0x7628EC + 65 * 4);      // ZRenderWintelD3D[65](x,y,w,h)
static u32* P_DeviceHolder = (u32*)0x909F0C;                      // -> object, device at +4

static bool Readable(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION m; if (!VirtualQuery(p, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return (u8*)p + n <= (u8*)m.BaseAddress + m.RegionSize;
}
static const char* ClassName(void* o) {      // MSVC RTTI name of an object
    __try { u32 vt = *(u32*)o; if (vt < 0x750000 || vt > 0x9C0000) return "?"; u32 col = *(u32*)(vt - 4), td = *(u32*)(col + 12); return (const char*)(td + 8); }
    __except (1) { return "?"; }
}
static void* PatchSlot(void** s, void* f) { DWORD o; void* old = *s; VirtualProtect(s, 4, PAGE_READWRITE, &o); *s = f; VirtualProtect(s, 4, o, &o); return old; }
static IDirect3DDevice9* Device() { u32 h = *P_DeviceHolder; return h && Readable((void*)h, 8) ? *(IDirect3DDevice9**)(h + 4) : 0; }

static void LogStack(void* top) {            // return addresses on the stack that follow a call instruction
    u32* s = (u32*)top; char b[700] = ""; int n = 0, c = 0;
    for (int i = 0; i < 30000 && c < 22; i++) {
        if (!(i & 1023) && !Readable(s + i, 4096)) break;
        u32 v = s[i]; if (v < 0x401010 || v >= 0x750000) continue; u8* p = (u8*)v;
        bool call = p[-5] == 0xE8 || (p[-2] == 0xFF && (p[-1] & 0xF8) == 0xD0) || (p[-3] == 0xFF && (p[-2] & 0xF8) == 0x50) || (p[-6] == 0xFF && (p[-5] & 0xF8) == 0x90);
        if (call) { n += sprintf_s(b + n, sizeof b - n, " %x", v); c++; }
    }
    Log("   stack:%s", b);
}
static void SaveSurf(IDirect3DSurface9* f, const char* tag) {
    typedef HRESULT(WINAPI* Save)(LPCSTR, int, IDirect3DSurface9*, const void*, const RECT*);
    HMODULE x = GetModuleHandleA("d3dx9_27.dll"); Save save = x ? (Save)GetProcAddress(x, "D3DXSaveSurfaceToFileA") : 0; if (!save || !f) return;
    char p[MAX_PATH]; sprintf_s(p, "%s\\shot_%02d_%s.png", g_dir, g_shotNo, tag); HRESULT h = save(p, 3, f, 0, 0); if (FAILED(h)) Log("save %s failed %lx", tag, h);
}
static bool g_verbose;
typedef void(__fastcall* SetViewport_t)(void*, void*, float, float, float, float); static SetViewport_t oSetViewport;
static void __fastcall hSetViewport(void* t, void* e, float x, float y, float w, float h) {
    if (g_verbose) Log("  SetViewport %.0f,%.0f %.0fx%.0f from %p", x, y, w, h, _ReturnAddress());
    oSetViewport(t, e, x, y, w, h);
}
typedef void(__fastcall* DrawFrame_t)(void*, void*, void*); static DrawFrame_t oDrawFrame;
static void DumpDraw(u8* draw, u8* rend) {     // what the draw object holds this frame
    u32 n = *(u32*)(draw + 0x88); Log(" view list: %lu", n);
    for (u32 i = 0; i < n && i < 32; i++) { u8* v = *(u8**)(draw + 0x8C + i * 4); Log("  view %lu %p %s owner=%p geoms=%lu", i, v, ClassName(v), *(void**)(v + 0x34), *(u32*)(v + 0x60)); }
    u32 m = *(u32*)(draw + 0x27F84); Log(" entry list: %lu", m);
    for (u32 i = 0; i < m && i < 400; i++) {
        u8* v = *(u8**)(draw + 0x27F88 + i * 4); const char* c = ClassName(v); if (!strstr(c, "Camera")) continue; Log("  entry %lu %p %s", i, v, c);
        char q[MAX_PATH]; sprintf_s(q, "%s\\cam_%p_%02d.bin", g_dir, v, g_shotNo); FILE* f; if (Readable(v, 0x600) && !fopen_s(&f, q, "wb")) { fwrite(v, 1, 0x600, f); fclose(f); }
    }
}
// ---- device hooks (the game recreates its device, so they are re-applied whenever the slot is not ours) ----
typedef HRESULT(STDMETHODCALLTYPE* Present_t)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
typedef HRESULT(STDMETHODCALLTYPE* Reset_t)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
static Present_t oPresent; static Reset_t oReset; static bool g_shot; static IDirect3DSurface9* g_view[2]; static IDirect3DDevice9* g_viewDev;
static void DropViews() { for (int i = 0; i < 2; i++) if (g_view[i]) { g_view[i]->Release(); g_view[i] = 0; } g_viewDev = 0; }
static HRESULT STDMETHODCALLTYPE hPresent(IDirect3DDevice9* d, const RECT* a, const RECT* b, HWND w, const RGNDATA* r) {
    if (g_shot) { IDirect3DSurface9* bb = 0; if (SUCCEEDED(d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb))) { SaveSurf(bb, "present"); bb->Release(); } g_shot = false; g_shotNo++; }
    return oPresent(d, a, b, w, r);
}
typedef HRESULT(STDMETHODCALLTYPE* ScPresent_t)(IDirect3DSwapChain9*, const RECT*, const RECT*, HWND, const RGNDATA*, DWORD); static ScPresent_t oScPresent;
static HRESULT STDMETHODCALLTYPE hScPresent(IDirect3DSwapChain9* c, const RECT* a, const RECT* b, HWND w, const RGNDATA* r, DWORD f) {
    static bool once; if (!once) { once = true; Log("first swap chain present"); }
    if (g_shot) { IDirect3DSurface9* bb = 0; if (SUCCEEDED(c->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &bb))) { SaveSurf(bb, "present"); bb->Release(); } g_shot = false; g_shotNo++; }
    return oScPresent(c, a, b, w, r, f);
}
static HRESULT STDMETHODCALLTYPE hReset(IDirect3DDevice9* d, D3DPRESENT_PARAMETERS* p) { Log("device reset"); DropViews(); return oReset(d, p); }
static void HookDevice(IDirect3DDevice9* d) {
    void** vt = *(void***)d; if (vt[17] == hPresent) return;
    oPresent = (Present_t)PatchSlot(&vt[17], hPresent); oReset = (Reset_t)PatchSlot(&vt[16], hReset); Log("hooked device %p", d);
    IDirect3DSwapChain9* c = 0; if (SUCCEEDED(d->GetSwapChain(0, &c)) && c) { void** cv = *(void***)c; if (cv[3] != hScPresent) { oScPresent = (ScPresent_t)PatchSlot(&cv[3], hScPresent); Log("hooked swap chain %p", c); } c->Release(); }
}
static bool MakeViews(IDirect3DDevice9* d, const D3DSURFACE_DESC& s) {
    if (g_viewDev == d) return true; DropViews();
    for (int i = 0; i < 2; i++) { HRESULT h = d->CreateRenderTarget(s.Width, s.Height, s.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &g_view[i], 0); if (FAILED(h)) { Log("CreateRenderTarget failed %lx", h); DropViews(); return false; } }
    g_viewDev = d; Log("view surfaces %ux%u format %d, target multisample %d", s.Width, s.Height, s.Format, s.MultiSampleType); return true;
}

// ---- camera record (ZRenderEntryCameraD3D): flags +0x30 (0x100 = drawing), 3x3 camera-to-world +0x48, position +0x6C, y is up ----
static int g_ab; static float g_yaw; static void* g_turn;      // g_turn: the ZCAMERA whose transform is changed during the second pass
static void Turn(float* m) { float k[9]; memcpy(k, m, sizeof k); float c = cosf(g_yaw), q = sinf(g_yaw); for (int i = 0; i < 3; i++) { m[i] = c * k[i] + q * k[6 + i]; m[6 + i] = c * k[6 + i] - q * k[i]; } }   // about world Y (up)
struct Cam { u8* geom; u8* entry; };
static Cam MainCamera(u8* draw, bool log) {     // same walk as the game: views -> cameras that are switched on -> their draw record
    Cam best = { 0, 0 }; u32 n = *(u32*)(draw + 0x88);
    for (u32 i = 0; i < n && i < 32; i++) {
        u8* v = *(u8**)(draw + 0x8C + i * 4); u32 g = *(u32*)(v + 0x60);
        for (u32 j = 0; j < g && j < 16; j++) {
            u8* geom = *(u8**)(v + 0x64 + j * 4); typedef bool(__fastcall* On)(void*, void*); if (!(*(On**)geom)[0x220 / 4](geom, 0)) continue;
            u32 id = *(unsigned short*)(*(u8**)(geom + 4) + 0x58); u8* en = id ? *(u8**)(draw + 0x7F70 + id * 4) : 0; if (!en) continue;
            if (log) { float* q = (float*)(en + 0x6C); Log("  camera view %lu.%lu %p %s record %p pos %.0f %.0f %.0f fov %.2f flags %x", i, j, geom, ClassName(geom), en, q[0], q[1], q[2], *(float*)(en + 0xA4), *(u32*)(en + 0x30)); }
            if (!best.geom) { best.geom = geom; best.entry = en; }
        }
    }
    return best;
}
// 0x4E5E70: camera->GetWorldTransform(float rot[9], float pos[3]); body is "ecx = [ecx+4]; jmp 0x4335B0"
typedef void(__fastcall* GetXf_t)(void*, void*, float*, float*);
static void __fastcall hGetXf(void* geom, void* e, float* m, float* pos) { ((GetXf_t)0x4335B0)(*(void**)((u8*)geom + 4), 0, m, pos); if (geom == g_turn) Turn(m); }
static bool HookGetXf() {
    static const u8 want[] = { 0x8B, 0x49, 0x04, 0xE9 }; u8* f = (u8*)0x4E5E70; if (memcmp(f, want, 4)) return false;
    DWORD o; VirtualProtect(f, 8, PAGE_EXECUTE_READWRITE, &o); f[0] = 0xE9; *(u32*)(f + 1) = (u32)hGetXf - (u32)f - 5; VirtualProtect(f, 8, o, &o); FlushInstructionCache(GetCurrentProcess(), f, 8); return true;
}
static double Ms() { static LARGE_INTEGER f; LARGE_INTEGER n; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&n); return n.QuadPart * 1000.0 / f.QuadPart; }

static void __fastcall hDrawFrame(void* t, void* e, void* rend) {
    static int n; DWORD now = GetTickCount(); static DWORD ft; static int fn; static double cost[2]; static int twice; fn++;
    if (now - ft > 5000) { Log("fps %.1f, frames with two views %d, cpu ms per pass %.2f / %.2f", fn * 1000.0 / (now - ft), twice, cost[0] / fn, twice ? cost[1] / twice : 0.0); ft = now; fn = twice = 0; cost[0] = cost[1] = 0; }
    g_verbose = false; if (g_shotMs && now - g_lastShot > (DWORD)g_shotMs) { g_lastShot = now; if (g_shot) g_shotNo++; g_verbose = g_logFrames > 0; g_shot = true; } else g_shot = false;
    IDirect3DDevice9* d = Device(); if (d) HookDevice(d);
    if (!n++) LogStack(_AddressOfReturnAddress());
    if (g_verbose) { Log("---- DrawFrame"); __try { DumpDraw((u8*)t, (u8*)rend); } __except (1) { Log(" dump failed"); } }
    u8* draw = (u8*)t; Cam cam = MainCamera(draw, g_shot); static u32 ent[8192]; static unsigned short fl[8192]; u32 m = *(u32*)(draw + 0x27F84); if (m > 8192) m = 0;
    static double last, sum, worst; static int cnt, win; static bool was;
    if (g_ab) {                                   // A/B timing: whole frames, only while the mission camera draws
        double nw = Ms(); bool on = cam.geom && g_frame > 60 && !g_shot;
        if (on && was) { double f = nw - last; sum += f; if (f > worst) worst = f; cnt++; }
        if (sum >= 4000) { Log("AB window %d views %d: %.1f fps, average %.2f ms, worst %.1f ms, %d frames", win, g_mode == 1 ? 2 : 1, cnt * 1000 / sum, sum / cnt, worst, cnt); win++; g_mode ^= 1; sum = worst = 0; cnt = 0; on = false; if (win == g_ab) { g_mode = 1; g_ab = 0; g_shotMs = 1; } }
        last = nw; was = on;
    }
    if (g_mode == 1 && cam.geom) for (u32 i = 0; i < m; i++) { ent[i] = *(u32*)(draw + 0x27F88 + i * 4); fl[i] = *(unsigned short*)(ent[i] + 0x30); }
    double a = Ms(); oDrawFrame(t, e, rend); double b = Ms(); cost[0] += b - a;
    IDirect3DSurface9 *rt = 0, *bb = 0; D3DSURFACE_DESC s;
    if (d && SUCCEEDED(d->GetRenderTarget(0, &rt)) && rt) {
        rt->GetDesc(&s); d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb);
        if (g_shot) { Log("target %p %ux%u fmt %d ms %d, backbuffer %p, camera %s", rt, s.Width, s.Height, s.Format, s.MultiSampleType, bb, cam.geom ? "yes" : "no"); }
        if (g_mode == 1 && cam.geom && MakeViews(d, s)) {
            HRESULT h0 = d->StretchRect(rt, 0, g_view[0], 0, D3DTEXF_NONE);
            float* rec = (float*)(cam.entry + 0x48); float keep[9]; memcpy(keep, rec, sizeof keep); Turn(rec); g_turn = cam.geom;
            u32 m2 = *(u32*)(draw + 0x27F84); int cleared = 0; if (m2 == m) for (u32 i = 0; i < m; i++) if (*(u32*)(draw + 0x27F88 + i * 4) == ent[i]) { unsigned short& f = *(unsigned short*)(ent[i] + 0x30); if (f != fl[i]) { cleared++; f = fl[i]; } }
            if (g_shot) Log("entries %lu -> %lu, flags restored %d", m, m2, cleared);
            b = Ms(); g_verbose = false; oDrawFrame(t, e, rend); cost[1] += Ms() - b; memcpy(rec, keep, sizeof keep); g_turn = 0;
            HRESULT h1 = d->StretchRect(rt, 0, g_view[1], 0, D3DTEXF_NONE);
            if (g_shot) { SaveSurf(g_view[0], "viewA"); SaveSurf(g_view[1], "viewB"); }
            LONG w = s.Width, hh = s.Height; RECT mid = { w / 4, 0, w / 4 + w / 2, hh }, L = { 0, 0, w / 2, hh }, R = { w / 2, 0, w / 2 * 2, hh };
            HRESULT h2 = d->StretchRect(g_view[0], &mid, rt, &L, D3DTEXF_NONE), h3 = d->StretchRect(g_view[1], &mid, rt, &R, D3DTEXF_NONE);
            if (g_shot || FAILED(h0 | h1 | h2 | h3)) Log("two views: %lx %lx %lx %lx", h0, h1, h2, h3); twice++;
        }
        if (g_shot && cam.geom && g_frame > 60) { SaveSurf(rt, "target"); static int got; if (++got == Ini("shots", 4)) Log("DONE"); }
        if (bb) bb->Release(); rt->Release();
    }
    if (g_shot && !oScPresent) { g_shot = false; g_shotNo++; } g_verbose = false; InterlockedIncrement(&g_frame);
}

static void Install() {
    static bool done; if (done) return; done = true; g_t0 = GetTickCount();
    if (!Readable(BUILD, 32) || strncmp(BUILD, "blood-build3-20060601-26089", 27)) { Log("unknown game build, standing down"); return; }
    if ((u32)*VT_DrawFrame != 0x4B0030 || (u32)*VT_SetViewport != 0x488B00) { Log("unexpected function tables %p %p, standing down", *VT_DrawFrame, *VT_SetViewport); return; }
    g_mode = Ini("mode", 0); g_shotMs = Ini("shotMs", 0); g_logFrames = Ini("detail", 0); g_ab = Ini("ab", 0); g_yaw = Ini("yaw", 40) * 0.0174533f; Log("build ok, mode %d", g_mode);
    if (!HookGetXf()) { Log("camera helper differs, standing down"); return; }
    oSetViewport = (SetViewport_t)PatchSlot(VT_SetViewport, hSetViewport); oDrawFrame = (DrawFrame_t)PatchSlot(VT_DrawFrame, hDrawFrame);
}
extern "C" HRESULT WINAPI Proxy_DirectInput8Create(HINSTANCE h, DWORD v, REFIID r, void** o, IUnknown* u) {
    typedef HRESULT(WINAPI* F)(HINSTANCE, DWORD, REFIID, void**, IUnknown*); static F f;
    if (!f) { char p[MAX_PATH]; GetSystemDirectoryA(p, MAX_PATH); strcat_s(p, "\\dinput8.dll"); f = (F)GetProcAddress(LoadLibraryA(p), "DirectInput8Create"); }
    Install(); return f(h, v, r, o, u);
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, void*) {
    if (r == DLL_PROCESS_ATTACH) { g_self = h; GetModuleFileNameA(h, g_dir, MAX_PATH); *strrchr(g_dir, '\\') = 0; DisableThreadLibraryCalls(h); }
    return TRUE;
}
