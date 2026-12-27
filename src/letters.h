// The game's own letters, sharp at every size. They are small pictures, white with a black shadow; drawn larger they get soft.
// Here
// each letter is taken from the game's picture in memory, enlarged four times along smooth curves, and its edges are drawn tight
// again: once for the white and once for the shadow. Up to the game's own size nothing changes.
static const int SH_W = 1024, SH_H = 2048, SH_UP = 4, SH_PAD = 2;  // SH_PAD: empty dots of the game's picture around each letter
static IDirect3DDevice9* g_sharpDev;

struct SharpCell {
    float u0, v0, u1, v1;
    bool ok;
};

static SharpCell g_sharpAt[3][128], g_sharpTick;
static int g_sharpX, g_sharpY, g_sharpTall;
static bool g_sharpNew;

static void SharpDrop() {
    if (g_sharp) g_sharp->Release();
    g_sharp = 0;
    memset(g_sharpAt, 0, sizeof g_sharpAt);
    memset(&g_sharpTick, 0, sizeof g_sharpTick);
    g_sharpX = g_sharpY = g_sharpTall = 0;
}

// a place for a cell of w x h dots
static bool SharpRoom(int w, int h, int& x, int& y) {
    if (g_sharpX + w > SH_W) g_sharpX = 0, g_sharpY += g_sharpTall, g_sharpTall = 0;
    if (g_sharpY + h > SH_H || w > SH_W) return false;
    x = g_sharpX, y = g_sharpY;
    g_sharpX += w;
    g_sharpTall = max(g_sharpTall, h);
    return true;
}

static float Cubic(float a, float b, float c, float d, float t) {
    return b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
}

// white: how much of the dot is the letter itself, whole: the letter or its shadow
static void SharpPut(const D3DLOCKED_RECT& to, int x, int y, float white, float whole) {
    u8* p = (u8*)to.pBits + y * to.Pitch + x * 4;
    whole = max(whole, white);
    p[0] = p[1] = p[2] = (u8)(whole > 0 ? white / whole * 255 + 0.5f : 255);
    p[3] = (u8)(whole * 255 + 0.5f);
}

static bool SharpMake(void* f, u32 ch, SharpCell& c, const D3DLOCKED_RECT& to) {
    typedef HRESULT(WINAPI * Load)(IDirect3DSurface9*, const PALETTEENTRY*, const RECT*, IDirect3DSurface9*, const PALETTEENTRY*,
                                   const RECT*, DWORD, D3DCOLOR);
    static Load load = (Load)GetProcAddress(GetModuleHandleA("d3dx9_27.dll"), "D3DXLoadSurfaceFromSurface");
    const Glyph* g = GlyphOf(f, ch);
    void* texts = *(void**)(*(u8**)0x8ABA30 + 0x14);
    u8* tex = (*(u8 * (__fastcall***)(void*, void*, u32, u32)) texts)[1](texts, 0, g->tex, 0);
    IDirect3DTexture9* d3 = tex ? *(IDirect3DTexture9**)(tex + 0x2C) : 0;
    D3DSURFACE_DESC d;
    const int w = g->size[0], h = g->size[1];
    if (!load || !d3 || !w || !h || w > 64 || h > 64 || FAILED(d3->GetLevelDesc(0, &d))) return false;
    // the letter's part of the picture, dot by dot
    const int px = (int)(g->a[0] / 128.0f * d.Width + 0.5f), py = (int)(g->a[1] / 128.0f * d.Height + 0.5f),
              pw = (int)(g->b[0] / 128.0f * d.Width + 0.5f) - px, ph = (int)(g->b[1] / 128.0f * d.Height + 0.5f) - py;
    if (pw < 1 || ph < 1 || pw > 64 || ph > 64) return false;
    IDirect3DSurface9 *from = 0, *mem = 0;
    static float light[68][68], solid[68][68];
    memset(light, 0, sizeof light), memset(solid, 0, sizeof solid);
    bool ok = SUCCEEDED(d3->GetSurfaceLevel(0, &from)) &&
              SUCCEEDED(g_ovDev->CreateOffscreenPlainSurface(pw, ph, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &mem, 0));
    RECT r = { px, py, px + pw, py + ph };
    D3DLOCKED_RECT q;
    ok = ok && SUCCEEDED(load(mem, 0, 0, from, 0, &r, 1, 0)) && SUCCEEDED(mem->LockRect(&q, 0, D3DLOCK_READONLY));
    if (ok) {
        for (int y = 0; y < ph; y++)
            for (int x = 0; x < pw; x++) {
                const u8* p = (u8*)q.pBits + y * q.Pitch + x * 4;
                solid[y + 2][x + 2] = p[3] / 255.0f;
                light[y + 2][x + 2] = p[3] / 255.0f * p[1] / 255.0f;
            }
        mem->UnlockRect();
    }
    if (from) from->Release();
    if (mem) mem->Release();
    const int cw = (pw + 2 * SH_PAD) * SH_UP, chh = (ph + 2 * SH_PAD) * SH_UP;
    int x0, y0;
    if (!ok || !SharpRoom(cw, chh, x0, y0)) return false;
    auto at = [&](const float(*m)[68], float x, float y) {
        const int ix = (int)floorf(x), iy = (int)floorf(y);
        float row[4];
        auto dot = [&](int a, int b) { return a < 0 || b < 0 || a > 67 || b > 67 ? 0.0f : m[b][a]; };
        for (int k = 0; k < 4; k++)
            row[k] =
                Cubic(dot(ix - 1, iy - 1 + k), dot(ix, iy - 1 + k), dot(ix + 1, iy - 1 + k), dot(ix + 2, iy - 1 + k), x - ix);
        return Cubic(row[0], row[1], row[2], row[3], y - iy);
    };
    for (int y = 0; y < chh; y++)
        for (int x = 0; x < cw; x++) {
            const float sx = (x + 0.5f) / SH_UP - 0.5f, sy = (y + 0.5f) / SH_UP - 0.5f;
            SharpPut(to, x0 + x, y0 + y, Soft(at(light, sx, sy), 0.32f, 0.68f), Soft(at(solid, sx, sy), 0.32f, 0.68f));
        }
    c = { (float)x0 / SH_W, (float)y0 / SH_H, (float)(x0 + cw) / SH_W, (float)(y0 + chh) / SH_H, true };
    return true;
}

// the tick of a box, 17 x 17 as the game's, from its line
static void SharpMakeTick(const D3DLOCKED_RECT& to) {
    const int n = 20 * SH_UP;
    int x0, y0;
    if (!SharpRoom(n, n, x0, y0)) return;
    static const float L[][2] = { { 4.3f, 8.6f }, { 6.6f, 12.6f }, { 9.3f, 4.2f }, { 12.8f, 3.9f } };
    auto line = [&](float x, float y) {
        float best = 99;
        for (int k = 0; k < 3; k++) {
            const float ax = L[k][0], ay = L[k][1], bx = L[k + 1][0] - ax, by = L[k + 1][1] - ay,
                        t = max(0.0f, min(1.0f, ((x - ax) * bx + (y - ay) * by) / (bx * bx + by * by))), dx = x - ax - t * bx,
                        dy = y - ay - t * by;
            best = min(best, sqrtf(dx * dx + dy * dy) - (k == 0 ? 1.1f : k == 1 ? 0.85f : 0.6f));
        }
        return 1 - Soft(best, -0.13f, 0.13f);
    };
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            const float sx = (x + 0.5f) / SH_UP, sy = (y + 0.5f) / SH_UP, white = line(sx, sy);
            SharpPut(to, x0 + x, y0 + y, white, max(white, line(sx - 1, sy - 1)));
        }
    g_sharpTick = { (float)x0 / SH_W, (float)y0 / SH_H, (float)(x0 + n) / SH_W, (float)(y0 + n) / SH_H, true };
}

static bool SharpReady() {
    if (g_sharp && g_sharpDev == g_ovDev) return true;
    static int faults;
    if (faults > 2) return false;
    SharpDrop();
    g_sharpDev = g_ovDev;
    D3DLOCKED_RECT q;
    if (FAILED(g_ovDev->CreateTexture(SH_W, SH_H, 3, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_sharp, 0)) ||
        FAILED(g_sharp->LockRect(0, &q, 0, 0))) {
        faults++;
        SharpDrop();
        return false;
    }
    memset(q.pBits, 0, q.Pitch * SH_H);
    int n = 0;
    for (int font : { F_HEADER, F_MENU, F_TEXT })
        for (u32 ch = 33; ch < 127 && OvFont(font); ch++) n += SharpMake(OvFont(font), ch, g_sharpAt[font][ch], q);
    SharpMakeTick(q);
    g_sharp->UnlockRect(0);
    typedef HRESULT(WINAPI * Filter)(IDirect3DBaseTexture9*, const PALETTEENTRY*, UINT, DWORD);
    if (Filter filter = (Filter)GetProcAddress(GetModuleHandleA("d3dx9_27.dll"), "D3DXFilterTexture"))
        filter(g_sharp, 0, 0, (DWORD)-1);
    Log("letters: %d sharp ones made, %d of %d lines used", n, g_sharpY + g_sharpTall, SH_H);
    return true;
}

static int g_sharpUse = -1;

// one letter for OvLine; false: there is no sharp copy, it is drawn from the game's picture
static bool SharpDraw(int font, u32 ch, const Glyph* g, float x, float y, float s, D3DCOLOR c) {
    if (g_sharpUse < 0) g_sharpUse = Ini("sharpletters", 1);
    if (!g_sharpUse || ch > 126 || !SharpReady() || !g_sharpAt[font][ch].ok) return false;
    const SharpCell& q = g_sharpAt[font][ch];
    // the cell has SH_PAD empty dots more on every side
    const float w = (float)g->size[0], h = (float)g->size[1], pw = (q.u1 - q.u0) * SH_W / SH_UP - 2 * SH_PAD,
                ph = (q.v1 - q.v0) * SH_H / SH_UP - 2 * SH_PAD, ex = SH_PAD * w / pw * s, ey = SH_PAD * h / ph * s,
                gx = x + g->start[0] * s, gy = y + g->start[1] * s;
    OvTex(g_sharp);
    OvQuad(gx - ex, gy - ey, gx + w * s + ex, gy + h * s + ey, q.u0, q.v0, q.u1, q.v1, g->icon ? c | 0xFFFFFF : c);
    return true;
}

// the box of an option: a thin white frame with its shadow, and the tick
static void OwnBox(float x, float y, float size, float line, bool tick, D3DCOLOR c) {
    const float s = size / 17, l = max(1.0f, floorf(line + 0.5f));
    x = floorf(x + 0.5f), y = floorf(y + 0.5f), size = floorf(size + 0.5f);
    auto frame = [&](float a, float b, D3DCOLOR k) {
        OvBox(a, b, size, l, k), OvBox(a, b + size - l, size, l, k);
        OvBox(a, b + l, l, size - 2 * l, k), OvBox(a + size - l, b + l, l, size - 2 * l, k);
    };
    frame(x + l, y + l, c & 0xFF000000);
    frame(x, y, c);
    if (!tick || !SharpReady() || !g_sharpTick.ok) return;
    OvTex(g_sharp);
    OvQuad(x, y, x + 20 * s, y + 20 * s, g_sharpTick.u0, g_sharpTick.v0, g_sharpTick.u1, g_sharpTick.v1, c);
}
