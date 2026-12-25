// Hitman: Blood Money split screen - stand-in dinput8.dll (32-bit). Build blood-build3-20060601-26089 only.
#define WIN32_LEAN_AND_MEAN
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <psapi.h>
#include <d3d9.h>
#include <intrin.h>
#include <stdio.h>
#include <share.h>
#include <stdarg.h>
#include <math.h>
#include <initializer_list>
#include <string>
#include <vector>
#include <type_traits>
typedef unsigned char u8; typedef DWORD u32;

static int g_slot0; static volatile bool g_loading; static HMODULE g_self; static char g_dir[MAX_PATH]; static FILE* g_log; static DWORD g_t0;
static int g_mode, g_shotMs, g_logFrames; static volatile LONG g_frame; static DWORD g_lastShot; static int g_shotNo;
// Which build this is: when it was made and from which commit ("+": with changes that were not committed). tools/build.bat gives the commit. First line of every log, on our pages in the menu (VersionText), and in the name of what tools/package.sh keeps.
#ifndef MOD_REV
#define MOD_REV unknown
#endif
#define TEXTOF2(x) #x
#define TEXTOF(x) TEXTOF2(x)
static const char* Version() { static char t[60]; if (!*t) { static const char M[] = "JanFebMarAprMayJunJulAugSepOctNovDec", D[] = __DATE__; char m[4] = { D[0], D[1], D[2], 0 }; sprintf_s(t, "%s-%02d-%02d %.5s (%s)", D + 7, (int)(strstr(M, m) - M) / 3 + 1, atoi(D + 4), __TIME__, TEXTOF(MOD_REV)); } return t; }
// The log of the last start is not thrown away: the last ten lie in "older logs", named by the time they ended. (Until 25 December only one was kept, as splitscreen_before.log; two restarts, and what had happened was lost.)
static const char OLDER[] = "older logs"; static void LogOpen() {
    static int tried; if (tried++ >= 3) return; char p[MAX_PATH], o[MAX_PATH]; static char have[200][24]; int n = 0; sprintf_s(o, "%s\\%s", g_dir, OLDER);
    for (const char* f : { "splitscreen_before.log", "splitscreen.log" }) { WIN32_FILE_ATTRIBUTE_DATA a; FILETIME l; SYSTEMTIME t; sprintf_s(p, "%s\\%s", g_dir, f); if (!GetFileAttributesExA(p, GetFileExInfoStandard, &a) || !FileTimeToLocalFileTime(&a.ftLastWriteTime, &l) || !FileTimeToSystemTime(&l, &t)) continue; CreateDirectoryA(o, 0); char to[MAX_PATH]; sprintf_s(to, "%s\\%04d-%02d-%02d %02d.%02d.%02d.log", o, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); MoveFileExA(p, to, MOVEFILE_REPLACE_EXISTING); }
    WIN32_FIND_DATAA d; sprintf_s(p, "%s\\*.log", o); HANDLE h = FindFirstFileA(p, &d); if (h != INVALID_HANDLE_VALUE) { do { int v[6]; char rest[8]; if (strlen(d.cFileName) == 23 && sscanf_s(d.cFileName, "%4d-%2d-%2d %2d.%2d.%2d%7s", v, v + 1, v + 2, v + 3, v + 4, v + 5, rest, 8) == 7 && !strcmp(rest, ".log") && n < 200) strcpy_s(have[n++], d.cFileName); } while (FindNextFileA(h, &d)); FindClose(h); }      // only files with such a name are ever deleted
    qsort(have, n, sizeof *have, [](const void* a, const void* b) { return strcmp((const char*)a, (const char*)b); }); for (int i = 0; i < n - 10; i++) { sprintf_s(p, "%s\\%s", o, have[i]); DeleteFileA(p); }
    sprintf_s(p, "%s\\splitscreen.log", g_dir); g_log = _fsopen(p, "w", _SH_DENYNO); if (!g_log) return; SYSTEMTIME t; GetLocalTime(&t); fprintf(g_log, "Split Screen Plus, version %s, started %04d-%02d-%02d %02d:%02d:%02d, %d older logs\n", Version(), t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, min(n, 10)); }
static void Log(const char* f, ...) {
    if (!g_log) { LogOpen(); if (!g_log) return; }
    va_list a; va_start(a, f); fprintf(g_log, "[%7lu f%ld] ", GetTickCount() - g_t0, g_frame); vfprintf(g_log, f, a); fputc('\n', g_log); fflush(g_log); va_end(a);
}
// Every setting is read from the disk once and then remembered: some places ask in every frame.
static int Ini(const char* k, int d) {
    static struct { char key[28]; int v; } got[400]; static volatile int n; static SRWLOCK lock = SRWLOCK_INIT; const int NONE = 0x7FFFFF11; int m = n; for (int i = 0; i < m; i++) if (!strcmp(got[i].key, k)) return got[i].v == NONE ? d : got[i].v;
    char p[MAX_PATH]; sprintf_s(p, "%s\\splitscreen.ini", g_dir); int v = GetPrivateProfileIntA("test", k, NONE, p); AcquireSRWLockExclusive(&lock); if (n < 400 && strlen(k) < 28) { strcpy_s(got[n].key, k); got[n].v = v; MemoryBarrier(); n = n + 1; } ReleaseSRWLockExclusive(&lock); return v == NONE ? d : v;
}

// spawn=: after how many frames of play the others appear (0 = never, test). One place for it: with two defaults the players 2-4 never came when there was no settings file.
static int SpawnAfter() { return Ini("spawn", 60); }

// ---- addresses, valid for this build only (checked in CheckBuild) ----
static const char* BUILD = (const char*)0x7552C0;
static void** VT_DrawFrame = (void**)(0x764F14 + 16 * 4);       // ZRenderDrawD3D[16](renderer)
static void** VT_SetViewport = (void**)(0x7628EC + 65 * 4);      // ZRenderWintelD3D[65](x,y,w,h)
static u32* P_DeviceHolder = (u32*)0x909F0C;                      // -> object, device at +4

// Asking Windows is slow, and it is asked for every key of every player: 3 % of the time. A page that could be read counts as readable for the rest of the same frame (and of the same 16 ms).
static int g_abOld;      // test ab=: see AbTest
static bool Asked(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION m; if (!VirtualQuery(p, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return (u8*)p + n <= (u8*)m.BaseAddress + m.RegionSize;
}
static bool Readable(const void* p, size_t n) {
    static __declspec(thread) struct { u32 page; LONG frame; DWORD tick; } known[256]; static int keep = -1; if (keep < 0) { char f[MAX_PATH]; sprintf_s(f, "%s\\splitscreen.ini", g_dir); keep = GetPrivateProfileIntA("test", "askonce", 1, f); }
    u32 page = (u32)p >> 12; if (!keep || (g_abOld & 8) || !n || ((u32)p + n - 1) >> 12 != page) return Asked(p, n); auto& k = known[(page ^ page >> 8) & 255]; DWORD t = GetTickCount();
    if (k.page == page && k.frame == g_frame && k.tick == t) return true; if (!Asked(p, n)) return false; k.page = page; k.frame = g_frame; k.tick = t; return true;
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
        if (!(i & 63) && !Readable(s + i, 256)) break;
        u32 v = s[i]; if (v < 0x401010 || v >= 0x750000) continue; u8* p = (u8*)v;
        bool call = p[-5] == 0xE8 || (p[-2] == 0xFF && (p[-1] & 0xF8) == 0xD0) || (p[-3] == 0xFF && (p[-2] & 0xF8) == 0x50) || (p[-6] == 0xFF && (p[-5] & 0xF8) == 0x90);
        if (call) { n += sprintf_s(b + n, sizeof b - n, " %x", v); c++; }
    }
    Log("   stack:%s", b);
}
static int g_viewPics, g_plain, g_compare;      // compare=1: after every picture four ordinary one-view frames, the last one saved as 'plain'
static bool g_saved;      // this picture already shows the finished screen
static void SaveSurf(IDirect3DSurface9* f, const char* tag) {
    typedef HRESULT(WINAPI* Save)(LPCSTR, int, IDirect3DSurface9*, const void*, const RECT*);
    HMODULE x = GetModuleHandleA("d3dx9_27.dll"); Save save = x ? (Save)GetProcAddress(x, "D3DXSaveSurfaceToFileA") : 0; if (!save || !f) return;
    char p[MAX_PATH]; sprintf_s(p, "%s\\shot_%02d_%s.bmp", g_dir, g_shotNo, tag); HRESULT h = save(p, 0, f, 0, 0); if (FAILED(h)) Log("save %s failed %lx", tag, h);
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
static Present_t oPresent; static Reset_t oReset; static bool g_shot; static const int MAXP = 4; static IDirect3DSurface9* g_view[MAXP]; static int g_viewN; static IDirect3DDevice9* g_viewDev;      // the game has four player slots, so four is the most
static void DropKept(); static void DropViews() { DropKept(); for (auto& v : g_view) if (v) { v->Release(); v = 0; } g_viewDev = 0; }
static HRESULT STDMETHODCALLTYPE hPresent(IDirect3DDevice9* d, const RECT* a, const RECT* b, HWND w, const RGNDATA* r) {
    if (g_shot) { IDirect3DSurface9* bb = 0; if (SUCCEEDED(d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb))) { if (!g_saved) SaveSurf(bb, "present"); bb->Release(); } g_saved = g_shot = false; g_shotNo++; }
    return oPresent(d, a, b, w, r);
}
typedef HRESULT(STDMETHODCALLTYPE* ScPresent_t)(IDirect3DSwapChain9*, const RECT*, const RECT*, HWND, const RGNDATA*, DWORD); static ScPresent_t oScPresent;
static HRESULT STDMETHODCALLTYPE hScPresent(IDirect3DSwapChain9* c, const RECT* a, const RECT* b, HWND w, const RGNDATA* r, DWORD f) {
    static bool once; if (!once) { once = true; Log("first swap chain present"); }
    if (g_shot) { IDirect3DSurface9* bb = 0; if (SUCCEEDED(c->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &bb))) { if (!g_saved) SaveSurf(bb, "present"); bb->Release(); } g_saved = g_shot = false; g_shotNo++; }
    return oScPresent(c, a, b, w, r, f);
}
static void OvDrop(); static HRESULT STDMETHODCALLTYPE hReset(IDirect3DDevice9* d, D3DPRESENT_PARAMETERS* p) { Log("device reset"); DropViews(); OvDrop(); return oReset(d, p); }
// Test runs only (ini background=1): the game stops drawing when its window loses the focus, so it is not told.
static WNDPROC oWnd; static HWND g_wnd;
static LRESULT CALLBACK hWnd(HWND w, UINT m, WPARAM a, LPARAM b) { if ((m == WM_ACTIVATE && LOWORD(a) == WA_INACTIVE) || (m == WM_ACTIVATEAPP && !a) || m == WM_KILLFOCUS) { Log("focus lost, game not told (%x)", m); return 0; } return CallWindowProcA(oWnd, w, m, a, b); }
static void HookDevice(IDirect3DDevice9* d) {
    void** vt = *(void***)d; if (vt[17] == hPresent) return;
    D3DDEVICE_CREATION_PARAMETERS cp; if (Ini("background", 0) && SUCCEEDED(d->GetCreationParameters(&cp)) && cp.hFocusWindow && cp.hFocusWindow != g_wnd) { g_wnd = cp.hFocusWindow; oWnd = (WNDPROC)SetWindowLongA(g_wnd, GWL_WNDPROC, (LONG)hWnd); Log("window %p keeps running in the background", g_wnd); }
    oPresent = (Present_t)PatchSlot(&vt[17], hPresent); oReset = (Reset_t)PatchSlot(&vt[16], hReset); Log("hooked device %p", d);
    IDirect3DSwapChain9* c = 0; if (SUCCEEDED(d->GetSwapChain(0, &c)) && c) { void** cv = *(void***)c; if (cv[3] != hScPresent) { oScPresent = (ScPresent_t)PatchSlot(&cv[3], hScPresent); Log("hooked swap chain %p", c); } c->Release(); }
}
static bool MakeViews(IDirect3DDevice9* d, const D3DSURFACE_DESC& s, int n) {
    if (g_viewDev == d && g_viewN == n) return true; DropViews();
    for (int i = 0; i < n; i++) { HRESULT h = d->CreateRenderTarget(s.Width, s.Height, s.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &g_view[i], 0); if (FAILED(h)) { Log("CreateRenderTarget failed %lx", h); DropViews(); return false; } }
    g_viewDev = d; g_viewN = n; Log("%d view surfaces %ux%u format %d, target multisample %d", n, s.Width, s.Height, s.Format, s.MultiSampleType); return true;
}

// ---- camera record (ZRenderEntryCameraD3D): flags +0x30 (0x100 = drawing), 3x3 camera-to-world +0x48, position +0x6C, y is up ----
static int g_ab; static float g_yaw; static void* g_turn;      // g_turn: the ZCAMERA whose transform is changed during the second pass
static void Turn(float* m) { float k[9]; memcpy(k, m, sizeof k); float c = cosf(g_yaw), q = sinf(g_yaw); for (int i = 0; i < 3; i++) { m[i] = c * k[i] + q * k[6 + i]; m[6 + i] = c * k[6 + i] - q * k[i]; } }   // about world Y (up)
// Everything the mod keeps per player. Player 1 is the game's own 47; the others are copies of him.
struct Link { u8 *a, *geom; };
struct Player { float zoomTurn; u8 offNet; u8 *geom, *grp; u32 ref;          // his 47, the group that is moved when he walks, his object id
    bool own; float xf[12]; u8 cam[0x1000];       // own: he has his own camera. Its matrix (forwards, up, right), position and contents while it is not in use
    Link links[8]; int nLinks; u32 seen[2]; int updates, huds; bool first;
    u8 scope[0x2C]; u32 scopeOn; float scopeXf[12];      // the enlarged picture in the middle of some scopes (ScopeCopy)
    float lens[2]; u32 frame[6]; u8 mask[0x70];                 // viewing angle and near distance of his camera, and his scope / binocular / keyhole mask (MaskCopy)
    u8 box[92];                                   // his weapon box and crosshair while it is not his turn (BoxCopy)
    u32 guide[4]; float zoneAt[3]; };                              // the pipe, ladder, ledge or fence he is on, and the one before; what his stick says for the camera (SwitchTo)
static Player P[MAXP + 1]; static int g_n, g_want;      // [1..g_n] are in the level; g_want: how many there should be
static int g_side;                                // whose view is being drawn (0 = none)
static int OptNum(int k);      // options.h
// Two players: side by side (each sees the middle half of the picture's width) or, option "Top and bottom", one above the other (the middle half of its height). So little height leaves no room for 47 from head to foot, so the usual angle of 1.5 is made wider there (ours: 1.3 times as much to be seen; what somebody looks through, a scope for instance, keeps its own).
static bool g_two; static bool Stacked(); static float Wider(float angle) { static float k = Ini("stackwide", 130) / 100.0f; return Stacked() && angle > 1.2f && angle < 2 ? 2 * atanf(tanf(angle / 2) * k) : angle; }
static int g_views = 1, g_pass;      // how many views this frame shows, and which one is being drawn now (0 = none)
static int IndexOf(void* geom) { for (int i = 1; i <= g_n; i++) if (P[i].geom == geom) return i; return 0; }
struct Cam { u8* geom; u8* entry; };
static bool IsFilmCam(u8* geom), Watching(int v); static int FilmOf(); static void FilmTurn(int who), FilmView(int side), FilmForget(), FilmHook(), LaserForget(), LaserHook(), LaserTurn(int i), AimTurn(int i);      // film.h
static Cam MainCamera(u8* draw, bool log) {     // same walk as the game: views -> cameras that are switched on -> their draw record
    Cam best = { 0, 0 }; u32 n = *(u32*)(draw + 0x88);
    for (u32 i = 0; i < n && i < 32; i++) {
        u8* v = *(u8**)(draw + 0x8C + i * 4); u32 g = *(u32*)(v + 0x60);
        for (u32 j = 0; j < g && j < 16; j++) {
            u8* geom = *(u8**)(v + 0x64 + j * 4); typedef bool(__fastcall* On)(void*, void*); if (!(*(On**)geom)[0x220 / 4](geom, 0)) continue;
            u32 id = *(unsigned short*)(*(u8**)(geom + 4) + 0x58); u8* en = id ? *(u8**)(draw + 0x7F70 + id * 4) : 0; if (!en) continue;
            if (log) { float* q = (float*)(en + 0x6C); Log("  camera view %lu.%lu %p %s record %p pos %.0f %.0f %.0f fov %.2f flags %x", i, j, geom, ClassName(geom), en, q[0], q[1], q[2], *(float*)(en + 0xA4), *(u32*)(en + 0x30)); }
            if (!best.geom && !IsFilmCam(geom)) { best.geom = geom; best.entry = en; }
        }
    }
    return best;
}
// Size of the display. The game lays it out in dots, so at 2560x1440 it is tiny. Every piece is made bigger where it is handed to the draw buffer (hSprites). The menus are made for 1024x768 and only moved to the middle of a bigger screen; they go the same way.
static void NotorFrame(), SleepFrame(), SleepForget(); static bool MenuUp(), HudLow(int v), HudTop(int v), Gone(int i), OthersLive(int but), PatchCall(u32 at, u32 want, void* to); static int& FilmCount(); static bool g_mission;      // a mission's level is loaded, not the main menu
static float FitScale() { int* s = (int*)(*(u8**)0x81F820 + 0x84); return max(1.0f, min(s[0] / 1024.0f, s[1] / 768.0f)); } static int SizeOf(bool hud);      // options: 0 the game's own size, 1 fits the screen, 2 and 3 larger still (wish of the players)
static float Larger(bool hud) { int k = SizeOf(hud); return k == 3 ? (hud ? 1.5f : 1.4f) : k == 2 ? (hud ? 1.25f : 1.2f) : 1; } static float UiScale() { return SizeOf(false) ? FitScale() * Larger(false) : 1; } static float HudScale() { return SizeOf(true) ? FitScale() * Larger(true) : 1; }      // menus; display while playing
// 0x4E5E70: camera->GetWorldTransform(float rot[9], float pos[3]); body is "ecx = [ecx+4]; jmp 0x4335B0"
typedef void(__fastcall* GetXf_t)(void*, void*, float*, float*);
static bool CamerasReady(u8* draw) {      // the game's own walk, which crashes (0x4B0267) on a camera that is on but has no draw record yet
    u32 n = *(u32*)(draw + 0x88); for (u32 i = 0; i < n && i < 32; i++) { u8* v = *(u8**)(draw + 0x8C + i * 4); u32 g = *(u32*)(v + 0x60);
        for (u32 j = 0; j < g && j < 16; j++) { u8* geom = *(u8**)(v + 0x64 + j * 4); typedef bool(__fastcall* On)(void*, void*); if (!(*(On**)geom)[0x220 / 4](geom, 0)) continue; u32 id = *(unsigned short*)(*(u8**)(geom + 4) + 0x58); if (!id || !*(u8**)(draw + 0x7F70 + id * 4)) return false; } }
    return true;
}
static void __fastcall hGetXf(void* geom, void* e, float* m, float* pos) { ((GetXf_t)0x4335B0)(*(void**)((u8*)geom + 4), 0, m, pos); if (geom == g_turn) { if (P[g_side].own) { memcpy(m, P[g_side].xf, 36); memcpy(pos, P[g_side].xf + 9, 12); } else Turn(m); } }
static bool HookGetXf() {
    static const u8 want[] = { 0x8B, 0x49, 0x04, 0xE9 }; u8* f = (u8*)0x4E5E70; if (memcmp(f, want, 4)) return false;
    DWORD o; VirtualProtect(f, 8, PAGE_EXECUTE_READWRITE, &o); f[0] = 0xE9; *(u32*)(f + 1) = (u32)hGetXf - (u32)f - 5; VirtualProtect(f, 8, o, &o); FlushInstructionCache(GetCurrentProcess(), f, 8); return true;
}
// ---- the other players: clones of 47 ----
static const u32 VT_HITMAN = 0x78FE8C; static DWORD g_botStart; static u8 *g_new, *g_draw; static int g_alive, g_spawnAt; static DWORD g_aliveAt;      // g_alive: frames in a row that 47 has been updated with the camera near him (not in an opening scene)
static void WorldPos(u8* geom, float* pos) { float m[9]; ((GetXf_t)0x4335B0)(*(void**)(geom + 4), 0, m, pos); }
static u8* GameData() { return *(u8**)0x81F83C; }
// "The current 47" is kept twice: a pointer (+0xA40) and his object id (+0xA44, m_rHitman in the guide). Both are written when a 47 is set up (0x5F995D, 0x5F9964).
struct Cur { u8* ptr; u32 ref; }; static Cur& Current() { return *(Cur*)(GameData() + 0xA40); }
static u8*& Slot0() { return *(u8**)(GameData() + 0xA20); }      // the first of the four player slots (guide: GetPlayer(0)); doors, human shields and items ask for it. It follows the current player.
static int ScanGameData(const char* when, u8* want) {      // every place the game-data block points at a 47
    u8* g = GameData(); int n = 0; if (!g) return 0;
    for (u32 o = 0; o < 0x6A00; o += 4) { if (!Readable(g + o, 4)) break; u8* v = *(u8**)(g + o); if ((u32)v < 0x10000 || ((u32)v & 3) || !Readable(v, 4) || *(u32*)v != VT_HITMAN) continue; if (!want || v == want) { Log("  %s: game data +%lx -> 47 %p", when, o, v); n++; } }
    return n;
}
// Attached "events" (behaviours) of an object: list at geom+8.
static int Events(u8* geom, u8** out, int max) {
    struct It { u32 p; unsigned short w; u8 end, x; } it = {}; int n = 0; u8* ex = *(u8**)(geom + 8); if (!ex) return 0; void* list = ex + 2; void* mgr = *(void**)0x8B90B8;
    typedef void(__fastcall* Init_t)(void*, void*, It*); typedef u32(__fastcall* Get_t)(void*, void*, It*); typedef u8*(__fastcall* Res_t)(void*, void*, u32); typedef void(__fastcall* Next_t)(void*, void*, It*);
    ((Init_t)0x4C4790)(list, 0, &it);
    while (!it.end && n < max) { u32 id = ((Get_t)0x4C4820)(list, 0, &it); u8* e = ((Res_t)0x4613B0)(mgr, 0, id); if (e) out[n++] = e; if (*(u8*)list != 3) break; ((Next_t)0x4C4740)(*(void**)0x971374, 0, &it); }
    return n;
}
static void MatchEvents(u8* a, u8* b) {
    u8 *ea[64], *eb[64]; int na = Events(a, ea, 64), nb = Events(b, eb, 64); Log("events: player 1 has %d, copy has %d", na, nb);
    for (int i = 0; i < na; i++) {
        const char* c = ClassName(ea[i]); char name[80]; strcpy_s(name, c ? c : "?"); int j = 0; while (j < nb && *(u32*)eb[j] != *(u32*)ea[i]) j++;
        if (j == nb) { Log("  %-44s missing on the copy", name); continue; }
        char d[400] = ""; int k = 0, m = 0; for (int o = 0x10; o < 0xC0; o += 4) if (Readable(ea[i] + o, 4) && Readable(eb[j] + o, 4) && *(u32*)(ea[i] + o) && !*(u32*)(eb[j] + o) && m++ < 24) k += sprintf_s(d + k, sizeof d - k, " +%x=%x", o, *(u32*)(ea[i] + o));
        Log("  %-44s empty on the copy:%s", name, d);
        if (strstr(name, "ZPostFilterAnimEvent")) { for (int o = 0x8C; o <= 0xA8; o += 4) *(u32*)(eb[j] + o) = *(u32*)(ea[i] + o); /* always: a new event has leftovers there, not zeros (guide: m_PostFilterFrames) */ Log("    tables shared with player 1"); }
        eb[j] = eb[--nb];
    }
}
static const char* GeomName(u8* g) { const char* n = *(const char**)(*(u8**)(g + 4) + 0x6C); return n && Readable((void*)n, 4) ? n : "-"; }
static void ListGroup(const char* what, u8* group) {       // a group and everything in it
    typedef void(__fastcall* Next_t)(void*, void*, u8**); u8* it = *(u8**)(group + 4); Log("%s: list number %d", what, *(unsigned short*)(it + 0x5A));
    for (int n = 0; it && n < 60; n++) { u8* g = *(u8**)(it + 0x60); const char* c = g ? ClassName(g) : 0; Log("   %p %-34s '%s' flags %x", g, c ? c : "-", g ? GeomName(g) : "", *(u32*)(it + 0x3C)); (*(Next_t**)group)[0x80 / 4](group, 0, &it); }
}
// Things attached to a body (tie, items): *(geom+0x84): count at +0x14, 0x38-byte entries from +0x18 that start with an object id; a second id list has its count at +0x314.
// The body moves and shades them every frame (0x474390). A copy still names player 1's things, so point it at its own.
static u8* BaseOf(u32 id) { typedef u8*(__fastcall* F)(void*, void*, u32); return id ? ((F)0x462AD0)(*(void**)0x8B90C0, 0, id) : 0; }
static u32 IdOf(u8* base) { typedef u32(__fastcall* F)(void*, void*, u8*); return ((F)0x4628A0)(*(void**)0x8B90C0, 0, base); }
static int Tree(u8* group, u8** out, int max) { typedef void(__fastcall* Next_t)(void*, void*, u8**); int n = 0; for (u8* it = *(u8**)(group + 4); it && n < max; (*(Next_t**)group)[0x80 / 4](group, 0, &it)) out[n++] = it; return n; }
static u32 Counterpart(u32 id, u8** t0, int n0, u8** t1, int n1, bool* mine) {     // same name and class in the other group; 0 if there is none
    u8* b = BaseOf(id); *mine = false; for (int i = 0; i < n0; i++) if (t0[i] == b) *mine = true; if (!*mine) return id;
    u8* g = *(u8**)(b + 0x60); for (int i = 0; i < n1; i++) { u8* h = *(u8**)(t1[i] + 0x60); if (g && h && *(u32*)g == *(u32*)h && (b == t0[0] ? i == 0 : !strcmp(GeomName(g), GeomName(h)))) return IdOf(t1[i]); } return 0;
}
static void Attachments(int who) {       // every frame: cheap unless a list names something of player 1's
    u8 *g1 = P[1].grp, *g2 = P[who].grp, *a = *(u8**)(P[1].geom + 0x84), *b = *(u8**)(P[who].geom + 0x84); if (!a || !b || a == b) return; u32* seen = P[who].seen;
    for (int list = 0; list < 2; list++) { u32* cnt = (u32*)(b + (list ? 0x314 : 0x14)); u32 step = list ? 4 : 0x38; u8* e = b + (list ? 0x318 : 0x18); if (*cnt > (list ? 64u : 12u)) continue;
        bool log = *cnt != seen[list]; if (log) Log("attachments list %d: player 1 %d, player %d %d (frame %d)", list, *(u32*)(a + (list ? 0x314 : 0x14)), who, *cnt, g_frame); if (!*cnt) { seen[list] = 0; continue; }
        u8 *t0[64], *t1[64]; int n0 = Tree(g1, t0, 64), n1 = Tree(g2, t1, 64);
        for (u32 i = 0; i < *cnt;) { u32* id = (u32*)(e + i * step); bool mine; u32 to = Counterpart(*id, t0, n0, t1, n1, &mine); u8* bs = BaseOf(*id); u8* g = bs ? *(u8**)(bs + 0x60) : 0;
            if (log || mine) Log("  %x %s '%s'%s -> %x", *id, g ? ClassName(g) : "-", g ? GeomName(g) : "-", mine ? " is player 1's" : "", to);
            if (!mine || !Ini("attach", 1)) { i++; continue; } if (to) { *id = to; i++; } else { --*cnt; memmove(e + i * step, e + *cnt * step, step); } }
        seen[list] = *cnt; }
}
static u8* TieIn(u8* grp) { u8* t[64]; int n = Tree(grp, t, 64); for (int i = 0; i < n; i++) { u8* o = *(u8**)(t[i] + 0x60); if (o && *(u32*)o == 0x7818CC) return o; } return 0; }
// ---- the copies' ties ----
// Field names follow the Open Blood Money sources (cloth.h, physicslinkage.h); in the PC game the cloth fields sit 4 bytes later.
// A cloth keeps its state in a data block with room for one wearer, and hangs on the body through ZPhysicsLinkage events whose copy comes out empty.
static u8* Mirror(u8* base, u8** t0, u8** t1, int n) { for (int i = 0; i < n; i++) if (t0[i] == base) return t1[i]; return 0; }
static u8* Linkage(u8* geom) { u8* ev[64]; int n = Events(geom, ev, 64); for (int i = 0; i < n; i++) if (*(u32*)ev[i] == 0x78143C) return ev[i]; return 0; }
static Link* g_links; static int g_nLinks;      // player 1's linkage event, the copy's part that needs one
// Things on 47 that are borrowed from a shared supply (guide: ZAllocMany; the breath cloud in the snow of mission 2) cannot be copied one by one: that stopped the copy at 0x4FF147. They are decoration, the others go without.
static const u32 SUPPLY[] = { 0x76EEE4, 0x78C184, 0x798554 };      // function tables of ZAllocMany, ZCigs, ZHM3ClipParticleControl
static bool Borrowed(u8* geom) { for (u32 vt : SUPPLY) if (geom && *(u32*)geom == vt) return true; return false; }
static bool Inside(u8* b, u8* top) { for (int n = 0; b && n < 50; n++, b = *(u8**)(b + 0x50)) if (b == top) return true; return false; }
static bool GiveTie(u8* pg, u8* grp) {       // after the group is copied, before it is set up
    u8 *t0[64], *t1[64]; int n = Tree(pg, t0, 64), n1 = Tree(grp, t1, 64); { int m = 0; u8* skip = 0; for (int i = 0; i < n; i++) { if (skip && Inside(t0[i], skip)) continue; skip = Borrowed(*(u8**)(t0[i] + 0x60)) ? t0[i] : 0; if (!skip) t0[m++] = t0[i]; } n = m; } u8 *a = TieIn(pg), *b = TieIn(grp);
    if (!a || !b || n != n1) { Log("tie: %p %p, parts %d %d, left out", a, b, n, n1); return false; }
    for (int i = 1; i < n; i++) if (strcmp(GeomName(*(u8**)(t0[i] + 0x60)), GeomName(*(u8**)(t1[i] + 0x60)))) { Log("tie: part %d differs, left out", i); return false; }
    g_nLinks = 0; for (int i = 0; i < n && g_nLinks < 8; i++) { u8* ea = Linkage(*(u8**)(t0[i] + 0x60)); if (!ea) continue; g_links[g_nLinks].a = ea; g_links[g_nLinks++].geom = *(u8**)(t1[i] + 0x60); }
    if (!g_nLinks) { Log("tie: player 1's hangs on nothing, left out"); return false; }
    u8* block = *(u8**)(a + 0xAC); u32 parts = *(u32*)(a + 0x40), slots = *(u32*)(a + 0x18), boxes = *(u32*)(a + 0x74), planes = *(u32*)(a + 0x8C);
    if (!block || slots != 1 || parts > 500 || boxes > 16 || planes > 32) { Log("tie: unexpected data, left out"); return false; }
    u8* pos = *(u8**)(*(u8**)(a + 0x58)); u32 size = (u32)(pos + parts * 24 - block); if (size > 0x10000) { Log("tie: block of %lu bytes, left out", size); return false; }
    typedef void*(__cdecl* New_t)(u32, const char*, int); New_t make = (New_t)0x446620;
    memcpy(b + 0x14, a + 0x14, 0xB2 - 0x14); u8* own = (u8*)make(size + 16, "splitscreen", 1); memcpy(own, block, size); int d = (int)(own - block);
    for (int o : { 0x48, 0x4C, 0x54, 0x58, 0x60, 0x64, 0x68, 0x70, 0x84, 0xAC }) { u8* v = *(u8**)(b + o); if (v < block || v > block + size) { if (v) Log("tie: +%x points outside the block", o); continue; } *(u8**)(b + o) = v + d; }
    u8* slot = *(u8**)(b + 0x58); *(u8**)slot += d; *(u32*)(slot + 8) = 0; *(u32*)(slot + 12) = 0; *(float*)(own + 4) = 0; *(u32*)(b + 0x5C) = 0; *(u32*)(b + 0x98) = 0;
    *(float*)(b + 0x30) = 1 - *(float*)(a + 0x30);           // setup turns this value round, and player 1's has already been through it
    u8 **bx = (u8**)make(boxes * 4 + 4, "splitscreen", 2), **pl = (u8**)make(planes * 4 + 4, "splitscreen", 3); bool ok = true;
    for (u32 i = 0; i < boxes; i++) { u8* m = Mirror(*(u8**)((*(u8***)(a + 0x78))[i] + 4), t0, t1, n); bx[i] = m ? *(u8**)(m + 0x60) : 0; ok &= m != 0; }
    for (u32 i = 0; i < planes; i++) { pl[i] = Mirror((*(u8***)(a + 0x94))[i], t0, t1, n); ok &= pl[i] != 0; }
    *(u8***)(b + 0x78) = bx; *(u8***)(b + 0x94) = pl; if (!ok) { *(u32*)(b + 0x74) = 0; *(u32*)(b + 0x8C) = *(u32*)(b + 0x90) = 0; Log("tie: anchor or collision part not found"); }
    Log("tie: %lu points, own block of %lu bytes, %d linkages", parts, size, g_nLinks); return true;
}
static void TieStarted(u8* grp, u8* p2) {       // after setup and start: the wearer is the copy, hung exactly as on player 1
    u8* b = TieIn(grp); if (!b) return; *(u32*)(b + 0x7C) = IdOf(*(u8**)(p2 + 4)); *(u8**)(b + 0x80) = grp;
    typedef void*(__cdecl* Mgr_t)(); typedef u8*(__fastcall* Find_t)(void*, void*, const char*); typedef u8*(__cdecl* Create_t)(u8*); typedef void(__fastcall* Put_t)(void*, void*, u8*); typedef void(__cdecl* Begin_t)(u8*); typedef void(__fastcall* Void_t)(void*, void*);
    for (int i = 0; i < g_nLinks; i++) {                 // the game's own "add event" (0x4E8030), with the owner filled in before the event starts
        u8 *a = g_links[i].a, *geom = g_links[i].geom, *kind = ((Find_t)0x4613F0)(((Mgr_t)0x4E0B00)(), 0, "ZGEOM_PhysicsLinkage"), *e = kind ? (*(Create_t*)(kind + 0x38))(kind) : 0; if (!e) { Log("  no linkage event made"); continue; }
        (*(Put_t**)geom)[0x10C / 4](geom, 0, e); *(u32*)(e + 0x6C) = IdOf(*(u8**)(p2 + 4)); *(u32*)(e + 0x70) = *(u32*)(a + 0x70); ((Begin_t)0x4E08D0)(e); int st = e[0x68]; if (!(st & 0x10)) (*(Void_t**)e)[0x44 / 4](e, 0);
        Log("  linkage on '%s': player 1 bone %d status %x, copy bone %d status %x then %x", GeomName(geom), *(short*)(a + 0x30), a[0x68], *(short*)(e + 0x30), st, e[0x68]); memcpy(e + 0x34, a + 0x34, 0x30); *(u32*)(e + 0x70) = 0; }
}
// 47's helpers look up "the current 47" once, when they are made, and keep it (m_pHitman in the Open Blood Money sources). Player 2's are
// partly made while player 1 is current. Find them by comparing both bodies: same field, same class, both naming player 1.
static void Owners(u8* a, u8* b, bool fix) {
    int found = 0; for (int o = 0x10; o < 0x1400; o += 4) {
        if (!Readable(a + o, 4) || !Readable(b + o, 4)) break; u8 *x = *(u8**)(a + o), *y = *(u8**)(b + o);
        if (y == a && x == a) { Log("  +%x itself names player 1", o); found++; if (fix) *(u8**)(b + o) = b; continue; }
        if (!x || !y || x == y || x == a || y == b || ((u32)x & 3) || ((u32)y & 3) || !Readable(x, 0x40) || !Readable(y, 0x40)) continue;
        bool same = *(u32*)x == *(u32*)y && *(u32*)x > 0x750000 && *(u32*)x < 0x7F0000; const char* cn = same ? ClassName(y) : 0;
        for (int k = 0; k < 0x100; k += 4) { if (!Readable(x + k, 4) || !Readable(y + k, 4)) break; if (*(u8**)(x + k) == a && *(u8**)(y + k) == a) { Log("  +%x %s (%lx) +%x names player 1", o, cn ? cn : "-", *(u32*)y, k); found++; if (fix) *(u8**)(y + k) = b; } } }
    Log("the copy's helpers naming player 1: %d%s", found, found && fix ? ", corrected" : "");
}
static void* __fastcall NoTie(void*, void*, void*, const char*, int) { return 0; }
// test (at=distance): puts a new player next to the person in the level whose distance from player 1 is closest to that (guide: ZGameData::actor_vec, +0x008): a spot where people can stand
static int g_actType = 0x30;      // guide: ZAction::m_eType
static void NearSomebody(int want, float* gp) {
    u8* g = GameData(); float me[3], w[3], best[3] = {}, off = 1e9f; WorldPos(P[1].geom, me); int n = 0; static u8* seen[600];
    for (u32 o = 8; o < 0xA18; o += 4) { u8* a = *(u8**)(g + o); if ((u32)a < 0x10000 || ((u32)a & 3) || !Readable(a, 0x100) || !Readable(*(void**)a, 4) || !strstr(ClassName(a), "Actor")) continue; bool twice = false; for (int k = 0; k < n; k++) twice |= seen[k] == a; if (twice || n >= 600) continue; seen[n++] = a;
        WorldPos(a, w); float x = w[0] - me[0], z = w[2] - me[2], d = sqrtf(x * x + z * z); if (fabsf(d - want) < off) { off = fabsf(d - want); memcpy(best, w, 12); } }
    if (!n) { Log("test: no people found"); return; } gp[0] += best[0] + 60 - me[0]; gp[1] += best[1] - me[1]; gp[2] += best[2] - me[2]; Log("test: %d people, wanted %d away, placed at %.0f %.0f %.0f", n, want, best[0], best[1], best[2]);
}
// Test: what is there in this level? Objects by their table (all objects have numbers from 1 on, 112 to a block) and actions waiting on objects (guide: ZAction, table of all events).
static const struct { u32 vt; const char* name; } THINGS[] = { { 0, "-" }, { 0x7876B4, "clothes" }, { 0x789714, "body container" }, { 0x7972F4, "item container" }, { 0x78A074, "search gate" }, { 0x788CAC, "lift button" } };
static int Things(int kind, u8** out, int max) {      // kind 1..5: THINGS; 100 + type: objects with an action of that type
    int n = 0; if (kind < 100) { u8* mgr = *(u8**)0x8B90C0; if (kind < 1 || kind > 5) return 0; u32 top = *(u32*)(*(u8**)(mgr + 0xC) + 8) * 112; for (u32 k = 0; k < top && n < max; k++) { u8* b = ((u8*(__fastcall*)(void*, void*, u32))0x462AD0)(mgr, 0, k + 1); if (!Readable(b, 0x64)) continue; u8* g = *(u8**)(b + 0x60); if (g && !((u32)g & 3) && Readable(g, 8) && *(u32*)g == THINGS[kind].vt && *(u8**)(g + 4) == b) out[n++] = g; } return n; }
    u8* c = *(u8**)(*(u8**)0x8B90B8 + 4); u32 size = *(u32*)(c + 8), step = *(u32*)(c + 4); u8* e = *(u8**)(c + 0xC); for (u32 k = 0; k < size && n < max; k++) { u8* a = *(u8**)(e + k * step); if (!a || ((u32)a & 3) || !Readable(a, 0x60) || *(u32*)a != 0x776C54) continue; u8* g = *(u8**)(a + 0x24); if (g && Readable(g, 8) && (kind == 100 || *(int*)(a + g_actType) == kind - 100)) { out[n++] = kind == 100 ? a : g; } } return n;
}
static const char* ActText(u8* a, int at) { u8* t = *(u8**)(a + at); return t && Readable(t + 12, 1) ? (char*)t + 12 : ""; }      // guide: ZAction::m_szOriginalString +0x68, m_szActionName +0x6C
static void Errand(); static void Survey() {
    static u8* o[4000]; float w[3]; for (int k = 1; k <= 5; k++) { int n = Things(k, o, 4000); char t[500] = ""; for (int j = 0; j < n && j < 6; j++) { WorldPos(o[j], w); sprintf_s(t + strlen(t), sizeof t - strlen(t), " '%.24s' %.0f %.0f %.0f;", GeomName(o[j]), w[0], w[1], w[2]); } Log("level has %d x %s:%s", n, THINGS[k].name, t); }
    int n = Things(100, o, 4000); static int by[256]; memset(by, 0, sizeof by); for (int j = 0; j < n; j++) { int t = *(int*)(o[j] + g_actType); if (t >= 0 && t < 256) by[t]++; } char t[600] = ""; for (int j = 0; j < 256; j++) if (by[j]) sprintf_s(t + strlen(t), sizeof t - strlen(t), " %d:%d", j, by[j]); Log("level has %d actions, by type:%s", n, t);
    for (int j = 0; j < n && j < 3; j++) { u32* a = (u32*)o[j]; Log("  action on '%s': %lx %lx %lx %lx %lx %lx %lx %lx", GeomName(*(u8**)(o[j] + 0x24)), a[10], a[11], a[12], a[13], a[14], a[15], a[16], a[17]); }
    for (int j = 0; j < n; j++) { u8* a = o[j], *g = *(u8**)(a + 0x24); if (*(int*)(a + g_actType) != 6 || !g || !Readable(g, 8)) continue; WorldPos(g, w); Log("  generic action '%s' / '%s' on '%s' (%s) at %.0f %.0f %.0f, message %x, range %d, state %lx", ActText(a, 0x68), ActText(a, 0x6C), GeomName(g), ClassName(g), w[0], w[1], w[2], *(unsigned short*)(a + 0x34), *(int*)(a + 0x40), *(u32*)(a + 0x48)); }
}
static void NearThing(int kind, float* gp) {      // by=kind, nth=n: player 1 is put 80 beside the (n+1)th nearest thing of that kind; the others appear around him as usual
    static u8* o[4000]; static bool used[4000]; int n = Things(kind, o, 4000), nth = Ini("nth", 0), b = -1; if (!n) { Log("test: nothing of kind %d in this level", kind); return; } float me[3], w[3]; WorldPos(P[1].geom, me); memset(used, 0, sizeof used);
    for (int r = 0; r <= nth && r < n; r++) { float off = 1e12f; b = -1; for (int j = 0; j < n; j++) if (!used[j]) { WorldPos(o[j], w); float x = w[0] - me[0], y = w[1] - me[1], z = w[2] - me[2], d = x * x + y * y * 4 + z * z; if (d < off) { off = d; b = j; } } used[b] = true; }
    WorldPos(o[b], w); Log("test: player 1 beside '%s' at %.0f %.0f %.0f (%d of that kind)", GeomName(o[b]), w[0], w[1], w[2], n); gp[0] += w[0] + Ini("byx", 80) - me[0]; gp[1] += w[1] - me[1]; gp[2] += w[2] + Ini("byz", 0) - me[2];
}
// test (me=distance): player 1 himself is put next to somebody that far away first, so that he also stands among people
static void MoveFirst(int want) {
    typedef void*(__fastcall* Up_t)(void*, void*); typedef void(__fastcall* SetXf_t)(void*, void*, float*, float*); u8* pg = (u8*)((Up_t)0x4326B0)(*(void**)(P[1].geom + 4), 0); if (!pg) { Log("test: player 1's group unknown"); return; } float m[9], gp[3], w[3]; ((GetXf_t)0x4335B0)(*(void**)(pg + 4), 0, m, gp); if (int by = Ini("by", 0)) NearThing(by, gp); else NearSomebody(want, gp); (*(SetXf_t**)pg)[37](pg, 0, m, gp); WorldPos(P[1].geom, w); Log("test: player 1 moved to %.0f %.0f %.0f", w[0], w[1], w[2]);
}
static void EmptyBox(u8* b);
static bool KeptPlace(int who, float* m, float* pos, float* own); static int g_load = -1;
static void MissionItems(); static bool g_foeKnife;      // saves.h, zones.h
#include "gather.h"
static void* g_supplyWas[3]; static u32 g_snap[0x1A80]; static int g_badSpawn; static bool Spawn(int who) {
    Log("---- player %d", who); ScanGameData("before", 0); u8* g_p1 = P[1].geom; if (!g_p1) { Log("no 47 found"); return false; } g_links = P[who].links; char hero[16]; sprintf_s(hero, "Hero%d", who);
    static const int PLACE[MAXP + 1][2] = { { 0, 0 }, { 0, 0 }, { 1, 0 }, { 0, -1 }, { 1, -1 } };      // where he appears: times dx, dz
    u8* g = GameData(); u32* snap = g_snap; memcpy(snap, g, sizeof g_snap);
    typedef void*(__fastcall* Parent_t)(void*, void*); void* parent = ((Parent_t)0x4326B0)(*(void**)(g_p1 + 4), 0);
    float m[9], pos[3], w[3]; ((GetXf_t)0x4E5370)(g_p1, 0, m, pos); WorldPos(g_p1, w);
    Cur was = Current(); Log("current 47 %p, id %lx", was.ptr, was.ref);
    Log("47 %p parent %p %s local %.0f %.0f %.0f world %.0f %.0f %.0f", g_p1, parent, parent ? ClassName(parent) : "-", pos[0], pos[1], pos[2], w[0], w[1], w[2]);
    // The engine has four player slots (game data +0xA20); a 47 registers himself in the one named by his player number (+0x408).
    if (!parent) return false; u8* pg = (u8*)parent; void* top = ((Parent_t)0x4326B0)(*(void**)(pg + 4), 0); void* under = parent;
    Log("player number %d, group's parent %p %s", *(int*)(g_p1 + 0x408), top, top ? ClassName(top) : "-"); ListGroup("player 1's group", pg);
    typedef u8*(__fastcall* Create_t)(void*, void*, void*, const char*, int); typedef bool(__fastcall* Init_t)(void*, void*);
    typedef void(__fastcall* SetXf_t)(void*, void*, float*, float*); typedef void(__fastcall* Start_t)(void*, void*);
    // 47 is moved by moving the group he sits in ("Hero"), so copy the whole group: that brings a 47, his tie and his collision planes.
    // Leave out the tie (a cloth simulation): its data only comes from the mission file, and copying it breaks player 1's own tie (crash at 0x473530).
    void** tieCreate = (void**)(0x7818CC + 100 * 4); bool noTie = Ini("notie", 0) && *tieCreate == (void*)0x4E5B30; if (noTie) PatchSlot(tieCreate, NoTie); void* supply[3]; for (int k = 0; k < 3; k++) g_supplyWas[k] = supply[k] = PatchSlot((void**)(SUPPLY[k] + 100 * 4), NoTie);
    u8* grp = (*(Create_t**)pg)[100](pg, 0, top, hero, 1); if (noTie) PatchSlot(tieCreate, (void*)0x4E5B30); for (int k = 0; k < 3; k++) PatchSlot((void**)(SUPPLY[k] + 100 * 4), supply[k]), g_supplyWas[k] = 0;
    if (!grp) { Log("no group"); return false; }
    ListGroup("his group", grp); u8* c = 0;
    typedef void(__fastcall* Next_t)(void*, void*, u8**); for (u8* it = *(u8**)(grp + 4); it && !c; (*(Next_t**)grp)[0x80 / 4](grp, 0, &it)) { u8* o = *(u8**)(it + 0x60); if (o && *(u32*)o == VT_HITMAN) c = o; }
    if (!c || c == g_p1) { Log("no 47 in the copied group"); return false; }
    // "Already in the list of moved objects" (0x20000000; guide: ZEngineGeomControl::GeomMoved) is copied along when player 1 is just moving. The copy is not in that list, so the engine never noticed that he moves: he stayed
    // in the room where he appeared and was not drawn anywhere else (last mission, on the grass), nor was his light worked out again. The game drops this flag itself when it loads (guide: ZGEOM::LoadObject).
    if (Ini("moved", 1)) { int n = 0, kept = 0; for (u8* it = *(u8**)(grp + 4); it; (*(Next_t**)grp)[0x80 / 4](grp, 0, &it)) if (*(u32*)(it + 0x3C) & 0x20000000) { u8* list = (u8*)0x7F4AA8; bool on = false; for (u32 k = 0, m = min(128u, *(u32*)(list + 0x204)); k < m && !on; k++) on = ((u8*(__fastcall*)(void*, void*, u32))0x462AD0)(*(void**)0x8B90C0, 0, *(u32*)(list + 4 + k * 4)) == it; if (on) { kept++; continue; } *(u32*)(it + 0x3C) &= ~0x20000000; n++; } Log("inherited 'has moved' notes removed: %d, right ones: %d", n, kept); }
    if (Ini("flag1000", 1)) {      // copies lose flag 0x1000, which the collision parts and 47 himself carry
        typedef void(__fastcall* Flags_t)(void*, void*, u32, u32); u8 *i0 = *(u8**)(pg + 4), *i1 = *(u8**)(grp + 4); int n = 0;
        while (i0 && i1) { u8* o0 = *(u8**)(i0 + 0x60); if (Borrowed(o0)) { u8* top = i0; while (i0 && Inside(i0, top)) (*(Next_t**)pg)[0x80 / 4](pg, 0, &i0); continue; } if (noTie && o0 && *(u32*)o0 == 0x7818CC) { (*(Next_t**)pg)[0x80 / 4](pg, 0, &i0); continue; }
            if ((*(u32*)(i0 + 0x3C) & 0x1000) && !(*(u32*)(i1 + 0x3C) & 0x1000)) { ((Flags_t)0x434030)(i1, 0, 0x1000, 0); n++; } (*(Next_t**)pg)[0x80 / 4](pg, 0, &i0); (*(Next_t**)grp)[0x80 / 4](grp, 0, &i1); }
        Log("flag 0x1000 restored on %d parts", n);
    }
    // Without its data the copied tie must stay inactive: mark it as already set up.
    bool tied = !noTie && GiveTie(pg, grp); if (!tied) for (u8* it = *(u8**)(grp + 4); it; (*(Next_t**)grp)[0x80 / 4](grp, 0, &it)) { u8* o = *(u8**)(it + 0x60); const char* n = o ? ClassName(o) : 0; if (!n) continue;
        bool tie = strstr(n, "ZTie@") != 0; if (tie) o[0xE] = 5;
        if ((tie || !strncmp(GeomName(o), "Tie", 3)) && Ini("hidetie", 1)) { typedef void(__fastcall* Flags_t)(void*, void*, u32, u32); ((Flags_t)0x434030)(it, 0, 0x1000, 0); Log("%s hidden", GeomName(o)); } }
    *(int*)(c + 0x408) = who - 1; g_new = c;
    // The scene loader calls slot 0xC (0x5268D0) before setup; it makes the movement handlers. Copies miss it, so do the same two calls here.
    typedef void(__fastcall* Int_t)(void*, void*, int); typedef void(__fastcall* Void_t)(void*, void*);
    (*(Int_t**)c)[0x3BC / 4](c, 0, 0); (*(Void_t**)c)[0x614 / 4](c, 0);
    Log("handlers made: highest %d, %p %p %p", *(int*)(c + 0x658), *(void**)(c + 0x5D4), *(void**)(c + 0x5D8), *(void**)(c + 0x5EC));
    for (int o = 0x5C0; o < 0x658; o += 4) if (u8* mv = *(u8**)(c + o)) if (Readable(mv, 4) && *(u32*)mv == 0x7943FC) mv[0x4E4] = 1;      // he does not have to get up from the table of the last mission (guide: ZHM3MovementOnTable::m_bDone)
    MatchEvents(g_p1, c);
    float gp[3]; ((GetXf_t)0x4335B0)(*(void**)(pg + 4), 0, m, gp); { float to[3]; Beside(who, PLACE[who][0] * (float)Ini("dx", 120), PLACE[who][1] * (float)Ini("dz", 120), to); for (int k = 0; k < 3; k++) gp[k] += to[k] - w[k]; }      // only where there is floor and nothing in between: in mission 9 two of them fell off the map
    ((GetXf_t)0x4E5E40)(top, 0, m, gp);
    if (int at = Ini("at", 0)) NearSomebody(at * (who - 1), gp); float own[12]; bool kept = KeptPlace(who, m, gp, own); if (kept) ((GetXf_t)0x4E5E40)(top, 0, m, gp);      // the level comes from a save: where he was then
    (*(SetXf_t**)grp)[37](grp, 0, m, gp); if (kept) (*(SetXf_t**)c)[37](c, 0, own, own + 9); bool ok = (*(Init_t**)grp)[16](grp, 0);
    WorldPos(c, w); Log("setup returned %d, 47 stage %d, camera %p, at %.0f %.0f %.0f", ok, c[0xE], *(void**)(c + 0xB50), w[0], w[1], w[2]); ScanGameData("after setup", 0); if (!ok) return false;
    // Borrowed camera until he has his own. After setup, not before: setup points the linked camera at its new owner.
    if (!*(void**)(c + 0xB50)) *(void**)(c + 0xB50) = *(void**)(g_p1 + 0xB50);
    if (g_badSpawn == 1 && who == 3) { g_badSpawn = 2; Log("test: this copy goes wrong on purpose"); *(volatile int*)16 = 1; } (*(Start_t**)grp)[23](grp, 0); (*(Start_t**)c)[23](c, 0); Log("started"); if (tied) TieStarted(grp, c); Owners(g_p1, c, Ini("owners", 1) != 0); ListGroup("his group now", grp);
    int fixed = 0; for (u32 i = 0; i < 0x1A80; i++) if (((u32*)g)[i] == (u32)c && snap[i] == (u32)g_p1) { ((u32*)g)[i] = snap[i]; Log("  game data +%lx given back to player 1", i * 4); fixed++; }
    if (Current().ref != was.ref) { Log("  current id %lx given back: %lx", Current().ref, was.ref); Current() = was; }
    WorldPos(c, w); Log("player %d at %.0f %.0f %.0f, %d pointers given back; may be controlled (+0x779): player 1 %d, he %d", who, w[0], w[1], w[2], fixed, g_p1[0x779], c[0x779]);
    // What can be combined with what (poison and food ...) is entered in player 1's list when the level starts (guide: ZHM3CombineItems::ClassInit2, ZHitman3::RegisterCombineItemInstance: number +0x1058, ten entries of 12 bytes).
    if (!*(int*)(c + 0x1058) && *(u32*)(g_p1 + 0x1058) <= 10) { memcpy(c + 0x1058, g_p1 + 0x1058, 4 + 10 * 12); Log("things to combine: %d", *(int*)(c + 0x1058)); }
    if (Ini("gaps", 0)) { char l[4000] = ""; int n = 0; for (int o = 0x300; o < 0x1400; o += 4) if (*(u32*)(g_p1 + o) && !*(u32*)(c + o) && strlen(l) < 3900) { sprintf_s(l + strlen(l), sizeof l - strlen(l), " +%x=%lx", o, *(u32*)(g_p1 + o)); n++; } Log("filled in for player 1, empty for player %d: %d%s", who, n, l); }
    Player& p = P[who]; p.geom = c; p.grp = grp; p.ref = IdOf(*(u8**)(c + 4)); p.nLinks = g_nLinks; P[1].grp = pg; P[1].ref = IdOf(*(u8**)(g_p1 + 4)); EmptyBox(p.box); g_n = who; g_new = 0; return true;
}
typedef void(__fastcall* RenderFrame_t)(void*, void*); static RenderFrame_t oRenderFrame; static void** VT_RenderFrame = (void**)(0x7628EC + 44 * 4);   // ZRenderWintelD3D[44], before the frame is built
static int g_copying, g_eventsNew, g_eventsDirty;      // pools.h: the copying of a 47, and what lay in the memory his parts were given
// If it ever goes wrong half way, a half-made 47 is left behind, and the game stumbles over him within a moment (runs hh2, hh3, load9). So what he entered is taken back and the level is started again, twice at most.
enum { X_LETTERS, X_ASK, X_NAMES, X_DYING, X_EXIT, X_RANK, X_CONTRACT, X_POINT, X_PADS, X_INV, X_PANEL, X_PAUSE, X_STATS, X_SHARE, X_FAIL, X_VERSION, X_LIVE, X_SHAKE, X_N };      // extras.h
static bool Extra(int k, void (*f)(int, int), int a = 0, int b = 0);
static void LevelAgain(); static int g_spawnFails; static bool TrySpawn(int who) { bool ok = false; Cur was = Current(); void* slot = g_slot0 ? Slot0() : 0; u32 *guide = (u32*)0x9AFB24, climbs[2] = { guide[0], guide[1] }; g_copying = 1; g_eventsNew = g_eventsDirty = 0; __try { ok = Spawn(who); } __except (1) { Log("spawn failed with an exception"); for (int k = 0; k < 3; k++) if (g_supplyWas[k]) PatchSlot((void**)(SUPPLY[k] + 100 * 4), g_supplyWas[k]), g_supplyWas[k] = 0; u32* g = (u32*)GameData(); u32 half = (u32)g_new; for (u32 i = 0; half && i < 0x1A80; i++) if (g[i] == half) g[i] = g_snap[i]; Current() = was; if (slot) Slot0() = (decltype(Slot0()))slot; g_new = 0; if (g_spawnFails++ < 2 && g_load < 0) LevelAgain(); } g_copying = 0; if (climbs[0] || climbs[1]) { Log("player 1 was climbing (%lx %lx, now %lx %lx): given back", climbs[0], climbs[1], guide[0], guide[1]); guide[0] = climbs[0]; guide[1] = climbs[1]; } if (ok) g_spawnFails = 0; Log("player %d: %d attached things copied, %d of them into memory with something old in it", who, g_eventsNew, g_eventsDirty); return ok; }
static void TurnSet(), PlayerLines(), BundlesFrame(), LeapFrame(); static void BotMeasure(); extern int g_bot; static void ContractFrame(); static void DyingFrame(), InvFrame(), TurnHook(), UpgradesHook(), MusicHook(), MenuHooks(), Overlay(IDirect3DDevice9*, IDirect3DSurface9*, int, int), TestOrders(), TestArm(), TestGive(), Errand();
#include "mem.h"
static char g_scene[80]; static void LeftAfter(); static void RecStart(); static void SwapWatch(), SwapAtStart(), NameFrame(), AnimLine(), PointFrame(), CutFrame(), CutHook(); struct SubsKeep { u8* o; u8 was; SubsKeep(u8* osd, int v); ~SubsKeep() { if (o) o[0x13] = was; } }; static void FindSaved(), SaveBack(), TestDiffer(), Finish(), Hunt(), Mob(), Stage(), Tour(), FarCheck(), PipTest(), Sweep(), Shield(), Play(), ExitsShow(), EarsLine(), StatsStart(int players); static void GuardLine(); static void WarnLine();
static void PoolLine(const char* when); static void __fastcall hRenderFrame(void* t, void* e) {
    // Counted in frames alone, a PC with 144 frames a second would make the others after 0.4 s instead of 1 s; everything was tested with 1 s. So the time has to have passed as well.
    if (g_spawnAt && g_alive >= g_spawnAt && GetTickCount() - g_aliveAt >= (DWORD)g_spawnAt * 1000 / 60) { u8* g = GameData(); u8* now = g ? *(u8**)(g + 0xA40) : 0; static bool lay; bool lies = now && Readable(now, 4) && *(u32*)now == VT_HITMAN && State(now) == 24; if (lies != lay) { lay = lies; Log(lies ? "player 1 lies on the table, the others wait" : "player 1 is up"); } if (!lies && now && Readable(now, 4) && *(u32*)now == VT_HITMAN) { g_spawnAt = 0; P[1].geom = now; g_n = 1; MissionItems(); LeftAfter(); if (Ini("survey", 0)) Survey(); if (int far_ = Ini("by", 0) ? 1 : Ini("me", 0)) MoveFirst(far_); for (int i = 2; i <= g_want && TrySpawn(i); i++) {} g_botStart = GetTickCount() - Ini("botskip", 0) * 1000; Log("%d of %d players in the level", g_n, g_want); PoolLine("with all players there"); StatsStart(g_n); FindSaved(); SaveBack(); RecStart(); } }
    MemFrame(); BundlesFrame(); LeapFrame(); StoodFrame(); NotorFrame(); SleepFrame(); SwapWatch(); SwapAtStart(); NameFrame(); TestArm(); TestGive(); TestDiffer(); Finish(); Errand(); Hunt(); Mob(); Stage(); Tour(); FarCheck(); PipTest(); Sweep(); Shield(); Play(); ExitsShow(); EarsLine(); Gather(); DyingFrame(); CutFrame(); ContractFrame(); InvFrame(); Extra(X_POINT, [](int, int) { PointFrame(); }); TestOrders(); for (int i = 2; i <= g_n; i++) Attachments(i);
    if (g_n > 1 && g_bot == 2) BotMeasure(); static DWORD lt; if (g_n > 1 && GetTickCount() - lt > 1000) { lt = GetTickCount(); PlayerLines(); AnimLine(); GuardLine(); WarnLine(); }
    oRenderFrame(t, e);
}
// ---- crash recorder; the engine's asserts are bare int3 instructions, which are logged once and stepped over ----
static u8* EntryOf(u8* geom) { u32 id = geom ? *(unsigned short*)(*(u8**)(geom + 4) + 0x58) : 0; u8* r = (u8*)0; if (!id || !g_draw) return r; return *(u8**)(g_draw + 0x7F70 + id * 4); }
static void Lists(const char* who, u8* geom) {        // shadow list and attachments of a body
    u8* e = EntryOf(geom); u8* a = geom ? *(u8**)(geom + 0x84) : 0; if (!e || !a) return;
    Log("   %s: shadows %d, flags %x; attachments %d and %d", who, *(u32*)(e + 0x14), *(unsigned short*)(e + 0x30), *(u32*)(a + 0x14), *(u32*)(a + 0x314));
    struct { u32 n; struct { u8* base; u32 x; } it[40]; } out = {}; typedef void(__fastcall* Enum_t)(void*, void*, void*); (*(Enum_t**)e)[0x40 / 4](e, 0, &out);
    for (u32 i = 0; i < out.n && i < 32; i++) { u8* b = out.it[i].base; u8* g = b ? *(u8**)(b + 0x60) : 0; u32 id = b ? *(unsigned short*)(b + 0x58) : 0; u8* en = id ? *(u8**)(g_draw + 0x7F70 + id * 4) : 0;
        Log("      draws with it: %p %s '%s' shadows %d", g, g ? ClassName(g) : "-", g ? GeomName(g) : "-", en ? *(int*)(en + 0x14) : -1); }
    for (u32 i = 0; i < *(u32*)(a + 0x314) && i < 16; i++) { u8* g = ((u8*(__cdecl*)(u32))0x4E5110)(*(u32*)(a + 0x318 + i * 4)); Log("      list 2: %x -> %p %s '%s'", *(u32*)(a + 0x318 + i * 4), g, g ? ClassName(g) : "-", g ? GeomName(g) : "-"); }
}
static void DrawnPart(u32* sp, u8* entry) {                 // find the draw context on the stack: context+8 = part, part+0xC = its record
    Log("   view %d, record %p", g_side, entry);
    __try { char who[16]; for (int i = 1; i <= g_n; i++) { sprintf_s(who, "player %d", i); Log("   %s's record %p", who, EntryOf(P[i].geom)); Lists(who, P[i].geom); } } __except (1) { Log("   lists unreadable"); }
    u8* b = *(u8**)(entry + 0x8C); if (Readable(b, 0x70)) { u8* g = *(u8**)(b + 0x60); Log("   belongs to %p %s '%s'", g, g ? ClassName(g) : "-", g ? GeomName(g) : "-"); }
    for (int i = 0; i < 400; i++) { if (!Readable(sp + i, 4)) break; u8* c = (u8*)sp[i]; if ((u32)c < 0x10000 || ((u32)c & 3) || !Readable(c, 0x190)) continue; u8* q = *(u8**)(c + 8); if ((u32)q < 0x10000 || ((u32)q & 3) || !Readable(q, 0x60) || *(u8**)(q + 0xC) != entry) continue;
        u32* w = (u32*)q; Log("   context %p part %p %s light index %x pass %x", c, q, ClassName(q), *(u32*)(c + 0x180), *(u32*)(c + 0x174)); for (int k = 0; k < 24; k += 8) Log("     +%02x: %x %x %x %x  %x %x %x %x", k * 4, w[k], w[k+1], w[k+2], w[k+3], w[k+4], w[k+5], w[k+6], w[k+7]); return; }
}
static volatile DWORD g_faultAt; static void CrashAgain(), CrashFirst(EXCEPTION_POINTERS* x);      // crash.h
static LONG CALLBACK Recorder(EXCEPTION_POINTERS* x) {
    u32 c = x->ExceptionRecord->ExceptionCode, a = x->ContextRecord->Eip; static u32 seen[64]; static int ns; bool game = a >= 0x401000 && a < 0x750000;
    if (c == EXCEPTION_BREAKPOINT && game) { int i = 0; while (i < ns && seen[i] != a) i++; if (i == ns && ns < 64) { seen[ns++] = a; Log("engine check failed at %lx", a); LogStack((void*)x->ContextRecord->Esp);
        u32* o = (u32*)x->ContextRecord->Ecx; if (Readable(o, 64)) { const char* n = Readable((void*)o[0], 4) ? ClassName(o) : 0; if (a == 0x473530) DrawnPart((u32*)x->ContextRecord->Esp, (u8*)o); Log("   ecx %p %s: %x %x %x %x  %x %x %x %x  %x %x %x %x", o, n ? n : "-", o[0], o[1], o[2], o[3], o[4], o[5], o[6], o[7], o[8], o[9], o[10], o[11]); for (int k = 0; k < 12; k++) if (o[k] > 0x10000 && !(o[k] & 3) && Readable((void*)o[k], 8) && Readable(*(void**)o[k], 4)) { n = ClassName((void*)o[k]); if (n) Log("     +%x -> %s", k * 4, n); } } } x->ContextRecord->Eip++; return EXCEPTION_CONTINUE_EXECUTION; }
    static struct { u32 at; int n; } was[60]; bool fault = c == EXCEPTION_ACCESS_VIOLATION || c == EXCEPTION_ILLEGAL_INSTRUCTION || c == EXCEPTION_STACK_OVERFLOW || c == EXCEPTION_INT_DIVIDE_BY_ZERO || c == EXCEPTION_PRIV_INSTRUCTION || c == EXCEPTION_IN_PAGE_ERROR || c == 0xC0000374 || c == 0xC0000409; int k = 0; if (fault) { while (k < 60 && was[k].at && was[k].at != a) k++; g_faultAt = GetTickCount(); } if (fault && k < 60 && was[k].n < 3) { was[k].at = a; was[k].n++; Log("exception %lx at %lx, address %lx, ecx %lx esi %lx", c, a, x->ExceptionRecord->NumberParameters > 1 ? (u32)x->ExceptionRecord->ExceptionInformation[1] : 0, x->ContextRecord->Ecx, x->ContextRecord->Esi); { HMODULE m = 0; char n[MAX_PATH] = "?"; if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (char*)a, &m)) GetModuleFileNameA(m, n, MAX_PATH); Log("   in %s +%lx", strrchr(n, '\\') ? strrchr(n, '\\') + 1 : n, a - (u32)m); } if (a == 0x4B0267) { u8* bs = (u8*)x->ContextRecord->Esi; u8* g = *(u8**)(bs + 0x60); Log("  view %d: camera %p %s '%s' (47's own: %p) has draw id %x, flags %lx", g_side, g, g ? ClassName(g) : "-", g ? GeomName(g) : "-", P[1].geom && *(u8**)(P[1].geom + 0xB50) ? *(u8**)(*(u8**)(P[1].geom + 0xB50) + 0x24) : 0, *(unsigned short*)(bs + 0x58), *(u32*)(bs + 0x3C)); }
        if (g_new) Log("  during setup of player %d, stage %d", g_n + 1, g_new[0xE]);
        if (c != EXCEPTION_STACK_OVERFLOW) { LogStack((void*)x->ContextRecord->Esp); if (a >= 0x527520 && a < 0x527800) LogStack((void*)(x->ContextRecord->Esp + 0x10000)); } }
    if (fault && c != EXCEPTION_STACK_OVERFLOW) CrashFirst(x);
    return EXCEPTION_CONTINUE_SEARCH;
}
// ---- input per player ----
// 47's movement code works on "the current 47" (game data +0xA40), so every player is made current while his own update runs, and stick reads made during it are his.
static bool g_inTurn;      // a player's own update is running. g_base: whose turn it is otherwise - player 1's, or whoever has the inventory open (it pauses the game and fills the screen)
static int g_player = 1, g_base = 1; static bool g_invOpen; int g_bot; static volatile LONG g_lastUpd;
#include "options.h"
static LONG g_solo = -99;      // the last frame in which the one 47 moved with the camera on him: a mission is running, no film, no pause
static bool Paused();
#include "pads.h"
#include "stats.h"
static bool Alone() { return g_n < 2 && !(g_n == 1 && g_bot >= 3); }      // one player: the game reads its own input, except when the random bot plays (a reference to compare with)
static int g_mapOf; static bool g_mapAway, g_mapMany, g_mapQuiet; static u8* g_map;      // whose turn it is with the map (0: nobody has it open), it is to be put away, more than one had it open, the map object (maps.h)
static struct MapOf { bool open; int legend; u8 keep[0xA8]; float cam[12], size; } g_maps[MAXP + 1]; static const char* g_later; static LONG g_laterAt; static void MenuLater(const char* n) { g_later = !strcmp(n, "Briefing") ? "Briefing" : "IngameMenu"; g_laterAt = g_frame; g_mapAway = true; }
static bool HasMap(int i) { return g_mapMany ? g_maps[i].open : g_mapOf == i; } static int Maps() { int n = 0; for (auto& m : g_maps) n += m.open; return n; }
typedef float(__fastcall* Axis_t)(void*, void*); static Axis_t oAxis;      // 0x44B0D0: value of a named action, handle = { name, .. }
typedef bool(__fastcall* Button_t)(void*, void*); static Button_t oButton; // 0x44B020: is a named action happening
// The game's windows (names "ZW_.." and "Analog_..") ask whenever they are open: the inventory belongs to the player who opened it, all others listen to every pad.
template<class F> static bool AnyPad(F ask) { for (int i = 1; i <= g_want; i++) if (!g_invOpen || i == g_base) { Pad& q = PadOf(i); if (q.on && ask(q)) return true; } return false; }
static bool WindowName(const char* n) { return !strncmp(n, "DropCut", 7) || !strcmp(n, "DropVideo") || !strncmp(n, "ZW_", 3) || !strncmp(n, "Analog_", 7) || (!strncmp(n, "Stat", 4) && n[4] >= 'A' && n[4] <= 'Z'); }      // Stat..: the newspaper after a mission (guide: ZStatisticsTest)
static u32 UiState() { u8* g = GameData(); u8* gui = g_n && g ? *(u8**)(g + 0xA50) : 0; return gui ? *(unsigned short*)(gui + 0x50) : 0; }      // which menus are open (guide: ZGui::m_sUIState): 1 inventory, 2 pick-up, 4 pause menu, 8 map, 0x20 briefing, 0x40 action
static u32 g_stale[MAXP + 1];      // buttons that were already down when the window came up: they were meant for the game, not for the menu
static bool WindowsUp() {
    static int early = Ini("early", 0); bool up = g_n < 2 ? !g_bot || early || g_bot == 11 || g_bot == 3 : g_invOpen || g_frame - g_lastUpd > 3; static bool was; static LONG at; if (up && at != g_frame) { at = g_frame; for (int i = 1; i <= g_want; i++) { Pad& q = PadOf(i); g_stale[i] = was ? g_stale[i] & q.now : q.now; } } was = up; return up;
}
static bool WindowButton(Pad& q, const char* w) { Pad fresh = q; u32 old = g_stale[&q - g_pad]; fresh.now &= ~old; fresh.tap &= ~old; return PadButton(fresh, w) || (!strcmp(w, "ZW_CANCEL") && (UiState() & 4) && (fresh.tap & XINPUT_GAMEPAD_START)); }      // Start also closes the pause menu (with the keyboard Esc does both)
// Last mission (guide: ZHM3MovementOnTable, state 24; ZHM3LevelControlM13::FrameUpdate): 47 lies on the table and wakes up when his stick changes direction often enough. The others appear when he is up.
static int State(u8* p); static bool OnTable() { u8* now = (u8*)Current().ptr; return now && Readable(now, 4) && *(u32*)now == VT_HITMAN && State(now) == 24; }
static DWORD g_acted[MAXP + 1];      // when each player last pressed the action button (dying.h)
static bool InvKey(const char*, bool);
// The map (guide: CIngameMap) is moved with "gc", the first controller the game finds, whoever holds it; the same one opens the legend and the list of maps, and with either open the floor cannot be changed. (Players: "seemingly being moved by another player", "couldn't change floor".) So these are only read from the owner's pad.
static bool AnyPadsMap(const char* n) { static int on = Ini("mappad", 1); return on && (!strncmp(n, "MapCamera", 9) || !strcmp(n, "MapLegend") || !strcmp(n, "MapSelect")); }
// Walking in first person (read at 0x62C41F and 0x62C42B; third person has a place of its own). The PC's step only knows "to the side" and "forward", as with keys: the least slant of a stick became a full step to the side, so nobody could walk straight ahead (report 58).
// The original with a controller leaves the side out up to 22.5 degrees from straight, and forward up to 22.5 degrees from sideways (guide: ZHitman3ControlConsoleStrafe::UpdateMovement). fpstraight=0: as before; 2: only for players 2 and 4 (to compare).
// The same on pipes, ladders and fences, along ledges and with the back to a wall: there the third person's step works like that too (0x62C600, while 47 +0x784 +0x3C is set). The original with a controller: to the side from 35 degrees on, up and down as far as 55 (ZHitman3ControlConsole::SetHitmanMovementStatusStrafe).
static float Straight(Pad& p, const char* n, float v, u32 from) { static int on = Ini("fpstraight", 1); if (!on || (on == 2 && (&p - g_pad) % 2)) return v; bool first = from == 0x62C424 || from == 0x62C430; if (!first) { u8* me = (from == 0x62D049 || from == 0x62D056) ? (u8*)Current().ptr : 0; if (!me || !me[0x7C0]) return v; }
    float a = fabsf(p.lx), b = fabsf(p.ly), side = first ? 0.41421356f : 0.70020754f, up = first ? 2.41421356f : 1.42814801f; return !strcmp(n, "MoveHor") ? (a < b * side ? 0 : v) : !strcmp(n, "MoveVer") ? (a > b * up ? 0 : v) : v; }
static float __fastcall hAxis(void* h, void* e) { u32 from = (u32)_ReturnAddress(); if (g_naming || g_mapQuiet) return 0;
    const char* w = *(const char**)h; if ((g_want > 1 || g_bot == 11) && Readable((void*)w, 8) && WindowName(w)) { float v = 0; if (WindowsUp() && AnyPad([&](Pad& q) { return PadAxis(q, w, &v) && v != 0; })) return v; return oAxis(h, e); }
    if (Alone()) { float v = oAxis(h, e), a; if ((g_want > 1 || g_bot > 1) && Readable((void*)w, 8) && !strncmp(w, "Move", 4) && OnTable()) for (int i = 1; i <= g_want; i++) { Pad& q = PadOf(i); if (q.on && PadAxis(q, w, &a) && fabsf(a) > fabsf(v)) v = a; } return v; }      // last mission: everybody's stick helps to wake him up
    const char* n = *(const char**)h; Pad& p = PadOf(g_player); float v = 0;
    if (g_player == 1 && g_bot < 2) { v = oAxis(h, e); if (!strncmp(n, "Stick", 5) || AnyPadsMap(n)) v = 0; }      // the game would let any pad drive player 1
    float q; return p.on && PadAxis(p, n, &q) && (q = Straight(p, n, q, from)) != 0 ? q : v;
}
// Everybody may open the pause menu; the picture says who did (wish of the players)
static LONG g_pressBy[2]; static int g_pauseBy; static u32 PauseBits() { u8* g = GameData(); g = g ? *(u8**)(g + 0xA50) : 0; return g && Readable(g, 0x54) ? *(unsigned short*)(g + 0x50) & 0x24 : 0; }
static void PauseBy(int i) { if (PauseBits()) return; g_pressBy[0] = i; g_pressBy[1] = g_frame; }
static bool PauseShown() { static u32 was; u32 now = g_n > 1 ? PauseBits() : 0; if (now && !was) { g_pauseBy = g_frame - g_pressBy[1] < 60 ? g_pressBy[0] : 0; if (g_pauseBy) Log("player %d has paused the game", g_pauseBy); } if (!now) g_pauseBy = 0; was = now; return g_pauseBy != 0; }
static bool FilmButton(void* h, void* e, bool& down); static int g_skipFilms; static bool __fastcall hButton(void* h, void* e) { static int films = Ini("films", 0); g_skipFilms = OptNum(O_FILMS) && !(films && g_mission); if (g_naming || g_mapQuiet) return false; { bool his; if (FilmButton(h, e, his)) return his; }
    const char* w = *(const char**)h; if ((g_want > 1 || g_bot == 11) && Readable((void*)w, 8) && WindowName(w) && !(g_skipFilms && !strncmp(w, "Drop", 4))) return (WindowsUp() && AnyPad([&](Pad& q) { return WindowButton(q, w); })) || oButton(h, e);
    if (Alone()) { const char* c = *(const char**)h; int skip = OptNum(O_FILMS); static int solo = Ini("fp", 0) & 1; if (g_n == 1 && solo && GetTickCount() - g_botStart > 2000 && !strcmp(c, "ToggleCamera")) { solo = 0; Log("test: player 1 presses the camera button"); return true; } if (skip && Readable(c, 16) && (!strncmp(c, "DropCutSequence", 15) || !strcmp(c, "DropVideo"))) return GetTickCount() / 200 & 1; return oButton(h, e); }
    const char* n = *(const char**)h; Pad& p = PadOf(g_player);
    static int fp = Ini("fp", 0), fps = Ini("fpat", 2); if (fp & (1 << (g_player - 1)) && !strcmp(n, "ToggleCamera") && (int)(GetTickCount() - g_botStart) > fps * 1000) { fp &= ~(1 << (g_player - 1)); Log("test: player %d presses the camera button", g_player); return true; }
    bool common = !strcmp(n, "IngameMenu") || !strcmp(n, "Briefing"); if (g_player != 1 && common) return false; if (!common && g_n > 1 && g_frame - g_lastUpd <= 3 && Gone(g_player) && OthersLive(g_player)) return false; static int several = Ini("maps", 1); if (!strcmp(n, "Map") && g_mapOf && !HasMap(g_player) && !several) return false; if (g_mapMany && !strcmp(n, "MapSelect")) return false;      // opened through player 1; the list of floors is one for all (the D-pad still changes the floor)
    bool v = g_player == 1 && g_bot < 2 && !AnyPadsMap(n) ? oButton(h, e) : false; if (g_player == 1 && !g_invOpen && (common || (g_frame - g_lastUpd > 3 && (!strncmp(n, "Menu", 4) || !strcmp(n, "Accept") || !strcmp(n, "Enter") || !strcmp(n, "Back"))))) for (int i = 2; i <= g_n; i++) { Pad& q = PadOf(i); bool his = q.on && !(common && HasMap(i)) && PadButton(q, n); if (his && common) PauseBy(i); v = v || his; } v = v || (p.on && !(HasMap(g_player) && !strcmp(n, "Back")) && PadButton(p, n)); /* Y is the legend there, not "back": the map closed again at once */ if (common && g_mapMany && HasMap(1)) v = v && !(p.on && PadButton(p, n)); if (common && v && g_pressBy[1] != g_frame) PauseBy(1);
    if (common) { if (v && g_mapOf) { v = false; if (g_mapOf != 1 || g_mapMany) MenuLater(n); } else if (g_later && !strcmp(g_later, n) && !g_mapOf) { v = g_frame - g_laterAt < 30; g_later = 0; } }      // somebody reads the map: it is put away first, the menu opens a moment later
    if (v && (!strcmp(n, "UseAction") || !strcmp(n, "ActionMenuFast") || !strcmp(n, "ActionMenuOpen") /* held: whoever wants to revive somebody does not only tap */)) g_acted[g_player] = GetTickCount(); return InvKey(n, v);
}
// ---- a camera per player ----
// 47's camera is one event object (47+0xB50) with eight camera modes of fixed size hanging off it. The game object always holds the contents of the
// player whose turn it is; the others' are kept in P[].cam. SwitchTo changes the turn: who "the current 47" is, whose controller is read, whose camera is in place.
static const struct { u32 at, size; } MODES[] = { { 0x9C, 0x84 }, { 0xA0, 0x24 }, { 0xA4, 0x1D0 }, { 0xA8, 0x64 }, { 0xAC, 0x38 }, { 0xB0, 0x1D0 }, { 0xB4, 0xD4 }, { 0xB8, 0x80 } };
static const u32 CAM_FROM = 0x28, CAM_SIZE = 0x14C; static u8* g_cam; static int g_camOf = 1;      // g_camOf: whose contents are in the game object
static u32 CamCopy(u8* buf, bool save) {
    u32 n = 0; auto move = [&](u8* at, u32 size) { if (save) memcpy(buf + n, at, size); else memcpy(at, buf + n, size); n += size; };
    move(g_cam + CAM_FROM, CAM_SIZE - CAM_FROM); for (auto& m : MODES) { u8* o = *(u8**)(g_cam + m.at); if (o) move(o, m.size); }
    u8* c = *(u8**)(g_cam + 0x24); u32& f = *(u32*)(c + 0x2C); u32 first = f & 0x1000000; move((u8*)&first, 4); if (!save) f = (f & ~0x1000000) | first;      // the camera object itself (guide: ZCAMERA): first person flag,
    move(c + 0x3C, 0x18); static int rooms = Ini("rooms", 1); if (rooms) { move(c + 0x15C, 4); move(c + 0x180, 4); } return n;      // perspective, field of view, near, far; the room it is in
}
static u8* CamGeom() { return *(u8**)(g_cam + 0x24); }
static void GetXf(u8* geom, float* x) { ((GetXf_t)0x4335B0)(*(void**)(geom + 4), 0, x, x + 9); }
static void SetXf(u8* geom, float* x) { typedef void(__fastcall* F)(void*, void*, float*, float*); (*(F**)geom)[0x9C / 4](geom, 0, x, x + 9); }
static float* CamXf(int who) { if (g_cam && who == g_camOf) GetXf(CamGeom(), P[who].xf); return P[who].xf; }      // up to date matrix and position of a player's camera
// Where something lies seen from a player's camera. The rows of the matrix are the camera's own axes: along the view, up, right (observed: the player himself is always at 287, -5, -15).
static void FromCamera(int i, const float* d, float& front, float& right, float& up) { float* c = CamXf(i); front = d[0] * c[0] + d[1] * c[1] + d[2] * c[2]; up = d[0] * c[3] + d[1] * c[4] + d[2] * c[5]; right = d[0] * c[6] + d[1] * c[7] + d[2] * c[8]; }
// The display keeps one weapon box and one crosshair (guide: ZOSD, ZWeaponDisplay). Their values are exchanged with the current player, so the game's own code fills in his. Only the text objects are shared: BoxTexts.
static int g_boxType[MAXP + 1];      // kind of item named in his box
static u8* Osd() { u8* g = GameData(); return g ? *(u8**)(g + 0xA4C) : 0; }
static u8* Off(u8* osd, int menu) { u8* m = *(u8**)(osd + menu); return m ? m + 0x4B : 0; }
static void BoxCopy(u8* b, bool save) {
    static const struct { short at, n; bool wd; } F[] = { { 0x14, 1, 0 }, { 0x1A, 1, 0 }, { 0x1F, 1, 0 }, { 0xA0, 1, 0 }, { 0x90, 4, 0 }, { 0xA4, 4, 0 }, { 0x654, 32, 0 }, { 0x6C, 20, 1 }, { 0x98, 16, 1 } };      // draw crosshair, draw box, hide crosshair, carries something else, symbol height, symbol; crosshair picture; name fading; bullets, spare, shown, bullets shown
    u8* o = Osd(); u8* wd = o ? *(u8**)(o + 0x9C) : 0; if (!wd) return; u8* gui = *(u8**)(GameData() + 0xA50); u8* inv = gui ? *(u8**)(gui + 0x5C) : 0; if (inv) { if (save) memcpy(b + 80, inv + 0x194, 4); else memcpy(inv + 0x194, b + 80, 4); } 
    u8* off[] = { gui ? gui + 0x4D : 0, gui ? gui + 0x4E : 0, o + 0x20, Off(o, 0x1C0), Off(o, 0x1D4), Off(o, 0x1E8) }; for (int k = 0; k < 6; k++) if (off[k]) { if (save) b[84 + k] = *off[k]; else *off[k] = b[84 + k]; }      // while he looks through a scope: interface, inventory and the small menus are off, only health is shown
    // what "draw" takes out next
    for (auto& f : F) { u8* q = (f.wd ? wd : o) + f.at; if (save) memcpy(b, q, f.n); else memcpy(q, b, f.n); b += f.n; }
}
static void EmptyBox(u8* b) { BoxCopy(b, true); b[0] = b[2] = b[3] = 0; b[1] = 1; *(int*)(b + 8) = 18; memset(b + 44, 0, 20); *(int*)(b + 64) = *(int*)(b + 68) = -1; memset(b + 72, 0, 8); *(int*)(b + 80) = 0x26; memset(b + 84, 0, 6); }      // 0x26: the fibre wire, as the game does it
// Scope, binoculars, keyhole and wardrobe: one mask camera for everybody (guide: ZHM3OverlayCameraClass, camera+0xBC). Its state goes with the player; in a view it is switched on (+0x2C, 0x20) only if that player looks through it.
static u8* MaskCam() { return g_cam ? *(u8**)(g_cam + 0xBC) : 0; }
static void MaskCopy(Player& p, bool save) {
    static const struct { int at, n; } F[] = { { 0x190, 0x14 }, { 0x1C8, 0xC }, { 0x1D8, 0x50 } }; u8* geom = CamGeom(); float *fov = (float*)(geom + 0x40), *nr = (float*)(geom + 0x4C);
    u32 *type = (u32*)(geom + 0x1C), *port = (u32*)(geom + 0x164);      // the picture's frame: black bars during a conversation, only for him who talks
    if (save) { p.frame[0] = *type; memcpy(p.frame + 1, port, 20); } else if (p.lens[0] && (*type != p.frame[0] || memcmp(port, p.frame + 1, 20))) { *type = p.frame[0]; memcpy(port, p.frame + 1, 20); *(u32*)(geom + 0x2C) |= 2; }
    if (save) { p.lens[0] = *fov; p.lens[1] = *nr; } else if (p.lens[0] && (*fov != p.lens[0] || *nr != p.lens[1])) { *fov = p.lens[0]; *nr = p.lens[1]; *(u32*)(geom + 0x2C) |= 2; }      // 2: work the projection out again
    u8 *m = MaskCam(), *b = p.mask; if (m) for (auto& f : F) { if (save) memcpy(b, m + f.at, f.n); else memcpy(m + f.at, b, f.n); b += f.n; }
}
typedef void(__fastcall* MaskUpdate_t)(void*, void*); static MaskUpdate_t oMaskUpdate;
static void __fastcall hMaskUpdate(void* t, void* e) { if (g_n < 2) oMaskUpdate(t, e); }      // with several players it runs before each view (MaskView)
// The game takes the mask camera out of the window's list when one player puts his scope away. With several players it stays there: another may still be looking, and
// taking it out and putting it back within one frame leaves it without a drawing number (crash at 0x4B0267). Bit 0x20 decides whether it is drawn.
static void __fastcall hMaskOut(void* win, void*, void* cam, u32 view) { if (g_n < 2) ((void(__fastcall*)(void*, void*, void*, u32))(*(u32**)win)[0x9C / 4])(win, 0, cam, view); }
static void* g_digits[2]; static u8* g_maskLast;
static void Digits(u8* m, bool on) {      // distance and zoom numbers: drawn without a visibility check, two at most
    for (int k = 0; k < 2; k++) {
        if (g_digits[k]) { ((bool(__fastcall*)(void*, void*, void*))(*(u32**)m)[0x228 / 4])(m, 0, g_digits[k]); g_digits[k] = 0; }
        u8* geom = on ? *(u8**)(m + 0x1E8 + k * 4) : 0; if (geom) { g_digits[k] = *(void**)(geom + 4); ((void(__fastcall*)(void*, void*, void*))(*(u32**)m)[0x224 / 4])(m, 0, g_digits[k]); }
    }
}
static bool MaskView(int side) {      // side 0: after the view
    u8* m = MaskCam(); if (!m || !oMaskUpdate) return false; u32& f = *(u32*)(m + 0x2C); bool on = side && *(u32*)(m + 0x190); if (g_maskLast != m) { g_maskLast = m; g_digits[0] = g_digits[1] = 0; } else Digits(m, false);
    if (!on) { bool any = *(u32*)(m + 0x190) != 0; for (int i = 1; i <= g_n && !side; i++) if (i != g_camOf && *(u32*)P[i].mask) any = true; f = !side && any ? f | 0x20 : f & ~0x20u; return false; }      // on again after the view if anybody uses it, so that the next frame prepares it
    f |= 0x20; void* win = *(void**)(*(u8**)0x81F820 + 0x97C); ((void(__fastcall*)(void*, void*, void*, u32, float))(*(u32**)win)[0x90 / 4])(win, 0, m, 0, 1200.0f);      // AddCamera: nothing happens if it is there already
    void* group = *(void**)(m + 0x190); ((void(__fastcall*)(void*, void*, u32))(*(u32**)m)[0x244 / 4])(m, 0, ((u32(__fastcall*)(void*, void*))0x4E50F0)(group, 0)); Digits(m, true); oMaskUpdate(m, 0); return true;
}
// Some rifles show the enlarged picture through a second camera in the middle (guide: ZHM3CameraScope, "USECENTER"; camera+0xC0), and blur what is around it (the inventory's filter set, mode object+0x7C).
// Camera, zoom, place in the picture and blur go with the player; the blur is worked out again before each view, but only while somebody aims like that.
static u8* ScopeCam() { return g_cam ? *(u8**)(g_cam + 0xC0) : 0; }
static void ScopeCopy(Player& p, bool save) {
    u8* c = ScopeCam(); if (!c) return; u32& f = *(u32*)(c + 0x2C); u8* b = p.scope; auto move = [&](int at, int n) { if (save) memcpy(b, c + at, n); else memcpy(c + at, b, n); b += n; };
    move(0x3C, 0x18); move(0x164, 0x14); if (save) { p.scopeOn = f & 0x20; if (p.scopeOn) GetXf(c, p.scopeXf); } else { f = (f & ~0x20u) | p.scopeOn | 2; if (p.scopeOn) SetXf(c, p.scopeXf); }
}
// Where something lies in a player's picture: -1 to 1 from the middle, to the right and up. Seen through a second camera (above) it lies elsewhere: tags and marks hung beside the one they belong to, so the scope showed a name and nobody under it.
// What such a scope does not show is put far outside: no name, and an arrow at the edge for marks.
static void Spot(int v, float f, float rt, float up, float w, float h, float& nx, float& ny) {
    static int on = Ini("scopetags", 1); Player& p = P[v]; float half = tanf(Wider(p.lens[0] > 0.01f && p.lens[0] < 3 ? p.lens[0] : 1.0f) / 2); const bool two = g_two && g_views == 2; float cutX = two && !Stacked() ? 2.0f : 1, cutY = Stacked() ? 2.0f : 1; w *= cutX; h *= cutY; struct Cut { float &x, &y, a, b; ~Cut() { x *= a; y *= b; } } cut = { nx, ny, cutX, cutY };      // of two views only half of the picture is shown: measured on the whole, then on what is shown
    nx = rt / f / half; ny = up / f / half * w / h; u8* c = ScopeCam(); if (!c || !on) return;
    bool live = v == g_camOf; if (!(live ? *(u32*)(c + 0x2C) & 0x20 : p.scopeOn)) return; float fov = *(float*)(live ? c + 0x40 : p.scope + 4), *port = (float*)(live ? c + 0x164 : p.scope + 0x18); if (!(fov > .001f && fov < 3 && port[2] > .05f && port[3] > .05f)) return;
    half = tanf(fov / 2); float x = rt / f / half * port[2], y = up / f / half * port[2] * w / h, r = min(port[2] * w, port[3] * h) / h; nx = 2 * port[0] + port[2] - 1 + x; ny = 1 - 2 * port[1] - port[3] + y; if (x * x * w * w / h / h + y * y > r * r) nx = x * 99, ny = y * 99;
}
static u8* g_blur;      // the filter set, from whoever aims like that in this level (a player who never did has none)
static void Blur(bool on, bool always) {      // always: work it out even if the strength is already right (the game itself just set it to 0)
    u8* set = g_blur; if (!set || !*(u32*)(set + 0x60)) return; float v = on ? 1.0f : 0.0f; if (!always && *(float*)(set + 0x34) == v) return;      // +0x34: how strong it is now
    ((void(__fastcall*)(void*, void*, float*))0x535340)(set, 0, &v); u8* geom = ((u8*(__cdecl*)(u32))0x4E5110)(*(u32*)(set + 0x60)); u32 id = *(unsigned short*)0x99EDAC;      // message "ForceUpdatePostFilter"
    if (geom && id) ((int(__fastcall*)(void*, void*, u32, void*, void*))(*(u32**)geom)[0x120 / 4])(geom, 0, id, 0, 0);
}
static void ScopeView(int side) {      // side 0: after the views
    u8* c = ScopeCam(); if (!c) return; bool mine = (*(u32*)(c + 0x2C) & 0x20) != 0, any = mine; for (int i = 1; i <= g_n; i++) if (i != g_camOf && P[i].scopeOn) any = true;
    if (mine) { u8* m = *(u8**)(g_cam + 0x9C); if (m && *(u8**)(m + 0x7C)) g_blur = *(u8**)(m + 0x7C); }
    static bool was; if (!any && !was) return; was = any; Blur(side ? mine : any, !any);
}
// The red picture of a dying 47 (guide: ZPostFilterAnimEvent, 47+0x1414): the event sends two strengths (+0x30, +0x5C) with the message UpdatePostFilter to the filter all views share (+0x88). Only player 1 has such an event (it is found by name when the level loads); the others borrow it (dying.h).
static bool Red(int i) { u8* g = P[i].geom; return g[0x1418] && (g[0x13F4] || (*(u32*)(g + 0x3D8) & 0x40000)); }
static void RedView(int side) {      // side 0: after the view. Only while somebody is dying; other uses of the filter (waking up in the last mission) stay in every view
    static u8* off; static float keep[2]; u8* a = g_n > 1 || (g_n == 1 && (!Opt(O_RED) || off)) ? *(u8**)(P[1].geom + 0x1414) : 0; bool any = false; for (int i = 1; i <= g_n; i++) any |= Red(i); if (a != off && off) off = 0; bool hide = a && any && side && (!Red(side) || !Opt(O_RED)); if (!a || hide == (off != 0)) return;
    float *x = (float*)(a + 0x30), *y = (float*)(a + 0x5C); if (hide) { keep[0] = *x; keep[1] = *y; *x = *y = 0; off = a; } else { *x = keep[0]; *y = keep[1]; off = 0; }
    u8* geom = *(u32*)(a + 0x88) ? ((u8*(__cdecl*)(u32))0x4E5110)(*(u32*)(a + 0x88)) : 0; u32 set = *(unsigned short*)0x99ED70, now = *(unsigned short*)0x99EDAC; if (!geom || !set || !now) return; auto send = [&](u32 id, void* data) { ((int(__fastcall*)(void*, void*, u32, void*, void*))(*(u32**)geom)[0x120 / 4])(geom, 0, id, data, 0); };
    send(set, x); send(set, y); send(now, 0); if (g_shot) Log("  red picture %s for the view of p%d (%.2f %.2f)", hide ? "off" : "on again", side, keep[0], keep[1]);
}
// Two syringes of each kind for a mission are counted in the level (guide: m_iSyringeUsed_HeartAttack, _Poison, _Anastetic; PC game data +0xA48, +0x2FC), so four players shared them. Now everybody has his own two. syringes=0: shared.
static u32 g_syringe[MAXP + 1][3]; static u8* g_syringeOf; static void Syringes(int was, int who) {
    static int own = Ini("syringes", 1); u8* lc = *(u8**)(GameData() + 0xA48); if (!own || !lc) return; u32* at = (u32*)(lc + 0x2FC); if (lc != g_syringeOf) { g_syringeOf = lc; for (int i = 0; i <= MAXP; i++) memcpy(g_syringe[i], at, 12); return; } memcpy(g_syringe[was], at, 12); memcpy(at, g_syringe[who], 12); }
static int Drugged(int i) { u8* lc = *(u8**)(GameData() + 0xA48); if (!lc || lc != g_syringeOf) return 0; return max(0, 2 - (int)(i == g_player ? *(u32*)(lc + 0x304) : g_syringe[i][2])); }      // how many people he has put to sleep with a syringe
static int SwitchTo(int who) {          // returns whose turn it was
    int was = g_player; if (who == was) return was; if (was >= 1 && was <= g_n && who >= 1 && who <= g_n) { BoxCopy(P[was].box, true); BoxCopy(P[who].box, false); Syringes(was, who);
        // What a 47 climbs is one value for the whole game (guide: ZHM3MovementGuideTools::m_pActiveGuide and m_pPreviousGuide, PC 0x9AFB24 and 28; g_SuperDuperInputVect behind it), and "is there one that is a pipe" is all his code asks (PC 0x6251F0): as soon as one player climbed a pipe, all the others were put on it.
        static u32* const G = (u32*)0x9AFB24; static int own = Ini("guides", 1); if (own) { memcpy(P[was].guide, G, 16); memcpy(G, P[who].guide, 16); }
        // Where the room he is in was last looked up is one place for all (guide: ZHitman3::UpdateClearance, vLastPosition; PC 0x5F4420, 0x9AF8F8): looked up again after 50 units, so somebody who walked close to another player kept his old room, and with it the wrong answer to "may he be here?".
        static float* const Z = (float*)0x9AF8F8; static int zone = Ini("zoneat", 1); if (zone) { memcpy(P[was].zoneAt, Z, 12); memcpy(Z, P[who].zoneAt, 12); }
        // How fast he looks round while zoomed in (guide: g_fZoomInputScale, hm3camerascope.cpp; PC 0x801B20: 1, and 0.5 to 0.2 in a scope) and "was he on the net of paths a moment ago?" (guide: ZHitman3::SetGroupPos, static bInsidePathfinderInfo; PC 0x800A2F, 1 = yes) are one value each for all: whoever used a scope slowed everybody down,
        // and of two players who walk at once the second was not looked up any more, so scripts sent guards to a place where he had been. zoomown=0, netown=0: as before.
        static float* const T = (float*)0x801B20; static u8* const N = (u8*)0x800A2F; static int zoom = Ini("zoomown", 1), net = Ini("netown", 1); if (zoom) { P[was].zoomTurn = *T; *T = P[who].zoomTurn > 0 ? P[who].zoomTurn : 1; } if (net) { P[was].offNet = !*N; *N = !P[who].offNet; } } g_player = who; Current() = { P[who].geom, P[who].ref }; if (g_slot0 && Slot0()) Slot0() = P[who].geom;
    if (P[who].own && g_camOf != who) { u8* geom = CamGeom(); GetXf(geom, P[g_camOf].xf); MaskCopy(P[g_camOf], true); ScopeCopy(P[g_camOf], true); CamCopy(P[g_camOf].cam, true); CamCopy(P[who].cam, false); MaskCopy(P[who], false); ScopeCopy(P[who], false); SetXf(geom, P[who].xf); g_camOf = who; } FilmTurn(who); return was;
}
static void StartCam(int who) {      // he starts with a copy of player 1's camera, moved to him
    g_cam = *(u8**)(P[1].geom + 0xB50); Player& p = P[who]; if (!g_cam || *(u32*)g_cam != 0x78C99C || !CamGeom()) { Log("camera object is not the expected kind, not shared out"); g_cam = 0; return; }
    P[1].own = true; memcpy(p.xf, CamXf(1), sizeof p.xf); float a[3], b[3]; WorldPos(P[1].geom, a); WorldPos(p.geom, b); for (int i = 0; i < 3; i++) p.xf[9 + i] += b[i] - a[i];
    u32 n = CamCopy(p.cam, true); int set = 0; for (u32 o = 0x34; o <= 0x3C; o += 4) { u32* f = (u32*)(p.cam + o - CAM_FROM); if (*f == P[1].ref) { *f = p.ref; set++; } }      // m_rFollowGeom
    g_blur = 0; ScopeCopy(p, true); p.scopeOn = 0; memcpy(p.scopeXf, p.xf, sizeof p.xf); MaskCopy(p, true); memset(p.mask, 0, 0x14); memset(p.mask + 0x14, 0, 0x10);      // not looking through anything
    p.own = true; Log("player %d has his own camera: %lu bytes, mode %d, follows him in %d fields", who, n, *(int*)(g_cam + 0xD0), set);
}
static void UiSwap(int who); int g_uiOf = 1;
typedef void(__fastcall* Update_t)(void*, void*); static Update_t oUpdate, oCamUpdate;    // ZHitman3 slot 0x15C; ZHM3Camera slot 0x6C; both every frame
static void __fastcall hCamUpdate(void* t, void* e) {
    // A scope sways when it is swung about: with a stick beyond 0.7, with the mouse above 20 steps a frame (guide: ZHM3CameraScope::UpdatePerturbation; PC 0x5E5070, only reader of these two). A controller is handed over as a mouse and never got there. sway=0: as before.
    auto swing = [](int i) { static int on = Ini("sway", 1); Pad& p = PadOf(i); if (!on || !p.on) return; bool far_ = fabsf(p.rx) > 0.7f || fabsf(p.ry) > 0.7f; if (far_ || i > 1) *(float*)0x9AFB2C = *(float*)0x9AFB30 = far_ ? 100.0f : 0.0f; };
    if (g_n > 0 && g_cam && t == g_cam) swing(g_base); oCamUpdate(t, e); if (!g_cam || t != g_cam || g_player != g_base) return;
    for (int i = 1; i <= g_n; i++) if (i != g_base && P[i].own) { SwitchTo(i); swing(i); int ui = g_uiOf; if (g_mapOf) UiSwap(i); oCamUpdate(t, e); { static int log = Ini("swaylog", 0); static DWORD at; if (log && *(int*)(g_cam + 0xD0) == 3 && GetTickCount() - at > 300) { at = GetTickCount(); u8* c = *(u8**)(g_cam + 0x9C); Log("sway: player %d, stick %.2f %.2f, sways %.4f", i, PadOf(i).rx, PadOf(i).ry, c && Readable(c, 0x80) ? *(float*)(c + 0x58) : -1); } } if (g_uiOf != ui) UiSwap(ui); SwitchTo(g_base); }      // his own display while somebody reads the map: "is the map open" kept the others from putting scope and binoculars away
}
// ---- who is near an item, door or switch ----
// Every action (guide: ZAction) is checked against up to four 47s, but notes only two of them as near (+0x5C) and has one mark "out of range" (+0x48, bit 1) for everybody: the 47 who was checked last decides.
// So every player gets marks of his own in the unused top bits of +0x48: near = 1 << (23 + player), out of range = 1 << (27 + player). The shared ones are his while he is checked and while it is his turn.
static u32& Marks(u8* action) { return *(u32*)(action + 0x48); }
static void MarkFor(u8* action, int i) { u32& m = Marks(action); m = (m & ~2u) | (m >> (27 + i) & 1) << 1; }
typedef void(__fastcall* Range_t)(u8*, void*, void*); static Range_t oRange;      // 0x52BDA0 ZAction::FrameUpdate(who)
// Some things have a rule of the mission's own (guide: CanHitmanOperateGenericAction: M02, M04, M05, M11, M13), and that asks where "the" 47 stands and what he has on him. So the check runs as the player it is about; before, the gas bottle
// and Agent Smith in M04 were offered to players 2-4 by where player 1 stood: never. rangeas=0: the old fault back.
static void RangeAs(int i, u8* a, void* e, void* who);
static void __fastcall hRange(u8* a, void* e, void* who) {
    int i = g_n > 1 ? IndexOf(who) : 0; if (!i || !a[0x4C]) { oRange(a, e, who); return; }      // [0x4C]: the item's first action, which holds the list of all of them (+0x70: number, then pointers)
    u32* near_ = (u32*)(a + 0x5C); u32 n = *(u32*)(a + 0x70), *list = (u32*)(a + 0x74); if (n > 32) n = 32; for (u32 k = 0; k < n; k++) if (list[k]) MarkFor((u8*)list[k], i);
    near_[0] = Marks(a) >> (23 + i) & 1; near_[1] = P[i].ref; RangeAs(i, a, e, who); bool in = false; for (u32 k = 0; k < near_[0] && k < 2; k++) in |= near_[1 + k] == P[i].ref;
    n = *(u32*)(a + 0x70); for (u32 k = 0; k < n && k < 32; k++) if (u8* x = (u8*)list[k]) Marks(x) = (Marks(x) & ~(1u << (27 + i))) | (Marks(x) >> 1 & 1) << (27 + i);
    Marks(a) = (Marks(a) & ~(1u << (23 + i))) | (u32)in << (23 + i); near_[0] = 0; for (int p = 1; p <= g_n && near_[0] < 2; p++) if (Marks(a) >> (23 + p) & 1) near_[1 + near_[0]++] = P[p].ref;      // the game tells these two when the action goes away
    for (u32 k = 0; k < n && k < 32; k++) if (list[k]) MarkFor((u8*)list[k], g_player); static bool told[MAXP + 1]; if (!told[i]) { told[i] = true; Log("items are checked against player %d", i); }
}
static void MarksFor(int i) {      // the start of a player's turn: the shared marks of everything near him are his
    if (g_n < 2 || !oRange) return; u8* g = P[i].geom; void* tab = ((void*(__fastcall*)(void*, void*))(*(u32**)g)[0x4EC / 4])(g, 0); if (!tab) return; u32* vt = *(u32**)tab; u32 run[8] = {}; typedef u32(__fastcall* Run_t)(void*, void*, void*); ((Run_t)vt[0x50 / 4])(tab, 0, run); u32 ref = ((Run_t)vt[0x60 / 4])(tab, 0, run);
    for (int k = 0; run[0] && k < 200; k++, ref = ((Run_t)vt[0x60 / 4])(tab, 0, run)) { u8* o = ((u8*(__cdecl*)(u32))0x4E5110)(ref); if (!o) continue; u32* acts = 0; ((int(__fastcall*)(void*, void*, u32, void*, void*))(*(u32**)o)[0x120 / 4])(o, 0, *(unsigned short*)0x99B7A8, &acts, g); if (acts) for (u32 a = 0; a < acts[0] && a < 32; a++) if (acts[1 + a]) MarkFor((u8*)acts[1 + a], i); }
}
// test (looksbad=player, from=seconds): he looks as if he were attacking (0x1000000, visibly armed 0x800), told to everybody who sees him with the game's own message (0x5EB150)
static u32 g_pretend[MAXP + 1];      // acts= (hunt.h): what he seems to do
static void LooksBad(int i) {      // looksbad2=, from2=, until2=, how2= the same for a second player; how: 1 attacks, 2 armed, 3 off limits
    static struct { int who, from, until, how; } T[2] = { { Ini("looksbad", 0), Ini("from", 5), Ini("until", 9999), Ini("how", 1) }, { Ini("looksbad2", 0), Ini("from2", 5), Ini("until2", 9999), Ini("how2", 1) } }; static bool on[2]; static DWORD last[2];
    static u32 did[MAXP + 1]; if (g_pretend[i] || did[i]) { *(u32*)(P[i].geom + 0xB7C) |= g_pretend[i]; static DWORD told[MAXP + 1]; if (g_pretend[i] != did[i] || (g_pretend[i] & 0x1000000 && GetTickCount() - told[i] > 500)) { did[i] = g_pretend[i]; told[i] = GetTickCount(); ((void(__fastcall*)(void*, void*))0x5EB150)(P[i].geom, 0); } }      // tells everybody who sees him, as the game does when something changes
    for (int k = 0; k < 2; k++) { auto& q = T[k]; if (i != q.who || g_n < i) continue; float t = (GetTickCount() - g_botStart) / 1000.0f; bool now = t >= q.from && t < q.until; if (now != on[k]) { on[k] = now; Log("test: player %d %s", i, !now ? "is innocent again" : q.how == 1 ? "attacks" : q.how == 2 ? "is armed" : "is off limits"); last[k] = 0; } if (!now) continue;
        if (q.how == 9) continue; *(u32*)(P[i].geom + 0xB7C) |= q.how == 1 ? 0x1000800 : q.how == 2 ? 0x800 : 0x8000000; if (GetTickCount() - last[k] < 500) continue; last[k] = GetTickCount(); ((void(__fastcall*)(void*, void*))0x5EB150)(P[i].geom, 0); } }
static void __fastcall hUpdate(void* t, void* e) {
    int i = IndexOf(t); if ((g_spawnAt || g_n < 2) && t == Current().ptr) { u8* cam = *(u8**)((u8*)t + 0xB50); u8* geom = cam ? *(u8**)(cam + 0x24) : 0; float a[3], x[12]; bool near_ = false; if (geom) { WorldPos((u8*)t, a); GetXf(geom, x); near_ = fabsf(x[9] - a[0]) < 600 && fabsf(x[10] - a[1]) < 600 && fabsf(x[11] - a[2]) < 600; } g_alive = near_ ? g_alive + 1 : 0; if (g_alive == 1) g_aliveAt = GetTickCount(); if (near_) g_solo = g_frame; } if (i) P[i].updates++, CountFor(0, 0); if (i == 1) g_lastUpd = g_frame; if (i < 2) { int one = i == 1 && g_n > 1 ? SwitchTo(1) : 0; g_inTurn = i == 1 && g_n > 1; oUpdate(t, e); AimTurn(i); if (g_inTurn) LaserTurn(1); static bool alone = Ini("bot", 0) == 13; if (g_inTurn || (i == 1 && alone)) LooksBad(1); if (i) CountFor(1, 1); g_inTurn = false; if (one > 1) SwitchTo(one); return; }
    static int own = Ini("owncam", 1); if (own && !P[i].own) StartCam(i); int was = SwitchTo(i); MarksFor(i); g_inTurn = true; oUpdate(t, e); LaserTurn(i); AimTurn(i); LooksBad(i); CountFor(i, i); g_inTurn = false; SwitchTo(was); if (was != i) MarksFor(was);
}
// ---- the level ends: let go of every 47 before the game deletes them ----
extern int g_uiOf; static bool g_uiMade[MAXP + 1];      // menus per player: who has his own copy, and whose is in the game's objects now
static bool Paused();      // this frame shows several views
static void ClothForget(), BundlesForget(), FilmEnd();
static void *g_inHand[MAXP + 1], *g_hadLast[MAXP + 1];      // what each has in his hand, and had last
static void ContractFrame(), ContractHit(u8* who, u32* d); static bool ContractOn(), PlayersHurt(); static void MapClose(); static void ZonesForget(); static void BombsForget(); static void BloodForget(); static void GoalsOnMap(int side); static void SharpFrame(); static void EarsForget(); static void LightsForget(); static void MeshForget(); static void UiSwap(int who); static void RecKeep(); static void ForgetAll(); static void PoolLine(const char* when); static void LeftBefore(), LeftCopy(), LeftAfter(); static void LetGo(const char* why) {
    FilmEnd(); LeftBefore(); PoolLine("when the level is left");
    Log("%s: letting go of %d players", why, g_n); if (g_n) CountFor(0, 0); RecKeep(); if (g_uiOf != 1) UiSwap(1); if (g_player != 1) SwitchTo(1); g_base = 1; g_invOpen = false; MapClose(); ZonesForget(); BombsForget(); BloodForget(); EarsForget(); LightsForget(); MeshForget();
    ClothForget(); BundlesForget(); memset(g_inHand, 0, sizeof g_inHand); memset(g_hadLast, 0, sizeof g_hadLast); memset(P, 0, sizeof P); for (auto& p : P) p.seen[0] = p.seen[1] = 99; g_n = 0; g_new = g_cam = 0; g_camOf = 1; g_two = false; g_turn = 0; g_nLinks = 0; g_side = 0; FilmForget(); LaserForget(); g_alive = 0; memset(g_uiMade, 0, sizeof g_uiMade); g_uiMade[1] = true; g_uiOf = 1; ForgetAll(); LeftCopy(); g_spawnAt = SpawnAfter();
}
typedef void(__fastcall* Void1_t)(void*, void*); static Void1_t oSceneChange;      // ZEngineDataBase slot 0x98 (ControlSceneChange), every frame; +0x24 = scene: [0] change wanted, [1] loaded, [2..] name
static void PlayersWant() { int n = max(1, min(MAXP, OptNum(O_PLAYERS))); if (n != g_want) { Log("players wanted: %d instead of %d", n, g_want); g_want = n; } PadsWant(); }      // the page can change the number at any time; it counts from the next start of a level
static void InsteadOf(char* name) {      // test (instead=M04): the first mission chosen in the menu is that one, so that the whole way through results, newspaper and the next mission can be tried with it
    static char to[8]; static int state; if (!state) { state = 1; char f[MAX_PATH]; sprintf_s(f, "%s\\splitscreen.ini", g_dir); GetPrivateProfileStringA("test", "instead", "", to, sizeof to, f); if (to[0] != 'M' || strlen(to) != 3) state = 2; }
    if (state == 1 && !_strnicmp(name, "M01\\M01_MAIN", 12)) { state = 2; memcpy(name, to, 3); memcpy(name + 4, to, 3); Log("test: %s instead of mission 1", to); } }
static void __fastcall hSceneChange(void* t, void* e) { u8* sc = *(u8**)((u8*)t + 0x24); if (sc && sc[0]) { InsteadOf((char*)sc + 2); g_scene[0] = g_scene[1] = 1; strncpy_s(g_scene + 2, sizeof g_scene - 2, (char*)sc + 2, _TRUNCATE); const char* at = strstr((char*)sc + 2, "\\M"); g_mission = at && at[2] >= '0' && at[2] <= '9'; if (g_mission) for (const char* k = at; *k; k++) if (!_strnicmp(k, "premission", 10) || !_strnicmp(k, "postmission", 11) || !_strnicmp(k, "_News", 5)) g_mission = false;      // briefing and weapons before a mission, results and newspaper after it are menus
    g_loading = true; g_changes++; Log("level change: loaded %d, next '%.60s'", sc[1], (char*)sc + 2); if (sc[1]) MemLine("before the level is left"); g_memDue = true; CrashAgain(); LetGo("level change"); PlayersWant(); } oSceneChange(t, e); }
// ---- everything that happens to a player from outside (hits, bites, orders) must find him as the current 47 ----
typedef int(__fastcall* Command_t)(void*, void*, u32, void*); static Command_t oCommand; static float Health(u8* p);      // ZHitman3 slot 0x164 (ClassCommand)
// ---- guards ----
// The engine tells a guard which 47 he sees, but his code then works with "the current 47" and his scripts with one saved name (Alllevels_Perceptionconverter_savedHitman, ..Actor and
// Alllevels_Baseboid_savedHitman): always player 1. So others were ignored (the distance was measured to player 1: guide ZHM3Actor::VerifyPlayerVisible) and player 1 was blamed.
// Here every guard has one player he deals with, and that player is "the current 47" and the saved name while the guard's code and scripts run.
// Every person's own notes about "Hitman" (guide: ZHM3Actor, m_tBeganSeeingHitman .. hitmanTrackingFlags; PC +0x99C and +0x9D8): since when he sees him, sees him run, he is in a gate, sees him sneak (1024 = 1 s); and marks: too long running (8),
// too long sneaking (0x10), near (0x20), armed, picking a lock. There is room for one 47. And his script notes whom he fights: one man in one suit (guide: Alllevels_Perceptionconverter, target and dress; PC: value 0x13 and 6 of the script);
// who fits both is attacked on sight, also when everything has long been quiet again. With several players each of these was overwritten by the next one. Here everybody has them for every player; they change places in Turn2.
struct Track { int t[4]; unsigned short marks; }; static const unsigned short ABOUT47 = 0x37B; static bool g_memory = true;      // ABOUT47: the marks that are about 47 and not about the person himself; memory=0: as it was before (test)
struct Guard { u8* geom; int who, sees, grudge, mad, talks; float alarm; DWORD last[MAXP + 1], look, since, hush, lives; bool civil; u32 known[MAXP + 1]; int worst[MAXP + 1]; Track track[MAXP + 1]; u32* var; DWORD varAt; u32 fights; int wants; };      // known: the clothes in which he fought him; worst: grudge of the players he does not deal with now; var: values of his script; fights: whom the script fought when last looked at; wants: it has chosen this player by itself      // since: when he took up with his player      // grudge: the worst he has seen his player do
// How long a guard stays after one player is the game's own rule (guide: Alllevels_Human, HuntTargetState and StandDownState; times in its DifficultySettings.xml): out of sight he knows for 5 s where his man is (HuntTargetTrackTime, the same on
// every difficulty), then he searches the hiding places near there, then he stands on alert for 20/30/45/60 s (StandDownTime), and going back to his routine sets his alarm to 0 (Alllevels_Guard_EnterIdle: SetAlertLevel(Neutral)).
// So nothing is timed here: mad = the player who made him tense, until his own script has calmed down. (gate5: he searched player 3, lost him, and three seconds later shot at player 1, who had done nothing.)
static const DWORD TRACK = 5000; static Guard g_guard[1024]; static int g_guards, g_guardFix; static u32* g_names47[16]; static int g_nNames47; 
static Guard* GuardOf(u8* geom) { u32 h = ((u32)geom >> 4) * 2654435761u >> 22; for (int k = 0; k < 1024; k++, h = (h + 1) & 1023) { if (g_guard[h].geom == geom) return &g_guard[h]; if (!g_guard[h].geom) { if (g_guards > 900) return 0; g_guards++; g_guard[h].geom = geom; g_guard[h].who = 1; return &g_guard[h]; } } return 0; }
// Who warns a trespasser is one value for the whole level (guide: Alllevels_Guard_savedTrespassResponder, and _savedLastTrespassCheckTime beside it): with several players only one of them ever got a warning. Here every player has his own (option O_WARN).
static struct Own { u32* at; u32 of[MAXP + 1]; bool guard, always; } g_own[8]; static int g_owns, g_ownOf = 1;      // g_ownOf: whose values are in place
static void OwnSwap(int i) { if (i == g_ownOf) return; for (int k = 0; k < g_owns; k++) { if (!g_own[k].always && !Opt(O_WARN)) continue; g_own[k].of[g_ownOf] = *g_own[k].at; *g_own[k].at = g_own[k].of[i]; } g_ownOf = i; }
static void Unwarn(u32 guard, int from, int to) {      // he changes over in the middle of a warning: his script will clear the new player's place at its end, so the old one's has to be cleared here
    if (!Opt(O_WARN)) return; for (int k = 0; k < g_owns; k++) { if (!g_own[k].guard) continue; u32 &a = from == g_ownOf ? *g_own[k].at : g_own[k].of[from], &b = to == g_ownOf ? *g_own[k].at : g_own[k].of[to]; if (a == guard) { a = 0; if (!b) b = guard; } } }
static u8* GeomOf(u32 ref); static int BombOf(u8* bomb); static float Away(Guard* g, int i);
static int ByRef(u32 ref) { for (int i = 1; i <= g_n; i++) if (P[i].ref == ref) return i; return 0; }
struct About { int own;      // while this exists, everything is about player i. During his own turn he already is the current 47, but the scripts' saved name is not his yet.
    Cur was; u8* first; u32 saved[16]; bool on; About(int i) { on = i >= 1 && i <= g_n && (Current().ptr != P[i].geom || (g_slot0 && Slot0() != P[i].geom) || (g_nNames47 && *g_names47[0] != P[i].ref) || (g_owns && g_ownOf != i)); if (!on) return; own = g_ownOf; OwnSwap(i); was = Current(); first = Slot0(); if (g_slot0) Slot0() = P[i].geom; Current().ptr = P[i].geom; Current().ref = P[i].ref; for (int k = 0; k < g_nNames47; k++) { saved[k] = *g_names47[k]; *g_names47[k] = P[i].ref; } }
    ~About() { if (!on) return; OwnSwap(own); Current() = was; Slot0() = first; for (int k = 0; k < g_nNames47; k++) *g_names47[k] = saved[k]; } };
static void RangeAs(int i, u8* a, void* e, void* who) { static int on = Ini("rangeas", 1); About me(on ? i : 0); oRange(a, e, who); }
static struct Bar { float goal, tense, value, worn, mine, felt, seen; } g_bar[MAXP + 1];      // suspicion bar; worn: how far somebody has seen through his clothes; seen: the tension that makes
// Clothes (guide: ZClothTracker): the game keeps one list of who is inspecting "Hitman's" clothes (game data +0x699C), measures the distance to the current 47 and reports him. So a disguised player 2 was
// judged by where player 1 stood, and player 1 was blamed. Now every player has his own list: the game makes one when the place is empty.
static u8* g_cloth[MAXP + 1]; typedef void(__fastcall* Inspect_t)(void*, void*, u32); static Inspect_t oInspect[3]; static Void1_t oCloth;
static u8*& ClothSlot() { return *(u8**)(GameData() + 0x699C); }
template<int K> static void __fastcall hInspect(void* t, void* e, u32 actor) {      // K: 0 begins, 1 ends, 2 sees through it at once
    int i = g_n > 1 && g_guardFix ? IndexOf(t) : 0; if (i < 2) { oInspect[K](t, e, actor); return; }
    u8* first = ClothSlot(); ClothSlot() = g_cloth[i]; { About a(i); oInspect[K](t, e, actor); } if (!g_cloth[i] && ClothSlot()) Log("clothes of player %d: own list %p (player 1: %p)", i, ClothSlot(), first); g_cloth[i] = ClothSlot(); ClothSlot() = first;
}
// test (inspectlog=1): who looks through whose clothes (guide: SInspector; PC list at +0x4C, how many +0x64)
static void ClothLog(u8* t, int i) { static int on = Ini("inspectlog", 0); static DWORD at[MAXP + 1]; if (!on || GetTickCount() - at[i] < 1000) return; at[i] = GetTickCount(); u32* a = (u32*)(t + 0x4C); float me[3], his[3]; WorldPos(P[i].geom, me); for (u32 k = 0; k < a[6] && k < 20; k++) { u8* q = ((u8**)a[5])[k >> a[2]] + (k & a[3]) * a[1]; u8* g = ((u8*(__cdecl*)(u32))0x4E5110)(*(u32*)q); if (!g) continue; WorldPos(g, his); Log("inspects: player %d by %p, left %.3f, flags %x, own values %p, distance %.0f", i, g, *(float*)(q + 4), q[0xD], *(void**)(q + 8), sqrtf((me[0] - his[0]) * (me[0] - his[0]) + (me[1] - his[1]) * (me[1] - his[1]) + (me[2] - his[2]) * (me[2] - his[2]))); } }
static void __fastcall hCloth(void* t, void* e) {
    int i = 0; if (g_n > 1 && g_guardFix) { i = t == ClothSlot() ? 1 : 0; for (int k = 2; k <= g_n; k++) if (t == g_cloth[k]) i = k; } u8* o = i ? *(u8**)(GameData() + 0xA4C) : 0; if (!o) { oCloth(t, e); return; }
    float &w = *(float*)(o + 0x188), &goal = *(float*)(o + 0x168), g = goal; w = g_bar[i].worn; goal = 0; { int turn = g_inTurn ? g_player : 0; CountFor(turn, turn); About a(i); ClothLog((u8*)t, i); oCloth(t, e); CountFor(i, i); }      // "covers blown" is counted in there (0x5BDB53)
    g_bar[i].worn = w; g_bar[i].seen = max(g_bar[i].seen, goal); w = g_bar[1].worn; goal = g;
}
// test (notoriety=80): sets that number in memory and writes down which one each player's list works with (guide: ZClothTracker::CalculateNotorietyModifiers; PC 0x5BC9A0, +0x78 number, +0x7C speed, +0x80 distance), and the camera's tape
static void NotorFrame() { static int first = Ini("notoriety", -1), then = Ini("notoriety2", -1), levels = 0; static bool in = false; if (first < 0) return; if ((g_n > 0) != in) { in = g_n > 0; if (in) levels++; } int want = then >= 0 && levels + (in ? 0 : 1) > 1 ? then : first; u8* g = GameData(); if (!g || !Readable(g, 0x6A00)) return; u32& v = *(u32*)(g + 0xAD8 + *(u32*)(g + 0x6664) * 0x16F0); if (v != (u32)want) { Log("notoriety: was %lu, now %d", v, want); v = want; } if (g_n < 1) return; for (int i = 2; i <= g_n; i++) if (!g_cloth[i] && P[i].geom) hInspect<0>(P[i].geom, 0, 0);      // nobody looks: only so that his list exists
    static DWORD at; if (GetTickCount() - at < 2000) return; at = GetTickCount(); char b[200] = "";
    for (int i = 1; i <= g_n; i++) { u8* t = i == 1 ? ClothSlot() : g_cloth[i]; if (t && Readable(t, 0x88)) sprintf_s(b + strlen(b), sizeof b - strlen(b), " | p%d %lu speed %.2f distance %.2f", i, *(u32*)(t + 0x78), *(float*)(t + 0x7C), *(float*)(t + 0x80)); else sprintf_s(b + strlen(b), sizeof b - strlen(b), " | p%d nobody looked yet", i); }
    u8* lc = *(u8**)(g + 0xA48); Log("notoriety %lu%s | tape %d, stolen %d", v, b, ((int*)0x9B2538)[0xEC / 4], lc ? lc[0x1B0] : -1); }
// Gates where people are searched (guide: ZFriskBox) also know only the current 47. Their notes about him (inside, coming in or out, dealt with, case looked at) are kept per player.
static DWORD g_loudAt; static int g_zoneOf, g_loud = 1;      // g_zoneOf: a place this player just came to sends messages (zones.h); g_loud: who shot last
static int g_searchOf; static struct Gate { u8* box; unsigned short is[MAXP + 1]; } g_gate[24]; static int g_atGate; static u8* g_gateBox; static Void1_t oGate; static const unsigned short GATE = 0x47F;
static void __fastcall hGate(u8* t, void* e) {
    if (g_n < 2 || !g_guardFix) { g_gateBox = t; oGate(t, e); g_gateBox = 0; return; } Gate* q = 0; for (auto& x : g_gate) if (x.box == t || !x.box) { q = &x; break; } if (!q) { oGate(t, e); return; }
    unsigned short& now = *(unsigned short*)(t + 0x1D8); if (!q->box) { q->box = t; for (auto& v : q->is) v = 0; q->is[1] = now & GATE; }
    for (int i = 1; i <= g_n; i++) { unsigned short was = q->is[i]; now = (now & ~GATE) | was; g_atGate = i; g_gateBox = t; if (!*(u32*)(GameData() + 0x69A0)) g_searchOf = 0; { About a(i); oGate(t, e); } g_atGate = 0; g_gateBox = 0; q->is[i] = now & GATE; if ((q->is[i] ^ was) & 0x7F) Log("gate %p: player %d %s%s%s%s", t, i, q->is[i] & 0x20 ? "coming in " : "", q->is[i] & 0x40 ? "going out " : "", q->is[i] & 8 ? "inside " : "outside ", q->is[i] & 0x10 ? "dealt with" : ""); }
    now = (now & ~GATE) | q->is[1];
}
static Command_t oGateMsg; static int __fastcall hGateMsg(void* t, void* e, u32 msg, void* data) { int i = 0; static int told; if (told++ < 100) Log("gate %p: message %lx", t, msg); if (g_n > 1 && g_guardFix && data && Readable(data, 8)) { i = ByRef(((u32*)data)[0]); if (!i) i = ByRef(((u32*)data)[1]); } About a(i); return oGateMsg(t, e, msg, data); }
// "Searched and let through" is noted per suit (guide: ZFriskBox::IsAccessGranted, AccesDenied, ResetAccessGranted, AccessGranted), and all players wear the same one: searching player 2 took player 1's permission away while he was still
// walking through, so he counted as an intruder. Players 2-4 have their own notes here; player 1's stay with the game, which saves them.
static struct Pass { u8* box; int who; u32 suit; int no; bool yes; } g_may[64]; static int g_mays; typedef bool(__fastcall* May_t)(void*, void*, void*); typedef int(__fastcall* Deny_t)(void*, void*, void*, u32); static May_t oMay; static Deny_t oDeny; static Command_t oUnpass, oPass;
static Pass* PassOf(void* box, void* geom) {
    int i = g_n > 1 && g_guardFix ? IndexOf((u8*)geom) : 0; if (i < 2) return 0; u32 suit = *(u32*)((u8*)geom + 0xFD0); for (auto& p : g_may) if (p.box == box && p.who == i && p.suit == suit) return &p;
    Pass* p = &g_may[g_mays++ % 64]; *p = { (u8*)box, i, suit, 0, false }; return p; }
static void PassSays(void* box, int i, const char* what) { static int said; if (said++ < 200) Log("gate %p: player %d %s (player 1 may pass: %s)", box, i, what, oMay(box, 0, P[1].geom) ? "yes" : "no"); }
static bool __fastcall hMay(void* t, void* e, void* geom) { Pass* p = PassOf(t, geom); return p ? p->yes : oMay(t, e, geom); }
static int __fastcall hDeny(void* t, void* e, void* geom, u32 count) { static int told; if (told++ < 100) Log("gate %p: refusal, counted %lu, during a gate's turn: %s", t, count & 0xFF, g_gateBox ? "yes" : "no"); Pass* p = PassOf(t, geom); if (!p) return oDeny(t, e, geom, count); p->yes = false; if (count & 0xFF) p->no++; PassSays(t, p->who, "is refused"); return p->no; }
static void __fastcall hUnpass(void* t, void* e, void* geom) { Pass* p = PassOf(t, geom); if (!p) { static int told; if (told++ < 50) Log("gate %p: player 1 is to be searched", t); ((void(__fastcall*)(void*, void*, void*))oUnpass)(t, e, geom); return; } p->yes = false; PassSays(t, p->who, "is to be searched"); }
static void __fastcall hPass(void* t, void* e, void* geom) { Pass* p = PassOf(t, geom); if (!p) { static int told; if (told++ < 50) Log("gate %p: player 1 may pass", t); ((void(__fastcall*)(void*, void*, void*))oPass)(t, e, geom); return; } p->yes = true; p->no = 0; PassSays(t, p->who, "may pass"); }
static u32* g_guardVals; static void FindSaved() {      // the saved names in the level's script file: export "Scripts" -> scripts from number 1 (name +0, table of saved values +0x20: 8 bytes each, address at +4)
    g_owns = 0; g_ownOf = 1; g_nNames47 = 0; g_guards = 0; memset(g_guard, 0, sizeof g_guard); memset(g_bar, 0, sizeof g_bar); HMODULE m[400]; DWORD need = 0; if (!EnumProcessModules(GetCurrentProcess(), m, sizeof m, &need)) return;
    for (u32 k = 0; k < need / sizeof *m && k < 400; k++) { u32* list = (u32*)GetProcAddress(m[k], "Scripts"); if (!list) continue; char name[MAX_PATH]; GetModuleFileNameA(m[k], name, MAX_PATH); int found = 0;
        for (int j = 1; j < 0x3B4 && Readable(list + j, 4); j++) { u8* sc = (u8*)list[j]; if (!sc || !Readable(sc, 0x24)) break; const char* n = *(const char**)sc; if (!Readable(n, 32)) break; int from, to; if (!strcmp(n, "Alllevels_Perceptionconverter")) { from = 4, to = 5;
                // Whether a famous face is recognised is rolled once a second, with one clock for the whole level (guide: RollRecognitionLevel, saved value 11; -1 at the start): with four players each was recognised a quarter as often. And who warns a trespasser or somebody at a lock is one name each for civilians and guards (Alllevels_Civilian, 1 and 2). ownrolls=0: off.
                u32* w = *(u32**)(sc + 0x20); if (Ini("ownrolls", 1) && Readable(w + 22, 8) && Readable((void*)w[23], 4) && *(float*)w[23] >= -1 && *(float*)w[23] < 1e6f && g_owns < 8) { g_own[g_owns] = { (u32*)w[23], {}, false, true }; for (u32& v : g_own[g_owns].of) v = *(u32*)w[23]; g_owns++; Log("guards: recognised at %p (now %.2f)", w[23], *(float*)w[23]); } else Log("guards: recognised: not as expected"); }
            else if (!strcmp(n, "Alllevels_Civilian")) { u32* w = *(u32**)(sc + 0x20); if (Ini("ownrolls", 1)) for (int q : { 1, 2 }) if (Readable(w + q * 2, 8) && Readable((void*)w[q * 2 + 1], 4) && g_owns < 8) { g_own[g_owns++] = { (u32*)w[q * 2 + 1], {}, true }; Log("guards: civilian value %d at %p (now %lx)", q, w[q * 2 + 1], *(u32*)w[q * 2 + 1]); } continue; } else if (!strcmp(n, "Alllevels_Baseboid")) from = to = 0; else if (!strcmp(n, "Alllevels_Guard")) { u32* w = *(u32**)(sc + 0x20); g_guardVals = w; if (Readable(w + 2, 16) && Readable((void*)w[3], 4) && Readable((void*)w[5], 4) && g_owns < 7) { g_own[g_owns++] = { (u32*)w[3], {}, true }; g_own[g_owns++] = { (u32*)w[5] }; Log("guards: who warns %p (now %lx), last checked %p (now %.2f)", w[3], *(u32*)w[3], w[5], *(float*)w[5]); } continue; } else continue;
            u32* t = *(u32**)(sc + 0x20); for (int q = from; q <= to; q++) { if (!Readable(t + q * 2, 8)) break; u32* v = (u32*)t[q * 2 + 1]; if (Readable(v, 4) && *v == P[1].ref && g_nNames47 < 16) { g_names47[g_nNames47++] = v; found++; } else Log("guards: %s value %d at %p is not player 1 (%lx)", n, q, v, Readable(v, 4) ? *v : 0); } }
        Log("guards: %d saved names in %s", found, strrchr(name, '\\') + 1); }
}
static u32 Doing(int i) { return *(u32*)(P[i].geom + 0xB7C); }      // m_iObjectVisibleFlags[0]
static u32 SuitOf(int i) { u8* s = *(u8**)(P[i].geom + 0xFD0); return s && Readable(s, 8) ? ((u32(__fastcall*)(void*, void*))0x4E50F0)(s, 0) : 0; }
static bool Known(Guard* g, int i) { return g_memory && g->known[i] && g->known[i] == SuitOf(i); }      // the same man in the same clothes
static bool Gone(int i) { return (*(u32*)(P[i].geom + 0x3D8) & 0x40000) != 0; }      // dead (not: dying)
static int Ticks() { return *(int*)(*(u8**)0x81F820 + 0x48); }
static Track TrackOf(u8* a) { Track t; memcpy(t.t, a + 0x99C, 16); t.marks = *(unsigned short*)(a + 0x9D8) & ABOUT47; return t; }
static void TrackTo(u8* a, const Track& t) { memcpy(a + 0x99C, t.t, 16); unsigned short& m = *(unsigned short*)(a + 0x9D8); m = (m & ~ABOUT47) | t.marks; }
static void Notice(Guard* g, int i) {      // he sees a player he does not deal with: the clocks run for him as well (guide: ZHM3Actor::OnObjectVisible, CheckRunningHitman, CheckStealthyHitman; PC 0x631F80, 0x631FF0)
    Track& t = g->track[i]; u32 f = Doing(i); int now = Ticks(); t.t[0] = now; if (!(f & 0x20000)) t.t[1] = 0, t.marks &= ~8; else if (!t.t[1]) t.t[1] = now; if (!(f & 0x810000)) t.t[3] = 0, t.marks &= ~0x10; else if ((f & 0x800000) && !t.t[3]) t.t[3] = now;
    if (!t.t[1] && !t.t[3]) return; if (t.t[1] && now - t.t[1] > (Away(g, i) > 300 ? 0x1800 : 0x600)) t.marks |= 8; if (t.t[3] && now - t.t[3] > 0xC00) t.marks |= 0x10; }
static float RunRange() { static DWORD at; static float v; if (!at || GetTickCount() - at > 1000) { u8 set[0x200] = {}; ((void*(__fastcall*)(void*, void*, void*))0x69D000)(GameData(), 0, set); float r = *(float*)(set + 0x18); if (r != v || !at) Log("guards: running too long is suspicious from %.0f", r); at = GetTickCount(); v = r; } return v; }      // guide: sDifficultySettings, RunSuspiciousRange
static int TooLong(Guard* g, int i) {      // suspicious: sneaking too long nearer than 3 m, running too long nearer than the difficulty says
    if (!g_memory) return 0; int m = (i == g->who ? *(unsigned short*)(g->geom + 0x9D8) : g->track[i].marks) & 0x18; if (!m) return 0; float a = Away(g, i); return ((m & 0x10) && a < 300) || ((m & 8) && a < RunRange()) ? 3 : 0; }
// How bad does what player i is doing look to this guard? The game's own scale (guide: Alllevels_Perceptionconverter, "suspicious" = 3, "threatening" = 4); an actual attack counts more (5), which is this mod's rule.
static bool Keen(u8* actor) { int t = *(int*)(actor + 0x900); return t == 1 || t == 3 || t == 5 || t == 6; }      // guide: eCharacterType: enemy, target, policeman, optional target; the others notice less
static float SmallGun(bool keen) {      // guide: sDifficultySettings, SmallWeaponVisibleMultiplier (difficultysettings.xml): guards 1 / 1 / 2 / 2.5, civilians 0.4 / 0.8 / 1.2 / 1.6
    static DWORD at; static float v[2] = { 1, 1 }; if (!at || GetTickCount() - at > 1000) { u8 set[0x200] = {}; ((void*(__fastcall*)(void*, void*, void*))0x69D000)(GameData(), 0, set); float c = *(float*)(set + 0x68), k = *(float*)(set + 0x6C); if (c != v[0] || k != v[1] || !at) Log("guards: a pistol is noticed from %.0f by guards, %.0f by civilians", k * 500, c * 500); at = GetTickCount(); v[0] = c; v[1] = k; } return 500 * v[keen]; }
// Visibly armed (guide: ZHM3Actor::CheckArmedHitman, PC 0x632050): the right hand, then the left one. The fibre wire only when it is drawn tight; what can be hidden at most 5 m away, one-handed by the difficulty, two-handed 30 m.
static bool Armed(int i, Guard* g, float away) {
    typedef u8*(__fastcall* F)(void*, void*); typedef int(__fastcall* H)(void*, void*); u8* p = P[i].geom; float small_ = SmallGun(Keen(g->geom)); bool right = true;
    for (int slot : { 0x4CC, 0x4C8 }) { u8* w = (*(F**)p)[slot / 4](p, 0); bool r = right; right = false; if (!w) continue; if (((int(__cdecl*)(void*))0x64CA70)(w) == 0x26 && !((bool(__fastcall*)(void*, void*))0x5EC800)(p, 0)) return false;
        u8* kind = (*(F**)w)[0x2E4 / 4](w, 0); float far_ = ((bool(__fastcall*)(void*, void*, void*))0x5EE560)(p, 0, w) ? (r ? min(small_, 500.0f) : 500.0f) : (*(H**)kind)[0x27C / 4](kind, 0) == 1 ? small_ : 3000.0f; if (away < far_) return true; }
    return false; }
static float Away(Guard* g, int i) { float a[3], b[3]; WorldPos(P[i].geom, a); WorldPos(g->geom, b); return sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }
static int Bad(int i, Guard* g) {
    if (g_memory && Gone(i)) return 0; u32 f = Doing(i); if (f & 0x1000000) return 5; if (f & 0x1000) return 3; if (f & 0x4680800 || Known(g, i)) return 4;      // attacking; dragging a body, changing clothes in sight, past a gate without being searched, human shield, visibly armed
    if (!(f & 0xA141000)) return TooLong(g, i); float away = Away(g, i); if ((f & 0x2000000) && (g->mad || g->grudge >= 3 || Armed(i, g, away))) return 4;      // once he is alarmed, any weapon these clothes do not allow (guide: Perceptionconverter, alertLevel >= 3)
   
    bool pick = (f & 0x100000) && away < (Keen(g->geom) ? 3000 : 800);      // guide: CheckLockpickingHitman, PC 0x6322D0
    if (!g->civil) { if (f & 0x40000) return 3; if (f & 0x8000000) return pick ? 4 : 3; }      // climbing; off limits, and picking a lock there. Whose script has the "civilian" mark does not mind either (guide: PERCEPTION_FLAG_CIVILIAN_PERCEPTION)
    return pick ? 3 : TooLong(g, i); }      // picking a lock, in a closet
typedef int(__fastcall* Send_t)(void*, void*, u32, void*, void*); static Send_t oSend;      // ZGEOM::SendCommand in the table of ZHM3Actor
// Everybody who sees Hitman in a disguise looks him over (guide: ZHM3Actor::OnObjectVisible, PC 0x63871B). That was done by the message he got about the player he deals with only: beside player 1 in a guard's sight the others walked past in any clothes. inspects=0: as before.
static void LookOver(Guard* g, int i, bool begin) { static int on = Ini("inspects", 1); if (!on || (begin && (g->geom[0xA3E] & 0x20))) return; u32 ref = ((u32(__fastcall*)(void*, void*))0x4E50F0)(g->geom, 0); About a(i); { static int log = Ini("inspectlog", 0); if (log && log++ < 200) Log("inspects: guard %p (deals with %d) %s player %d, ref %lx, flags %x, list %p", g->geom, g->who, begin ? "begins with" : "stops with", i, ref, g->geom[0xA3E], i == 1 ? ClothSlot() : g_cloth[i]); } if (begin) hInspect<0>(P[i].geom, 0, ref); else hInspect<1>(P[i].geom, 0, ref); }
static void Turn2(Guard* g, int to, void* sender) {      // the guard changes over to another player
    int from = g->who; Log("guard %p: from player %d (seen %d, bad %d, worst %d) to player %d (bad %d); sees%s%s%s%s", g->geom, from, g->sees >> from & 1, Bad(from, g), g->grudge, to, Bad(to, g), g->sees & 2 ? " 1" : "", g->sees & 4 ? " 2" : "", g->sees & 8 ? " 3" : "", g->sees & 16 ? " 4" : ""); if (g->sees >> from & 1) { Track his = TrackOf(g->geom); { About a(from); u32 d[3] = { P[from].ref, 0, 0 }; oSend(g->geom, 0, 0x809, d, sender); } g->track[from] = his; LookOver(g, from, true); } else g->track[from] = {};      // the message wipes the notes about the old one, whom he still sees
    Unwarn(((u32(__fastcall*)(void*, void*))0x4E50F0)(g->geom, 0), from, to); g->worst[from] = g->grudge; g->who = to; g->mad = 0; g->grudge = Bad(to, g); if (g_memory && g->worst[to] > g->grudge) g->grudge = g->worst[to]; g->since = GetTickCount(); if (!g_memory) return;
    TrackTo(g->geom, g->track[to]); if (g->known[to] && g->var && GetTickCount() - g->varAt < 2000 && Readable(g->var, 0x50)) { g->var[0x13] = g->fights = P[to].ref; g->var[6] = g->known[to]; static int said; if (said++ < 100) Log("guard %p remembers player %d%s", g->geom, to, Known(g, to) ? "" : ", but not in these clothes"); }
}
// Two who are equally bad: he keeps the one he has, unless the other is much nearer (60 %), and changes at most every three seconds. In the first half second simply the nearer one: the game looks at player 1 first, which would make him the one every time.
// Sharing out (option O_SHARE; ours, the game has only one 47): how many guards are after a player already. A guard goes to the one who has two fewer, and never to the one who has as many or more.
static int Hunters(int i, DWORD now) { int n = 0; for (auto& g : g_guard) if (g.geom && g.who == i && g.grudge >= 3 && now - g.lives < 1000 && ((g.sees >> i & 1) || g.mad == i || now - g.since < 2000)) n++; return n; }
static bool Nearer(Guard* g, int i, DWORD now) { if (u32 f = *(u32*)(GameData() + 0x69A0)) if (f == ((u32(__fastcall*)(void*, void*))0x4E50F0)(g->geom, 0)) return false;      // he is searching his man at a gate (m_rActorFriskingHM)
    DWORD t = now - g->since; if (t >= 500 && t < 3000) return false;
    if (Opt(O_SHARE)) { int his = Hunters(g->who, now), its = Hunters(i, now); if (his >= its + 2) { static int said; if (said++ < 100) Log("guard %p leaves player %d (%d guards) for player %d (%d)", g->geom, g->who, his, i, its); return true; } if (his <= its) return false; }
    return Away(g, i) < Away(g, g->who) * (t < 500 ? 1.0f : 0.6f); }
#include "everybody.h"
static u8* g_danceWith; static int g_danceFor;      // dance.h: she walks to this player and dances with him
static bool Rather(Guard* g, int i, DWORD now) {      // does he leave the player he deals with for player i, whom he sees?
    if (g_danceFor && g_danceFor == g->who && g->geom == g_danceWith) return Bad(i, g) >= 4;
    if (g->talks && g->talks == g->who && Bad(i, g) < 4 && (!g->hush || now - g->hush < 4000)) return false;      // in the middle of a conversation (talk.h; between two sentences too) only for somebody dangerous
    if (g_memory && Gone(g->who)) return !Gone(i) && (Bad(i, g) || !g->mad);      // his man is dead: he does not blame somebody innocent for the alarm
    DWORD gone = g->sees >> g->who & 1 ? 0 : g->last[g->who] ? now - g->last[g->who] : ~0u; int his = Bad(i, g);
    int mine = Bad(g->who, g); if (Opt(O_SHARE) && gone < TRACK && his >= 4 && max(mine, g->grudge) >= 4) return Nearer(g, i, now);      // sharing out: for the game an attacker and somebody armed are the same, "threatening". Ranked, all guards swung round whenever one of two shooters had to reload (split1)
    if (gone < TRACK && his == mine && his >= 3 && his >= g->grudge) return Nearer(g, i, now); if (gone < TRACK) return (his > mine && his >= g->grudge) || HarmlessNear(g, i, now);      // with his man in sight only for somebody worse, and as bad as the worst his man has done
    return g->mad != g->who || his; }      // while he hunts him, for anybody who does something wrong; once he has calmed down, for anybody
static bool Angry(Guard* g) { return g->mad && g->mad == g->who; }      // still after his man, whom he may have lost
static struct SetOff { void* script; int who; DWORD at; } g_setOff[64]; static int g_setOffs;      // hScriptMsg
static void ClothForget() { memset(g_cloth, 0, sizeof g_cloth); memset(g_gate, 0, sizeof g_gate); memset(g_may, 0, sizeof g_may); g_mays = 0; memset(g_setOff, 0, sizeof g_setOff); }
static void* g_searchBy; static bool Searching(void* t) { u32 f = *(u32*)(GameData() + 0x69A0); return f && f == ((u32(__fastcall*)(void*, void*))0x4E50F0)(t, 0); }      // whom the guard at the gate is searching (m_rActorFriskingHM)
// The list of the guards who fight (guide: ZFightController; PC +0x38, 0x18 each: guard, channel, status, style, target, clothes; how many +0x4E8). Whom does this one fight?
static u8* g_fights; static int FightTarget(u32 guard) { if (!g_fights || !Readable(g_fights + 0x4E8, 4)) return 0; int n = *(int*)(g_fights + 0x4E8); for (int k = 0; k < n && k < 50; k++) { u32* q = (u32*)(g_fights + 0x38 + k * 0x18); if (q[0] == guard) return ByRef(q[4]); } return 0; }
// When one leaves, the last of the list takes his place, but the game only moves guard, channel and status (guide: RemoveActor; PC 0x654EF0): style, target and clothes stay those of the one who left. With one 47 that is the same; with several the other guard then counted against the wrong player. fightlist=0: as before.
typedef void(__fastcall* FightOut_t)(u8*, void*, u32); static FightOut_t oFightOut; static void __fastcall hFightOut(u8* t, void* e, u32 guard) { static int on = Ini("fightlist", 1); int n = *(int*)(t + 0x4E8), at = -1; u32 last[6]; if (on && g_n > 1 && n > 1 && n <= 50) { memcpy(last, t + 0x38 + (n - 1) * 0x18, 0x18); for (int k = 0; k < n && at < 0; k++) if (*(u32*)(t + 0x38 + k * 0x18) == guard) at = k; } oFightOut(t, e, guard);
    if (at >= 0 && at < n - 1) { u32* q = (u32*)(t + 0x38 + at * 0x18); static int said; if (q[4] != last[4] && said++ < 60) Log("fight: a guard leaves, the one who takes his place keeps his own target: player %d, not %d", ByRef(last[4]), ByRef(q[4])); memcpy(q, last, 0x18); } }
static int __fastcall hSend(void* t, void* e, u32 msg, u32* data, void* sender) {
    if (msg == 0x921 && data && g_n > 1 && data[10] == 16 && data[6] == 1000) if (int k = LastDragged(t)) { Log("body %p dies in a container: the doing of player %d", t, k); data[7] = P[k].ref; }      // everybody.h, 3
    if (msg == 0x921 && data) ContractHit((u8*)t, data);
    if (g_gateBox && msg != 0x91F && msg != 0x922) { static int told; if (told++ < 100) Log("gate %p: order %lx to guard %p (%s) about player %d", g_gateBox, msg, t, GeomName((u8*)t), data && Readable(data, 4) ? ByRef(data[0]) : 0); }
    Guard* g = g_n > 1 && g_guardFix ? GuardOf((u8*)t) : 0; if (!g) { static int alone; if (msg == 0x921 && data && alone < 60) alone++, Log("guard %p is hurt (%lu), one player", t, data[6]); return oSend(t, e, msg, data, sender); } int i = 0; DWORD now = GetTickCount();
    if ((msg == 0x808 || msg == 0x922 || msg == 0x809) && data && (i = ByRef(data[0])) != 0) {
        if (msg == 0x809) { g->sees &= ~(1 << i); g->last[i] = now; if (i != g->who) { g->track[i] = {}; LookOver(g, i, false); return 0; } About a(i); return oSend(t, e, msg, data, sender); }
        if (msg == 0x808) g->sees |= 1 << i; else if (!(g->sees >> i & 1)) return 0; g->last[i] = now;
        if (i != g->who) { if (!Rather(g, i, now)) { if (msg == 0x808) LookOver(g, i, true); return 0; } Turn2(g, i, sender); About a(i); u32 d[3] = { data[0], data[1], data[2] }; return oSend(t, e, 0x808, d, sender); }
        if (int b = Bad(i, g)) { if (!g->grudge) g->since = now; if (b > g->grudge) g->grudge = b; } About a(i); return oSend(t, e, msg, data, sender);
    }
    if (msg == 0x91D && data && ByRef(data[0])) {      // guide: MSG_settarget (target, clothes), from M13_M13_Levelcontrol every three seconds to everybody: "fight Hitman", by name. Each keeps the player he deals with; who has not seen his for ten seconds takes the nearest one alive.
        int w = g->who, n = 0; for (int k = 1; k <= g_n; k++) if (Health(P[k].geom) > 0 && (!n || Away(g, k) < Away(g, n))) n = k; bool knows = (g->sees >> w & 1) || (g->last[w] && now - g->last[w] < 10000);
        if (n && n != w && (Health(P[w].geom) <= 0 || (!knows && Away(g, n) < Away(g, w) * 0.6f))) Turn2(g, n, sender); w = g->who; u8* suit = *(u8**)(P[w].geom + 0xFD0); u32 d[2] = { P[w].ref, suit && Readable(suit, 8) ? ((u32(__fastcall*)(void*, void*))0x4E50F0)(suit, 0) : data[1] };
        static int told[MAXP + 1]; if (told[w]++ < 5) Log("guard %p is told to fight: player %d instead of %d", t, w, ByRef(data[0])); About a(w); return oSend(t, e, msg, d, sender); }
    if (msg == 0x921 && data && (i = ByRef(data[7])) != 0) {      // guide: MSG_ActorDamage, zmsg_actordamage: place, direction, damage, who. The script (Alllevels_Basefunc_on_actordamage) ignores 90 % of the damage by anybody who is not "the" Hitman, so it has to be told that the one who hurt him is.
        int turn = g_inTurn ? g_player : 0, r; u32 was = data[6]; CountFor(turn, turn); Hurt(t, i); bool stay = g->who != i && (g->sees >> g->who & 1) && Bad(g->who, g) > max(4, Bad(i, g)); if (g->who != i && !stay) Turn2(g, i, sender); if (!stay) g->last[i] = now; if (stay) data[7] = P[g->who].ref;      // his man in sight attacks too: he stays with him
        { About a(g->who); r = oSend(t, e, msg, data, sender); } if (stay) data[7] = P[i].ref; CountFor(i, i); static int said; if (said++ < 60) Log("guard %p is hurt by player %d (%lu, counts as %lu)%s", t, i, was, data[6], stay ? ", stays with his man" : ""); return r; }
    // Somebody is told about a player: over the radio ("lost him, he looks like this"), by a noise, by a colleague (guide: MSG_Perception 0x91F: what, distance, place, who, how bad, clothes, when, why). It is about that player, not about the one he deals with.
    if (msg == 0x91F && g_memory && !g_atGate && !g_zoneOf && !g_inTurn && data && Readable(data, 40) && (i = ByRef(data[5])) != 0 && i != g->who) {
        bool busy = (g->grudge && (g->sees >> g->who & 1)) || Angry(g) || g->talks; static int told; if (told++ < 200) Log("guard %p is told about player %d (kind %lu, level %lu, clothes %lx) while after player %d%s", t, i, data[0], data[6], data[7], g->who, busy ? ", stays with him" : "");
        if (!busy) { Turn2(g, i, sender); g->last[i] = now; About a(i); return oSend(t, e, msg, data, sender); } if (data[0] == 36 && data[7]) g->known[i] = data[7]; if (data[0] == 36 || data[0] == 17) return 0; }      // busy: he only remembers the description (36: "lost him"); a call for help against another one (17, guide: ZFightController) goes to somebody who is free
    // A colleague is heard shooting (kinds 19 and 25). He joins in if that one fights "Hitman" (guide: Alllevels_Guard, Fightcontroller__Querytarget(source) == savedHitman): that was asked about the player he deals with, so nobody came when a colleague fought another player. hearfight=0: as before.
    if (msg == 0x91F && g_memory && !g_atGate && !g_zoneOf && !g_inTurn && data && Readable(data, 40) && (data[0] == 19 || data[0] == 25) && data[5] && !ByRef(data[5])) { static int on = Ini("hearfight", 1), told; int k = on ? FightTarget(data[5]) : 0; if (k && k != g->who && !Gone(k) && !(g->grudge && (g->sees >> g->who & 1)) && !Angry(g) && !g->talks) { if (told++ < 100) Log("guard %p hears a colleague fight player %d (dealt with player %d)", t, k, g->who); Turn2(g, k, sender); About a(k); return oSend(t, e, msg, data, sender); } }
    // A guard who searches somebody finishes that first. When any player walked out of the gate's area the game told "the guard who is searching" (+0x69A0) to stop (0x84E, guide: StopFollowFriskTarget), also while he was searching another one: that one was
    // never searched again and counted as an intruder further on. The same if somebody in the wrong clothes came along. He now waits: the gate asks again (mark 0x10 off). gateturn=0: the old fault back.
    if (g_atGate && g_searchOf && g_searchOf <= g_n && g_searchOf != g_atGate && g_searchBy == t && Searching(t) && !Gone(g_searchOf)) { static int on = Ini("gateturn", 1), told; if (told++ < 60) Log("gate: guard %p is searching player %d, order %lx because of player %d %s", t, g_searchOf, msg, g_atGate, on ? "waits" : "goes through"); if (on) { if (msg != 0x84E && g_gateBox) g_gateBox[0x1D8] &= ~0x10; return 0; } }
    if (g_atGate && msg == 0x846) g_searchOf = g_atGate, g_searchBy = t;
    if (g_atGate) { i = g_atGate; if (g->who != i) { if ((g->grudge && (g->sees >> g->who & 1)) || Angry(g)) {      // busy with an offender. The gate has already noted "this guard is searching somebody" (+0x69A0); left like that, no gate would ever search anybody again
            if (msg == 0x846) { *(u32*)(GameData() + 0x69A0) = 0; if (g_gateBox) g_gateBox[0x1D8] &= ~0x10; } return 0; } Turn2(g, i, sender); } g->last[i] = now; About a(i); return oSend(t, e, msg, data, sender); }      // a gate tells him to search player i
    if (g_zoneOf) { if (g->who != g_zoneOf && !(g->grudge && (g->sees >> g->who & 1)) && !Angry(g)) Turn2(g, g_zoneOf, sender); About a(g->who); return oSend(t, e, msg, data, sender); }      // somebody busy with an offender hears it too, but stays with his man
    if (g_inTurn) { bool busy = Opt(O_SHARE) && g->who != g_player && g->grudge >= 4 && ((g->sees >> g->who & 1) || Angry(g)) && !Nearer(g, g_player, now); if (!busy && g->who != g_player && (Doing(g_player) & 0x1000000)) Turn2(g, g_player, sender); About a(busy ? g->who : g_player); return oSend(t, e, msg, data, sender); }      // sent during a player's turn: it is his doing
    About a(g->who); return oSend(t, e, msg, data, sender);
}
static bool Blameless(Guard* g) {      // he is alarmed, but his man has done nothing that he knows of, and another player is attacking or known to him: then it is not about his man
    if (!g_memory || g->grudge || Bad(g->who, g)) return false; for (int k = 1; k <= g_n; k++) if (k != g->who && Bad(k, g) >= 4) return true; return false; }
static Update_t oGuardUpdate; static int __fastcall hGuardUpdate(void* t, void* e) {
    Guard* g = g_n > 1 && g_guardFix ? GuardOf((u8*)t) : 0; if (!g) return ((int(__fastcall*)(void*, void*))oGuardUpdate)(t, e);
    DWORD now = GetTickCount(); g->lives = now; if ((g->sees & ~(1 << g->who)) && now - g->look > 250) {      // four times a second: is one of the others he sees worse? (His own code only watches the player he deals with, e.g. for a drawn gun.)
        g->look = now; int i = 0, most = -1; float near_ = 0; for (int k = 1; k <= g_n; k++) if (k != g->who && (g->sees >> k & 1)) { Notice(g, k); int b = Bad(k, g); float d = Away(g, k); if (b > most || (b == most && d < near_)) most = b, i = k, near_ = d; } if (i && Rather(g, i, now)) { Turn2(g, i, 0); About a(i); u32 d[3] = { P[i].ref, 0, 0 }; oSend(t, 0, 0x808, d, 0); } }
    // His script has chosen an enemy by itself, one he heard or was told of (guide: Alllevels_Armed, SetFightTarget with the source of what he noticed). Then he deals with that player, unless the one he has is in sight and as dangerous.
    if (int k = g_memory ? g->wants : 0) { g->wants = 0; if (k != g->who && k <= g_n && !Gone(k)) { bool keep = (g->sees >> g->who & 1) && Bad(g->who, g) >= max(4, Bad(k, g)) && !Gone(g->who); static int said; if (said++ < 100) Log("guard %p: his script fights player %d, he dealt with player %d%s", t, k, g->who, keep ? " and stays with him" : "");
        if (!keep) { Turn2(g, k, 0); g->last[k] = now; if (g->sees >> k & 1) { About a(k); u32 d[3] = { P[k].ref, 0, 0 }; oSend(t, 0, 0x808, d, 0); } } else if (g->known[g->who] && g->var && now - g->varAt < 2000 && Readable(g->var, 0x50)) g->var[0x13] = g->fights = P[g->who].ref, g->var[6] = g->known[g->who]; } }
    CountFor(0, 0); g->alarm = ((u8*)t)[0x930] ? 0 : *(float*)((u8*)t + 0x92C);      // guide: m_fTension, m_bDecayTension
    static int said; if (g->alarm <= 10) { if (g->mad) { if (said++ < 200) Log("guard %p has calmed down about player %d, %.1f s after he last saw him", t, g->mad, (now - g->last[g->mad]) / 1000.0f); g->mad = g->grudge = 0; memset(g->worst, 0, sizeof g->worst); } }
    else if (!g->mad && !Blameless(g) && ((g->sees >> g->who & 1) || (g->last[g->who] && now - g->last[g->who] < TRACK))) { g->mad = g->who; if (said++ < 200) Log("guard %p is after player %d (alarm %.0f, bad %d)", t, g->who, g->alarm, Bad(g->who, g)); }
    int r, drag = DraggedBy(t); { About a(drag ? drag : g->who); r = ((int(__fastcall*)(void*, void*))oGuardUpdate)(t, e); } CountFor(HurtBy(t), g->who); return r;
}
// The yellow bar (guide: ZOSD::UpdateTension and UpdateDisguiseBar) shows the highest alarm of all guards. Here each player gets the highest alarm of the guards who deal with him, moved as the game does it.
// Alarmed guards who have not seen anybody yet count for everyone. Display +0x188: how far somebody has seen through the clothes; kept per player (hCloth).
static void ShowBar(u8* o, int i) { float v = g_bar[i].value; *(float*)(o + 0x18C) = v; u32 c = v > 75 ? 0xFFDA0000 : v > 50 ? 0xFFE9C616 : 0xFF00AE09; if (u8* s = *(u8**)(o + 0x3B4)) for (int k = 0; k < 4; k++) *(u32*)(s + 0x64 + k * 4) = c; }
// While guards fight, but nobody fights him in these clothes, his bar stops at 60 (guide: ZFightController::TimeUpdate, ZOSD::m_bClampTension; PC 0x655D20: list +0x38, 0x18 each, target +0x10, his clothes +0x14, count +0x4E8).
static Void1_t oFight; static bool g_clamp[MAXP + 1]; static u32 RefOf(void* geom) { return geom ? ((u32(__fastcall*)(void*, void*))0x4E50F0)(geom, 0) : 0; }
static void BackupOver(u8* t); static void __fastcall hFight(u8* t, void* e) { g_fights = t;
    if (g_n > 1 && g_guardFix) { int n = *(int*)(t + 0x4E8); for (int i = 1; i <= g_n; i++) { u32 suit = RefOf(*(u8**)(P[i].geom + 0xFD0)); int at = 0; for (int k = 0; k < n && k < 50; k++) { u32* q = (u32*)(t + 0x38 + k * 0x18); if (q[4] == P[i].ref && q[5] == suit) at++; } bool c = n > 0 && !at; if (c != g_clamp[i]) { g_clamp[i] = c; static int said; if (said++ < 60) Log("fight: %d guards in it, %d against player %d as he is dressed now%s", n, at, i, c ? ", his bar stops at 60" : ""); } } }
    BackupOver(t); oFight(t, e); }
static void __fastcall hBar(u8* o, void* e) {
    if (g_n < 2 || !g_guardFix) { ((Void1_t)0x65F8D0)(o, e); return; } float most[MAXP + 1] = {}, own[MAXP + 1] = {};
    for (auto& g : g_guard) if (g.geom && g.alarm > 1) { bool met = g.sees != 0; for (int i = 1; i <= g_n; i++) met |= g.last[i] != 0; for (int i = 1; i <= g_n; i++) if (!met || i == g.who) { most[i] = max(most[i], g.alarm); if (met) own[i] = max(own[i], g.alarm); } }
    for (int i = 1; i <= g_n; i++) { Bar& b = g_bar[i]; most[i] = max(most[i], b.seen); own[i] = max(own[i], b.seen); b.seen = 0;      // seeing through a disguise raises the tension too, at 2 a frame and with the heartbeat (guide: ZClothTracker, SetTensionf; PC 0x5BD710, 0x660290)
        b.mine = b.mine > 1 ? b.mine * 0.998f : 0; b.mine = max(b.mine, min(100.0f, own[i])); b.felt = b.felt < b.mine ? min(b.felt + 2, b.mine) : max(b.felt - 2, b.mine); b.goal = b.goal > 1 ? b.goal * 0.998f : 0; b.goal = max(b.goal, min(100.0f, most[i])); b.tense = b.tense < b.goal ? min(b.tense + 2, b.goal) : max(b.tense - 2, b.goal);
        b.worn = b.worn > 1 ? b.worn * 0.998f : 0; float worn = b.worn; if (i == 1) *(float*)(o + 0x188) = worn; float shown = g_clamp[i] ? min(b.tense, 60.0f) : b.tense; b.value = max(b.value, shown); if (fabsf(b.value - worn) >= 0.5f) b.value = b.value < worn ? min(min(b.value + 0.5f, 100.0f), worn) : max(b.value - 0.5f, max(worn, shown)); }
    static int test = Ini("worn", 0); if (test) { g_bar[2].worn = (float)test; static float most2; static DWORD said; if (g_bar[2].value > most2) most2 = g_bar[2].value; if (GetTickCount() - said > 2000) { said = GetTickCount(); Log("test: player 2's clothes are seen through by %d, his bar stands at %.1f, never higher than %.1f", test, g_bar[2].value, most2); } }      // the end of the bar is 100 (guide: ZOSD::UpdateDisguiseBar)
    ShowBar(o, 1);
}
static LONG g_smith = -1; static u8* g_smithIs; static void* g_scriptOf; static int WhoseScript(void* ev) { u8* o = *(u8**)((u8*)ev + 0x24); if (!o) return 0; if (*(u32*)o != 0x795334) { if (!Readable(o + 0x60, 4)) return 0; o = *(u8**)(o + 0x60); if (!o || !Readable(o, 4) || *(u32*)o != 0x795334) return 0; } Guard* g = GuardOf(o); g_scriptOf = o; if (!g) return 0;
    if (u8* in = *(u8**)((u8*)ev + 0x28)) if (u32** st = *(u32***)(in + 0x10)) if (u32* root = *st) if (u32* var = *(u32**)root) { bool civil = (*var >> 9 & 1) != 0; static int said; if (civil != g->civil && said++ < 60) { const char* n = root[1] ? *(const char**)root[1] : 0; Log("guards: '%s' type %d, script %s, civilian %d", GeomName(o), *(int*)(o + 0x900), n && Readable((void*)n, 8) ? n : "?", civil); } g->civil = civil; if (g->var && g->var != var && GetTickCount() - g->varAt < 2000) { static int two; if (two++ < 30) Log("guards: '%s' has two scripts (%s)", GeomName(o), root[1] ? *(const char**)root[1] : "?"); } g->var = var; g->varAt = GetTickCount();
        if (g_smith != g_changes && strstr(g_scene, "\\M04_") && strstr(GeomName(o), "AgentSmith")) g_smith = g_changes, g_smithIs = o; if (o == g_smithIs && g_smith == g_changes && ByRef(var[0x2AC / 4])) var[0x2AC / 4] = P[g->who].ref;      // the agent notes once whom he follows (guide: M04_M04_Agentsmith, variables->hitman)
        if (var[0x13] != g->fights) { g->fights = var[0x13]; int k = ByRef(g->fights); g->wants = k && k != g->who ? k : 0; }
        if (int k = ByRef(var[0x13])) if (u32 suit = var[6]) if (g->known[k] != suit) { static int fought; if (fought++ < 200) Log("guard %p fights player %d and remembers his clothes (%lx%s)", o, k, suit, suit == SuitOf(k) ? "" : ", he wears others now"); g->known[k] = suit; } }      // guide: ZScriptC, ScriptState; the flags are the first value of the person's script
    return g->who; }
typedef int(__fastcall* Sched_t)(void*, void*); static Sched_t oSched; 
// Scripts of things, not of people (the x-ray machine and the checkpoint in M12, mission scripts): they start when a player does something and ask for "Hitman" seconds later. For eight seconds they go on in the name of the player who set them off:
// the one whose place or turn it is, or the one named in the message (its size: 0x43C2C0).
static u32 ClothesMsg(); static u32 CardMsg() { return strstr(g_scene, "\\M04_") ? 0x8A1 : ~0u; }      // guide: ZMSG_M04_HitmanPickedUpKeyCard, a fixed number
static Command_t oScriptMsg; static void LevelIn(void* t, bool person, int who, bool msg), LevelOut(void* t, bool msg), ZoneTold(void* script);      // level.h, zones.h
static int SetOffBy(void* script) { for (auto& x : g_setOff) if (x.script == script && GetTickCount() - x.at < 8000) return x.who; return 0; }
// "Talk to him" and the like is an action on a person that sends his script a message (guide: ZAction::Run). The script then asks things like "has Hitman got the coat?" (guide: M03_M03_Wardrobeguard, m03_talklobby) and means the one 47 it knows, at that moment always player 1:
// only he could set off the scenes that begin so. Now the person deals with whoever spoke to him, in the message and afterwards (what he says, films and hands over).
static int g_actBy;      // whose action is running (exits.h)
static void SpokenTo(u8* person, int i, u32 msg) { Guard* g = GuardOf(person); if (!g) return; bool busy = g->who != i && Bad(g->who, g) >= 4 && (g->sees >> g->who & 1); Log("player %d speaks to '%s' (%p, message %lx), who dealt with player %d%s", i, GeomName(person), person, msg, g->who, busy ? " and is fighting him: he stays with him" : ""); if (busy) return; if (g->who != i) Turn2(g, i, 0); g->talks = i; g->hush = GetTickCount(); }
static int __fastcall hScriptMsg(void* t, void* e, u32 msg, void* data) {
    if (g_n < 2 || !g_guardFix) return oScriptMsg(t, e, msg, data); void* was = g_scriptOf; g_scriptOf = 0; WhoseScript(t); u8* man = (u8*)g_scriptOf; bool person = man != 0; g_scriptOf = was; if (person && g_actBy && data == (void*)P[g_actBy].ref) { int i = g_actBy; SpokenTo(man, i, msg); About a(i); LevelIn(t, true, i, true); return oScriptMsg(t, e, msg, data); }
    if (!person) { int i = g_zoneOf ? g_zoneOf : g_inTurn ? g_player : 0, size = !i && data ? ((int(__cdecl*)(u32))0x43C2C0)(msg) : 0; if (size >= 4 && Readable(data, size)) for (int k = 0; k < min(size / 4, 4) && !i; k++) i = ByRef(((u32*)data)[k]);
        if (i) { SetOff* s = 0; for (auto& x : g_setOff) if (x.script == t) s = &x; if (!s) s = &g_setOff[g_setOffs++ % 64]; static int said; if ((s->script != t || s->who != i) && said++ < 200) { u8* o = *(u8**)((u8*)t + 0x24); Log("script of '%s': set off by player %d (message %lx)", o && Readable(o, 8) ? GeomName(o) : "-", i, msg); } *s = { t, i, GetTickCount() }; } }
    if (person && (msg & 0xFFFF) == CardMsg()) {      // he watches his keycard (guide: M04_M04_Metaldoorguard): did he see the one who took it? He only knew about the player he deals with
        int i = IndexOf(Current().ptr); Guard* g = i ? GuardOf(man) : 0; if (g) { bool sees = g->sees >> i & 1; Log("'%s': player %d takes the card he watches, %s", GeomName(man), i, sees ? "he sees it" : "he does not see it"); if (!sees) return 0; if (g->who != i) Turn2(g, i, 0); About a(i); return oScriptMsg(t, e, msg, data); } }
    const bool dress = (msg & 0xFFFF) == ClothesMsg(); ZoneTold(t); LevelIn(t, person, IndexOf(Current().ptr), dress); int r = oScriptMsg(t, e, msg, data); LevelOut(t, dress); return r; }
static void ValsLine(); static int __fastcall hSched(void* t, void* e) {
    static bool stage = Ini("bot", 0) == 13; if (stage && g_n == 1) WhoseScript(t); if (g_n < 2 || !g_guardFix) return oSched(t, e); g_scriptOf = 0; int i = WhoseScript(t), r; void* g = g_scriptOf; CountFor(0, 0); int by = g ? 0 : SetOffBy(t), zone = g_zoneOf; if (by) i = g_zoneOf = by; { About a(i); LevelIn(t, g != 0, i, false); r = oSched(t, e); LevelOut(t, false); if (g_guardVals) ValsLine(); } g_zoneOf = zone; CountFor(g ? HurtBy(g) : 0, i); return r; }
// A round leaves a player's gun (guide: ZHM3WeaponsControl::WeaponRoundFire, his 47 at +4). The later rounds of a burst are fired by the weapon itself, outside his turn. And a bullet hits somebody (guide: ZHM3Actor::OnProjectileDamage, SHitInfo: the shooter's
// reference is the fourth value): the game takes the camera of "the" 47 to decide which way the bullet pushes, so this has to be about the shooter.
typedef void(__fastcall* Round_t)(u8*, void*, void*); static Round_t oRound, oHit;
static void ShakeShot(int i, void* gun); static void __fastcall hRound(u8* t, void* e, void* gun) { int i = IndexOf(*(void**)(t + 4)); if (i) ShakeShot(i, gun); if (g_n < 2 || !i) { oRound(t, e, gun); return; } int turn = g_inTurn ? g_player : 0; CountFor(turn, turn); g_loud = i; g_loudAt = GetTickCount(); { About a(i); oRound(t, e, gun); } CountFor(i, i); }
// How long until somebody who was shot lies on the ground: his own script lets him fall when it gets its turn (guide: ZHM3Actor::OnProjectileDamage). From the last hit to being dead.
static struct { u8* who; DWORD at; } g_fall[32]; static int g_falls;
static void FallFrom(u8* t) { for (auto& f : g_fall) if (f.who == t) { f.at = GetTickCount(); return; } g_fall[g_falls++ % 32] = { t, GetTickCount() }; }
static bool Dead_(u8* g); static void Falls() { DWORD now = GetTickCount(); for (auto& f : g_fall) if (f.who) { if (now - f.at > 30000 || !Readable(f.who, 8) || !Readable(f.who + 0x5E2, 1)) f.who = 0; else if (!IndexOf(f.who) && Dead_(f.who)) { static int said; if (said++ < 200) Log("shot person %p is dead %lu ms after the last hit", f.who, now - f.at); f.who = 0; } } }
static void HitLine(u8* t, void* info) { static int said; if (said++ > 80) return; u32* v = (u32*)info; u8* tpl = (u8*)((void*(__cdecl*)(u32))0x4E5110)(v[4]); void* gun = ((void*(__cdecl*)(u32))0x4E5110)(v[2]); float* c = (float*)v[0]; if (!tpl) return; float base = ((float(__fastcall*)(void*, void*, void*, float))(*(void***)tpl)[0x2E0 / 4])(tpl, 0, gun, ((float*)info)[5]); unsigned char bone[4] = {}; ((void*(__fastcall*)(void*, void*, void*, float*, float*))(*(void***)t)[0x328 / 4])(t, 0, bone, c + 6, c + 3); Log("  hit: range %.0f, damage before the body %.1f, body part %d %d, '%s'", ((float*)info)[5], base, bone[0], bone[1], gun ? GeomName((u8*)gun) : "no gun"); }
static void __fastcall hHit(u8* t, void* e, void* info) { HitLine(t, info); FallFrom(t); int i = info ? ByRef(((u32*)info)[3]) : 0; if (!i || g_n < 2) { oHit(t, e, info); static int alone; if (i && alone++ < 60) Log("player %d hits %p", i, t); return; } int turn = g_inTurn ? g_player : 0; CountFor(turn, turn); { About a(i); oHit(t, e, info); } CountFor(i, i); static int said; if (said++ < 60) Log("player %d hits %p", i, t); }
// An explosion names itself as the one who did it (guide: ZHM3ItemBomb::ProjectileHitEvent, CExplosionController), so these kills were nobody's. They are his who placed the bomb, or who fired in the last three seconds (a gas can that was shot). It has to be noted here (0x63E630, guide: ZHM3Actor::OnZHM3Damage;
// kind +0x80, 7 explosive): an explosion that is stronger than what is left of somebody's life kills at once, without the message 0x921.
static Round_t oBlast; static void __fastcall hBlast(u8* t, void* e, void* info) { u32* v = (u32*)info; if (g_n < 2 || !v || v[0x80 / 4] != 7 || ByRef(v[3])) { oBlast(t, e, info); return; }
    u8* b = v[2] ? GeomOf(v[2]) : 0; int by = b ? BombOf(b) : 0; if (!by && g_loudAt && GetTickCount() - g_loudAt < 3000) by = g_loud; static int said; if (said++ < 60) Log("explosion '%s' hits %p: player %d's", b && Readable(b, 8) ? GeomName(b) : "-", t, by); if (by < 1 || by > g_n) { oBlast(t, e, info); return; }
    int turn = g_inTurn ? g_player : 0; CountFor(turn, turn); Hurt(t, by); { About a(by); oBlast(t, e, info); } CountFor(by, by); }
typedef void(__fastcall* Visible_t)(void*, void*, u32, u32, u32, u32); static Visible_t oVisible;      // ZCheckVisible::UpdateVisible(seer, seen, visible, force)
static u8* g_vision; static int g_looks[MAXP + 1], g_yes[MAXP + 1];      // how often guards were asked about each player, and how often he was in sight
static void __fastcall hVisible(u8* t, void* e, u32 seer, u32 seen, u32 vis, u32 force) { int i = 0; g_vision = t; if (int q = IndexOf(*(u8**)(t + 0x127C0 + (seen & 0xFF) * 24))) { g_looks[q]++; if (vis & 0xFF) g_yes[q]++; } if (g_n > 1 && g_guardFix) i = IndexOf(*(u8**)(t + 0x127C0 + (seen & 0xFF) * 24)); About a(i); oVisible(t, e, seer, seen, vis, force); }
static void GuardLine() { char b[900]; int n[MAXP + 1] = {}, s[MAXP + 1] = {}; for (auto& g : g_guard) if (g.geom) for (int i = 1; i <= g_n; i++) { if (g.who == i) n[i]++; if (g.sees >> i & 1) s[i]++; } int k = 0; for (int i = 1; i <= g_n; i++) k += sprintf_s(b + k, sizeof b - k, " p%d: asked %d, in sight %d, seen by %d, dealt with by %d, doing %lx, health %.0f, bar %.0f, clothes %.0f |", i, g_looks[i], g_yes[i], s[i], n[i], Doing(i), Health(P[i].geom), g_bar[i].value, g_bar[i].worn), g_looks[i] = g_yes[i] = 0; Log("guards:%s", b); for (auto& g : g_guard) if (g.geom && g.grudge && g.sees) { char l[200] = ""; for (int i = 1; i <= g_n; i++) if (g.sees >> i & 1) sprintf_s(l + strlen(l), sizeof l - strlen(l), " %d (bad %d, %.0f away)", i, Bad(i, &g), Away(&g, i)); Log("  guard %p is after player %d (worst %d); sees%s", g.geom, g.who, g.grudge, l); }
    static int once; if (g_vision && once++ < 3) for (int k = 0; k < 200; k++) { u8* q = g_vision + 0x127C0 + k * 24; if (int i = IndexOf(*(u8**)q)) Log("  seeable %d: p%d type %d at %.0f %.0f %.0f", k, i, *(unsigned short*)(q + 0x14), *(float*)(q + 8), *(float*)(q + 12), *(float*)(q + 16)); } }
static void ValsLine() { static u32 was[16]; static int on = Ini("vals", 0); if (on == 2) Ini("vals", 0); if (!g_guardVals || on != 1) return;      // read once: this runs after every turn of every character, and reading the ini file each time used up nearly all of their time
    for (int k = 0; k < 8; k++) { u32* at = (u32*)g_guardVals[k * 2 + 1]; if (!Readable(g_guardVals + k * 2, 8) || !Readable(at, 4)) break; if (*at != was[k]) { was[k] = *at; u8* g = *at < 0x20000 ? ((u8*(__cdecl*)(u32))0x4E5110)(*at) : 0; Log("guard value %d (kind %lx) at %p: %lx = %.2f = %p", k, g_guardVals[k * 2], at, *at, *(float*)at, g); } } }
static void WarnLine() { static u32 was[MAXP + 1]; if (g_owns) for (int i = 1; i <= g_n; i++) { static int w; while (w < g_owns && !g_own[w].guard) w++; if (w >= g_owns) { w = 0; return; } u32 v = i == g_ownOf ? *g_own[w].at : g_own[w].of[i]; if (v == was[i]) continue; was[i] = v; u8* g = v ? ((u8*(__cdecl*)(u32))0x4E5110)(v) : 0; Log("warning guard of player %d: %p%s", i, g, Opt(O_WARN) ? "" : " (one for all)"); } }
static float Health(u8* p) { float m = *(float*)(p + 0xFA8); return m > 0 ? *(float*)(p + 0xFA4) * 100 / m : 0; }
static int State(u8* p) { typedef int(__fastcall* F)(void*, void*); return (*(F**)p)[0x5A4 / 4](p, 0); }      // what the movement code says he is doing
static Guard* g_acting;      // the guard whose code is running
static void HitBy(int i, u32* data) {      // for the log: who hurt player i, and whom was he after? (the shooter is named somewhere in the message, by number or address)
    Guard* who = g_acting; for (int k = 0; !who && k < 40 && Readable(data + k, 4); k++) for (auto& g : g_guard) if (g.geom && Readable(g.geom, 8) && *(u32*)g.geom == 0x795334 && (data[k] == (u32)g.geom || data[k] == *(u32*)(g.geom + 4) || (data[k] && data[k] == IdOf(*(u8**)(g.geom + 4))))) { who = &g; break; }
    if (!who) { Log("  by: unknown"); return; } float a[3], b[3], c[3]; WorldPos(who->geom, a); WorldPos(P[i].geom, b); int w = who->who; WorldPos(P[w].geom, c); float x = c[0] - a[0], z = c[2] - a[2], l = sqrtf(x * x + z * z), px = b[0] - a[0], pz = b[2] - a[2]; if (l < 1) l = 1;
    Log("  by: guard %p, who is after player %d%s; player %d stands %.0f along and %.0f beside his line of fire (%.0f long)", who->geom, w, w == i ? "" : " (STRAY)", i, (px * x + pz * z) / l, fabsf(px * z - pz * x) / l, l);
}
static int __fastcall hCommand(void* t, void* e, u32 msg, void* data) {
    int i = g_n > 1 ? IndexOf(t) : 0; if (!i) return oCommand(t, e, msg, data);
    if (!PlayersHurt() && !g_foeKnife && (short)msg == *(short*)((u8*)t + 0xF68) && Readable(data, 24) && ((u32*)data)[2] && ((u32*)data)[3]) {      // "ProjectileHit" (guide: SHitInfo: place, shot, weapon, owner; PC 0x600760). An explosion names the bomb as its owner. His own bomb still hurts him
        u32 ref = ((u32*)data)[3]; int by = ByRef(ref); if (!by) if (u8* b = GeomOf(ref)) by = BombOf(b); if (by && by != i) { static DWORD last; if (GetTickCount() - last > 500) { last = GetTickCount(); Log("player %d hit player %d: does not count", by, i); } return 0; } }
    float h = Health((u8*)t); Cur cur = Current(); void* slot = g_slot0 ? Slot0() : 0; int was = SwitchTo(i), ui = g_uiOf; if (Current().ptr != t) { Current() = { P[i].geom, P[i].ref }; if (slot) Slot0() = P[i].geom; }      // inside an "About" somebody else is the current 47 although it is his turn, and SwitchTo has nothing to do then
     if (g_mapOf) UiSwap(i); int r = oCommand(t, e, msg, data); if (g_mapOf || g_uiOf != ui) UiSwap(ui); SwitchTo(was); if (g_n && cur.ptr) { Current() = cur; if (slot) Slot0() = (decltype(Slot0()))slot; }      // a hit closes the map: his own, not somebody else's (guide: TakeDamage)
    if (P[i].geom && Health(P[i].geom) != h) Log("player %d was hurt: health %.0f -> %.0f, state %d", i, h, Health(P[i].geom), State(P[i].geom)), HitBy(i, (u32*)data); return r;
}
// ---- pick-up, actions, weapons ----
// ZGui (guide: gui.cpp, ClassFrameUpdate) holsters, picks up, opens doors and the small menus for "the current 47" only. It runs here once per player, each time with that player's own state in place:
// buttons and open menus of ZGui, the lists of the pick-up, action and container menu (guide: ZActionMenuBase, ZContainerMenu). Pause, briefing and map stay common: anybody opens them, through player 1.
static u8* Gui() { return *(u8**)(GameData() + 0xA50); }
static bool FailedUp(); static bool MenuUp() { static LONG at = -1; static bool up; if (at == g_frame) return up; at = g_frame; up = !g_mission; if (!up) { u8* g = GameData(); g = g ? *(u8**)(g + 0xA50) : 0; up = g && Readable(g, 0x54) && (*(unsigned short*)(g + 0x50) & 0x37); up = up || FailedUp(); } return up; }      // the main menu, or inventory, pause or briefing in a mission. Not the map (8): it fills the screen already, bigger it shows only a piece
static constexpr struct { char obj; short at, n; } UI[] = { { 0, 0x10, 0x24 }, { 0, 0x50, 2 }, { 0, 0x60, 0x1C }, { 1, 0x17, 1 }, { 1, 0x1D, 2 }, { 2, 0x49, 1 }, { 2, 0x58, 0x74C }, { 2, 0x7D4, 0x30 }, { 3, 0x49, 1 }, { 3, 0x58, 0x74C }, { 3, 0x7D4, 0x30 }, { 3, 0x808, 8 },
    { 4, 0x30, 0x5EC }, { 4, 0x620, 8 }, { 4, 0x62C, 8 }, { 5, 0, 8 } };      // of: ZGui, display, pick-up, action, container menu, the menus' common fading
static constexpr int UiSize() { int n = 0; for (auto& p : UI) n += p.n; return n; }
static u8 g_ui[MAXP + 1][UiSize()];
static bool UiObjs(u8** o) { o[0] = Gui(); o[1] = Osd(); if (!o[0] || !o[1]) return false; o[2] = *(u8**)(o[1] + 0x1C0); o[3] = *(u8**)(o[1] + 0x1E8); o[4] = *(u8**)(o[1] + 0x1FC); o[5] = (u8*)0x9B1AE0; return o[2] && o[3] && o[4] && *(int*)(o[2] + 0x60) >= 1 && *(int*)(o[3] + 0x60) >= 1 && *(int*)(o[4] + 0x30) >= 1; }
static void UiCopy(u8* b, bool save) { u8* o[6]; if (!UiObjs(o)) return; for (auto& p : UI) { u8* q = o[p.obj] + p.at; if (save) memcpy(b, q, p.n); else memcpy(q, b, p.n); b += p.n; } }
static void UiSwap(int who) { if (who == g_uiOf || !g_uiMade[who]) return; UiCopy(g_ui[g_uiOf], true); UiCopy(g_ui[who], false); g_uiOf = who; }
static bool UiMake(int who) {      // he starts with closed menus that hold only their last entry ("cancel")
    u8* o[6]; if (g_uiMade[who]) return true; if (g_uiOf != 1 || !UiObjs(o)) return false; UiCopy(g_ui[1], true); Log("menus of player %d: %p %p %p, tables %lx %lx %lx, entries %d %d %d", who, o[2], o[3], o[4], *(u32*)o[2], *(u32*)o[3], *(u32*)o[4], *(int*)(o[2] + 0x60), *(int*)(o[3] + 0x60), *(int*)(o[4] + 0x30));
    *(unsigned short*)(o[0] + 0x50) = 0; *(float*)(o[0] + 0x60) = *(float*)(o[0] + 0x78) = 0; o[0][0x64] = o[0][0x6C] = 0; o[1][0x17] = o[1][0x1D] = o[1][0x1E] = 0;
    for (int k = 2; k < 4; k++) { u8* m = o[k]; int n = *(int*)(m + 0x60) - 1; if (n > 0) { memcpy(m + 0x64, m + 0x64 + n * 40, 40); *(float*)(m + 0x6F4) = *(float*)(m + 0x6F4 + n * 4); } *(int*)(m + 0x60) = 1; m[0x49] = 0; *(float*)(m + 0x58) = 1; *(int*)(m + 0x7D4) = 0; memset(m + 0x7DC, 0, 40); } memset(o[3] + 0x808, 0, 8);
    { u8* m = o[4]; int n = *(int*)(m + 0x30) - 1; if (n > 0) { memcpy(m + 0x34, m + 0x34 + n * 32, 32); *(float*)(m + 0x574) = *(float*)(m + 0x574 + n * 4); } *(int*)(m + 0x30) = 1; m[0x620] = 0; } UiCopy(g_ui[who], true); UiCopy(g_ui[1], false); return g_uiMade[who] = true;
}
typedef void(__fastcall* Frame_t)(void*, void*); static Void1_t oGui; static int g_uiOn = 1;
static void* InHand(int i) { typedef void*(__fastcall* F)(void*, void*); return (*(F**)P[i].geom)[0x4C4 / 4](P[i].geom, 0); }      // GetRHandItem
// What a player can do now (guide: ZActionMenuBase::sActionEntry, 40 bytes: +0x18 action, +0x1C object, +0x20 kind; the last entry is "cancel")
static const char* DOES[] = { "none", "cancel", "open door", "close door", "lock door", "unlock door", "pick lock", "strangle", "hack", "push person", "reload", "combine", "drop", "throw", "holster", "look through keyhole", "pick up", "change clothes", "talk", "human shield", "release shield", "drag body", "put in suitcase",
    "conceal weapon", "hide weapon", "hide in closet", "drop body", "open lid", "close lid", "use key card", "grab", "release", "climb hatch", "strangle in lift", "put item in lift", "place item", "place bomb", "retrieve item", "jump balcony", "action kill", "lift button", "place", "retrieve", "use switch", "generic", "body on table",
    "place item there", "weapon storage", "break box", "light switch", "fire alarm", "leave keyhole", "leave closet", "surrender weapon", "steal tape", "body to dumpster", "body to crate", "body to truck", "over rail", "down chute" };
static struct Offer { int kind; u8* on; } g_offer[MAXP + 1]; static struct { int n, kind; u8* on; } g_pick[MAXP + 1];
static const char* Does(int k) { return k >= 0 && k < (int)(sizeof DOES / sizeof *DOES) ? DOES[k] : "?"; }
static void Lists(int i) {
    static int was[MAXP + 1]; u8* o[6]; if (!UiObjs(o)) return; int a = *(int*)(o[2] + 0x60) - 1, b = *(int*)(o[3] + 0x60) - 1; char t[300] = ""; int now = 1 + a * 100; g_offer[i] = { 0, 0 }; { u8* q = o[2] + 0x64; g_pick[i].n = a; g_pick[i].kind = a > 0 ? *(int*)(q + 0x20) : 0; g_pick[i].on = a > 0 ? *(u8**)(q + 0x1C) : 0; }
    for (int k = 0; k < b && k < 8; k++) { u8* q = o[3] + 0x64 + k * 40; int kind = *(int*)(q + 0x20); u8* on = *(u8**)(q + 0x1C); if (!k) g_offer[i] = { kind, on }; now = now * 61 + kind; sprintf_s(t + strlen(t), sizeof t - strlen(t), "%s%s", k ? ", " : ": ", Does(kind)); }
    if (now != was[i]) { was[i] = now; Log("player %d can pick up %d, do %d%s", i, a, b, t); }
}
static bool Offered(int i, char* what) { auto& f = g_offer[i]; if (f.kind < 2 || i > g_n) return false; sprintf_s(what, 120, "%s '%s'", Does(f.kind), f.on && Readable(f.on, 8) ? GeomName(f.on) : "-"); return true; }
static bool OffersHere(int i, char* w, bool& pick) { pick = false; if (Offered(i, w)) return true; auto& f = g_pick[i]; if (f.n < 1) return false; pick = true; sprintf_s(w, 120, "pick-up: %s '%s'", Does(f.kind), f.on && Readable(f.on, 8) ? GeomName(f.on) : "-"); return true; }
// bot=10 with by=kind: one player after the other is put beside the nearest thing of that kind (four sides, two distances), uses what the game offers him there, uses it once more if that is a way out, and goes back.
// finish=text (test): a few seconds after the start everybody whose group's name contains the text dies (guide: ZActor::DieByForce, slot 0x5F4); then by=kind takes the players to the way out. Mission 1: finish=DonChilean by=106.
static int g_finish; static void Finish() {
    static char who[40]; static bool read; static DWORD at; if (!read) { read = true; char f[MAX_PATH]; sprintf_s(f, "%s\\splitscreen.ini", g_dir); GetPrivateProfileStringA("test", "finish", "", who, sizeof who, f); } if (!who[0] || g_n < g_want || g_finish == 2) return; DWORD now = GetTickCount();
    if (!g_finish && now - g_botStart > 4000) { g_finish = 1; at = now; u8* mgr = *(u8**)0x8B90C0; u32 top = *(u32*)(*(u8**)(mgr + 0xC) + 8); static u8* o[20]; int n = 0; for (u32 k = 0; k < top && n < 20; k++) { u8* b = ((u8*(__fastcall*)(void*, void*, u32))0x462AD0)(mgr, 0, k + 1); if (!Readable(b, 0x64)) continue; u8* g = *(u8**)(b + 0x60); if (!g || ((u32)g & 3) || !Readable(g, 8) || *(u32*)g != 0x795334) continue; u8* up = *(u8**)(b + 0x50); u8* pg = up ? *(u8**)(up + 0x60) : 0; if (pg && strstr(GeomName(pg), who)) o[n++] = g; }
        for (int k = 0; k < n; k++) { float w[3], d[3] = { 0, 0, 1 }; WorldPos(o[k], w); Log("test: '%s' dies at %.0f %.0f %.0f", GeomName(*(u8**)(*(u8**)(*(u8**)(o[k] + 4) + 0x50) + 0x60)), w[0], w[1], w[2]); (*(void(__fastcall***)(void*, void*, float*, float*, float, u32))o[k])[0x5F4 / 4](o[k], 0, w, d, 0.1f, P[(k + 1) % g_n + 1].ref); CountFor((k + 1) % g_n + 1, 0); } if (!n) Log("test: nobody called '%s' here", who); }
    if (g_finish == 1 && now - at > 5000) g_finish = 2;
}
static struct { int who, step, side; DWORD at; float home[3]; u32 btn; int kind; bool pick; } g_errand; static const char* Suit(int i) { u8* s = *(u8**)(P[i].geom + 0xFD0); return s && Readable(s, 8) ? GeomName(s) : "-"; }
static void MovePlayer(int i, const float* to) { typedef void*(__fastcall* Up_t)(void*, void*); typedef void(__fastcall* SetXf_t)(void*, void*, float*, float*); u8* pg = (u8*)((Up_t)0x4326B0)(*(void**)(P[i].geom + 4), 0); float m[9], gp[3], w[3]; if (!pg) return; ((GetXf_t)0x4335B0)(*(void**)(pg + 4), 0, m, gp); WorldPos(P[i].geom, w); for (int k = 0; k < 3; k++) gp[k] += to[k] - w[k]; (*(SetXf_t**)pg)[37](pg, 0, m, gp); }
static void Everybody(const char* when) { char t[500] = ""; for (int i = 1; i <= g_n; i++) { char w[120]; bool pk; if (!OffersHere(i, w, pk)) strcpy_s(w, "nothing"); sprintf_s(t + strlen(t), sizeof t - strlen(t), " | p%d wears '%s', state %d, camera mode %d, offered %s", i, Suit(i), State(P[i].geom), i == g_camOf ? *(int*)(g_cam + 0xD0) : *(int*)(P[i].cam + 0xD0), w); } Log("errand %s%s", when, t); }
static void Errand() {      // once a frame
    static int by = Ini("by", 0), bot = Ini("bot", 0); auto& q = g_errand; static int first = Ini("first", 1); if ((bot != 10 && !(bot == 11 && g_finish == 2)) || !by || g_n < g_want || g_n < 1) return; if (!g_cam && g_want == 1) g_cam = *(u8**)(P[1].geom + 0xB50); if (!g_cam) return; DWORD now = GetTickCount(), t = now - q.at; q.btn = 0; if (!q.who) { if (now - g_botStart < 3000) return; q.who = first; q.step = 0; Everybody("start"); } if (q.who > g_n) { if (q.who < 99 && t > 4000) { q.who = 99; if (!g_finish) Log("DONE"); } return; } int i = q.who; static u8* o[4000]; static float goal[3]; static u8* thing;
    if (q.step == 0) { WorldPos(P[i].geom, q.home); float at[3], w[3], off = 1e12f; WorldPos(P[1].geom, at); int n = Things(by, o, 4000); thing = 0; for (int j = 0; j < n; j++) { WorldPos(o[j], w); if ((!w[0] && !w[1] && !w[2]) || (by == 104 && strstr(GeomName(o[j]), "HitmanCloth"))) continue; float x = w[0] - at[0], y = w[1] - at[1], z = w[2] - at[2], d = x * x + y * y * 4 + z * z; if (d < off) { off = d; thing = o[j]; memcpy(goal, w, 12); } } if (!thing) { Log("errand: nothing of kind %d", by); q.who = 99; return; } q.side = -1; q.step = by == 136 && !InHand(i) ? 5 : 1; q.at = q.step == 5 ? now : 0; t = q.step == 5 ? 0 : 99999; }
    if (q.step == 5) { if (t < 120) q.btn = XINPUT_GAMEPAD_X; if (t > 2500) { void* h = InHand(i); Log("errand p%d: in his hand before: '%s'", i, h ? GeomName((u8*)h) : "nothing"); q.step = 1; q.at = 0; } return; }      // the weapon crate takes what he holds
    if (q.step == 1 && t > 700) { char w[120]; bool pk; if (q.side >= 0 && OffersHere(i, w, pk)) { q.pick = pk; q.kind = pk ? 0 : g_offer[i].kind; Log("errand p%d: offered %s", i, w); q.step = 2; q.at = now; return; } if (++q.side >= 12) { Log("errand p%d: nothing offered beside '%s'", i, GeomName(thing)); q.step = 4; q.at = now; return; }
        static const int D[4][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } }; float r = 50.0f + q.side / 4 * 35, to[3] = { goal[0] + D[q.side & 3][0] * r, q.home[1], goal[2] + D[q.side & 3][1] * r }; if (fabsf(goal[1] - to[1]) > 120) to[1] = goal[1]; MovePlayer(i, to); q.at = now; return; }
    if (q.step == 2) { if (t < 120) q.btn = q.pick ? XINPUT_GAMEPAD_B : XINPUT_GAMEPAD_A; if (t > 4000) { Everybody("after use"); if (by == 136) { void* h = InHand(i); Log("errand p%d: in his hand after: '%s'", i, h ? GeomName((u8*)h) : "nothing"); } q.step = 3; q.at = now; } return; }
    if (q.step == 3) { char w[120]; bool out = q.kind == 25 || q.kind == 15; if (out && t < 120) q.btn = XINPUT_GAMEPAD_A; if (t > (out ? 3500u : 100u)) { if (out) Everybody("after leaving"); q.step = 4; q.at = now; } return; }
    if (q.step == 4) { MovePlayer(i, q.home); q.who++; q.step = 0; if (q.who > g_n) { Everybody("end"); q.at = now; } }
}
static u32 ErrandPad(int player) { return player == g_errand.who ? g_errand.btn : 0; }
static bool IsItem(void* g) { if (!Readable(g, 8)) return false; __try { return *(u8**)((u8*)g + 4) && **(u32**)g > 0x400000; } __except (1) { return false; } }
static void ItemPos(void* g, float* v) { typedef void(__fastcall* F)(void*, void*, float*); ((F)0x4E5340)(g, 0, v); ((F)0x4E5DC0)(g, 0, v); }
static void DropLine(void** last) {      // test: once a second, where the item somebody had in his hand last is lying
    static int give = Ini("give", 0); if (!give) return; static DWORD gone[MAXP + 1];
    for (int i = 1; i <= g_n; i++) if (InHand(i) || !last[i]) gone[i] = GetTickCount(); else if (gone[i] && GetTickCount() - gone[i] > 1200 && IsItem(last[i]) && !(*(u32*)(*(u8**)((u8*)last[i] + 4) + 0x3C) & 0x800)) {      // a dropped gun can bounce metres away, in a plain game too: put it back at his feet
        gone[i] = 0; float w[3], a[3], x[12]; ItemPos(last[i], w); WorldPos(P[i].geom, a); GetXf((u8*)last[i], x); for (int k = 0; k < 3; k++) x[9 + k] += a[k] - w[k]; x[10] += 8; SetXf((u8*)last[i], x); ItemPos(last[i], x); Log("test: gun of player %d was %.0f away, now %.0f", i, sqrtf((w[0]-a[0])*(w[0]-a[0]) + (w[2]-a[2])*(w[2]-a[2])), sqrtf((x[0]-a[0])*(x[0]-a[0]) + (x[2]-a[2])*(x[2]-a[2]))); }
    static DWORD at; if (GetTickCount() - at < 5000) return; at = GetTickCount(); for (int i = 1; i <= g_n; i++) if (last[i] && !InHand(i) && IsItem(last[i])) { float w[3], a[3]; ItemPos(last[i], w); char b[200] = ""; for (int k = 1; k <= g_n; k++) { ItemPos(P[k].geom, a); char c[60]; sprintf_s(c, "  p%d %.0f/%.0f/%.0f", k, w[0] - a[0], w[1] - a[1], w[2] - a[2]); strcat_s(b, c); }
        Log("  item of player %d (flags %lx) lies from%s", i, *(u32*)(*(u8**)((u8*)last[i] + 4) + 0x3C), b); }
}
// ---- the map ----
#include "extras.h"
#include "maps.h"
#include "livemap.h"
// The game does not open its menu while its 47 lies dead (guide: ZGui::ClassFrameUpdate asks IsDoingLinkActions 0x5ECB40 and IsPauseGameAllowed 0x670D10). With "If everyone dies" that was player 1, and nobody could pause any more.
static bool DeadOne() { int i = g_n > 1 ? IndexOf(Current().ptr) : 0; return i && Gone(i) && OthersLive(i); }
typedef bool(__fastcall* Ask_t)(void*, void*); static bool __fastcall hBusy47(void* t, void* e) { return !DeadOne() && ((Ask_t)0x5ECB40)(t, 0); } static bool __fastcall hMayPause(void* t, void* e) { return DeadOne() || ((Ask_t)0x670D10)(t, 0); }
static void DeadHook() { if (!PatchCall(0x6710D0, 0x5ECB40, (void*)hBusy47) || !PatchCall(0x671122, 0x670D10, (void*)hMayPause)) Log("pausing while player 1 is dead: the program looks different"); }
static void __fastcall hGui(u8* t, void* e) {
    { static u32 was; u32 now = *(unsigned short*)(t + 0x50) & 0x3F; if (now != was) { was = now; Log("menus open: %s%s%s%s%s", now & 1 ? "inventory " : "", now & 2 ? "pick-up " : "", now & 4 ? "pause " : "", now & 8 ? "map " : "", now & 0x20 ? "briefing" : now ? "" : "none"); } }
    u8* o[6]; bool busy = g_n < 2 || !g_uiOn || !UiObjs(o) || o[0] != t || (*(unsigned short*)(t + 0x50) & 0x135) || t[0x4C] || *(float*)(t + 0x48) != 0 || *(u8*)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0xBC);      // a big menu is open, being faded, or the game is paused
    if (g_base != 1) {      // he stays the current 47 until his inventory is closed and the game runs again
        static int idle; oGui(t, e); g_invOpen = *(unsigned short*)(t + 0x50) & 1; if (g_invOpen || *(u8*)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0xBC)) idle = 0; else if (++idle > 5) { idle = 0; Log("player %d closed the inventory", g_base); g_base = 1; UiSwap(1); SwitchTo(1); MarksFor(1); } return; }
    if (g_mapAway || (busy && g_mapOf > 1 && g_n > 1)) { g_mapAway = false; MapClose(); } Extra(X_LIVE, [](int b, int) { LiveTick(b != 0); }, busy);
    if (!busy) for (int i = 2; i <= g_n; i++) if (UiMake(i)) {
        int was = SwitchTo(i); UiSwap(i); MarksFor(i); g_inTurn = true; for (int k = 2; k < 5; k++) (*(Frame_t**)o[k])[0x6C / 4](o[k], 0); oGui(t, e); Lists(i); g_inTurn = false; if (*(unsigned short*)(t + 0x50) & 1) { g_base = i; g_invOpen = true; Log("player %d opens the inventory", i); return; } UiSwap(1); SwitchTo(was); MarksFor(was); }
    if (!busy) MarksFor(1); oGui(t, e); g_invOpen = *(unsigned short*)(t + 0x50) & 1; Lists(1); for (int i = 1; i <= g_n; i++) { void* h = InHand(i); if (h) g_hadLast[i] = h; if (h == g_inHand[i]) continue; g_inHand[i] = h; Log("player %d has in his hand: %s", i, h ? GeomName((u8*)h) : "nothing"); } DropLine(g_hadLast);
}
static void UiDraw(u8* o) {      // before a view is drawn: the symbols and the drop hint are shared, so set them for this player
    static u32 frame; static int pass; if (frame == g_frame && pass == g_pass) return; frame = g_frame; pass = g_pass; typedef void(__fastcall* Alpha_t)(void*, void*, int);
    for (int k : { 0x1C0, 0x1E8 }) { u8* m = *(u8**)(o + k); int a = *(int*)(m + 0x60) > 1 ? 254 : 140; for (int q : { 0x38, 0x3C, 0x40, 0x44 }) if (u8* x = *(u8**)(m + q)) if (q > 0x3C || !m[0x48]) (*(Alpha_t**)x)[0x214 / 4](x, 0, a); }
    if (u8* d = *(u8**)(o + 0x1D4)) if (!d[0x4B]) { int& fade = *(int*)0x9B1AE4; int keep = fade; fade = 0; *(u32*)(d + 0xC4) = *(u32*)(d + 0xC8) = 0; (*(Frame_t**)d)[0x6C / 4](d, 0); fade = keep; }
}
// ---- on-screen display ----
// Menus of the display (guide: ZOSD::DrawBufferViewUpdate draws pick-up, action, drop, container). Everybody sees his own (UiSwap); without that they are player 1's.
typedef void(__fastcall* Menu_t)(void*, void*, void*, void*, void*, void*);
template<u32 F> static void __fastcall hMenu(void* t, void* e, void* a, void* b, void* c, void* d) { if (g_side < 2 || g_uiOf == g_side) ((Menu_t)F)(t, e, a, b, c, d); }
// Everything on the display ends in this one Draw(buffer, camera, matrix, position). Side by side only the middle half of the picture is kept, so what lies outside is moved in.
static Menu_t oDraw; static bool g_inHud, g_inHudY; static int g_drawDepth;
typedef void*(__fastcall* Sprites_t)(void*, void*, u32, void*, const float*, const float*, u32, u32, u32); static Sprites_t oSprites; static void* __fastcall hSprites(void*, void*, u32, void*, const float*, const float*, u32, u32, u32);
static void __fastcall hDraw(void* t, void* e, void* a, void* b, void* c, float* pos) {
    float q[3], w = 0; if (g_inHud && !g_drawDepth && pos) { w = (float)*(int*)(*(u8**)0x81F820 + 0x84); memcpy(q, pos, 12); if (q[0] < w / 4) q[0] += w / 4; else if (q[0] > w * 3 / 4) q[0] -= w / 4; pos = q; } if (g_inHudY && !g_drawDepth && pos) { w = (float)*(int*)(*(u8**)0x81F820 + 0x88); memcpy(q, pos, 12); if (q[1] < w / 4) q[1] += w / 4; else if (q[1] > w * 3 / 4) q[1] -= w / 4; pos = q; }
    g_drawDepth++; oDraw(t, e, a, b, c, pos); g_drawDepth--;
}
// It is laid out for the whole screen. Side by side each player sees only the middle half of his picture, so it is moved inwards while it is drawn; in the 2x2 grid nothing
// is cut off. Each player gets his own health and compass.
typedef void(__fastcall* SetItem_t)(void*, void*, int, int); static SetItem_t oSetItem; static void __fastcall hSetItem(void* t, void* e, int type, int large) { g_boxType[g_player] = type; oSetItem(t, e, type, large); }      // ZWeaponDisplay::SetCurrentItem
static void BoxTexts(u8* o, int i) {      // name and bullets of the current player's weapon, written into the shared text objects just before his box is drawn
    // Setting a text frees its letters, and the draw buffer still points at them until the view is finished: so only at the first call of a view.
    static u32 frame; static int pass; if (frame == g_frame && pass == g_pass) return; frame = g_frame; pass = g_pass;
    u8* wd = *(u8**)(o + 0x9C); static int told; if (told < 8) { told++; Log("weapon box of player %d in view %d: shown %d, bullets shown %d (%d/%d), kind %d", i, g_pass, wd ? wd[0xA0] : -1, wd ? wd[0xA1] : -1, wd ? *(int*)(wd + 0x98) : -1, wd ? *(int*)(wd + 0x9C) : -1, g_boxType[i]); }
    if (!wd || !wd[0xA0]) return; typedef void(__fastcall* Text_t)(void*, void*, const char*); typedef void(__fastcall* Alpha_t)(void*, void*, int); int a = i == 1 ? (int)(*(float*)(wd + 0x70) * 254) : 254;
    auto put = [&](int at, const char* s) { for (int k = 0; k < 2; k++) if (u8* x = *(u8**)(wd + at + k * 4)) { (*(Text_t**)x)[0x240 / 4](x, 0, s); (*(Alpha_t**)x)[0x214 / 4](x, 0, a); } };
    char path[256], n[32]; sprintf_s(path, "AllLevels/Items/%s/Shortname", ((const char*(__cdecl*)(int))0x648CA0)(g_boxType[i])); void* res = *(void**)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0x98); typedef const char*(__fastcall* Res_t)(void*, void*, const char*, const char*);
    if (const char* name = (**(Res_t**)res)(res, 0, "", path)) put(0x30, name); if (wd[0xA1]) { sprintf_s(n, "%d/%d", *(int*)(wd + 0x98), *(int*)(wd + 0x9C)); put(0x8C, n); }
}
// The keys beside "pick up", "do" and "drop" (OSD +0x1C0, +0x1E8, +0x1D4; guide: m_rButtonSymbolChar_PcOnly) are plain texts: +0x40, outline +0x44, +0x48 = needs the wide frame. The game writes the keyboard's names (0x66D9E0). Who plays with a controller
// sees the button of his own make there. Written at the start of a view, like the weapon's name, and only if the last view had other ones.
static void KeyLabels(u8* o, int i) {
    static u32 frame, at; static int pass, shown; static u8* last; if (frame == g_frame && pass == g_pass) return; frame = g_frame; pass = g_pass; static int pretend = Ini("make", -1); int dev = g_dev[i], make = pretend >= 0 ? (i + pretend) % 4 : dev >= 0 ? 1 + g_make[dev] : i > 1 || g_bot ? 1 : 0;
    if (last != o) { last = o; shown = 0; at = 0; } if (make == shown && (!make || g_frame - at < 30)) return; at = g_frame; static const char* N[4][3] = { {}, { "B", "A", "Y" }, { "O", "X", "TRI" }, { "A", "B", "X" } };      // keyboard, Xbox, PlayStation, Nintendo
    static const int AT[3] = { 0x1C0, 0x1E8, 0x1D4 }; if (make != shown) { static int said; if (said++ < 12) Log("prompts of player %d: %s", i, !make ? "keyboard" : make == 1 ? "Xbox" : make == 2 ? "PlayStation" : "Nintendo"); }
    for (int k = 0; k < 3; k++) { u8* m = *(u8**)(o + AT[k]); if (!m || !*(u8**)(m + 0x40) || !*(u8**)(m + 0x44)) continue; if (!make) { ((Void1_t)0x66D9E0)(m, 0); continue; } typedef void(__fastcall* Text_t)(void*, void*, const char*); m[0x48] = N[make][k][1] != 0; for (int q : { 0x40, 0x44 }) { u8* x = *(u8**)(m + q); (*(Text_t**)x)[0x240 / 4](x, 0, N[make][k]); } } shown = make;
}
// In the 2x2 grid every picture is halved, letters are then 7 dots high at 1920x1080. Everything on the display goes through one function of the draw buffer (slot 4, guide: ZDrawBuffer::DrawSpriteArray) with a size matrix and a place in front of the camera;
// there it is made bigger (hud= in the ini, percent), each thing towards the edge or corner it belongs to. The picture's edges at depth +0x8C4: +0x8BC, +0x8C0 of the display.
 static float g_zoom, g_edgeX = 1, g_edgeY = 1; static float* g_edge;
static void* __fastcall hSprites(void* t, void* e, u32 prim, void* arr, const float* m, const float* p, u32 prio, u32 local, u32 mask) {
    if (!g_zoom && (local & 0xFF) && m && p && MenuUp()) {      // a piece of a menu's window (guide: ZWINOBJ::Draw): around the middle of the screen, the mouse pointer too, so it still points at what it stands on
        float k = UiScale(); if (k > 1) { float q[3] = { p[0] * k, p[1] * k, p[2] }, b[9]; for (int j = 0; j < 9; j++) b[j] = m[j] * k; return oSprites(t, e, prim, arr, b, q, prio, local, mask); } }
    if (!g_zoom || (g_zoom <= 1 && g_edgeY == 1) || !(local & 0xFF) || !m || !p || !g_edge || !g_edge[2]) return oSprites(t, e, prim, arr, m, p, prio, local, mask);
    // Health and alarm bar, compass line and crosshair have a size of their own (guide: SSpriteArrayElementRaw::fScale, +0x5C behind the 12 bytes of the list) that the matrix does not change: so a bigger copy, one per view, because the picture is only drawn later.
    static const int OWN[] = { 0x314, 0x3AC, 0x43C, 0x63C }; static u8 copy[MAXP + 1][4][0x80]; u8* osd = (u8*)g_edge - 0x8BC; u32 at = (u32)((u8*)arr - osd); if (at >= 0x4BC && at < 0x63C) return oSprites(t, e, prim, arr, m, p, prio, local, mask);      // these three fill the picture of a security camera
    for (int k = 0; k < 4; k++) if (at == (u32)OWN[k] && g_pass >= 0 && g_pass <= MAXP) { u8* c = copy[g_pass][k]; memcpy(c, arr, 0x80); for (int j = 0; j < 3; j++) if (*(u8**)(c + j * 4) == (u8*)arr + 12) *(u8**)(c + j * 4) = c + 12; *(float*)(c + 0x68) *= g_zoom; *(float*)(c + 0x6C) *= g_zoom; arr = c; break; }
    float q[3] = { p[0], p[1], p[2] }, b[9]; for (int k = 0; k < 9; k++) b[k] = m[k] * g_zoom;
    for (int k = 0; k < 2; k++) { float edge = fabsf(g_edge[k] * p[2] / g_edge[2]) * (k ? 1 : g_edgeX), a = fabsf(p[k]) < .15f * edge ? 0 : p[k] < 0 ? -edge : edge; q[k] = a * (k ? g_edgeY : 1) + (p[k] - a) * g_zoom; } return oSprites(t, e, prim, arr, b, q, prio, local, mask);
}
// What the mod itself writes on the picture goes away with the game's own display (wish of the players). Guide: ZOSD::DrawBufferViewUpdate leaves out everything when the display is off (PC +0x12; death, briefing, fades) or a scene runs, and the bottom part (health, weapon) also while there are subtitles (+0x19).
static LONG g_hudLow[MAXP + 1], g_hudTop[MAXP + 1]; static bool HudLow(int v) { return g_frame - g_hudLow[v] <= 1; } static bool HudTop(int v) { return g_frame - g_hudTop[v] <= 1; }
static void HudSeen(u8* o, int v) { if (!*(int*)0x8031D0 || !o[0x12] || FilmCount()) return; g_hudTop[v] = g_frame; if (o[0x19]) g_hudLow[v] = g_frame; }
typedef bool(__fastcall* Hud_t)(void*, void*, void*, void*); static Hud_t oHud;      // ZOSD slot 0xE0 (DrawBufferViewUpdate)
static bool __fastcall hHud(void* t, void* e, void* buf, void* cam) {
    // It switches itself off for good when the 47 whose view it is has died (+0x12); it is one for all, so with "If everyone dies" the living would lose theirs
    struct Stay { u8* o; u8 was; bool on; ~Stay() { if (on) o[0x12] = was; } } stay = { (u8*)t, ((u8*)t)[0x12], false }; { int i = g_n > 1 ? IndexOf(Current().ptr) : 0; stay.on = i && Gone(i) && OthersLive(i); }
    u8* o = (u8*)t; P[g_side].huds++; int W = *(int*)(*(u8**)0x81F820 + 0x84); bool two = g_two && g_side, stack = two && Stacked(), crop = two && g_views == 2 && !stack;
    static float hud = Ini("hud", 160) / 100.0f; float big = HudScale() * (two && !crop && !stack ? hud : 1); bool grid = big > 1; static int lines; static u8* linesOf; int want = crop ? (int)((W / 2 - 96) / big) : grid ? (int)((W - 48) / big) - 8 : W - 48; static LONG linesAt; if (linesOf != o || linesAt != g_changes) { linesOf = o; linesAt = g_changes; lines = W - 48; }
    if (lines != want) { lines = want; for (int k : { 0x54, 0x58 }) if (u8* text = *(u8**)(o + k)) { typedef void(__fastcall* Width_t)(void*, void*, int); (*(Width_t**)text)[0x25C / 4](text, 0, want); } }      // subtitles
    static int texts = Ini("boxtext", 1); if (g_n > 1 && texts) BoxTexts(o, g_player); if (g_n >= 1 && texts) KeyLabels(o, g_player >= 1 ? g_player : 1); auto zoom = [&] { g_edgeY = stack ? 0.5f : 1; if (!grid && !stack) return; void** v = *(void***)buf; if (!oSprites) oSprites = (Sprites_t)PatchSlot(v + 4, hSprites); if (v[4] == hSprites) { g_edge = (float*)(o + 0x8BC); g_edgeX = crop ? 0.5f : 1; g_zoom = max(big, 1.0f); } else { static bool said; if (!said) { said = true; Log("display: another draw buffer, not enlarged"); } } };
    SubsKeep subs(o, two ? g_side : 0);
    if (!two) { zoom(); bool r = oHud(t, e, buf, cam); g_zoom = 0; HudSeen(o, 0); return r; }
    if (g_side > 1) ((Void1_t)0x661140)(o, 0);      // compass: reads the camera, which is this player's during his view
    ((void(__fastcall*)(void*, void*, int))0x661860)(o, 0, (int)max(0.0f, Health(P[g_side].geom))); if (g_guardFix) ShowBar(o, g_side);
    static const int LEFT[] = { 0x40, 0x394, 0x3A0, 0x42C, 0x1B0, 0x1C4, 0x1D8, 0x1EC }, RIGHT[] = { 0x80, 0x8C, 0x10C, 0x118, 0x124, 0x130, 0x144, 0x150 }; float keep[16]; int n = 0, by = crop ? W / 4 : 0;
    for (int k : LEFT) { keep[n++] = *(float*)(o + k); *(float*)(o + k) += by; } for (int k : RIGHT) { keep[n++] = *(float*)(o + k); *(float*)(o + k) -= by; }
    if (g_uiMade[2]) { UiSwap(g_side); UiDraw(o); } zoom(); g_inHud = crop; g_inHudY = stack && !g_zoom; bool r = oHud(t, e, buf, cam); g_inHud = g_inHudY = false; g_zoom = 0; HudSeen(o, g_side); UiSwap(g_base); n = 0; for (int k : LEFT) *(float*)(o + k) = keep[n++]; for (int k : RIGHT) *(float*)(o + k) = keep[n++]; return r;
}
// The mouse pointer (guide: ZWINDOWS::SetMousePos, PC slot 0x298): the game keeps it on the screen; with bigger menus only the middle of its plane is seen, so it is kept there.
typedef u32(__fastcall* Mouse_t)(void*, void*, float*); static Mouse_t oMouse;
static u32 __fastcall hMouse(void* t, void* e, float* v) { float k = v && MenuUp() ? UiScale() : 1; if (k <= 1) return oMouse(t, e, v); int* s = (int*)(*(u8**)0x81F820 + 0x84); float q[2]; for (int i = 0; i < 2; i++) { float m = s[i] / 2.0f, r = m / k; q[i] = max(m - r, min(m + r - 2, v[i])); } return oMouse(t, e, q); }
// ---- test orders (ini: kill=seconds after the others appear, victim=player, restart=seconds) ----
static void TestArm() { static bool done; if (done || !Ini("arm", 0) || g_n < 2 || GetTickCount() - g_botStart < 2000) return; done = true; static const int T[] = { 0, 2, 5, 0, 7 };      // every player but the third gets something else in his box (display only)
    for (int i = 1; i <= g_n; i++) if (T[i]) { int was = SwitchTo(i); u8* o = Osd(); ((void(__fastcall*)(void*, void*, int))0x660470)(o, 0, T[i]); ((void(__fastcall*)(void*, void*, int, int))0x6605A0)(o, 0, i * 3, i * 11); SwitchTo(was); } Log("test: weapon boxes filled"); }
// give=1 (2: sniper rifles, 3: things to throw): say what every player carries, then give each a different gun that this level has, as the item his holster button takes out (guide: CInventory::GiveItem)
static void* Carried(int i, int type) { return ((void*(__fastcall*)(void*, void*, int))0x6177A0)(P[i].geom + 0xB40, 0, type); }
static void TestGive() {
    static LONG level = -1; static DWORD here; if (level == g_changes || !Ini("give", 0)) return; if (g_n < 1 || g_n < g_want) { here = 0; return; } if (!here) here = GetTickCount(); if (GetTickCount() - here < 2000) return; level = g_changes;      // again after every start of the map
    static const int GUNS[] = { 29, 30, 31, 4, 12, 33, 27, 11, 10, 24, 25, 26, 34, 35, 36, 19, 13, 2 }, BLADES[] = { 43, 42, 41, 40, 188, 200, 201 }; const bool blades = Ini("give", 0) == 3; const int* list = blades ? BLADES : GUNS; const int many = blades ? 7 : 18; bool used[400] = {}; typedef const char*(__cdecl* Name_t)(int); Name_t Name = (Name_t)0x648CA0;
    for (int i = 1; i <= g_n; i++) { int was = SwitchTo(i); char b[400] = ""; for (int t = 1; t < 100; t++) if (Carried(i, t)) { strcat_s(b, " "); strcat_s(b, Name(t)); } Log("player %d carries:%s", i, b);
        void* inv = ((void*(__fastcall*)(void*, void*, void*))(*(u32**)P[i].geom)[0x100 / 4])(P[i].geom, 0, (void*)0x78945C); int got = 0; if (int t = Ini(i == 1 ? "gun" : i == 2 ? "gun2" : i == 3 ? "gun3" : "gun4", 0)) if (inv) { used[t] = true; ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, Name(t)); if (Carried(i, t)) got = t; } if (inv && !got) for (int k = 0, t; k < many; k++) if (t = list[k], !used[t] && (Ini("give", 0) >= 2 || (t != 4 && (t < 29 || t > 31)))) { used[t] = true; ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, Name(t)); if (Carried(i, t)) { got = t; break; } }
        u8* menu = *(u8**)(Gui() + 0x5C); if (got && menu) *(int*)(menu + 0x194) = got; Log("test: player %d gets %s", i, got ? Name(got) : "nothing"); SwitchTo(was); }
}
static void TestOrders() {
    static int diff = Ini("diff", -1); if (diff >= 0 && GameData()) { int& d = *(int*)(GameData() + 0x6664); if (d != diff) { Log("test: difficulty %d instead of %d", diff, d); d = diff; } }      // 0 Rookie to 3 Professional
    static int kill = Ini("kill", 0), victim = Ini("victim", 2), restart = Ini("restart", 0), times = Ini("restarts", 1); if (g_n < 2 || (!kill && !restart)) return; int s = (int)(GetTickCount() - g_botStart) / 1000;
    if (kill && s >= kill && victim <= g_n) { kill = 0; u8* v = P[victim].geom; Log("test: player %d is told to die", victim); (*(Command_t**)v)[0x164 / 4](v, 0, *(unsigned short*)(v + 0xF80), 0); }
    if (restart && times && s >= restart) { times--; u8* en = *(u8**)(*(u8**)0x81F820 + 0xB8); u8* sc = *(u8**)(en + 0x24); Log("test: level restarts ('%.60s')", (char*)sc + 2); *(int*)(en + 0xB8) = 2; sc[0] = 1; }
}
static bool Detour(u32 at, const u8* want, int n, void* to, void** old) {      // whole instructions without relative jumps only
    u8* f = (u8*)at; if (memcmp(f, want, n)) return false; u8* tr = (u8*)VirtualAlloc(0, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); memcpy(tr, f, n); tr[n] = 0xE9; *(u32*)(tr + n + 1) = (u32)f + n - (u32)(tr + n + 5); *old = tr;
    DWORD o; VirtualProtect(f, n, PAGE_EXECUTE_READWRITE, &o); f[0] = 0xE9; *(u32*)(f + 1) = (u32)to - at - 5; memset(f + 5, 0x90, n - 5); VirtualProtect(f, n, o, &o); FlushInstructionCache(GetCurrentProcess(), f, n); return true;
}
static bool PatchCall(u32 at, u32 want, void* to) { u8* c = (u8*)at; if (c[0] != 0xE8 || *(int*)(c + 1) + at + 5 != want) return false; DWORD o; VirtualProtect(c, 5, PAGE_EXECUTE_READWRITE, &o); *(int*)(c + 1) = (int)to - (int)(at + 5); VirtualProtect(c, 5, o, &o); FlushInstructionCache(GetCurrentProcess(), c, 5); return true; }
#include "saves.h"
#include "bundles.h"
#include "ears.h"
#include "slowed.h"
#include "zones.h"
#include "talk.h"
#include "lights.h"
#include "suits.h"
#include "colour.h"
#include "hunt.h"
#include "mob.h"
#include "overlay.h"
#include "names.h"
#include "buttons.h"
#include "swap.h"
#include "suitpick.h"
#include "records.h"
#include "dying.h"
#include "film.h"
#include "cut.h"
#include "level.h"
#include "cards.h"
#include "audit26.h"
#include "climb.h"
#include "asleep.h"
#include "contracts.h"
#include "fell.h"
#include "left.h"
#include "near.h"
#include "dance.h"
#include "backup.h"
#include "blood.h"
#include "bombs.h"
#include "exits.h"
#include "inv.h"
#include "felt.h"
#include "point.h"
#include "onmap.h"
#include "menu.h"
#include "prof.h"
#include "turns.h"
#include "res.h"
#include "upgrades.h"
#include "music.h"
#include "ambient.h"
#include "vbuf.h"
#include "mesh.h"
#include "heap.h"
#include "crash.h"
#include "leftover.h"
#include "pools.h"
#include "play.h"
static void GuardHooks() { { static const u8 out[] = { 0x8B, 0x91, 0xE8, 0x04, 0x00, 0x00 }; if (!Detour(0x654EF0, out, 6, (void*)hFightOut, (void**)&oFightOut)) Log("fight list: the program looks different"); }
    static const u8 vis[] = { 0x8B, 0x44, 0x24, 0x04, 0x83, 0xEC, 0x0C }; void **send = (void**)(0x795334 + 0x120), **upd = (void**)(0x795334 + 0x15C), **sch = (void**)0x77B2B0; g_memory = Ini("memory", 1) != 0; g_guardFix = Ini("guards", 1);
    if ((u32)*send != 0x4E6C50 || (u32)*upd != 0x63DA70 || (u32)*sch != 0x549A30 || !Detour(0x52DA30, vis, 7, hVisible, (void**)&oVisible)) { g_guardFix = 0; Log("guard code differs, guards left alone"); return; }
    static const u8 rd[] = { 0x56, 0x8B, 0xF1, 0x8B, 0x46, 0x04 }, ht[] = { 0x83, 0xEC, 0x5C, 0x53, 0x56 }; if (!Detour(0x62DDE0, rd, 6, hRound, (void**)&oRound) || !Detour(0x63CE60, ht, 5, hHit, (void**)&oHit)) Log("shot or hit function differs"); oBlast = (Round_t)0x63E630; if (!PatchCall(0x63EA35, 0x63E630, hBlast)) Log("explosion code differs, their kills are nobody's");
    oSend = (Send_t)PatchSlot(send, hSend); oGuardUpdate = (Update_t)PatchSlot(upd, hGuardUpdate); oSched = (Sched_t)PatchSlot(sch, hSched); void** sm = (void**)(0x77B22C + 0x70); if ((u32)*sm == 0x549E50) oScriptMsg = (Command_t)PatchSlot(sm, hScriptMsg); else Log("script messages differ, left alone");
    static const u8 ins[] = { 0x8B, 0x0D, 0x3C, 0xF8, 0x81, 0x00 }; void **cl = (void**)(0x7887CC + 0x6C), **gt = (void**)(0x78A074 + 0x15C), **gm = (void**)(0x78A074 + 0x164);
    if ((u32)*cl != 0x5BD0B0 || !Detour(0x5EBC00, ins, 6, hInspect<0>, (void**)&oInspect[0]) || !Detour(0x5EBC50, ins, 6, hInspect<1>, (void**)&oInspect[1]) || !Detour(0x5EBCA0, ins, 6, hInspect<2>, (void**)&oInspect[2])) Log("clothes code differs"); else oCloth = (Void1_t)PatchSlot(cl, hCloth);
    if ((u32)*gt != 0x5CFD70 || (u32)*gm != 0x5CF8B0) Log("gate code differs"); else { oGate = (Void1_t)PatchSlot(gt, hGate); oGateMsg = (Command_t)PatchSlot(gm, hGateMsg); }
    static const u8 p6[] = { 0x53, 0x56, 0x8B, 0x74, 0x24, 0x0C }, p5[] = { 0x53, 0x56, 0x57, 0x8B, 0xD9 };
    if (memcmp((void*)0x5CE1D0, p6, 6) || memcmp((void*)0x5CE310, p6, 6) || memcmp((void*)0x5CE390, p6, 6) || memcmp((void*)0x5CE250, p5, 5)) Log("gate notes differ, left alone");
    else { Detour(0x5CE1D0, p6, 6, hMay, (void**)&oMay); Detour(0x5CE310, p6, 6, hUnpass, (void**)&oUnpass); Detour(0x5CE390, p6, 6, hPass, (void**)&oPass); Detour(0x5CE250, p5, 5, hDeny, (void**)&oDeny); }
}
static void PartHook(); static void KeepHook();
static bool HookInput() {
    static const u8 ax[] = { 0x51, 0x56, 0x57, 0x8B, 0xF9 }, bt[] = { 0x56, 0x57, 0x8B, 0xF9, 0x8B, 0x0D, 0xC4, 0xBA, 0x8A, 0x00 }; void **slot = (void**)(VT_HITMAN + 0x15C), **cam = (void**)(0x78C99C + 0x6C);
    if ((u32)*slot != 0x6044B0 || (u32)*cam != 0x5DE990) return false; PadsInit();
    if (!Detour(0x44B0D0, ax, 5, hAxis, (void**)&oAxis) || !Detour(0x44B020, bt, 10, hButton, (void**)&oButton)) return false;
    void **sc = (void**)(0x75FD34 + 0x98), **cmd = (void**)(VT_HITMAN + 0x164), **hud = (void**)(0x79EFE4 + 0xE0);
    if ((u32)*sc == 0x45E320 && (u32)*cmd == 0x600760 && (u32)*hud == 0x661BB0) { oSceneChange = (Void1_t)PatchSlot(sc, hSceneChange); GuardHooks(); ShakeHooks(); PoolHook(); EventRamHook(); MapMarkHook(); KeepHook(); DeadHook(); FilmHook(); CutHook(); LevelHook(); CardHook(); Audit26Hook(); SuitsHook(); BundleHook(); ClimbHook(); SleepHook(); ColourHook(); FlowHook(); LaserHook(); MapHook(); SaveHooks(); StatsHooks(); ResHook(); EarsHook(); SlowedHook(); ZonesHook(); TalkHook(); LightsHook(); PartHook(); VbHook(); ExitHook(); BombHook(); ContractHooks(); LeftHook(); FellHook(); EverybodyHook(); DanceHook(); BackupHook(); BloodHook(); oCommand = (Command_t)PatchSlot(cmd, hCommand); oHud = (Hud_t)PatchSlot(hud, hHud); } else Log("level change, message or display function differs");
    { void** v = (void**)0x7619AC; if ((u32)v[4] == 0x4751D0) oSprites = (Sprites_t)PatchSlot(v + 4, hSprites); else Log("draw buffer differs: interface not scaled"); }      // ZDrawBufferSimple
    { static const u8 mo[] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8, 0x83, 0xEC, 0x7C }; if (!Detour(0x551C80, mo, sizeof mo, hMouse, (void**)&oMouse)) Log("mouse pointer differs"); }
    static const u8 dr[] = { 0x8B, 0x01, 0x33, 0xD2, 0x8A, 0x91, 0x83, 0, 0, 0 }; if (!Detour(0x54E6B0, dr, 10, hDraw, (void**)&oDraw)) Log("shared draw function differs");
    static const u8 si[] = { 0x64, 0xA1, 0, 0, 0, 0 }; if (!Detour(0x66FB80, si, 6, hSetItem, (void**)&oSetItem)) Log("weapon box function differs");
    { u8* c = (u8*)0x604A4D; static const u8 was[] = { 0x75, 0x01, 0xCC, 0x8B, 0xCE, 0xE8 }; if (memcmp(c - 2, was, 6)) Log("breath check differs"); else { DWORD o; VirtualProtect(c, 1, PAGE_EXECUTE_READWRITE, &o); *c = 0x90; VirtualProtect(c, 1, o, &o); FlushInstructionCache(GetCurrentProcess(), c, 1); } }      // cold missions: a supply of breath clouds that is too small for four stops the game's own check; one of them goes without (guide: AllocBreathEmitter)
    static const u8 rng[] = { 0x83, 0xEC, 0x08, 0x8B, 0x44, 0x24, 0x0C }; if (Ini("near", 1) && !Detour(0x52BDA0, rng, 7, hRange, (void**)&oRange)) Log("range check differs");
    void** mask = (void**)0x78D610; if ((u32)*mask == 0x5E2F20) oMaskUpdate = (MaskUpdate_t)PatchSlot(mask, hMaskUpdate); else Log("mask camera differs");
    { u8* c = (u8*)0x5E28BC; static const u8 was[] = { 0xFF, 0x92, 0x9C, 0, 0, 0 }; if (memcmp(c, was, 6)) Log("mask camera removal differs"); else { DWORD o; VirtualProtect(c, 6, PAGE_EXECUTE_READWRITE, &o); c[0] = 0xE8; *(u32*)(c + 1) = (u32)hMaskOut - (u32)(c + 5); c[5] = 0x90; VirtualProtect(c, 6, o, &o); FlushInstructionCache(GetCurrentProcess(), c, 6); } }
    { void** m = (void**)0x79F8E4; if ((u32)m[0xB8 / 4] == 0x667C60 && (u32)m[0xBC / 4] == 0x6647E0 && (u32)m[0x6C / 4] == 0x6677A0) { oMapOpen = (Win_t)PatchSlot(m + 0xB8 / 4, hMapOpen); oMapDone = (Win_t)PatchSlot(m + 0xBC / 4, hMapDone); oMapFrame = (Void1_t)PatchSlot(m + 0x6C / 4, hMapFrame); } else Log("map differs"); }
    void** gui = (void**)0x7A0BB0; if ((u32)*gui == 0x670FC0) { g_uiMade[1] = true; g_uiOn = Ini("menus", 1); oGui = (Void1_t)PatchSlot(gui, hGui); } else Log("interface update differs");
    if (!PatchCall(0x661474, 0x65F8D0, hBar)) Log("suspicion bar call differs"); static const u8 fc[] = { 0x51, 0x56, 0x8B, 0xF1, 0x8B, 0x86, 0xE8, 0x04, 0x00, 0x00 }; if (!Detour(0x655D20, fc, 10, hFight, (void**)&oFight)) Log("fight code differs");
    if (!PatchCall(0x661ED7, 0x66A850, hMenu<0x66A850>) || !PatchCall(0x661EF0, 0x66A850, hMenu<0x66A850>) || !PatchCall(0x661F09, 0x668D30, hMenu<0x668D30>) || !PatchCall(0x662074, 0x66AF60, hMenu<0x66AF60>)) Log("menu draw calls not found: function differs");
    oUpdate = (Update_t)PatchSlot(slot, hUpdate); oCamUpdate = (Update_t)PatchSlot(cam, hCamUpdate); return true;
}
// Shadow passes (0x4B4110) draw a body's attached parts once per shadow on the body, trusting that the parts already hold the same shadow list.
// With a second 47 that list can be a frame behind, so refresh it here, with the game's own copy function (0x473A40).
typedef void(__stdcall* Passes_t)(void*, u32, int*, void*, void*, void*, int, void*); static int g_synced;
static void SyncShadows(int* list) {
    for (int i = 1; i <= list[0]; i++) { u8* e = (u8*)list[i]; if (!e || !*(int*)(e + 0x14)) continue;
        struct { u32 n; struct { u8* base; u32 x; } it[40]; } out; out.n = 0; typedef void(__fastcall* Enum_t)(void*, void*, void*); (*(Enum_t**)e)[0x40 / 4](e, 0, &out);
        for (u32 k = 0; k < out.n && k < 32; k++) { u32 id = *(unsigned short*)(out.it[k].base + 0x58); u8* part = id ? *(u8**)(g_draw + 0x7F70 + id * 4) : 0;
            if (part && *(int*)(part + 0x14) < *(int*)(e + 0x14)) { if (g_synced++ < 5) Log("shadow list refreshed on an attached part: %d -> %d", *(int*)(part + 0x14), *(int*)(e + 0x14)); ((void(__fastcall*)(void*, void*, void*))0x473A40)(part, 0, e); } } }
}
static void __stdcall hPasses(void* a, u32 n, int* list, void* d, void* e, void* f, int g, void* h) { if (n && g_draw) SyncShadows(list); ((Passes_t)0x4B4110)(a, n, list, d, e, f, g, h); }
static void MashPos(int player, float* pos) { WorldPos(P[player].geom, pos); } static bool MapMine(int player) { return HasMap(player); }
static int MashState(int player) { return State(P[player].geom); }
static void PlayerLines() {      // once a second: where everybody and his camera is, and whether they belong together
    char l[600]; int k = 0; float pos[MAXP + 1][3]; DWORD fp = 0; GetWindowThreadProcessId(GetForegroundWindow(), &fp); auto dist = [](float* p, float* q) { float x = p[0] - q[0], y = p[1] - q[1], z = p[2] - q[2]; return sqrtf(x * x + y * y + z * z); };
    static int odd[MAXP + 1]; for (int i = 1; i <= g_n; i++) WorldPos(P[i].geom, pos[i]);
    for (int i = 1; i <= g_n; i++) { float* x = CamXf(i); float d = dist(x + 9, pos[i]); if (!g_cam) d = 0; bool bad = P[i].own && d > 600; for (int j = 1; j < i; j++) bad |= P[i].own && dist(pos[i], pos[j]) > 100 && dist(x + 9, CamXf(j) + 9) < 20;
        k += sprintf_s(l + k, sizeof l - k, "%sp%d %.0f %.0f %.0f state %d cam %.0f away mode %d upd %d%s", i > 1 ? " | " : "", i, pos[i][0], pos[i][1], pos[i][2], State(P[i].geom), d, !g_cam ? -1 : i == g_camOf ? *(int*)(g_cam + 0xD0) : *(int*)(P[i].cam + 0xD0 - CAM_FROM), P[i].updates, (odd[i] = bad && P[i].updates ? odd[i] + 1 : 0) > 1 ? " WRONG TARGET" : ""); P[i].updates = 0; }      // twice in a row: two cameras can meet by chance (lv_M02b); in a cut scene (nobody is updated) there are no players' cameras (fin5)
    Log("%s%s", l, fp == GetCurrentProcessId() ? "" : " | NOT IN FOCUS"); if (Current().ptr != P[g_base].geom || Current().ref != P[g_base].ref) Log("WRONG TARGET: current 47 is %p with id %lx, player %d is %p %lx", Current().ptr, Current().ref, g_base, P[g_base].geom, P[g_base].ref);
}
// Bot steps, measured: how far he went to the right / forwards on his own screen, and how his camera turned (right, up). Camera matrix rows: forwards, up, right.
static void BotMeasure() {
    if (!g_cam) return;
    static int last[MAXP + 1] = { -1, -1, -1, -1, -1 }; static float at[MAXP + 1][3], cam[MAXP + 1][12];
    for (int p = 1; p <= g_n; p++) { int s = BotIndex(p); if (s == last[p]) continue; float now[3], c[12]; WorldPos(P[p].geom, now); memcpy(c, CamXf(p), 48);
        if (last[p] >= 0) { float* m = cam[p]; float d[3] = { now[0] - at[p][0], now[1] - at[p][1], now[2] - at[p][2] }; auto dot = [](float* a, float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
            Log("bot p%d %-12s went right %.0f forward %.0f, camera turned right %.0f up %.0f", p, BOT[last[p]].name, dot(d, m + 6), dot(d, m), 57.3f * asinf(max(-1.0f, min(1.0f, dot(c, m + 6)))), 57.3f * (asinf(c[1]) - asinf(m[1]))); }
        last[p] = s; memcpy(at[p], now, 12); memcpy(cam[p], c, 48); }
}
// ---- one frame, several views ----
// After drawing a view the game deletes every draw record (camera, body, light ...) that was not used "this frame" and wipes the used-marks of the others (0x475DA0; guide:
// ZOldDrawBase::EndFrame -> Cleanup, by frame number). With several views per frame each view would delete what only the others need, the shared camera included. So the marks of
// all views are collected and the clean-up runs once, after the last view. Record: flags +0x30 (1 = used), detail levels that exist / are used +0x28 / +0x29.
struct Used { u8* rec; u8 lod; }; static Used g_used[8192]; static int g_usedN;
static Used* FindUsed(u8* r, bool add) { u32 h = ((u32)r >> 3) * 2654435761u >> 19; for (int k = 0; k < 8192; k++, h = (h + 1) & 8191) { if (g_used[h].rec == r) return &g_used[h]; if (!g_used[h].rec) { if (!add || g_usedN > 7000) return 0; g_usedN++; g_used[h].rec = r; return &g_used[h]; } } return 0; }
static Void1_t oCleanup; static void Seen(); static bool g_cleaned;
static void __fastcall hCleanup(void* t, void* e) {
    if (g_pass && g_n > 1) Seen();
    if (!g_pass || g_views < 2) { oCleanup(t, e); return; }
    u8* draw = (u8*)t; u32 n = *(u32*)(draw + 0x27F84); bool last = g_pass == g_views; if (g_pass == 1) { memset(g_used, 0, sizeof g_used); g_usedN = 0; g_cleaned = false; }
    for (u32 i = 0; i < n; i++) { u8* r = *(u8**)(draw + 0x27F88 + i * 4); unsigned short& f = *(unsigned short*)(r + 0x30); Used* u = FindUsed(r, f & 1); if (!u) continue;
        if (last) { f |= 1; r[0x29] |= u->lod; continue; } if (!(f & 1)) continue; Void1_t reset = (*(Void1_t**)r)[0x1C / 4];
        static int people = Ini("keeppeople", 1); if ((u32)reset == 0x4783C0 && people && !(g_abOld & 2)) { *(u32*)(r + 0xA4) = 0x7E967699; ((Void1_t)0x477170)(r, 0); } else if ((u32)reset != 0x476AD0) { reset(r, 0); continue; }      // people have a cleaner of their own: these two things and then the usual one. Called in every view it threw away whoever was not in sight there, to be built again in the next view: 300 models a frame in a fight (keeppeople=0)
        u->lod |= r[0x29]; f &= 0xFE8E; *(u32*)(r + 0x78) = 0; r[0x28] |= r[0x29]; r[0x29] = 0; }      // what 0x476AD0 does, without deleting detail levels
    if (last) oCleanup(t, e), g_cleaned = true;
}
// The last view can fall away: its player is dead and watches somebody else, or the camera is not ready. Then nothing was ever thrown away, and the list of things to draw grew until the end of the level (report 23, audit of 24 December). So it is done after the views in that case. cleanlate=0: as before.
static void CleanLate(u8* draw) { static int on = Ini("cleanlate", 1); if (g_cleaned || !on || !g_usedN) return; u32 n = *(u32*)(draw + 0x27F84); for (u32 i = 0; i < n; i++) { u8* r = *(u8**)(draw + 0x27F88 + i * 4); if (Used* u = FindUsed(r, false)) { *(unsigned short*)(r + 0x30) |= 1; r[0x29] |= u->lod; } } oCleanup(draw, 0); static int said; if (said++ < 10) Log("cleaned up after the views, the last one was left out: %lu -> %lu things", n, *(u32*)(draw + 0x27F84)); }
// Check: at the end of every view, was the player's own 47 drawn (mark 1 in his record)? g_gone counts views in third person without him, per player.
int g_views2[MAXP + 1], g_gone[MAXP + 1];
static double Ms() { static LARGE_INTEGER f; LARGE_INTEGER n; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&n); return n.QuadPart * 1000.0 / f.QuadPart; }

// While a menu is open the game stops updating 47: show one full view then, so the menu appears once.
static bool Paused() { static bool was; bool p = g_n > 1 && g_frame - g_lastUpd > 3; if (p != was) { was = p; Log(p ? "paused: one view" : "running: all views"); } return p; }
// First person: 47 draws only legs and arms when his flag +0x104C is on (guide: m_bFirstPersonModeBones; +0x104B m_bVisibleToCameraUpdate). In somebody else's view he is a normal body.
// His draw record and those of what he carries keep the layer they are drawn in at +0x2D (0x10 = first person, 0 = as usual).
static struct { u8 vis, bones; } g_body[MAXP + 1];
// Every part of a record (list at +0x44, count +0x32) has a layer of its own as well (+0x0D, usually 0x89), and most of the drawing goes by that one. On entering first person the game makes a new record, and its parts are all given 0x10 (0x476B70: the record's layer wins over the usual one).
// The others then saw him without the light that casts shadows on himself, which is only added to parts of layer 1: much darker than before. So the parts change with the view too; the usual layer is noted when a part is made. partlayer=0: the old fault back.
static struct { u8 *part, usual; } g_usual[256]; static int g_usualN;
static void NoteUsual(u8* part, u8 l) { for (int k = 0; k < min(g_usualN, 256); k++) if (g_usual[k].part == part) { g_usual[k].usual = l; return; } g_usual[g_usualN++ & 255] = { part, l }; }
static void PartLayers(u8* rec, u8 v) {
    static int on = Ini("partlayer", 1); u8** l = *(u8***)(rec + 0x44); int n = *(unsigned short*)(rec + 0x32); if (!on || !l || n > 200) return;
    for (int j = 0; j < n; j++) if (u8* q = l[j]) { if (v && q[0xD] != v) { NoteUsual(q, q[0xD]); q[0xD] = v; } else if (!v && q[0xD] == 0x10) { u8 was = 0x89; for (auto& u : g_usual) if (u.part == q && u.usual != 0x10) was = u.usual; q[0xD] = was; } }
}
typedef void(__fastcall* MakePart_t)(u8*, void*, u8*, u32, u32, u32, u32); static void __fastcall hMakePart(u8* rec, void* e, u8* part, u32 lod, u32 layer, u32 a, u32 b) { ((MakePart_t)0x476B70)(rec, e, part, lod, layer, a, b); if (rec[0x2D] == 0x10) NoteUsual(part, (u8)layer); }
static void PartHook() { for (u32 at : { 0x477488, 0x4776FB, 0x47787E, 0x47832D, 0x4B3B80 }) if (!PatchCall(at, 0x476B70, hMakePart)) Log("part code differs at %lx", at); }
static void Layer(u8* geom, u8 v) {
    u8* e = EntryOf(geom); if (!e) return; e[0x2D] = v; PartLayers(e, v); struct { u32 n; struct { u8* base; u32 x; } it[40]; } out; out.n = 0; typedef void(__fastcall* Enum_t)(void*, void*, void*); (*(Enum_t**)e)[0x40 / 4](e, 0, &out);
    for (u32 k = 0; k < out.n && k < 32; k++) { u32 id = *(unsigned short*)(out.it[k].base + 0x58); u8* part = id ? *(u8**)(g_draw + 0x7F70 + id * 4) : 0; if (part) { part[0x2D] = v; PartLayers(part, v); } }
}
// test (who=1): whose body is it? Pictures in threes: 0 = as usual, 1 = player 1 hidden in his own view, 2 = the others hidden in his view. Also lists the parts of every 47's body.
static int g_who;
static void WhoTest() {
    int m = g_shotNo % 3; for (int i = 1; i <= g_n; i++) if (m == 1 ? i == 1 : m == 2 ? i != 1 : false) P[i].geom[0x104B] = 0;
    for (int i = 1; i <= g_n; i++) { u8* e = EntryOf(P[i].geom); char b[400]; int k = 0; b[0] = 0; if (e && *(u8**)(e + 0x44)) for (int j = 0; j < *(unsigned short*)(e + 0x32) && k < 360; j++) { u8* part = (*(u8***)(e + 0x44))[j]; k += sprintf_s(b + k, sizeof b - k, " %x", part ? part[0xC] : 0); }
        float* c = CamXf(1); float w[3]; WorldPos(P[i].geom, w); Log("  who %d: p%d bones %p state %p, %.0f from the camera, override %x, detail bits of the parts:%s", m, i, *(u8**)(*(u8**)(P[i].geom + 0x6C) + 0x294), *(u8**)(*(u8**)(P[i].geom + 0x6C) + 0x298), sqrtf((w[0] - c[9]) * (w[0] - c[9]) + (w[1] - c[10]) * (w[1] - c[10]) + (w[2] - c[11]) * (w[2] - c[11])), e ? *(u32*)(e + 0x80) : 0, b); }
}
// The camera has a drawing record like everything else (matrix at +0x48, place at +0x6C). Detail levels, and "is the camera inside this body?" (0x478B80: then it is not drawn), are worked out from the place in it.
// With a map open the game has switched its camera off, and the record then takes over a move one view late: player 1 in first person with the map open was missing in player 2's view, which was still asked from inside his head.
static void CamRecord(int side) {
    static int on = Ini("camrecord", 1); u8* e = g_cam ? EntryOf(CamGeom()) : 0; if (!e) return; float x[12]; GetXf(CamGeom(), x); float* r = (float*)(e + 0x48); bool late = fabsf(r[9] - x[9]) + fabsf(r[10] - x[10]) + fabsf(r[11] - x[11]) > 0.5f; static int said[2]; if (late && said[g_mapOf != 0]++ < 6) Log("camera record of view %d is late: at %.0f %.0f %.0f instead of %.0f %.0f %.0f, map %d; axes %.2f %.2f %.2f and %.2f %.2f %.2f", side, r[9], r[10], r[11], x[9], x[10], x[11], g_mapOf, r[0], r[1], r[2], x[0], x[1], x[2]);
    if (on && late) memcpy(r, x, sizeof x);
    // the second camera of some scopes has such a record too, and two players may look through one at the same time
    u8* c = ScopeCam(); if (!c || !(*(u32*)(c + 0x2C) & 0x20) || !(e = EntryOf(c))) return; GetXf(c, x); r = (float*)(e + 0x48); late = fabsf(r[9] - x[9]) + fabsf(r[10] - x[10]) + fabsf(r[11] - x[11]) > 0.5f; static int told; if (late && told++ < 20) Log("scope record of view %d is late: at %.0f %.0f %.0f instead of %.0f %.0f %.0f", side, r[9], r[10], r[11], x[9], x[10], x[11]);
    if (g_shot) { float* q = (float*)(c + 0x164); Log("  scope of view %d: angle %.3f, picture %.3f %.3f %.3f %.3f aspect %.3f, room %lx %lx, record at %.0f %.0f %.0f", side, *(float*)(c + 0x40), q[0], q[1], q[2], q[3], q[4], *(u32*)(c + 0x15C), *(u32*)(c + 0x180), r[9], r[10], r[11]); }
    static int fix = Ini("scoperecord", 1); if (fix && late) memcpy(r, x, sizeof x);
}
// Reported: "when players shove the same person at the same time or close to it, they can't interact with anything afterwards".
// A shove gets two calls from its movement: at the contact and at the end. Which of the two it is, the game keeps in one switch for everybody (guide: ZHitmanActionPushActor::CallBack, static bFirst; PC 0x605DE0, 0x800C29): the contact of the second player counted as his end, and the end of the first as a contact, so his shove never ended.
// Now everybody has his own switch, set back when a shove begins. shoveflag=0: the old fault back.
typedef bool(__fastcall* Shove_t)(u8*, void*); static Shove_t oShove, oShoveCall; static u8 g_shove[MAXP + 1];
static bool __fastcall hShove(u8* a, void* e) { int i = IndexOf(*(u8**)(a + 0xC)); g_shove[i] = 1; if (i) Log("player %d shoves somebody", i); return oShove(a, e); }
static bool __fastcall hShoveCall(u8* a, void* e) {
    static int own = Ini("shoveflag", 1); int i = IndexOf(*(u8**)(a + 0xC)); u8& f = *(u8*)0x800C29; if (!i || !own) { bool r = oShoveCall(a, e); if (i) Log("shove of player %d: %s", i, r ? "contact" : "over"); return r; }
    u8 was = f; f = g_shove[i]; bool r = oShoveCall(a, e); g_shove[i] = f; f = was; Log("shove of player %d: %s", i, r ? "contact" : "over"); return r; }
// What lies inside the picture is found with six planes kept in the camera (guide: ZCAMERA::SetCam6ClipPlanes; PC 0x4E3830, table entry 0x234), worked out from its viewing angle and the shape of its picture. The game does that once a frame (0x4B16BD), before anything is drawn: for player 1.
// Reported: "weird culling" in first person (a wider angle than his: walls and ceilings missing along the edges, white behind), and in Flatline "the ceiling goes white whenever another player is in the cutscene" (black bars make a flat picture: the others lost what is above and below it).
// So the planes are worked out again for every view. viewplanes=0: the old fault back.
typedef void(__fastcall* Planes_t)(u8*, void*, float, float, float, int, int, float); static Planes_t oPlanes; static int g_planeW, g_planeH; static float g_planeP;
static void __fastcall hPlanes(u8* c, void* e, float fov, float nr, float fr, int w, int h, float px) { oPlanes(c, e, fov, nr, fr, w, h, px); if (g_cam && c == CamGeom()) { g_planeW = w; g_planeH = h; g_planeP = px; } }
static void Planes(u8* c) { static int on = Ini("viewplanes", 1); if (on && oPlanes && g_planeW && c) ((Planes_t)0x4E3830)(c, 0, *(float*)(c + 0x40), *(float*)(c + 0x4C), *(float*)(c + 0x50), g_planeW, g_planeH, g_planeP); }
static void ViewPlanes() { if (!g_cam) return; Planes(CamGeom()); u8* c = ScopeCam(); if (c && *(u32*)(c + 0x2C) & 0x20) Planes(c); if (g_shot) Log("  planes in view %d: angle %.3f, shape %.3f", g_side, *(float*)(CamGeom() + 0x40), *(float*)(CamGeom() + 0x174)); }
#include "lod.h"
// A 47's tie (+0xFD8) is hidden (tie +0xB0) while he looks through his own eyes, sits in a hiding place or wears other clothes; he sets that once a frame (0x5F3270, guide: HandleTieState), so his first-person view took his tie off for everybody. Only his own view may do that.
static u8 g_tieOff[MAXP + 1]; static u8* TieOf(int i) { u8* t = P[i].geom ? *(u8**)(P[i].geom + 0xFD8) : 0; return t && Readable(t + 0xB0, 2) ? t : 0; }
static void TieView(int side) { for (int i = 1; i <= g_n; i++) if (u8* t = TieOf(i)) { if (!side) t[0xB0] = g_tieOff[i]; else { g_tieOff[i] = t[0xB0]; if (i != side && g_body[i].bones) t[0xB0] = t[0xB1]; } } }      // +0xB1: the same without the first-person view (used for mirrors)
static bool Stacked() { return g_two && g_views == 2 && OptNum(O_LAYOUT) == 1; }
static void WideView(bool in) { static float was; static u8* of; u8* c = g_cam ? CamGeom() : 0; if (of && !in) { *(float*)(of + 0x40) = was; *(u32*)(of + 0x2C) |= 2; of = 0; } if (!in || !c) return; float& a = *(float*)(c + 0x40); float to = Wider(a); if (to == a) return; was = a; of = c; a = to; *(u32*)(c + 0x2C) |= 2; }
// The colours of the picture are only worked out while the camera they belong to is on (guide: ZPostFilterEvent::FrameUpdate, IsActive). With a map open the game's camera is off between the views, and a scene's camera works out its own for the same picture: what RedView and ColourView
// had changed came one view late (observed: the red picture of player 2 in the views of 1 and 3 as soon as somebody had the map open, warmer colours for everybody during a scene). So then once more, when everything is set for this view. filternow=0: as before.
static void FilterNow(int side) { static int on = Ini("filternow", 1); u32 now = *(unsigned short*)0x99EDAC; if (!on || !side || !g_cam || !now || !(g_mapOf || g_film.cam)) return; u8* c = Watching(side) && !g_liveView ? g_film.cam : CamGeom(); if (!c || !(*(u32*)(c + 0x2C) & 0x20)) return;
    static int said; u8* f = ColourFilter(); if (f && f != CamGeom() && said++ < 2) Log("colours: the filter belongs to '%s', not to the camera", GeomName(f)); if (c == CamGeom() && f) c = f; ((int(__fastcall*)(void*, void*, u32, void*, void*))(*(u32**)c)[0x120 / 4])(c, 0, now, 0, 0); }
// Who hides in a closet has it hidden (guide: ZHitman3::OnHideClosetEnter, bit 0x40000 of +0xB64, closet +0x12F8), so that his camera can look out: the whole closet was gone for everybody else, and their cameras went through it. Now it is hidden only while his own view is drawn (side; 0: at the end). closetview=0: as before.
static u8* g_closet[MAXP + 1]; static void ClosetView(int side) { static int on = Ini("closetview", 1); if (!on || g_n < 2) return; for (int i = 1; i <= g_n; i++) { u8 *p = P[i].geom, *c = *(u32*)(p + 0xB64) & 0x40000 ? *(u8**)(p + 0x12F8) : 0; if (!c || !Readable(c, 8) || !*(u8**)(c + 4) || !Readable(*(u8**)(c + 4), 0x64) || *(u8**)(*(u8**)(c + 4) + 0x60) != c) { g_closet[i] = 0; continue; }
    if (g_closet[i] != c) Log("closet: player %d hides in '%s', the others still see it", i, GeomName(c)), g_closet[i] = c; else if (i != side && side) continue; ((void(__fastcall*)(void*, void*, u32))(*(u32**)c)[0xA8 / 4])(c, 0, i == side); } }
static void PipView(int side); static void EnterView(int side) {
    for (int i = 1; i <= g_n; i++) { u8* g = P[i].geom; g_body[i] = { g[0x104B], g[0x104C] }; if (i != side && g[0x104C]) { g[0x104C] = 0; g[0x104B] = 1; } }
    ClosetView(side); TieView(side); SwitchTo(side); for (int i = 1; i <= g_n; i++) if (P[i].first || g_body[i].bones) { P[i].first = g_body[i].bones != 0; Layer(P[i].geom, i == side && g_body[i].bones ? 0x10 : 0); }
    ScopeView(side); RedView(side); MapView(side); GoalsOnMap(side); CamRecord(side); LodView(side); ColourView(side); WideView(true); ViewPlanes(); PipView(side); if (MaskView(side) && g_shot) Log("  view of p%d: looks through a mask, viewing angle %.2f", side, *(float*)(CamGeom() + 0x40)); FilmView(side); FilterNow(side);
    if (g_who && g_shot && side == 1 && g_cam) WhoTest();
    if (g_shot && g_cam) for (int i = 1; i <= g_n; i++) if (g_body[i].bones || !g_body[i].vis || P[i].first) { u8* e = EntryOf(P[i].geom); Log("  view of p%d: p%d visible %d, first person %d, camera flags %lx mode %d, record %p layer %x flags %x levels %x/%x prims %d", side, i, g_body[i].vis, g_body[i].bones, *(u32*)(CamGeom() + 0x2C), *(int*)(g_cam + 0xD0), e, e ? e[0x2D] : 0, e ? *(unsigned short*)(e + 0x30) : 0, e ? e[0x28] : 0, e ? e[0x29] : 0, e ? *(unsigned short*)(e + 0x32) : 0); }
}
static void LeaveView() { PipView(0); ClosetView(0); FilmView(0); TieView(0); for (int i = 1; i <= g_n; i++) { P[i].geom[0x104B] = g_body[i].vis; P[i].geom[0x104C] = g_body[i].bones; } LodView(0); ColourView(0); WideView(false); SwitchTo(g_base); MaskView(0); ScopeView(0); RedView(0); MapView(0); GoalsOnMap(0); ViewPlanes(); }
// In first person 47's upper body is bent to the camera, and bent back while others (or his shadow) are drawn: one global switch and two saved bones, for player 0 only
// (guide: ZBoneModifyBase::AnimDone / UpdateFirstPersonBones; PC 0x46EEB0 / 0x46E0B0, values at 0x8EAE18, switch at 0x8EAE50: -1 = not in first person). While somebody else's view
// was drawn in first person it bent player 1 with leftover values: long white shreds of his shirt across the picture. Now everybody has his own switch.
static int Viewer() { return g_side ? g_side : g_pass ? g_base : 0; }      // whose view is being drawn (0 = none; one full view, as while a menu is open, is the base player's)
#include "keep.h"
#include "laser.h"
#include "aim.h"
static u8 g_bend[MAXP + 1][0x3C]; static bool g_bendInit;
static void Bend(int i, int v) {
    int& set = *(int*)(g_bend[i] + 0x38); if (g_shot && (set != -1 || g_body[i].bones)) Log("  bend p%d: %d -> %d (in view %d)", i, set, v, g_side); if (set == -1 || set == v) return; u8*& slot0 = *(u8**)(GameData() + 0xA20); u8* was = slot0; slot0 = P[i].geom;
    memcpy((void*)0x8EAE18, g_bend[i], 0x3C); ((void(__cdecl*)(int))0x46E0B0)(v); memcpy(g_bend[i], (void*)0x8EAE18, 0x3C); slot0 = was; *(int*)0x8EAE50 = -1;
}
// Every view animates the bodies in it anew: his own view the first-person arms, everybody else's the normal body. What was drawn last stayed, and the game measures from it where his gun points: the laser, and with it the shot, of somebody in first person went off to the side as soon as
// another view (or a scene's camera) after his own had him in the picture (report 69; run lq1: 24 degrees too high). With one player the pose of his own view stays. So it is noted at the end of his view and put back after the last one. fparms=0: the old fault.
static struct Arms { float b[256 * 12]; u8 bend[0x3C]; u8* geom; int n; LONG frame; } g_arms[MAXP + 1];
static float* BonesOf(u8* geom, int& n) { u8* model = Readable(geom + 0x6C, 4) ? *(u8**)(geom + 0x6C) : 0; if (!model || !Readable(model + 0x1FC, 0x9C)) return 0; n = *(int*)(model + 0x1FC); float* b = *(float**)(model + 0x294); return b && n >= 2 && n <= 256 ? b : 0; }
static void ArmsNote(int i) { static int on = Ini("fparms", 1); if (!on || i < 1 || i > g_n || !g_body[i].bones) return; Arms& a = g_arms[i]; int n; float* b = BonesOf(P[i].geom, n); if (!b) return; memcpy(a.b, b, n * 48); memcpy(a.bend, g_bend[i], 0x3C); a.n = n; a.geom = P[i].geom; a.frame = g_frame; }
static void ArmsBack() { for (int i = 1; i <= g_n; i++) { Arms& a = g_arms[i]; int n; if (a.frame != g_frame || a.geom != P[i].geom || !a.n) continue; float* b = BonesOf(P[i].geom, n); if (b && n == a.n) { static int said; if (said < 4 && memcmp(b, a.b, n * 48)) said++, Log("player %d: his first-person arms are back after the other views", i); memcpy(b, a.b, n * 48); memcpy(g_bend[i], a.bend, 0x3C); } a.n = 0; } }
static void __cdecl hBend(int v) { if (g_n < 2) { ((void(__cdecl*)(int))0x46E0B0)(v); return; } int who = Viewer() ? Viewer() : g_player; for (int i = 1; i <= g_n; i++) Bend(i, i == who ? v : 0); }
// "Is he in first person?" (0x5F1030, table entry 0x540; guide: ZHitman3::IsFirstPersonCamera) is answered from the camera, which all 47s share. In a first person view every 47 in sight
// therefore had his head and shoulders put to that camera: long shreds of somebody standing far away. Only the player whose view or turn it is asks the camera; others in a view look
// ordinary, and outside the views each one's own flag (+0x104C) answers.
typedef bool(__fastcall* First_t)(void*, void*); static First_t oFirst;
static bool g_askAll;      // test (askall=1): the old fault back, to see that the check below notices it
static bool __fastcall hFirst(u8* geom, void* e) { int i = g_n < 2 || g_askAll ? 0 : IndexOf(geom); if (!i || i == (Viewer() ? Viewer() : g_player)) return oFirst(geom, e); return Viewer() ? false : geom[0x104C] != 0; }
// Check: how far the furthest bone of a freshly animated 47 is from his middle (bones: 0x30 bytes each, place at +0x24, relative to him). More than 300 = stretched.
static float g_reach[MAXP + 1]; static int g_stretched[MAXP + 1];
// A bone can also sit in its place and still be drawn out itself (rows of its matrix longer than 1): the skin on it then goes far away. And two tables are shared by all 47s: the resting pose (model +4, 0x1C a bone) and the bone definitions (table entry 0x288, 0x40 a bone).
// Reported: a line from the mouth of every 47 at once.
static void Bones2(u8* geom, int i) {
    u8* model = *(u8**)(geom + 0x6C); float* b = *(float**)(model + 0x294); int n = *(int*)(model + 0x1FC); if (!b || n < 2 || n > 256) return; static int said, bent[256];
    for (int k = 1; k < n; k++) for (int r = 0; r < 3; r++) { float* v = b + k * 12 + r * 3, l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (!(l < 1.3f) && bent[k]++ < 3 && said++ < 60) Log("BONE DRAWN OUT p%d in view %d: bone %d of %d, row %d is %.2f long; %.2f %.2f %.2f / %.2f %.2f %.2f / %.2f %.2f %.2f at %.1f %.1f %.1f", i, g_side, k, n, r, l, b[k * 12], b[k * 12 + 1], b[k * 12 + 2], b[k * 12 + 3], b[k * 12 + 4], b[k * 12 + 5], b[k * 12 + 6], b[k * 12 + 7], b[k * 12 + 8], b[k * 12 + 9], b[k * 12 + 10], b[k * 12 + 11]); }
    static struct Copy { u8 *of[2], *was[2]; int n; } copy[MAXP + 1]; static DWORD at[MAXP + 1]; DWORD now = GetTickCount(); if (now - at[i] < 1000) return; at[i] = now; Copy& c = copy[i];
    u8* cur[2] = { *(u8**)(model + 4), ((u8*(__fastcall*)(void*, void*))(*(u32**)geom)[0x288 / 4])(geom, 0) }; const int size[2] = { 0x1C, 0x40 }; for (int j = 0; j < 2; j++) { u32 len = n * size[j]; if (!cur[j] || !Readable(cur[j], len)) continue;
        if (c.of[j] != cur[j] || c.n != n || !c.was[j]) { free(c.was[j]); c.was[j] = (u8*)malloc(len); memcpy(c.was[j], cur[j], len); c.of[j] = cur[j]; static int first; if (first++ < 12) Log("bones: p%d %s at %p, %d bones", i, j ? "definitions" : "resting pose", cur[j], n); continue; }
        if (memcmp(c.was[j], cur[j], len)) { for (u32 k = 0; k < len; k += 4) if (*(u32*)(c.was[j] + k) != *(u32*)(cur[j] + k) && said++ < 60) Log("BONE TABLE CHANGED p%d: %s, bone %lu +%lx: %f -> %f (%lx)", i, j ? "definitions" : "resting pose", k / size[j], k % size[j], *(float*)(c.was[j] + k), *(float*)(cur[j] + k), *(u32*)(cur[j] + k)); memcpy(c.was[j], cur[j], len); } }
    c.n = n;
}
static void Reach(u8* geom, int i) {
    u8* model = *(u8**)(geom + 0x6C); float* b = *(float**)(model + 0x294); int n = *(int*)(model + 0x1FC); if (!b || n < 2 || n > 256) return; float far2 = 0;
    for (int k = 2; k < n; k++) { float x = b[k * 12 + 9] - b[12 + 9], y = b[k * 12 + 10] - b[12 + 10], z = b[k * 12 + 11] - b[12 + 11], d = x * x + y * y + z * z; if (!(d <= far2)) far2 = d; }
    float r = sqrtf(far2); if (!(r <= g_reach[i])) g_reach[i] = r; if (!(r <= 300)) { g_stretched[i]++; static int said; if (said++ < 10) Log("STRETCHED p%d in view %d: a bone %.0f from his middle", i, g_side, r); }
}
static int g_anim[MAXP + 1][MAXP + 1], g_animFirst[MAXP + 1];      // how often each body was animated, per view (0 = outside the views)
static void __cdecl AnimDone(u8* geom) {
    if (!g_bendInit || g_n < 2) { for (auto& b : g_bend) *(int*)(b + 0x38) = -1; g_bendInit = true; } if (g_n < 2) { ((void(__cdecl*)())0x46EEB0)(); return; }
    int i = IndexOf(geom); if (i) { Reach(geom, i); Bones2(geom, i); } g_anim[i][g_side]++; g_animFirst[i] = Viewer() ? g_body[i].bones : geom[0x104C]; if (!i) return; *(int*)(g_bend[i] + 0x38) = -1; if (Viewer() ? i == Viewer() && g_body[i].bones : geom[0x104C]) { *(int*)(g_bend[i] + 0x38) = 1; Bend(i, 0); }
}
static __declspec(naked) void hAnimDone() { __asm { push esi } __asm { call AnimDone } __asm { add esp, 4 } __asm { ret } }      // esi = the body that has just been animated
static void Seen() {
    int i = Viewer(); if (!i || !g_cam || *(int*)(g_cam + 0xD0) != 1 || g_body[i].bones) return; u8* e = EntryOf(P[i].geom); g_views2[i]++; static int gap[MAXP + 1]; if (e && (*(unsigned short*)(e + 0x30) & 1)) { gap[i] = 0; return; }
    if (HasMap(i) || State(P[i].geom) == 7) return;      // his view shows the map; he falls (test bots are sometimes put down below the floor)
    g_gone[i]++; static int said; if (++gap[i] > 30 && said++ < 12) { float* c = CamXf(i); float w[3]; WorldPos(P[i].geom, w); float d[3] = { w[0] - c[9], w[1] - c[10], w[2] - c[11] }, front, right, up; FromCamera(i, d, front, right, up); Log("GONE p%d is not in his own view: record %p flags %x, base flags %lx, %.0f in front, %.0f right, %.0f up of the camera, camera room %lx", i, e, e ? *(unsigned short*)(e + 0x30) : 0, *(u32*)(*(u8**)(P[i].geom + 4) + 0x3C), front, right, up, *(u32*)(CamGeom() + 0x15C)); }
}
// Test hidelog=1: "is this part of him hidden in this view?" (0x5EAB30, table entry 0xE8; guide: ZHitman3::WantViewPrimHide), asked for player 1: who asks, in which view, how often yes and no.
typedef u32(__fastcall* Hide_t)(u8*, void*, u32, u32); static Hide_t oHide; static struct { void* from; int side, first, yes, no; } g_hides[64];
static u32 __fastcall hHide(u8* geom, void* e, u32 lod, u32 first) { u32 r = oHide(geom, e, lod, first); if (IndexOf(geom) == 1) for (auto& h : g_hides) { if (!h.from) h.from = _ReturnAddress(), h.side = g_side, h.first = first & 255; if (h.from == _ReturnAddress() && h.side == g_side && h.first == (int)(first & 255)) { (r & 255 ? h.yes : h.no)++; break; } } return r; }
typedef void(__fastcall* Parts_t)(u8*, void*, u32, u32, u32, u32, u32, u32); static struct { int side; u32 level, mask, kind, layer, asks, flags; int n; } g_parts[96];
static void __fastcall hParts(u8* rec, void* e, u32 out, u32 mask, u32 kind, u32 asks, u32 p6, u32 first) {
    if (rec == EntryOf(P[1].geom)) for (auto& q : g_parts) { u32 f = *(unsigned short*)(rec + 0x30); if (!q.n) q = { g_side, rec[0x29], mask & 255, kind, rec[0x2D], asks & 255, f, 0 }; if (q.side == g_side && q.level == rec[0x29] && q.mask == (mask & 255) && q.kind == kind && q.layer == rec[0x2D] && q.asks == (asks & 255) && q.flags == f) { q.n++; break; } }
    ((Parts_t)0x476840)(rec, e, out, mask, kind, asks, p6, first); }
typedef void(__fastcall* Level_t)(u8*, void*, float*); static Level_t oLevel;      // which detail level (s[7]: a bit) for the camera at s[1]: none at all when the camera is behind both of the planes at +0x94
static void __fastcall hLevel(u8* rec, void* e, float* s) { oLevel(rec, e, s); static DWORD at; static int left; if (GetTickCount() - at > 1000) at = GetTickCount(), left = 6; if (rec != EntryOf(P[1].geom) || !g_side || left < 1) return; left--; float* c = CamXf(g_side); float* q = *(float**)(rec + 0x94); u8* cam = CamGeom();
    Log("  level p1 in view %d: %lx, asked from %.0f %.0f %.0f, camera of this view %.0f %.0f %.0f, planes %p: %.2f %.2f %.2f %.1f / %.2f %.2f %.2f %.1f; his place %.0f %.0f %.0f", g_side, *(u32*)(s + 7), s[1], s[2], s[3], c[9], c[10], c[11], q, q ? q[0] : 0, q ? q[1] : 0, q ? q[2] : 0, q ? q[3] : 0, q ? q[4] : 0, q ? q[5] : 0, q ? q[6] : 0, q ? q[7] : 0, *(float*)(rec + 0x6C), *(float*)(rec + 0x70), *(float*)(rec + 0x74)); (void)cam; }
static void HideLine() { static DWORD at; DWORD now = GetTickCount(); if (!oHide || now - at < 1000) return; at = now; char b[900] = ""; int k = 0; for (auto& h : g_hides) if (h.from && k < 850) k += sprintf_s(b + k, sizeof b - k, " %p view %d%s: hidden %d shown %d |", h.from, h.side, h.first ? " first" : "", h.yes, h.no); memset(g_hides, 0, sizeof g_hides); Log("hide p1:%s", b); for (auto& q : g_parts) if (q.n) Log("  parts p1 view %d: level %lx of %lx, kind %lx, layer %lx of %lx, flags %lx, %d times", q.side, q.level, q.mask, q.kind, q.layer, q.asks, q.flags, q.n); memset(g_parts, 0, sizeof g_parts); }
static void AnimLine() { char b[800]; int k = 0; for (int i = 1; i <= g_n; i++) { k += sprintf_s(b + k, sizeof b - k, " p%d: %d/%d/%d/%d/%d first %d bones flag %d switch %d reach %.0f stretched %d gone %d of %d |", i, g_anim[i][0], g_anim[i][1], g_anim[i][2], g_anim[i][3], g_anim[i][4], g_animFirst[i], P[i].geom[0x104C], *(int*)(g_bend[i] + 0x38), g_reach[i], g_stretched[i], g_gone[i], g_views2[i]); g_reach[i] = 0; memset(g_anim[i], 0, sizeof g_anim[i]); } Log("animated outside/in view 1/2/3/4:%s", b); }
// Bodies in view are animated by 0x475F90: it looks for the first 47 in the list, animates him and stops looking; then come all the others that are no 47. A second 47 in the same
// view was never animated: he slid along or stood with his arms out. Here every 47 gets his turn. (0x99B354/58: type number and mask of the class.)
static void __fastcall hAnimate(void* t, void* e, u32* list) {
    typedef void(__fastcall* One_t)(void*, void*, u32***); typedef u32(__fastcall* Type_t)(void*, void*); typedef u8*(__fastcall* Base_t)(void*, void*);
    for (int pass = 0; pass < 2; pass++) for (u32 i = 1; i <= list[0]; i++) { u32** at = (u32**)(list + i); u8* base = (*(Base_t**)*at)[0x28 / 4](*at, 0); u8* geom = *(u8**)(base + 0x60);
        bool is47 = ((*(Type_t**)geom)[0x34 / 4](geom, 0) & *(u32*)0x99B358) == *(u32*)0x99B354; if (is47 == !pass) ((One_t)0x4752B0)(t, 0, &at); }
}
static bool KeepLight() { static int on = Ini("keeplight", 1); return on != 0; }
static unsigned short Stay() { static int holes = Ini("keepholes", 1); return (KeepLight() ? 0x30 : 0) | (holes && !(g_abOld & 4) ? 0x400 : 0); }      // marks of a drawing record that are not put back before the next view
static int MinViews() { static int n = Ini("views", 0); return n; }
static void WipeTest() { static int on = Ini("wipetest", 0); IDirect3DSurface9* rt = 0; IDirect3DDevice9* d = on ? Device() : 0; if (d && SUCCEEDED(d->GetRenderTarget(0, &rt)) && rt) { HRESULT h = d->ColorFill(rt, 0, 0xFFFF00FF); if (g_shot) Log("pink before the view: %lx", h); rt->Release(); } }      // test: pink that is still there afterwards = a place the game does not draw
static void __fastcall hDrawFrame(void* t, void* e, void* rend) { SharpFrame(); TurnSet(); Falls(); TenseLine(); HideLine();
    static int n; DWORD now = GetTickCount(); static DWORD ft; static int fn; static double cost[2]; static int twice; fn++;
    if (now - ft > 5000) { char l[200]; int k = 0; for (int i = 1; i <= g_n; i++) { k += sprintf_s(l + k, sizeof l - k, " p%d %d times, health %.0f;", i, P[i].huds, Health(P[i].geom)); P[i].huds = 0; } if (k) Log("display drawn:%s", l);
        MEMORYSTATUSEX ms = { sizeof ms }; GlobalMemoryStatusEx(&ms); Log("fps %.1f, frames with %d views %d, cpu ms view 1 %.2f, each further view %.2f; address space left %lu MB", fn * 1000.0 / (now - ft), g_views, twice, cost[0] / fn, twice ? cost[1] / twice / (g_views - 1) : 0.0, (u32)(ms.ullAvailVirtual >> 20)); ft = now; fn = twice = 0; cost[0] = cost[1] = 0; }
    g_verbose = false; if (g_shotMs && now - g_lastShot > (DWORD)g_shotMs) { g_lastShot = now; if (g_shot) g_shotNo++; g_verbose = g_logFrames > 0; g_shot = true; } else g_shot = false;
    IDirect3DDevice9* d = Device(); if (d) HookDevice(d);
    if (!n++) LogStack(_AddressOfReturnAddress());
    if (g_verbose) { Log("---- DrawFrame"); __try { DumpDraw((u8*)t, (u8*)rend); } __except (1) { Log(" dump failed"); } }
    Slim(g_two, g_views); Poke(); VbLine(); AbTest(); MeshWatch(); u8* draw = (u8*)t; g_draw = draw; Cam cam = MainCamera(draw, g_shot); static u32 ent[8192]; static unsigned short fl[8192]; u32 m = *(u32*)(draw + 0x27F84); if (m > 8192) m = 0;
    static double last, sum, worst; static int cnt, win; static bool was;
    if (g_ab) {                                   // A/B timing: whole frames, only while the mission camera draws
        double nw = Ms(); bool on = cam.geom && g_frame > 60 && !g_shot;
        if (on && was) { double f = nw - last; sum += f; if (f > worst) worst = f; cnt++; }
        if (sum >= 4000) { Log("AB window %d views %d: %.1f fps, average %.2f ms, worst %.1f ms, %d frames", win, g_mode == 1 ? 2 : 1, cnt * 1000 / sum, sum / cnt, worst, cnt); win++; g_mode ^= 1; sum = worst = 0; cnt = 0; on = false; if (win == g_ab) { g_mode = 1; g_ab = 0; g_shotMs = 1; } }
        last = nw; was = on;
    }
    if (g_mode == 1 && cam.geom) for (u32 i = 0; i < m; i++) { ent[i] = *(u32*)(draw + 0x27F88 + i * 4); fl[i] = *(unsigned short*)(ent[i] + 0x30); }
    g_two = g_mode == 1 && cam.geom && g_n > 1 && !Paused() && !g_plain; g_views = g_two ? min(MAXP, max(g_n + (g_live == 2), MinViews())) : 1; g_side = g_two ? 1 : 0; double a = Ms(); g_pass = 1; bool mine = g_n > 1 && cam.geom; if (mine) EnterView(g_two ? 1 : g_base == 1 && g_watch[1] ? g_watch[1] : g_base); else if (cam.geom && g_n == 1) RedView(1); Relight(draw, 1); WipeTest(); oDrawFrame(t, e, rend); if (g_two) ArmsNote(1); if (mine) LeaveView(); else if (cam.geom && g_n == 1) RedView(0); g_pass = 0; double b = Ms(); cost[0] += b - a;
    IDirect3DSurface9 *rt = 0, *bb = 0; D3DSURFACE_DESC s;
    if (d && SUCCEEDED(d->GetRenderTarget(0, &rt)) && rt) {
        rt->GetDesc(&s); d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb);
        if (g_shot) { Log("target %p %ux%u fmt %d ms %d, backbuffer %p, camera %s", rt, s.Width, s.Height, s.Format, s.MultiSampleType, bb, cam.geom ? "yes" : "no"); }
        if (g_two && MakeViews(d, s, g_views)) {
            HRESULT hr = d->StretchRect(rt, 0, g_view[0], 0, D3DTEXF_NONE); float keep[12]; bool have = false; g_verbose = false; b = Ms();
            for (int v = 1; v < g_views; v++) {
                const bool live = v == 3 && g_n == 3 && g_live == 2; if (!live && g_watch[v % g_n + 1]) continue;      // dead: he is shown somebody else's view
                Cam c2 = MainCamera(draw, false); if (c2.geom != cam.geom || !CamerasReady(draw)) { static int no; if (no++ < 20) Log("view %d: camera %p not ready (was %p), old picture stays", v + 1, c2.geom, cam.geom); continue; }
                float* rec = (float*)(c2.entry + 0x48); if (c2.entry != cam.entry) { static int nw; if (nw++ < 20) Log("view %d: new camera record %p (was %p)", v + 1, c2.entry, cam.entry); cam.entry = c2.entry; have = false; } if (!have) { memcpy(keep, rec, sizeof keep); have = true; }
                g_side = v % g_n + 1; if (P[g_side].own) memcpy(rec, g_side == 1 ? keep : P[g_side].xf, sizeof keep); else { memcpy(rec, keep, sizeof keep); Turn(rec); } g_turn = P[g_side].own ? 0 : cam.geom;      // more views than players (views= in the ini) only to measure speed
                u32 m2 = *(u32*)(draw + 0x27F84); int cleared = 0; u32 up = 0, dn = 0; for (u32 i = 0; i < m && i < m2; i++) if (*(u32*)(draw + 0x27F88 + i * 4) == ent[i]) { unsigned short& f = *(unsigned short*)(ent[i] + 0x30); const unsigned short stay = Stay(); unsigned short back = (fl[i] & ~stay) | (f & stay); up |= f & ~fl[i]; dn |= fl[i] & ~f; if (f != back) { cleared++; f = back; } }      // 0x30: its lights must be worked out when it is next drawn. That stays: it may be visible in another view only (otherwise walls went black after shots). 0x400: its bullet holes or wounds have changed and are to be built again (0x477780, 0x477BD0 clear it): once is enough, it used to happen in every view
                if (g_shot) Log("view %d: entries %lu -> %lu, flags restored %d (set by the view before: %lx, cleared: %lx)", v + 1, m, m2, cleared, up, dn);
                g_pass = v + 1; g_liveView = live; EnterView(g_side); Relight(draw, v + 1); WipeTest(); oDrawFrame(t, e, rend); if (!live) ArmsNote(g_side); LeaveView(); g_liveView = false; g_pass = 0; hr |= d->StretchRect(rt, 0, g_view[v], 0, D3DTEXF_NONE);
            }
            CleanLate(draw); ArmsBack(); g_side = 0; g_turn = 0; cost[1] += Ms() - b; if (have && MainCamera(draw, false).entry == cam.entry) memcpy(cam.entry + 0x48, keep, sizeof keep);
            if (g_shot && g_viewPics) for (int v = 0; v < g_views; v++) { char tag[8]; sprintf_s(tag, "view%d", v + 1); SaveSurf(g_view[v], tag); }
            LONG w = s.Width / 2, hh = s.Height / 2; RECT mid = { w / 2, 0, w / 2 + w, (LONG)s.Height }; const bool stack = Stacked(); if (stack) mid = { 0, hh / 2, (LONG)s.Width, hh / 2 + hh };
            auto shown = [](int v) { int w = v < g_n ? g_watch[v + 1] : 0; return g_view[w ? w - 1 : v]; }; for (int v = 0; v < g_views; v++) { RECT to = { v % 2 * w, v / 2 * hh, v % 2 * w + w, v / 2 * hh + hh }; if (g_views == 2) { if (stack) to = { 0, v * hh, (LONG)s.Width, v * hh + hh }; else to.bottom = s.Height; hr |= d->StretchRect(shown(v), &mid, rt, &to, D3DTEXF_NONE); } else hr |= d->StretchRect(shown(v), 0, rt, &to, D3DTEXF_LINEAR); }
            if (g_views == 3) { RECT rest = { w, hh, (LONG)s.Width, (LONG)s.Height }; d->ColorFill(rt, &rest, 0); }
            if (g_shot || FAILED(hr)) Log("several views: %lx", hr); twice++;
        }
        Overlay(d, rt, s.Width, s.Height);
        if (g_plain && --g_plain == 0) { g_shotNo--; SaveSurf(rt, "plain"); g_shotNo++; } else if (g_shot && g_two && g_compare) g_plain = 4;
        if (g_shot && cam.geom && g_frame > 60 && (g_n > 1 || !SpawnAfter())) { SaveSurf(rt, "target"); g_saved = true; static int got; if (++got == Ini("shots", 4)) Log("DONE"); }
        if (bb) bb->Release(); rt->Release();
    }
    if (g_shot && !oScPresent) { g_shot = false; g_shotNo++; } g_verbose = false; Extra(X_SHAKE, [](int, int) { ShakeFrame(); }); PoolFrame(); InterlockedIncrement(&g_frame);
}

// ini sample=ms: where the main thread is, every so many ms until the first level loads (or for sample2 ms afterwards)
static DWORD WINAPI Sampler(void*) {
    HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, g_mainThread); int ms = Ini("sample", 0); static u32 st[3000]; char b[400];
    while (!g_loading) { Sleep(ms); CONTEXT c = {}; c.ContextFlags = CONTEXT_CONTROL; if (SuspendThread(t) == (DWORD)-1) break; GetThreadContext(t, &c); int n = 0; __try { for (; n < 3000; n++) st[n] = ((u32*)c.Esp)[n]; } __except (1) {} ResumeThread(t);
        int k = sprintf_s(b, "at %lx, called from", c.Eip); for (int i = 0, f = 0; i < n && f < 14; i++) { u32 v = st[i]; if (v < 0x401010 || v >= 0x750000) continue; u8* p = (u8*)v; if (p[-5] == 0xE8 || (p[-2] == 0xFF && (p[-1] & 0xF8) == 0xD0) || (p[-3] == 0xFF && (p[-2] & 0xF8) == 0x50) || (p[-6] == 0xFF && (p[-5] == 0x15 || (p[-5] & 0xF8) == 0x90))) { k += sprintf_s(b + k, sizeof b - k, " %lx", v); f++; } } Log("sample: %s", b); }
    return 0;
}
static void Install() {
    static bool done; if (done) return; done = true; g_t0 = GetTickCount();
    if (!Readable(BUILD, 32) || strncmp(BUILD, "blood-build3-20060601-26089", 27)) { Log("unknown game build, standing down"); return; }
    if ((u32)*VT_DrawFrame != 0x4B0030 || (u32)*VT_SetViewport != 0x488B00) { Log("unexpected function tables %p %p, standing down", *VT_DrawFrame, *VT_SetViewport); return; }
    OptLoad(); g_mode = Ini("mode", 1); g_shotMs = Ini("shotMs", 0); g_logFrames = Ini("detail", 0); g_ab = Ini("ab", 0); g_spawnAt = SpawnAfter(); g_want = max(1, min(MAXP, OptNum(O_PLAYERS))); for (auto& p : P) p.seen[0] = p.seen[1] = 99; AddVectoredExceptionHandler(1, Recorder); g_yaw = Ini("yaw", 0) * 0.0174533f; Log("build ok, mode %d, %d players wanted", g_mode, g_want); MenuHooks(); TurnHook(); UpgradesHook(); MusicHook(); AmbientHook(); TenseHook(); ProfileStart(); HeapHook(); CrashStart(); if (Ini("sample", 0)) CloseHandle(CreateThread(0, 0, Sampler, 0, 0, 0));
    if (!HookGetXf()) { Log("camera helper differs, standing down"); return; }
    if ((u32)*VT_RenderFrame != 0x468AC0) { Log("frame function differs, standing down"); return; }
    if (Ini("sync", 1) && !PatchCall(0x4B5951, 0x4B4110, hPasses)) Log("shadow pass call not found");
    if (!PatchCall(0x470677, 0x46E0B0, hBend) || !PatchCall(0x4B13FF, 0x46E0B0, hBend) || !PatchCall(0x475983, 0x46EEB0, hAnimDone) || !PatchCall(0x4761FE, 0x475F90, hAnimate)) Log("first person bone calls not found: function differs");
    g_slot0 = Ini("slot0", 1); g_compare = Ini("compare", 0); g_who = Ini("who", 0); g_askAll = Ini("askall", 0) != 0; g_viewPics = Ini("viewpics", g_compare); g_bot = Ini("bot", 0); if (!HookInput()) Log("input functions differ, input left alone");
    oRenderFrame = (RenderFrame_t)PatchSlot(VT_RenderFrame, hRenderFrame);
    if (Ini("hidelog", 0)) { oHide = (Hide_t)PatchSlot((void**)(VT_HITMAN + 0xE8), hHide); PatchCall(0x4B1A04, 0x476840, hParts); oLevel = (Level_t)PatchSlot((void**)(0x7651FC + 0x3C), hLevel); }
    { void** f = (void**)(VT_HITMAN + 0x540); if ((u32)*f == 0x5F1030) oFirst = (First_t)PatchSlot(f, hFirst); else Log("first person question differs"); }
    { void** c = (void**)(0x764F14 + 0xB8); if ((u32)*c == 0x475DA0) oCleanup = (Void1_t)PatchSlot(c, hCleanup); else Log("record clean-up function differs"); } if (*(u32*)0x79074C == 0x60DF70 && *(u32*)0x790750 == 0x605DE0) { oShove = (Shove_t)PatchSlot((void**)0x79074C, hShove); oShoveCall = (Shove_t)PatchSlot((void**)0x790750, hShoveCall); } else Log("shove table differs"); if (*(u32*)0x78D190 == 0x4E3830) oPlanes = (Planes_t)PatchSlot((void**)0x78D190, hPlanes); else Log("camera table differs"); oSetViewport = (SetViewport_t)PatchSlot(VT_SetViewport, hSetViewport); oDrawFrame = (DrawFrame_t)PatchSlot(VT_DrawFrame, hDrawFrame);
}
extern "C" HRESULT WINAPI Proxy_DirectInput8Create(HINSTANCE h, DWORD v, REFIID r, void** o, IUnknown* u) {
    typedef HRESULT(WINAPI* F)(HINSTANCE, DWORD, REFIID, void**, IUnknown*); static F f;
    if (!f) { char p[MAX_PATH]; GetSystemDirectoryA(p, MAX_PATH); strcat_s(p, "\\dinput8.dll"); f = (F)GetProcAddress(LoadLibraryA(p), "DirectInput8Create"); }
    Install(); return f(h, v, r, o, u);
}
// ---- the level is gone: so is every person and thing in it, and the level's script file. Whatever the mod still remembers of them would point into nothing (players' report: crashes after a restart, mostly after a gunfight) ----
static void ForgetAll() { SuitsForget(); ColourForget(); g_syringeOf = 0;
    memset(g_guard, 0, sizeof g_guard); g_guards = 0; g_fights = 0; RowsForget(); memset(g_dragged, 0, sizeof g_dragged); g_danceWith = 0; g_danceFor = 0; g_acting = 0; g_vision = 0; g_scriptOf = 0; g_talkGuard = 0; g_searchBy = 0; g_searchOf = g_atGate = 0; g_gateBox = 0;
    g_nNames47 = g_owns = 0; g_ownOf = 1; memset(g_names47, 0, sizeof g_names47); memset(g_own, 0, sizeof g_own); g_guardVals = 0;      // these lie in the script file, which is unloaded
    memset(g_fall, 0, sizeof g_fall); memset(g_hurt, 0, sizeof g_hurt); memset(g_bar, 0, sizeof g_bar); memset(g_pretend, 0, sizeof g_pretend); memset(g_shove, 0, sizeof g_shove);
    memset(g_offer, 0, sizeof g_offer); memset(g_pick, 0, sizeof g_pick); memset(g_inv, 0, sizeof g_inv); memset(g_stand, 0, sizeof g_stand); memset(g_save, 0, sizeof g_save); memset(g_usual, 0, sizeof g_usual); g_usualN = 0; memset(g_hides, 0, sizeof g_hides);
    memset(g_digits, 0, sizeof g_digits); g_maskLast = 0; g_blur = 0; memset(g_hunt, 0, sizeof g_hunt); g_edge = 0; g_zoom = 0; g_pageNow = g_pageLast = g_statPage = 0; memset(g_maps, 0, sizeof g_maps); g_mapMany = false; memset(g_ui, 0, sizeof g_ui);
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, void*) {
    if (r == DLL_PROCESS_ATTACH) { g_self = h; GetModuleFileNameA(h, g_dir, MAX_PATH); *strrchr(g_dir, '\\') = 0; DisableThreadLibraryCalls(h); } if (r == DLL_PROCESS_DETACH && g_log) CrashEnd();
    return TRUE;
}
