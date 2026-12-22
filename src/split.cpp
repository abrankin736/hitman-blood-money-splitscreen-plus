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
#include <initializer_list>
typedef unsigned char u8; typedef DWORD u32;

static volatile bool g_loading; static HMODULE g_self; static char g_dir[MAX_PATH]; static FILE* g_log; static DWORD g_t0;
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
        if (!(i & 63) && !Readable(s + i, 256)) break;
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
// Test runs only (ini background=1): the game stops drawing when its window loses the focus, so it is not told.
static WNDPROC oWnd; static HWND g_wnd;
static LRESULT CALLBACK hWnd(HWND w, UINT m, WPARAM a, LPARAM b) { if ((m == WM_ACTIVATE && LOWORD(a) == WA_INACTIVE) || (m == WM_ACTIVATEAPP && !a) || m == WM_KILLFOCUS) { Log("focus lost, game not told (%x)", m); return 0; } return CallWindowProcA(oWnd, w, m, a, b); }
static void HookDevice(IDirect3DDevice9* d) {
    void** vt = *(void***)d; if (vt[17] == hPresent) return;
    D3DDEVICE_CREATION_PARAMETERS cp; if (Ini("background", 0) && SUCCEEDED(d->GetCreationParameters(&cp)) && cp.hFocusWindow && cp.hFocusWindow != g_wnd) { g_wnd = cp.hFocusWindow; oWnd = (WNDPROC)SetWindowLongA(g_wnd, GWL_WNDPROC, (LONG)hWnd); Log("window %p keeps running in the background", g_wnd); }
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
static float g_shift[3];                     // second pass: camera is moved from player 1 to player 2
static float g_xf2[12]; static bool g_own;   // player 2's own camera: 3x3 matrix and position; g_own: it is in use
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
static void __fastcall hGetXf(void* geom, void* e, float* m, float* pos) { ((GetXf_t)0x4335B0)(*(void**)((u8*)geom + 4), 0, m, pos); if (geom == g_turn) { if (g_own) { memcpy(m, g_xf2, 36); memcpy(pos, g_xf2 + 9, 12); return; } Turn(m); for (int i = 0; i < 3; i++) pos[i] += g_shift[i]; } }
static bool HookGetXf() {
    static const u8 want[] = { 0x8B, 0x49, 0x04, 0xE9 }; u8* f = (u8*)0x4E5E70; if (memcmp(f, want, 4)) return false;
    DWORD o; VirtualProtect(f, 8, PAGE_EXECUTE_READWRITE, &o); f[0] = 0xE9; *(u32*)(f + 1) = (u32)hGetXf - (u32)f - 5; VirtualProtect(f, 8, o, &o); FlushInstructionCache(GetCurrentProcess(), f, 8); return true;
}
// ---- player 2: a clone of 47 ----
static const u32 VT_HITMAN = 0x78FE8C; static DWORD g_botStart; static u8 *g_p1, *g_p2, *g_new, *g_draw; static int g_camFrames, g_spawnAt;
static void WorldPos(u8* geom, float* pos) { float m[9]; ((GetXf_t)0x4335B0)(*(void**)(geom + 4), 0, m, pos); }
static u8* GameData() { return *(u8**)0x81F83C; }
// "The current 47" is kept twice: a pointer (+0xA40) and his object id (+0xA44, m_rHitman in the guide). Both are written when a 47 is set up (0x5F995D, 0x5F9964).
struct Cur { u8* ptr; u32 ref; }; static Cur& Current() { return *(Cur*)(GameData() + 0xA40); }
static int ScanGameData(const char* when, u8* want) {      // every place the game-data block points at a 47
    u8* g = GameData(); int n = 0; if (!g) return 0;
    for (u32 o = 0; o < 0x6A00; o += 4) { if (!Readable(g + o, 4)) break; u8* v = *(u8**)(g + o); if ((u32)v < 0x10000 || ((u32)v & 3) || !Readable(v, 4) || *(u32*)v != VT_HITMAN) continue; if (!want || v == want) { Log("  %s: game data +%lx -> 47 %p", when, o, v); n++; if (!g_p1) g_p1 = v; } }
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
        if (strstr(name, "ZPostFilterAnimEvent")) { for (int o = 0x8C; o <= 0xA8; o += 4) if (!*(u32*)(eb[j] + o)) *(u32*)(eb[j] + o) = *(u32*)(ea[i] + o); Log("    tables shared with player 1"); }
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
static u8 *g_grp1, *g_grp2;
static void Attachments(u8* p1, u8* p2, u8* g1, u8* g2) {       // every frame: cheap unless a list names something of player 1's
    u8 *a = *(u8**)(p1 + 0x84), *b = *(u8**)(p2 + 0x84); if (!a || !b || a == b) return; static u32 seen[2] = { 99, 99 };
    for (int list = 0; list < 2; list++) { u32* cnt = (u32*)(b + (list ? 0x314 : 0x14)); u32 step = list ? 4 : 0x38; u8* e = b + (list ? 0x318 : 0x18); if (*cnt > (list ? 64u : 12u)) continue;
        bool log = *cnt != seen[list]; if (log) Log("attachments list %d: player 1 %d, player 2 %d (frame %d)", list, *(u32*)(a + (list ? 0x314 : 0x14)), *cnt, g_frame); if (!*cnt) { seen[list] = 0; continue; }
        u8 *t0[64], *t1[64]; int n0 = Tree(g1, t0, 64), n1 = Tree(g2, t1, 64);
        for (u32 i = 0; i < *cnt;) { u32* id = (u32*)(e + i * step); bool mine; u32 to = Counterpart(*id, t0, n0, t1, n1, &mine); u8* bs = BaseOf(*id); u8* g = bs ? *(u8**)(bs + 0x60) : 0;
            if (log || mine) Log("  %x %s '%s'%s -> %x", *id, g ? ClassName(g) : "-", g ? GeomName(g) : "-", mine ? " is player 1's" : "", to);
            if (!mine || !Ini("attach", 1)) { i++; continue; } if (to) { *id = to; i++; } else { --*cnt; memmove(e + i * step, e + *cnt * step, step); } }
        seen[list] = *cnt; }
}
static u8* TieIn(u8* grp) { u8* t[64]; int n = Tree(grp, t, 64); for (int i = 0; i < n; i++) { u8* o = *(u8**)(t[i] + 0x60); if (o && *(u32*)o == 0x7818CC) return o; } return 0; }
static void Hex(const char* what, u8* p, int from, int to) { for (int i = from; i < to; i += 32) { char l[200]; int k = sprintf_s(l, "%s +%03x:", what, i); for (int j = i; j < i + 32 && j < to; j += 4) k += sprintf_s(l + k, sizeof l - k, " %8lx", *(u32*)(p + j)); Log("%s", l); } }
static void TieDump(const char* who, u8* tie, u8* body) {
    if (!tie) { Log("%s: no tie", who); return; } Log("%s tie %p stage %d prim %lx", who, tie, tie[0xE], *(u32*)(*(u8**)(tie + 4) + 0x68)); Hex("tie", tie, 0, 0xB4); Hex("tie base", *(u8**)(tie + 4), 0, 0x74);
    u8* d = *(u8**)(tie + 0xAC); if (d) { Hex("block", d, 0, 0x40); u8* e = *(u8**)(tie + 0x58); if (e) { Log("positions table %p = block +%lx", e, (u32)(e - d)); Hex("positions", e, 0, 16 * min(4, *(int*)(tie + 0x18))); } }
    u8* a = *(u8**)(body + 0x84); if (a) { Hex("attach", a, 0, 0x60); Hex("attach", a, 0x300, 0x3A0); }
}
// ---- player 2's tie ----
// Field names follow the Open Blood Money sources (cloth.h, physicslinkage.h); in the PC game the cloth fields sit 4 bytes later.
// A cloth keeps its state in a data block with room for one wearer, and hangs on the body through ZPhysicsLinkage events whose copy comes out empty.
static u8* Mirror(u8* base, u8** t0, u8** t1, int n) { for (int i = 0; i < n; i++) if (t0[i] == base) return t1[i]; return 0; }
static u8* Linkage(u8* geom) { u8* ev[64]; int n = Events(geom, ev, 64); for (int i = 0; i < n; i++) if (*(u32*)ev[i] == 0x78143C) return ev[i]; return 0; }
static struct { u8 *a, *geom; } g_links[8]; static int g_nLinks;      // player 1's linkage event, player 2's part that needs one
static bool GiveTie(u8* pg, u8* grp, u8* p1, u8* p2) {       // after the group is copied, before it is set up
    u8 *t0[64], *t1[64]; int n = Tree(pg, t0, 64), n1 = Tree(grp, t1, 64); u8 *a = TieIn(pg), *b = TieIn(grp);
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
static void TieStarted(u8* grp, u8* p2) {       // after setup and start: the wearer is player 2, hung exactly as on player 1
    u8* b = TieIn(grp); if (!b) return; *(u32*)(b + 0x7C) = IdOf(*(u8**)(p2 + 4)); *(u8**)(b + 0x80) = grp;
    typedef void*(__cdecl* Mgr_t)(); typedef u8*(__fastcall* Find_t)(void*, void*, const char*); typedef u8*(__cdecl* Create_t)(u8*); typedef void(__fastcall* Put_t)(void*, void*, u8*); typedef void(__cdecl* Begin_t)(u8*); typedef void(__fastcall* Void_t)(void*, void*);
    for (int i = 0; i < g_nLinks; i++) {                 // the game's own "add event" (0x4E8030), with the owner filled in before the event starts
        u8 *a = g_links[i].a, *geom = g_links[i].geom, *kind = ((Find_t)0x4613F0)(((Mgr_t)0x4E0B00)(), 0, "ZGEOM_PhysicsLinkage"), *e = kind ? (*(Create_t*)(kind + 0x38))(kind) : 0; if (!e) { Log("  no linkage event made"); continue; }
        (*(Put_t**)geom)[0x10C / 4](geom, 0, e); *(u32*)(e + 0x6C) = IdOf(*(u8**)(p2 + 4)); *(u32*)(e + 0x70) = *(u32*)(a + 0x70); ((Begin_t)0x4E08D0)(e); int st = e[0x68]; if (!(st & 0x10)) (*(Void_t**)e)[0x44 / 4](e, 0);
        Log("  linkage on '%s': player 1 bone %d status %x, player 2 bone %d status %x then %x", GeomName(geom), *(short*)(a + 0x30), a[0x68], *(short*)(e + 0x30), st, e[0x68]); memcpy(e + 0x34, a + 0x34, 0x30); *(u32*)(e + 0x70) = 0; }
    TieDump("player 2", b, p2);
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
    Log("player 2's helpers naming player 1: %d%s", found, found && fix ? ", corrected" : "");
}
static void* __fastcall NoTie(void*, void*, void*, const char*, int) { return 0; }
static void Spawn() {
    ScanGameData("before", 0); if (!g_p1) { Log("no 47 found"); return; }
    u8* g = GameData(); static u32 snap[0x1A80]; memcpy(snap, g, sizeof snap);
    typedef void*(__fastcall* Parent_t)(void*, void*); void* parent = ((Parent_t)0x4326B0)(*(void**)(g_p1 + 4), 0);
    float m[9], pos[3], w[3]; ((GetXf_t)0x4E5370)(g_p1, 0, m, pos); WorldPos(g_p1, w);
    Cur was = Current(); Log("current 47 %p, id %lx", was.ptr, was.ref);
    Log("47 %p parent %p %s local %.0f %.0f %.0f world %.0f %.0f %.0f", g_p1, parent, parent ? ClassName(parent) : "-", pos[0], pos[1], pos[2], w[0], w[1], w[2]);
    // The engine has four player slots (game data +0xA20); a 47 registers himself in the one named by his player number (+0x408).
    if (!parent) return; u8* pg = (u8*)parent; void* top = ((Parent_t)0x4326B0)(*(void**)(pg + 4), 0); void* under = parent;
    Log("player number %d, group's parent %p %s", *(int*)(g_p1 + 0x408), top, top ? ClassName(top) : "-"); ListGroup("player 1's group", pg);
    typedef u8*(__fastcall* Create_t)(void*, void*, void*, const char*, int); typedef bool(__fastcall* Init_t)(void*, void*);
    typedef void(__fastcall* SetXf_t)(void*, void*, float*, float*); typedef void(__fastcall* Start_t)(void*, void*);
    // 47 is moved by moving the group he sits in ("Hero"), so copy the whole group: that brings a 47, his tie and his collision planes.
    // Leave out the tie (a cloth simulation): its data only comes from the mission file, and copying it breaks player 1's own tie (crash at 0x473530).
    void** tieCreate = (void**)(0x7818CC + 100 * 4); bool noTie = Ini("notie", 0) && *tieCreate == (void*)0x4E5B30; if (noTie) PatchSlot(tieCreate, NoTie);
    u8* grp = (*(Create_t**)pg)[100](pg, 0, top, "Hero2", 1); if (noTie) PatchSlot(tieCreate, (void*)0x4E5B30);
    if (!grp) { Log("no group"); return; }
    ListGroup("player 2's group", grp); u8* c = 0;
    typedef void(__fastcall* Next_t)(void*, void*, u8**); for (u8* it = *(u8**)(grp + 4); it && !c; (*(Next_t**)grp)[0x80 / 4](grp, 0, &it)) { u8* o = *(u8**)(it + 0x60); if (o && *(u32*)o == VT_HITMAN) c = o; }
    if (!c || c == g_p1) { Log("no 47 in the copied group"); return; }
    if (Ini("flag1000", 1)) {      // copies lose flag 0x1000, which the collision parts and 47 himself carry
        typedef void(__fastcall* Flags_t)(void*, void*, u32, u32); u8 *i0 = *(u8**)(pg + 4), *i1 = *(u8**)(grp + 4); int n = 0;
        while (i0 && i1) { u8* o0 = *(u8**)(i0 + 0x60); if (noTie && o0 && *(u32*)o0 == 0x7818CC) { (*(Next_t**)pg)[0x80 / 4](pg, 0, &i0); continue; }
            if ((*(u32*)(i0 + 0x3C) & 0x1000) && !(*(u32*)(i1 + 0x3C) & 0x1000)) { ((Flags_t)0x434030)(i1, 0, 0x1000, 0); n++; } (*(Next_t**)pg)[0x80 / 4](pg, 0, &i0); (*(Next_t**)grp)[0x80 / 4](grp, 0, &i1); }
        Log("flag 0x1000 restored on %d parts", n);
    }
    // Without its data the copied tie must stay inactive: mark it as already set up.
    bool tied = !noTie && GiveTie(pg, grp, g_p1, c); if (!tied) for (u8* it = *(u8**)(grp + 4); it; (*(Next_t**)grp)[0x80 / 4](grp, 0, &it)) { u8* o = *(u8**)(it + 0x60); const char* n = o ? ClassName(o) : 0; if (!n) continue;
        bool tie = strstr(n, "ZTie@") != 0; if (tie) o[0xE] = 5;
        if ((tie || !strncmp(GeomName(o), "Tie", 3)) && Ini("hidetie", 1)) { typedef void(__fastcall* Flags_t)(void*, void*, u32, u32); ((Flags_t)0x434030)(it, 0, 0x1000, 0); Log("%s hidden", GeomName(o)); } }
    *(int*)(c + 0x408) = 1; g_new = c;
    // The scene loader calls slot 0xC (0x5268D0) before setup; it makes the movement handlers. Copies miss it, so do the same two calls here.
    typedef void(__fastcall* Int_t)(void*, void*, int); typedef void(__fastcall* Void_t)(void*, void*);
    (*(Int_t**)c)[0x3BC / 4](c, 0, 0); (*(Void_t**)c)[0x614 / 4](c, 0);
    Log("handlers made: highest %d, %p %p %p", *(int*)(c + 0x658), *(void**)(c + 0x5D4), *(void**)(c + 0x5D8), *(void**)(c + 0x5EC));
    MatchEvents(g_p1, c);
    float gp[3]; ((GetXf_t)0x4335B0)(*(void**)(pg + 4), 0, m, gp); gp[0] += Ini("dx", 100); gp[2] += Ini("dz", 0); ((GetXf_t)0x4E5E40)(top, 0, m, gp);
    (*(SetXf_t**)grp)[37](grp, 0, m, gp); bool ok = (*(Init_t**)grp)[16](grp, 0);
    WorldPos(c, w); Log("setup returned %d, 47 stage %d, camera %p, at %.0f %.0f %.0f", ok, c[0xE], *(void**)(c + 0xB50), w[0], w[1], w[2]); ScanGameData("after setup", 0); if (!ok) return;
    g_grp1 = pg; g_grp2 = grp; if (Ini("tiedump", 0)) { TieDump("player 1", TieIn(pg), g_p1); TieDump("player 2", TieIn(grp), c); if (Ini("tiedump", 0) == 2) Log("DONE"); }
    // Borrowed camera until he has his own. After setup, not before: setup points the linked camera at its new owner.
    if (!*(void**)(c + 0xB50)) *(void**)(c + 0xB50) = *(void**)(g_p1 + 0xB50);
    (*(Start_t**)grp)[23](grp, 0); (*(Start_t**)c)[23](c, 0); Log("started"); if (tied) TieStarted(grp, c); Owners(g_p1, c, Ini("owners", 1) != 0); ListGroup("player 1 now", pg); ListGroup("player 2 now", grp);
    int fixed = 0; for (u32 i = 0; i < 0x1A80; i++) if (((u32*)g)[i] == (u32)c && snap[i] == (u32)g_p1) { ((u32*)g)[i] = snap[i]; Log("  game data +%lx given back to player 1", i * 4); fixed++; }
    if (Current().ref != was.ref) { Log("  current id %lx given back: %lx", Current().ref, was.ref); Current() = was; }
    WorldPos(c, w); Log("player 2 at %.0f %.0f %.0f, %d pointers given back", w[0], w[1], w[2], fixed); g_p2 = c; g_botStart = GetTickCount() - Ini("botskip", 0) * 1000; Log("may be controlled (+0x779): player 1 %d, player 2 %d", g_p1[0x779], c[0x779]);
}
typedef void(__fastcall* RenderFrame_t)(void*, void*); static RenderFrame_t oRenderFrame; static void** VT_RenderFrame = (void**)(0x7628EC + 44 * 4);   // ZRenderWintelD3D[44], before the frame is built
static void TrySpawn() { __try { Spawn(); } __except (1) { Log("spawn failed with an exception"); } }
static void PlayerLine(float* a, float* b, bool focus); static void BotMeasure(); extern int g_bot; static void TestOrders();
static void __fastcall hRenderFrame(void* t, void* e) {
    if (g_spawnAt && g_camFrames >= g_spawnAt) { u8* g = GameData(); u8* now = g ? *(u8**)(g + 0xA40) : 0; if (now && Readable(now, 4) && *(u32*)now == VT_HITMAN) { g_spawnAt = 0; g_p1 = now; TrySpawn(); } } TestOrders();
    if (g_p2) Attachments(g_p1, g_p2, g_grp1, g_grp2);
    if (g_p2 && g_bot == 2) BotMeasure();
    if (g_p2) { static DWORD lt; if (GetTickCount() - lt > 1000) { lt = GetTickCount(); float a[3], b[3]; WorldPos(g_p1, a); WorldPos(g_p2, b); DWORD fp = 0; GetWindowThreadProcessId(GetForegroundWindow(), &fp);
        PlayerLine(a, b, fp == GetCurrentProcessId()); } }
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
    Log("   pass %d, record %p (player 1 %p, player 2 %p)", g_turn ? 2 : 1, entry, EntryOf(g_p1), EntryOf(g_p2));
    __try { Lists("player 1", g_p1); Lists("player 2", g_p2); } __except (1) { Log("   lists unreadable"); }
    u8* b = *(u8**)(entry + 0x8C); if (Readable(b, 0x70)) { u8* g = *(u8**)(b + 0x60); Log("   belongs to %p %s '%s'", g, g ? ClassName(g) : "-", g ? GeomName(g) : "-"); }
    for (int i = 0; i < 400; i++) { if (!Readable(sp + i, 4)) break; u8* c = (u8*)sp[i]; if ((u32)c < 0x10000 || ((u32)c & 3) || !Readable(c, 0x190)) continue; u8* q = *(u8**)(c + 8); if ((u32)q < 0x10000 || ((u32)q & 3) || !Readable(q, 0x60) || *(u8**)(q + 0xC) != entry) continue;
        u32* w = (u32*)q; Log("   context %p part %p %s light index %x pass %x", c, q, ClassName(q), *(u32*)(c + 0x180), *(u32*)(c + 0x174)); for (int k = 0; k < 24; k += 8) Log("     +%02x: %x %x %x %x  %x %x %x %x", k * 4, w[k], w[k+1], w[k+2], w[k+3], w[k+4], w[k+5], w[k+6], w[k+7]); return; }
}
static LONG CALLBACK Recorder(EXCEPTION_POINTERS* x) {
    u32 c = x->ExceptionRecord->ExceptionCode, a = x->ContextRecord->Eip; static u32 seen[64]; static int ns; bool game = a >= 0x401000 && a < 0x750000;
    if (c == EXCEPTION_BREAKPOINT && game) { int i = 0; while (i < ns && seen[i] != a) i++; if (i == ns && ns < 64) { seen[ns++] = a; Log("engine check failed at %lx", a); LogStack((void*)x->ContextRecord->Esp);
        u32* o = (u32*)x->ContextRecord->Ecx; if (Readable(o, 64)) { const char* n = Readable((void*)o[0], 4) ? ClassName(o) : 0; if (a == 0x473530) DrawnPart((u32*)x->ContextRecord->Esp, (u8*)o); Log("   ecx %p %s: %x %x %x %x  %x %x %x %x  %x %x %x %x", o, n ? n : "-", o[0], o[1], o[2], o[3], o[4], o[5], o[6], o[7], o[8], o[9], o[10], o[11]); for (int k = 0; k < 12; k++) if (o[k] > 0x10000 && !(o[k] & 3) && Readable((void*)o[k], 8) && Readable(*(void**)o[k], 4)) { n = ClassName((void*)o[k]); if (n) Log("     +%x -> %s", k * 4, n); } } } x->ContextRecord->Eip++; return EXCEPTION_CONTINUE_EXECUTION; }
    static int left = 6; if ((c == EXCEPTION_ACCESS_VIOLATION || c == EXCEPTION_ILLEGAL_INSTRUCTION || c == EXCEPTION_STACK_OVERFLOW) && left > 0) { left--; Log("exception %lx at %lx, address %lx, ecx %lx esi %lx", c, a, x->ExceptionRecord->NumberParameters > 1 ? (u32)x->ExceptionRecord->ExceptionInformation[1] : 0, x->ContextRecord->Ecx, x->ContextRecord->Esi); if (g_new && !g_p2) Log("  during setup of player 2, stage %d", g_new[0xE]);
        if (c != EXCEPTION_STACK_OVERFLOW) { LogStack((void*)x->ContextRecord->Esp); if (a >= 0x527520 && a < 0x527800) LogStack((void*)(x->ContextRecord->Esp + 0x10000)); } }
    return EXCEPTION_CONTINUE_SEARCH;
}
// ---- input per player ----
// 47's movement code works on "the current 47" (game data +0xA40), so player 2 is made current while his own update runs, and stick reads made during it are his.
static int g_player = 1; int g_bot; static volatile LONG g_lastUpd; static int g_updates[3];
#include "pads.h"
typedef float(__fastcall* Axis_t)(void*, void*); static Axis_t oAxis;      // 0x44B0D0: value of a named action, handle = { name, .. }
typedef bool(__fastcall* Button_t)(void*, void*); static Button_t oButton; // 0x44B020: is a named action happening
static float __fastcall hAxis(void* h, void* e) {
    if (!g_p2) return oAxis(h, e); const char* n = *(const char**)h; Pad& p = PadOf(g_player); float v = 0;
    if (g_player == 1 && g_bot < 2) { v = oAxis(h, e); if (!strncmp(n, "Stick", 5)) v = 0; }      // the game would let any pad drive player 1
    float q; return p.on && PadAxis(p, n, &q) && q != 0 ? q : v;
}
static bool __fastcall hButton(void* h, void* e) {
    if (!g_p2) { const char* c = *(const char**)h; static int skip = Ini("skip", 0); if (skip && Readable(c, 16) && !strncmp(c, "DropCutSequence", 15)) return true; return oButton(h, e); }
    const char* n = *(const char**)h; Pad& p = PadOf(g_player);
    bool v = g_player == 1 && g_bot < 2 ? oButton(h, e) : false; if (g_player == 1 && !strcmp(n, "IngameMenu")) { Pad& q = PadOf(2); v = v || (q.on && PadButton(q, n)); } return v || (p.on && PadButton(p, n));
}
// ---- player 2's own camera ----
// 47's camera is one event object (47+0xB50) with eight camera modes of fixed size hanging off it. Player 2 gets a second set of
// their contents, put in place only while his camera or his 47 is being updated, with him as the current 47.
static const struct { u32 at, size; } MODES[] = { { 0x9C, 0x84 }, { 0xA0, 0x24 }, { 0xA4, 0x1D0 }, { 0xA8, 0x64 }, { 0xAC, 0x38 }, { 0xB0, 0x1D0 }, { 0xB4, 0xD4 }, { 0xB8, 0x80 } };
static const u32 CAM_FROM = 0x28, CAM_SIZE = 0x14C; static u8 g_camState[2][0x1000]; static bool g_camReady; static u8* g_cam;
static u32 CamCopy(u8* buf, bool save) {
    u32 n = 0; auto move = [&](u8* at, u32 size) { if (save) memcpy(buf + n, at, size); else memcpy(at, buf + n, size); n += size; };
    if (!save) { move(g_cam + CAM_FROM, CAM_SIZE - CAM_FROM); } else move(g_cam + CAM_FROM, CAM_SIZE - CAM_FROM);
    for (auto& m : MODES) { u8* o = *(u8**)(g_cam + m.at); if (o) move(o, m.size); } return n;
}
static void SetXf(u8* geom, float* x) { typedef void(__fastcall* F)(void*, void*, float*, float*); (*(F**)geom)[0x9C / 4](geom, 0, x, x + 9); }
static int g_depth; static float g_xf1[12]; static Cur g_wasCur;
static void EnterP2() {
    if (g_depth++) return; Cur& cur = Current(); g_wasCur = cur; cur.ptr = g_p2; cur.ref = IdOf(*(u8**)(g_p2 + 4)); g_player = 2; if (!g_camReady) return;
    u8* geom = *(u8**)(g_cam + 0x24); ((GetXf_t)0x4335B0)(*(void**)(geom + 4), 0, g_xf1, g_xf1 + 9); CamCopy(g_camState[0], true); CamCopy(g_camState[1], false); SetXf(geom, g_xf2);
}
static void LeaveP2() {
    if (--g_depth) return; Cur& cur = Current(); if (cur.ptr == g_p2) cur = g_wasCur; g_player = 1; if (!g_camReady) return;
    u8* geom = *(u8**)(g_cam + 0x24); ((GetXf_t)0x4335B0)(*(void**)(geom + 4), 0, g_xf2, g_xf2 + 9); CamCopy(g_camState[1], true); CamCopy(g_camState[0], false); SetXf(geom, g_xf1);
}
static void StartCam2() {      // player 2 starts with a copy of player 1's camera, moved to him
    g_cam = *(u8**)(g_p1 + 0xB50); if (!g_cam || *(u32*)g_cam != 0x78C99C) { Log("camera object is not the expected kind, player 2 shares player 1's"); return; }
    u8* geom = *(u8**)(g_cam + 0x24); if (!geom) return; ((GetXf_t)0x4335B0)(*(void**)(geom + 4), 0, g_xf2, g_xf2 + 9);
    float a[3], b[3]; WorldPos(g_p1, a); WorldPos(g_p2, b); for (int i = 0; i < 3; i++) g_xf2[9 + i] += b[i] - a[i];
    u32 n = CamCopy(g_camState[1], true); u32 me = IdOf(*(u8**)(g_p1 + 4)), him = IdOf(*(u8**)(g_p2 + 4)); int set = 0;
    for (u32 o = 0x34; o <= 0x3C; o += 4) { u32* f = (u32*)(g_camState[1] + o - CAM_FROM); if (*f == me) { *f = him; set++; Log("camera follows (+%lx) %lx, player 2's now follows %lx", o, me, him); } }      // m_rFollowGeom
    if (!set) Log("camera names nobody to follow (%lx %lx %lx), it uses the current 47", *(u32*)(g_cam + 0x34), *(u32*)(g_cam + 0x38), *(u32*)(g_cam + 0x3C)); g_camReady = g_own = true; Log("player 2 has his own camera: %lu bytes of state, mode %d", n, *(int*)(g_cam + 0xD0));
}
// ---- which of player 2's functions does the game call while player 1 is current? (outside=1) ----
// Player 2 gets a private copy of the function table whose entries count such calls and then run the original.
static const int SLOTS = 0x6A0 / 4; static u32 g_outCount[SLOTS], g_outFrom[SLOTS]; static u32 g_vtCopy[SLOTS + 1];
static void WatchOutside(u8* c) {
    u32* vt = *(u32**)c; u8* code = (u8*)VirtualAlloc(0, SLOTS * 48, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); g_vtCopy[0] = vt[-1];
    for (int i = 0; i < SLOTS; i++) {
        g_vtCopy[i + 1] = vt[i]; if (vt[i] < 0x401000 || vt[i] >= 0x751000) continue; u8* p = code + i * 48; int n = 0;
        auto b = [&](std::initializer_list<int> l) { for (int x : l) p[n++] = (u8)x; }; auto d = [&](u32 v) { *(u32*)(p + n) = v; n += 4; };
        b({ 0x83, 0x3D }); d((u32)&g_player); b({ 2, 0x74, 15 });                                  // cmp [g_player],2 ; je original
        b({ 0x8B, 0x04, 0x24, 0xA3 }); d((u32)&g_outFrom[i]); b({ 0xFF, 0x05 }); d((u32)&g_outCount[i]); b({ 0x90 });   // eax = caller ; store ; count
        b({ 0xE9 }); d(vt[i] - (u32)(p + n + 4)); }
    for (int i = 0; i < SLOTS; i++) if (vt[i] >= 0x401000 && vt[i] < 0x751000) g_vtCopy[i + 1] = (u32)(code + i * 48);
    FlushInstructionCache(GetCurrentProcess(), code, SLOTS * 48); *(u32**)c = g_vtCopy + 1; Log("watching player 2's functions");
}
static void OutsideReport() { static DWORD at; if (GetTickCount() - at < 5000) return; at = GetTickCount(); u32* vt = (u32*)VT_HITMAN; for (int i = 0; i < SLOTS; i++) if (g_outCount[i]) { Log("  outside: slot %x (%lx) %lu times, last from %lx", i * 4, vt[i], g_outCount[i], g_outFrom[i]); g_outCount[i] = 0; } }
typedef void(__fastcall* Update_t)(void*, void*); static Update_t oUpdate, oCamUpdate;    // ZHitman3 slot 0x15C; ZHM3Camera slot 0x6C; both every frame
static void __fastcall hCamUpdate(void* t, void* e) {
    oCamUpdate(t, e); if (!g_camReady || t != g_cam || g_depth) return;
    g_updates[0]++; EnterP2(); oCamUpdate(t, e); LeaveP2();
}
static void __fastcall hUpdate(void* t, void* e) {
    if (t == g_p1) { g_lastUpd = g_frame; g_updates[1]++; }
    if (!g_p2 || t != g_p2) { oUpdate(t, e); return; }
    if (!g_cam && Ini("owncam", 1)) { StartCam2(); if (Ini("outside", 0)) WatchOutside(g_p2); } if (*(u32**)g_p2 == g_vtCopy + 1) OutsideReport(); g_updates[2]++; EnterP2(); oUpdate(t, e); LeaveP2();
}
// ---- the level ends: let go of both 47s before the game deletes them ----
static bool g_two; static int g_side; static int g_huds[3];      // g_two: this frame shows two views; g_side: whose view is being drawn
static void LetGo(const char* why) {
    Log("%s: letting go of player 1 %p and player 2 %p", why, g_p1, g_p2);
    g_p1 = g_p2 = g_new = g_cam = g_grp1 = g_grp2 = 0; g_camReady = g_own = g_two = false; g_turn = 0; g_nLinks = 0; g_side = 0; g_depth = 0; g_player = 1; g_camFrames = 0; g_spawnAt = Ini("spawn", 0);
}
typedef void(__fastcall* Void1_t)(void*, void*); static Void1_t oSceneChange;      // ZEngineDataBase slot 0x98 (ControlSceneChange), every frame; +0x24 = scene: [0] change wanted, [1] loaded, [2..] name
static void __fastcall hSceneChange(void* t, void* e) { u8* sc = *(u8**)((u8*)t + 0x24); if (sc && sc[0]) { g_loading = true; Log("level change: loaded %d, next '%.60s'", sc[1], (char*)sc + 2); LetGo("level change"); } oSceneChange(t, e); }
// ---- everything that happens to player 2 from outside (hits, bites, orders) must find him, not player 1, as the current 47 ----
typedef int(__fastcall* Command_t)(void*, void*, u32, void*); static Command_t oCommand;      // ZHitman3 slot 0x164 (ClassCommand)
static float Health(u8* p) { float m = *(float*)(p + 0xFA8); return m > 0 ? *(float*)(p + 0xFA4) * 100 / m : 0; }
static int __fastcall hCommand(void* t, void* e, u32 msg, void* data) {
    if (!g_p2 || t != g_p2 || g_depth) return oCommand(t, e, msg, data);
    float h = Health(g_p2); EnterP2(); int r = oCommand(t, e, msg, data); LeaveP2(); if (g_p2 && Health(g_p2) != h) Log("player 2 was hurt: health %.0f -> %.0f, state %d", h, Health(g_p2), (*(int(__fastcall***)(void*, void*))g_p2)[0x5A4 / 4](g_p2, 0)); return r;
}
// ---- on-screen display ----
// It is laid out for the whole screen, but each player sees the middle half of his picture: move it inwards while it is drawn, and show each player his own health and compass.
typedef bool(__fastcall* Hud_t)(void*, void*, void*, void*); static Hud_t oHud;      // ZOSD slot 0xE0 (DrawBufferViewUpdate)
static bool __fastcall hHud(void* t, void* e, void* buf, void* cam) {
    u8* o = (u8*)t; g_huds[g_side < 3 ? g_side : 0]++; static bool wide = true; int W = *(int*)(*(u8**)0x81F820 + 0x84); bool two = g_two && g_side;
    if (wide == two) { wide = !two; for (int k : { 0x54, 0x58 }) if (u8* text = *(u8**)(o + k)) { typedef void(__fastcall* Width_t)(void*, void*, int); (*(Width_t**)text)[0x25C / 4](text, 0, two ? W / 2 - 96 : W - 48); } }      // subtitles
    if (!two) return oHud(t, e, buf, cam);
    u8* who = g_side == 2 ? g_p2 : g_p1; if (g_side == 2) ((Void1_t)0x661140)(o, 0);      // compass: reads the camera, which is player 2's during his view
    ((void(__fastcall*)(void*, void*, int))0x661860)(o, 0, (int)max(0.0f, Health(who)));
    static const int LEFT[] = { 0x40, 0x394, 0x3A0, 0x42C, 0x1B0, 0x1C4, 0x1D8, 0x1EC }, RIGHT[] = { 0x80, 0x8C, 0x10C, 0x118, 0x124, 0x130, 0x144, 0x150 }; float keep[16]; int n = 0;
    for (int k : LEFT) { keep[n++] = *(float*)(o + k); *(float*)(o + k) += W / 4; } for (int k : RIGHT) { keep[n++] = *(float*)(o + k); *(float*)(o + k) -= W / 4; }
    u8 weapon = o[0x1A]; if (g_side == 2) o[0x1A] = 0;      // the weapon box only knows player 1's weapon so far
    bool r = oHud(t, e, buf, cam); o[0x1A] = weapon; n = 0; for (int k : LEFT) *(float*)(o + k) = keep[n++]; for (int k : RIGHT) *(float*)(o + k) = keep[n++]; return r;
}
// ---- test orders (ini: kill=seconds after player 2 appears, restart=seconds) ----
static void TestOrders() {
    static int kill = Ini("kill", 0), restart = Ini("restart", 0), times = Ini("restarts", 1); if (!g_p2 || (!kill && !restart)) return; int s = (int)(GetTickCount() - g_botStart) / 1000;
    if (kill && s >= kill) { kill = 0; Log("test: player 2 is told to die"); (*(Command_t**)g_p2)[0x164 / 4](g_p2, 0, *(unsigned short*)(g_p2 + 0xF80), 0); }
    if (restart && times && s >= restart) { times--; u8* en = *(u8**)(*(u8**)0x81F820 + 0xB8); u8* sc = *(u8**)(en + 0x24); Log("test: level restarts ('%.60s')", (char*)sc + 2); *(int*)(en + 0xB8) = 2; sc[0] = 1; }
}
static bool Detour(u32 at, const u8* want, int n, void* to, void** old) {      // whole instructions without relative jumps only
    u8* f = (u8*)at; if (memcmp(f, want, n)) return false; u8* tr = (u8*)VirtualAlloc(0, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); memcpy(tr, f, n); tr[n] = 0xE9; *(u32*)(tr + n + 1) = (u32)f + n - (u32)(tr + n + 5); *old = tr;
    DWORD o; VirtualProtect(f, n, PAGE_EXECUTE_READWRITE, &o); f[0] = 0xE9; *(u32*)(f + 1) = (u32)to - at - 5; memset(f + 5, 0x90, n - 5); VirtualProtect(f, n, o, &o); FlushInstructionCache(GetCurrentProcess(), f, n); return true;
}
static bool HookInput() {
    static const u8 ax[] = { 0x51, 0x56, 0x57, 0x8B, 0xF9 }, bt[] = { 0x56, 0x57, 0x8B, 0xF9, 0x8B, 0x0D, 0xC4, 0xBA, 0x8A, 0x00 }; void **slot = (void**)(VT_HITMAN + 0x15C), **cam = (void**)(0x78C99C + 0x6C);
    if ((u32)*slot != 0x6044B0 || (u32)*cam != 0x5DE990) return false; PadsInit();
    if (!Detour(0x44B0D0, ax, 5, hAxis, (void**)&oAxis) || !Detour(0x44B020, bt, 10, hButton, (void**)&oButton)) return false;
    void **sc = (void**)(0x75FD34 + 0x98), **cmd = (void**)(VT_HITMAN + 0x164), **hud = (void**)(0x79EFE4 + 0xE0);
    if ((u32)*sc == 0x45E320 && (u32)*cmd == 0x600760 && (u32)*hud == 0x661BB0) { oSceneChange = (Void1_t)PatchSlot(sc, hSceneChange); oCommand = (Command_t)PatchSlot(cmd, hCommand); oHud = (Hud_t)PatchSlot(hud, hHud); } else Log("level change, message or display function differs");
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
static bool PatchCall(u32 at, u32 want, void* to) { u8* c = (u8*)at; if (c[0] != 0xE8 || *(int*)(c + 1) + at + 5 != want) return false; DWORD o; VirtualProtect(c, 5, PAGE_EXECUTE_READWRITE, &o); *(int*)(c + 1) = (int)to - (int)(at + 5); VirtualProtect(c, 5, o, &o); FlushInstructionCache(GetCurrentProcess(), c, 5); return true; }
static int State(u8* p) { typedef int(__fastcall* F)(void*, void*); return (*(F**)p)[0x5A4 / 4](p, 0); }      // what the movement code says he is doing
static void MashPos(int player, float* pos) { WorldPos(player == 1 ? g_p1 : g_p2, pos); } static int MashState(int player) { return State(player == 1 ? g_p1 : g_p2); }
static float Heading(float* x) { return atan2f(x[6], x[8]) * 57.29578f; }
static void PlayerLine(float* a, float* b, bool focus) {
    float c[12] = { 0 }; if (g_cam) ((GetXf_t)0x4335B0)(*(void**)(*(u8**)(g_cam + 0x24) + 4), 0, c, c + 9);
    auto far_ = [](float* p, float* q) { float x = p[0] - q[0], y = p[1] - q[1], z = p[2] - q[2]; return sqrtf(x * x + y * y + z * z); };
    float d11 = far_(c + 9, a), d22 = far_(g_xf2 + 9, b); if (g_camReady) Log("cameras: 1 is %.0f from p1, 2 is %.0f from p2, %.0f apart%s", d11, d22, far_(c + 9, g_xf2 + 9), d11 > 600 || d22 > 600 || (far_(a, b) > 100 && far_(c + 9, g_xf2 + 9) < 20) ? "  WRONG TARGET" : "");
    if (Current().ref != IdOf(*(u8**)(Current().ptr + 4))) Log("WRONG TARGET: current 47 %p is not id %lx", Current().ptr, Current().ref);
    Log("p1 %.0f %.0f %.0f state %d view %.0f mode %d | p2 %.0f %.0f %.0f state %d view %.0f mode %d | %s | updates cam %d p1 %d p2 %d%s", a[0], a[1], a[2], State(g_p1), Heading(c), g_cam ? *(int*)(g_cam + 0xD0) : -1,
        b[0], b[1], b[2], State(g_p2), Heading(g_xf2), *(int*)(g_camState[1] + 0xD0 - CAM_FROM), BotStep(), g_updates[0], g_updates[1], g_updates[2], focus ? "" : " NOT IN FOCUS"); memset(g_updates, 0, sizeof g_updates);
}
// Bot steps, measured: how far he went to the right / forwards on his own screen, and how his camera turned (right, up). Camera matrix rows: forwards, up, right.
static void BotMeasure() {
    if (!g_cam) return;
    static int last[3] = { -1, -1, -1 }; static float at[3][3], cam[3][12];
    for (int p = 1; p <= 2; p++) { int s = BotIndex(p); if (s == last[p]) continue; float now[3], c[12]; WorldPos(p == 1 ? g_p1 : g_p2, now); if (p == 2) memcpy(c, g_xf2, 48); else { if (!g_cam) return; ((GetXf_t)0x4335B0)(*(void**)(*(u8**)(g_cam + 0x24) + 4), 0, c, c + 9); }
        if (last[p] >= 0) { float* m = cam[p]; float d[3] = { now[0] - at[p][0], now[1] - at[p][1], now[2] - at[p][2] }; auto dot = [](float* a, float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
            Log("bot p%d %-12s went right %.0f forward %.0f, camera turned right %.0f up %.0f", p, BOT[last[p]].name, dot(d, m + 6), dot(d, m), 57.3f * asinf(max(-1.0f, min(1.0f, dot(c, m + 6)))), 57.3f * (asinf(c[1]) - asinf(m[1]))); }
        last[p] = s; memcpy(at[p], now, 12); memcpy(cam[p], c, 48); }
}
static double Ms() { static LARGE_INTEGER f; LARGE_INTEGER n; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&n); return n.QuadPart * 1000.0 / f.QuadPart; }

// While a menu is open the game stops updating 47: show one full view then, so the menu appears once.
static bool Paused() { static bool was; bool p = g_p2 && g_frame - g_lastUpd > 3; if (p != was) { was = p; Log(p ? "paused: one view" : "running: two views"); } return p; }
static void __fastcall hDrawFrame(void* t, void* e, void* rend) {
    static int n; DWORD now = GetTickCount(); static DWORD ft; static int fn; static double cost[2]; static int twice; fn++;
    if (now - ft > 5000) { Log("fps %.1f, frames with two views %d, cpu ms per pass %.2f / %.2f", fn * 1000.0 / (now - ft), twice, cost[0] / fn, twice ? cost[1] / twice : 0.0); Log("display drawn: view 1 %d, view 2 %d, elsewhere %d; health %.0f %.0f", g_huds[1], g_huds[2], g_huds[0], g_p1 ? Health(g_p1) : -1, g_p2 ? Health(g_p2) : -1); memset(g_huds, 0, sizeof g_huds); ft = now; fn = twice = 0; cost[0] = cost[1] = 0; }
    g_verbose = false; if (g_shotMs && now - g_lastShot > (DWORD)g_shotMs) { g_lastShot = now; if (g_shot) g_shotNo++; g_verbose = g_logFrames > 0; g_shot = true; } else g_shot = false;
    IDirect3DDevice9* d = Device(); if (d) HookDevice(d);
    if (!n++) LogStack(_AddressOfReturnAddress());
    if (g_verbose) { Log("---- DrawFrame"); __try { DumpDraw((u8*)t, (u8*)rend); } __except (1) { Log(" dump failed"); } }
    u8* draw = (u8*)t; g_draw = draw; Cam cam = MainCamera(draw, g_shot); if (cam.geom) g_camFrames++; static u32 ent[8192]; static unsigned short fl[8192]; u32 m = *(u32*)(draw + 0x27F84); if (m > 8192) m = 0;
    static double last, sum, worst; static int cnt, win; static bool was;
    if (g_ab) {                                   // A/B timing: whole frames, only while the mission camera draws
        double nw = Ms(); bool on = cam.geom && g_frame > 60 && !g_shot;
        if (on && was) { double f = nw - last; sum += f; if (f > worst) worst = f; cnt++; }
        if (sum >= 4000) { Log("AB window %d views %d: %.1f fps, average %.2f ms, worst %.1f ms, %d frames", win, g_mode == 1 ? 2 : 1, cnt * 1000 / sum, sum / cnt, worst, cnt); win++; g_mode ^= 1; sum = worst = 0; cnt = 0; on = false; if (win == g_ab) { g_mode = 1; g_ab = 0; g_shotMs = 1; } }
        last = nw; was = on;
    }
    if (g_mode == 1 && cam.geom) for (u32 i = 0; i < m; i++) { ent[i] = *(u32*)(draw + 0x27F88 + i * 4); fl[i] = *(unsigned short*)(ent[i] + 0x30); }
    g_two = g_mode == 1 && cam.geom && g_p1 && g_p2 && !Paused(); g_side = 1; double a = Ms(); oDrawFrame(t, e, rend); double b = Ms(); cost[0] += b - a;
    IDirect3DSurface9 *rt = 0, *bb = 0; D3DSURFACE_DESC s;
    if (d && SUCCEEDED(d->GetRenderTarget(0, &rt)) && rt) {
        rt->GetDesc(&s); d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb);
        if (g_shot) { Log("target %p %ux%u fmt %d ms %d, backbuffer %p, camera %s", rt, s.Width, s.Height, s.Format, s.MultiSampleType, bb, cam.geom ? "yes" : "no"); }
        if (g_two && MakeViews(d, s)) {
            HRESULT h0 = d->StretchRect(rt, 0, g_view[0], 0, D3DTEXF_NONE);
            float* rec = (float*)(cam.entry + 0x48); float keep[12]; memcpy(keep, rec, sizeof keep); if (g_own) memcpy(rec, g_xf2, sizeof keep); else Turn(rec);
            if (g_p2 && !g_own) { float a1[3], b1[3]; WorldPos(g_p1, a1); WorldPos(g_p2, b1); for (int i = 0; i < 3; i++) { g_shift[i] = b1[i] - a1[i]; rec[9 + i] += g_shift[i]; } } g_turn = cam.geom;
            u32 m2 = *(u32*)(draw + 0x27F84); int cleared = 0; if (m2 == m) for (u32 i = 0; i < m; i++) if (*(u32*)(draw + 0x27F88 + i * 4) == ent[i]) { unsigned short& f = *(unsigned short*)(ent[i] + 0x30); if (f != fl[i]) { cleared++; f = fl[i]; } }
            if (g_shot) Log("entries %lu -> %lu, flags restored %d", m, m2, cleared);
            b = Ms(); g_verbose = false; g_side = 2; oDrawFrame(t, e, rend); g_side = 0; cost[1] += Ms() - b; memcpy(rec, keep, sizeof keep); g_turn = 0;
            HRESULT h1 = d->StretchRect(rt, 0, g_view[1], 0, D3DTEXF_NONE);
            if (g_shot) { SaveSurf(g_view[0], "viewA"); SaveSurf(g_view[1], "viewB"); }
            LONG w = s.Width, hh = s.Height; RECT mid = { w / 4, 0, w / 4 + w / 2, hh }, L = { 0, 0, w / 2, hh }, R = { w / 2, 0, w / 2 * 2, hh };
            HRESULT h2 = d->StretchRect(g_view[0], &mid, rt, &L, D3DTEXF_NONE), h3 = d->StretchRect(g_view[1], &mid, rt, &R, D3DTEXF_NONE);
            if (g_shot || FAILED(h0 | h1 | h2 | h3)) Log("two views: %lx %lx %lx %lx", h0, h1, h2, h3); twice++;
        }
        if (g_shot && cam.geom && g_frame > 60 && (g_p2 || !Ini("spawn", 0))) { SaveSurf(rt, "target"); static int got; if (++got == Ini("shots", 4)) Log("DONE"); }
        if (bb) bb->Release(); rt->Release();
    }
    if (g_shot && !oScPresent) { g_shot = false; g_shotNo++; } g_verbose = false; InterlockedIncrement(&g_frame);
}

// ini sample=ms: where the main thread is, every so many ms until the first level loads (or for sample2 ms afterwards)
static DWORD g_mainThread;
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
    g_mode = Ini("mode", 0); g_shotMs = Ini("shotMs", 0); g_logFrames = Ini("detail", 0); g_ab = Ini("ab", 0); g_spawnAt = Ini("spawn", 0); AddVectoredExceptionHandler(1, Recorder); g_yaw = Ini("yaw", 40) * 0.0174533f; Log("build ok, mode %d", g_mode); g_mainThread = GetCurrentThreadId(); if (Ini("sample", 0)) CloseHandle(CreateThread(0, 0, Sampler, 0, 0, 0));
    if (!HookGetXf()) { Log("camera helper differs, standing down"); return; }
    if ((u32)*VT_RenderFrame != 0x468AC0) { Log("frame function differs, standing down"); return; }
    if (Ini("sync", 1) && !PatchCall(0x4B5951, 0x4B4110, hPasses)) Log("shadow pass call not found");
    g_bot = Ini("bot", 0); if (!HookInput()) Log("input functions differ, input left alone");
    oRenderFrame = (RenderFrame_t)PatchSlot(VT_RenderFrame, hRenderFrame);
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
