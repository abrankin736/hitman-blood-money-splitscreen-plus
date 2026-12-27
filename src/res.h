// Every resolution in the game's own list (Options, Graphics). The game asks the driver for all it can do and then keeps only
// those that are on a fixed list of 16 from 2006 (0x7F5D68, asked at 0x48BB62): no 2560x1440, no 3440x1440, no 3840x2160. With
// such a size in HitmanBloodMoney.ini
// the page does not find it and falls back to 800x600. Here the page gets our own list instead (render class 0x7628EC, slot
// 0x164, which returned the array at +0x1380 with room for 20): everything the driver offers from 800x600 up, the screen's own
// size and the one in use.
// An entry (seen in the fixed list): width, height, 32 bits, shape (0 = 4:3, 1 = 5:4, 2 = 16:9, 3 = 16:10), 0. The last one is
// empty.
static int g_modes[129][5];
static int g_modeN;

static void ModeAdd(int w, int h, int W, int H) {
    if (w < 800 || h < 600 || g_modeN >= 128 || (W && (w > W || h > H))) return;
    int at = 0;
    for (; at < g_modeN; at++) {
        if (g_modes[at][0] == w && g_modes[at][1] == h) return;
        if (g_modes[at][0] > w || (g_modes[at][0] == w && g_modes[at][1] > h)) break;
    }
    memmove(g_modes[at + 1], g_modes[at], (g_modeN - at) * sizeof g_modes[0]);
    static const float SHAPE[] = { 4 / 3.0f, 5 / 4.0f, 16 / 9.0f, 16 / 10.0f };
    float r = (float)w / h;
    int best = 0;
    for (int k = 1; k < 4; k++)
        if (fabsf(SHAPE[k] - r) < fabsf(SHAPE[best] - r)) best = k;
    int m[5] = { w, h, 32, best, 0 };
    memcpy(g_modes[at], m, sizeof m);
    g_modeN++;
}

static int* __fastcall hModes(u8*, void*) {
    u8* sys = *(u8**)0x81F820;
    bool full = sys[0x72] != 0;
    DEVMODEA d = {};
    d.dmSize = sizeof d;
    int W = 0, H = 0;
    if (EnumDisplaySettingsA(0, ENUM_CURRENT_SETTINGS, &d)) W = d.dmPelsWidth, H = d.dmPelsHeight;
    int mine[2] = { *(int*)(sys + 0x84), *(int*)(sys + 0x88) };
    static int was[3];
    if (g_modeN && was[0] == mine[0] && was[1] == mine[1] && was[2] == full) return g_modes[0];
    was[0] = mine[0];
    was[1] = mine[1];
    was[2] = full;
    memset(g_modes, 0, sizeof g_modes);
    g_modeN = 0;
    int w = full ? 0 : W;
    if (IDirect3D9* d3 = *(IDirect3D9**)0x909F08) {
        D3DDISPLAYMODE m;
        u32 n = d3->GetAdapterModeCount(0, D3DFMT_X8R8G8B8);
        for (u32 k = 0; k < n; k++)
            if (SUCCEEDED(d3->EnumAdapterModes(0, D3DFMT_X8R8G8B8, k, &m))) ModeAdd(m.Width, m.Height, w, H);
    }
    for (int* f = (int*)0x7F5D68; f[0] && !full; f += 5) ModeAdd(f[0], f[1], w, H);
    ModeAdd(W, H, 0, 0);
    ModeAdd(mine[0], mine[1], 0, 0);
    char t[4000] = "";
    for (int k = 0; k < g_modeN; k++) sprintf_s(t + strlen(t), sizeof t - strlen(t), " %dx%d", g_modes[k][0], g_modes[k][1]);
    Log("resolutions (%s): %d:%s", full ? "full screen" : "window", g_modeN, t);
    return g_modes[0];
}

// The words behind the size: the game knows four shapes ("16:9"), put into the text at 0x6952C2. Ours are worked out from the
// size, so 3440x1440 says 21:9.
static void __cdecl hModeText(void* out, const char* form, int w, int h, const char*) {
    static const struct {
        float r;
        const char* t;
    } S[] = { { 4 / 3.0f, "4:3" },    { 1.25f, "5:4" },      { 16 / 9.0f, "16:9" }, { 1.6f, "16:10" },
              { 64 / 27.0f, "21:9" }, { 32 / 9.0f, "32:9" }, { 1.5f, "3:2" } };

    const char* best = 0;
    float off = 0.03f, r = (float)w / h;
    for (auto& s : S)
        if (fabsf(s.r / r - 1) < off) off = fabsf(s.r / r - 1), best = s.t;
    auto put = (void(__cdecl*)(void*, const char*, ...))0x5A4400;
    if (best)
        put(out, form, w, h, best);
    else
        put(out, "%ix%i", w, h);
}

static int SizeOf(bool hud) { return OptNum(hud ? O_HUDSCALE : O_UISCALE); }

// The turning picture of a weapon (its details and its upgrades) is a camera of its own that draws into a rectangle on the screen
// (guide: ZMenu3DCam::SetViewPort, PC 0x568820, two callers). With a bigger interface the window round it grew and the picture
// stayed small in its old place.
// Now the rectangle grows with it, round the middle of the screen like everything else in the menus. previews=0: as before.
static void __fastcall hPreview(void* t, void* e, const float* at, const float* size) {
    float k = UiScale(), a[2] = { at[0], at[1] }, z[2] = { size[0], size[1] };
    int* s = (int*)(*(u8**)0x81F820 + 0x84);
    if (k > 1)
        for (int i = 0; i < 2; i++) {
            float m = s[i] / 2.0f;
            a[i] = max(0.0f, m + (at[i] - m) * k);
            z[i] = min(size[i] * k, s[i] - a[i]);
        }
    static int said;
    if (said++ < 40)
        Log("preview: %.0f %.0f, %.0f x %.0f; drawn at %.0f %.0f, %.0f x %.0f", at[0], at[1], size[0], size[1], a[0], a[1], z[0],
            z[1]);
    ((void(__fastcall*)(void*, void*, const float*, const float*))0x568820)(t, e, a, z);
}

// The things in the inventory turn in a ring before a camera of their own, which looks up the more, the higher the screen is
// (guide: ZHM3InventoryMenu::UpdateItemView, PC 0x680AD8), so the ring stays with the window. With a larger window it has to be
// the height of the plane that window is laid out on
static int g_ringHigh;

static void __stdcall RingHigh() { g_ringHigh = (int)(*(int*)(*(u8**)0x81F820 + 0x88) / max(1.0f, UiScale())); }

static __declspec(naked) void hRing() {
    __asm {
        pushad
        call RingHigh
        popad
        fild g_ringHigh
        ret
    }
}

static void RingHook() {
    static const u8 want[] = { 0xA1, 0x20, 0xF8, 0x81, 0x00, 0xDB, 0x80, 0x88, 0x00, 0x00, 0x00 };
    u8* at = (u8*)0x680AD3;
    DWORD old;
    if (memcmp(at, want, sizeof want) || !VirtualProtect(at, sizeof want, PAGE_EXECUTE_READWRITE, &old)) {
        Log("inventory: the ring is placed in another way");
        return;
    }
    memset(at, 0x90, sizeof want);
    at[0] = 0xE8;
    *(u32*)(at + 1) = (u32)hRing - (u32)at - 5;
    VirtualProtect(at, sizeof want, old, &old);
}

static void ResHook() {
    RingHook();
    if (!PatchCall(0x67DE8B, 0x568820, hPreview) || !PatchCall(0x689DE7, 0x568820, hPreview))
        Log("previews: placed in another way");
    if (!PatchCall(0x6952C2, 0x5A4400, hModeText)) Log("resolutions: the words are made in another way");
    void** s = (void**)(0x7628EC + 0x164);
    if ((u32)*s == 0x482E70 && *(int*)0x7F5D68 == 800)
        PatchSlot(s, hModes);
    else
        Log("resolutions: the program looks different");
}
