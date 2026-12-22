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
static float g_shift[3];                     // second pass: camera is moved from player 1 to player 2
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
static void __fastcall hGetXf(void* geom, void* e, float* m, float* pos) { ((GetXf_t)0x4335B0)(*(void**)((u8*)geom + 4), 0, m, pos); if (geom == g_turn) { Turn(m); for (int i = 0; i < 3; i++) pos[i] += g_shift[i]; } }
static bool HookGetXf() {
    static const u8 want[] = { 0x8B, 0x49, 0x04, 0xE9 }; u8* f = (u8*)0x4E5E70; if (memcmp(f, want, 4)) return false;
    DWORD o; VirtualProtect(f, 8, PAGE_EXECUTE_READWRITE, &o); f[0] = 0xE9; *(u32*)(f + 1) = (u32)hGetXf - (u32)f - 5; VirtualProtect(f, 8, o, &o); FlushInstructionCache(GetCurrentProcess(), f, 8); return true;
}
// ---- player 2: a clone of 47 ----
static const u32 VT_HITMAN = 0x78FE8C; static DWORD g_botStart; static u8 *g_p1, *g_p2, *g_new, *g_draw; static int g_camFrames, g_spawnAt;
static void WorldPos(u8* geom, float* pos) { float m[9]; ((GetXf_t)0x4335B0)(*(void**)(geom + 4), 0, m, pos); }
static u8* GameData() { return *(u8**)0x81F83C; }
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
static void* __fastcall NoTie(void*, void*, void*, const char*, int) { return 0; }
static void Spawn() {
    ScanGameData("before", 0); if (!g_p1) { Log("no 47 found"); return; }
    u8* g = GameData(); static u32 snap[0x1A80]; memcpy(snap, g, sizeof snap);
    typedef void*(__fastcall* Parent_t)(void*, void*); void* parent = ((Parent_t)0x4326B0)(*(void**)(g_p1 + 4), 0);
    float m[9], pos[3], w[3]; ((GetXf_t)0x4E5370)(g_p1, 0, m, pos); WorldPos(g_p1, w);
    Log("47 %p parent %p %s local %.0f %.0f %.0f world %.0f %.0f %.0f", g_p1, parent, parent ? ClassName(parent) : "-", pos[0], pos[1], pos[2], w[0], w[1], w[2]);
    // The engine has four player slots (game data +0xA20); a 47 registers himself in the one named by his player number (+0x408).
    if (!parent) return; u8* pg = (u8*)parent; void* top = ((Parent_t)0x4326B0)(*(void**)(pg + 4), 0); void* under = parent;
    Log("player number %d, group's parent %p %s", *(int*)(g_p1 + 0x408), top, top ? ClassName(top) : "-"); ListGroup("player 1's group", pg);
    typedef u8*(__fastcall* Create_t)(void*, void*, void*, const char*, int); typedef bool(__fastcall* Init_t)(void*, void*);
    typedef void(__fastcall* SetXf_t)(void*, void*, float*, float*); typedef void(__fastcall* Start_t)(void*, void*);
    // 47 is moved by moving the group he sits in ("Hero"), so copy the whole group: that brings a 47, his tie and his collision planes.
    // Leave out the tie (a cloth simulation): its data only comes from the mission file, and copying it breaks player 1's own tie (crash at 0x473530).
    void** tieCreate = (void**)(0x7818CC + 100 * 4); bool noTie = Ini("notie", 1) && *tieCreate == (void*)0x4E5B30; if (noTie) PatchSlot(tieCreate, NoTie);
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
    // The tie is a cloth simulation whose data only comes from the mission file: mark it as already set up so the copy's tie stays inactive.
    for (u8* it = *(u8**)(grp + 4); it; (*(Next_t**)grp)[0x80 / 4](grp, 0, &it)) { u8* o = *(u8**)(it + 0x60); const char* n = o ? ClassName(o) : 0; if (!n) continue;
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
    g_grp1 = pg; g_grp2 = grp;
    // Borrowed camera until he has his own. After setup, not before: setup points the linked camera at its new owner.
    if (!*(void**)(c + 0xB50)) *(void**)(c + 0xB50) = *(void**)(g_p1 + 0xB50);
    (*(Start_t**)grp)[23](grp, 0); (*(Start_t**)c)[23](c, 0); Log("started"); ListGroup("player 1 now", pg); ListGroup("player 2 now", grp);
    int fixed = 0; for (u32 i = 0; i < 0x1A80; i++) if (((u32*)g)[i] == (u32)c && snap[i] == (u32)g_p1) { ((u32*)g)[i] = snap[i]; Log("  game data +%lx given back to player 1", i * 4); fixed++; }
    WorldPos(c, w); Log("player 2 at %.0f %.0f %.0f, %d pointers given back", w[0], w[1], w[2], fixed); g_p2 = c; g_botStart = GetTickCount(); Log("may be controlled (+0x779): player 1 %d, player 2 %d", g_p1[0x779], c[0x779]);
}
typedef void(__fastcall* RenderFrame_t)(void*, void*); static RenderFrame_t oRenderFrame; static void** VT_RenderFrame = (void**)(0x7628EC + 44 * 4);   // ZRenderWintelD3D[44], before the frame is built
static void TrySpawn() { __try { Spawn(); } __except (1) { Log("spawn failed with an exception"); } }
static void __fastcall hRenderFrame(void* t, void* e) {
    if (g_spawnAt && g_camFrames >= g_spawnAt) { g_spawnAt = 0; TrySpawn(); }
    if (g_p2) Attachments(g_p1, g_p2, g_grp1, g_grp2);
    if (g_p2) { static DWORD lt; if (GetTickCount() - lt > 1000) { lt = GetTickCount(); float a[3], b[3]; WorldPos(g_p1, a); WorldPos(g_p2, b); DWORD fp = 0; GetWindowThreadProcessId(GetForegroundWindow(), &fp);
        Log("p1 %.0f %.0f %.0f | p2 %.0f %.0f %.0f | t%d ctl %d %d%s", a[0], a[1], a[2], b[0], b[1], b[2], (int)((GetTickCount() - g_botStart) / 1000 % 8), g_p1[0x779], g_p2[0x779], fp == GetCurrentProcessId() ? "" : " NOT IN FOCUS"); } }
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
static int g_player = 1, g_bot;
typedef float(__fastcall* Axis_t)(void*, void*); static Axis_t oAxis;      // 0x44B0D0: value of a named action, handle = { name, .. }
static float __fastcall hAxis(void* h, void* e) {
    if (!g_p2) return oAxis(h, e); const char* n = *(const char**)h; bool ver = !strcmp(n, "MoveVer") || !strcmp(n, "Stick1v"), hor = !strcmp(n, "MoveHor") || !strcmp(n, "Stick1h");
    if (g_bot) { int t = (GetTickCount() - g_botStart) / 1000 % 8; int who = t < 3 ? 2 : t < 6 ? 1 : 0; if (ver || hor) return ver && who == g_player ? (n[0] == 'S' ? -1.0f : 1.0f) : 0.0f; return 0.0f; }
    return g_player == 1 ? oAxis(h, e) : 0.0f;
}
typedef void(__fastcall* Update_t)(void*, void*); static Update_t oUpdate;    // ZHitman3 slot 0x15C, every frame
static void __fastcall hUpdate(void* t, void* e) {
    if (!g_p2 || t != g_p2) { oUpdate(t, e); return; }
    u8** cur = (u8**)(GameData() + 0xA40); u8* was = *cur; *cur = g_p2; g_player = 2; oUpdate(t, e); g_player = 1; if (*cur == g_p2) *cur = was;
}
static bool HookInput() {
    static const u8 want[] = { 0x51, 0x56, 0x57, 0x8B, 0xF9 }; u8* f = (u8*)0x44B0D0; void** slot = (void**)(VT_HITMAN + 0x15C); if (memcmp(f, want, 5) || (u32)*slot != 0x6044B0) return false;
    u8* tr = (u8*)VirtualAlloc(0, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE); memcpy(tr, f, 5); tr[5] = 0xE9; *(u32*)(tr + 6) = (u32)f + 5 - (u32)(tr + 10); oAxis = (Axis_t)tr;
    DWORD o; VirtualProtect(f, 5, PAGE_EXECUTE_READWRITE, &o); f[0] = 0xE9; *(u32*)(f + 1) = (u32)hAxis - (u32)f - 5; VirtualProtect(f, 5, o, &o); FlushInstructionCache(GetCurrentProcess(), f, 5);
    oUpdate = (Update_t)PatchSlot(slot, hUpdate); return true;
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
static double Ms() { static LARGE_INTEGER f; LARGE_INTEGER n; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&n); return n.QuadPart * 1000.0 / f.QuadPart; }

static void __fastcall hDrawFrame(void* t, void* e, void* rend) {
    static int n; DWORD now = GetTickCount(); static DWORD ft; static int fn; static double cost[2]; static int twice; fn++;
    if (now - ft > 5000) { Log("fps %.1f, frames with two views %d, cpu ms per pass %.2f / %.2f", fn * 1000.0 / (now - ft), twice, cost[0] / fn, twice ? cost[1] / twice : 0.0); ft = now; fn = twice = 0; cost[0] = cost[1] = 0; }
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
    double a = Ms(); oDrawFrame(t, e, rend); double b = Ms(); cost[0] += b - a;
    IDirect3DSurface9 *rt = 0, *bb = 0; D3DSURFACE_DESC s;
    if (d && SUCCEEDED(d->GetRenderTarget(0, &rt)) && rt) {
        rt->GetDesc(&s); d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb);
        if (g_shot) { Log("target %p %ux%u fmt %d ms %d, backbuffer %p, camera %s", rt, s.Width, s.Height, s.Format, s.MultiSampleType, bb, cam.geom ? "yes" : "no"); }
        if (g_mode == 1 && cam.geom && MakeViews(d, s)) {
            HRESULT h0 = d->StretchRect(rt, 0, g_view[0], 0, D3DTEXF_NONE);
            float* rec = (float*)(cam.entry + 0x48); float keep[12]; memcpy(keep, rec, sizeof keep); Turn(rec);
            if (g_p2) { float a1[3], b1[3]; WorldPos(g_p1, a1); WorldPos(g_p2, b1); for (int i = 0; i < 3; i++) { g_shift[i] = b1[i] - a1[i]; rec[9 + i] += g_shift[i]; } } g_turn = cam.geom;
            u32 m2 = *(u32*)(draw + 0x27F84); int cleared = 0; if (m2 == m) for (u32 i = 0; i < m; i++) if (*(u32*)(draw + 0x27F88 + i * 4) == ent[i]) { unsigned short& f = *(unsigned short*)(ent[i] + 0x30); if (f != fl[i]) { cleared++; f = fl[i]; } }
            if (g_shot) Log("entries %lu -> %lu, flags restored %d", m, m2, cleared);
            b = Ms(); g_verbose = false; oDrawFrame(t, e, rend); cost[1] += Ms() - b; memcpy(rec, keep, sizeof keep); g_turn = 0;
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

static void Install() {
    static bool done; if (done) return; done = true; g_t0 = GetTickCount();
    if (!Readable(BUILD, 32) || strncmp(BUILD, "blood-build3-20060601-26089", 27)) { Log("unknown game build, standing down"); return; }
    if ((u32)*VT_DrawFrame != 0x4B0030 || (u32)*VT_SetViewport != 0x488B00) { Log("unexpected function tables %p %p, standing down", *VT_DrawFrame, *VT_SetViewport); return; }
    g_mode = Ini("mode", 0); g_shotMs = Ini("shotMs", 0); g_logFrames = Ini("detail", 0); g_ab = Ini("ab", 0); g_spawnAt = Ini("spawn", 0); AddVectoredExceptionHandler(1, Recorder); g_yaw = Ini("yaw", 40) * 0.0174533f; Log("build ok, mode %d", g_mode);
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
