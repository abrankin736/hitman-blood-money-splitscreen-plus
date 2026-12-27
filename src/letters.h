// The game's letters, clean at every size. The game has them as small pictures, which get soft when they are drawn larger. Ours
// are
// drawn new as shapes, fitted to the originals (art/letters.py; pictures in art/letters, one for each of the game's nine): same
// look, same place, no line of text moves. Letters not drawn there stay the game's own.
static const int SH_W = 1024, SH_H = 2048, SH_UP = 4, SH_PAD = 2;  // SH_PAD: empty dots of the game's picture around each letter
static IDirect3DDevice9* g_sharpDev;

static const int DRAWN = 8;  // dots of ours for each dot of the game's
static const u32 LETTERS[9] = { 0x18F59B85, 0xEF33AA15, 0x8B125935, 0x29D769C5, 0x0AD94585,
                                0x89599585, 0x73A79375, 0x76A18735, 0x81EB3A85 };  // the game's pictures, by what is in them
static std::map<u32, std::vector<u8>> g_drawn;  // ours, as long as something is made of them

// one of the game's pictures of letters, dot by dot. 0: it cannot be read or is in colour
static u32 LettersRead(IDirect3DTexture9* from, float (*a)[128]) {
    typedef HRESULT(WINAPI * Load)(IDirect3DSurface9*, const PALETTEENTRY*, const RECT*, IDirect3DSurface9*, const PALETTEENTRY*,
                                   const RECT*, DWORD, D3DCOLOR);
    static Load load = (Load)GetProcAddress(GetModuleHandleA("d3dx9_27.dll"), "D3DXLoadSurfaceFromSurface");
    IDirect3DDevice9* dev = 0;
    IDirect3DSurface9 *top = 0, *mem = 0;
    D3DLOCKED_RECT q;
    D3DSURFACE_DESC d;
    u32 sum = 0;
    from->GetDevice(&dev);
    if (load && dev && SUCCEEDED(from->GetLevelDesc(0, &d)) && d.Width == 128 && d.Height == 128 &&
        SUCCEEDED(from->GetSurfaceLevel(0, &top)) &&
        SUCCEEDED(dev->CreateOffscreenPlainSurface(128, 128, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &mem, 0)) &&
        SUCCEEDED(load(mem, 0, 0, top, 0, 0, 1, 0)) && SUCCEEDED(mem->LockRect(&q, 0, D3DLOCK_READONLY))) {
        sum = 2166136261u;
        bool colour = false;
        for (int y = 0; y < 128; y++)
            for (int x = 0; x < 128; x++) {
                const u8* p = (u8*)q.pBits + y * q.Pitch + x * 4;
                a[y][x] = p[3] / 255.0f;
                sum = (sum ^ p[3]) * 16777619u;
                if (p[3] && min(p[0], min(p[1], p[2])) < 240) colour = true;
            }
        mem->UnlockRect();
        if (colour) sum = 0;
    }
    if (mem) mem->Release();
    if (top) top->Release();
    if (dev) dev->Release();
    return sum;
}

// our picture for the game's with this sum: 1024x1024 dots, empty where a letter is not drawn. Empty list: there is none
static const std::vector<u8>& LettersDrawn(u32 sum, IDirect3DTexture9* like) {
    typedef HRESULT(WINAPI * Load)(IDirect3DSurface9*, const PALETTEENTRY*, const RECT*, const void*, UINT, const RECT*, DWORD,
                                   D3DCOLOR, void*);
    static Load load = (Load)GetProcAddress(GetModuleHandleA("d3dx9_27.dll"), "D3DXLoadSurfaceFromFileInMemory");
    auto was = g_drawn.find(sum);
    if (was != g_drawn.end()) return was->second;
    std::vector<u8>& to = g_drawn[sum];
    const int N = 128 * DRAWN;
    for (int k = 0; k < 9; k++) {
        if (LETTERS[k] != sum) continue;
        HRSRC r = FindResourceA(g_self, MAKEINTRESOURCEA(241 + k), (LPCSTR)RT_RCDATA);
        HGLOBAL g = r ? LoadResource(g_self, r) : 0;
        IDirect3DDevice9* dev = 0;
        IDirect3DSurface9* mem = 0;
        D3DLOCKED_RECT q;
        like->GetDevice(&dev);
        if (load && g && dev && SUCCEEDED(dev->CreateOffscreenPlainSurface(N, N, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &mem, 0)) &&
            SUCCEEDED(load(mem, 0, 0, LockResource(g), SizeofResource(g_self, r), 0, 1, 0, 0)) &&
            SUCCEEDED(mem->LockRect(&q, 0, D3DLOCK_READONLY))) {
            to.resize(N * N);
            for (int y = 0; y < N; y++)
                for (int x = 0; x < N; x++) to[y * N + x] = ((u8*)q.pBits)[y * q.Pitch + x * 4 + 1];
            mem->UnlockRect();
        }
        if (mem) mem->Release();
        if (dev) dev->Release();
    }
    return to;
}

struct SheetBox {
    int x0, y0, x1, y1;
};

static float Cubic(float a, float b, float c, float d, float t) {
    return b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
}

// The letter in box b, up times larger: put(x, y, how much of the dot it covers), x and y from the corner of the box. Ours if it
// is
// drawn, or else the game's, enlarged smoothly and nothing more: that is how it looks without us. Nothing next to the box comes
// in
template<class F> static bool LetterPut(const float (*a)[128], const std::vector<u8>& ours, const SheetBox& b, int up, F put) {
    const int N = 128 * DRAWN, w = b.x1 - b.x0, h = b.y1 - b.y0;
    bool drawn = false;
    for (int y = b.y0 * DRAWN; y < b.y1 * DRAWN && !ours.empty() && !drawn; y++)
        for (int x = b.x0 * DRAWN; x < b.x1 * DRAWN && !drawn; x++) drawn = ours[y * N + x] > 128;
    auto dot = [&](int x, int y) { return x < b.x0 || y < b.y0 || x >= b.x1 || y >= b.y1 ? 0.0f : a[y][x]; };
    const float step = (float)DRAWN / up;
    for (int y = 0; y < h * up; y++)
        for (int x = 0; x < w * up; x++) {
            float v = 0;
            if (drawn) {  // the mean of ours under this dot
                const float x0 = b.x0 * DRAWN + x * step, y0 = b.y0 * DRAWN + y * step, x1 = x0 + step, y1 = y0 + step;
                for (int q = (int)y0; q < y1 - 0.001f; q++)
                    for (int p = (int)x0; p < x1 - 0.001f; p++)
                        v += ours[q * N + p] * (min(x1, p + 1.0f) - max(x0, (float)p)) * (min(y1, q + 1.0f) - max(y0, (float)q));
                v /= 255 * step * step;
            } else {
                const float sx = b.x0 + (x + 0.5f) / up - 0.5f, sy = b.y0 + (y + 0.5f) / up - 0.5f;
                const int ix = (int)floorf(sx), iy = (int)floorf(sy);
                float row[4];
                for (int k = 0; k < 4; k++)
                    row[k] = Cubic(dot(ix - 1, iy - 1 + k), dot(ix, iy - 1 + k), dot(ix + 1, iy - 1 + k), dot(ix + 2, iy - 1 + k),
                                   sx - ix);
                v = max(0.0f, min(1.0f, Cubic(row[0], row[1], row[2], row[3], sy - iy)));
            }
            put(x, y, v);
        }
    return drawn;
}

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

// white: how much of the dot is the letter itself, whole: the letter or its shadow
static void SharpPut(const D3DLOCKED_RECT& to, int x, int y, float white, float whole) {
    u8* p = (u8*)to.pBits + y * to.Pitch + x * 4;
    whole = max(whole, white);
    p[0] = p[1] = p[2] = (u8)(whole > 0 ? white / whole * 255 + 0.5f : 255);
    p[3] = (u8)(whole * 255 + 0.5f);
}

static bool SharpMake(void* f, u32 ch, SharpCell& c, const D3DLOCKED_RECT& to) {
    const Glyph* g = GlyphOf(f, ch);
    void* texts = *(void**)(*(u8**)0x8ABA30 + 0x14);
    u8* tex = g ? (*(u8 * (__fastcall***)(void*, void*, u32, u32)) texts)[1](texts, 0, g->tex, 0) : 0;
    IDirect3DTexture9* d3 = tex ? *(IDirect3DTexture9**)(tex + 0x2C) : 0;
    static float a[128][128];
    static IDirect3DTexture9* of;
    static u32 sum;
    if (!d3 || g->icon) return false;
    if (of != d3 || g_drawn.empty()) of = d3, sum = LettersRead(d3, a);
    const SheetBox b = { g->a[0], g->a[1], (u8)g->b[0], (u8)g->b[1] };
    const int cw = (b.x1 - b.x0 + 2 * SH_PAD) * SH_UP, chh = (b.y1 - b.y0 + 2 * SH_PAD) * SH_UP;
    int x0, y0;
    if (!sum || b.x0 < 0 || b.y0 < 0 || b.x1 > 128 || b.y1 > 128 || b.x1 <= b.x0 || b.y1 <= b.y0 || !SharpRoom(cw, chh, x0, y0))
        return false;
    LetterPut(a, LettersDrawn(sum, d3), b, SH_UP,
              [&](int x, int y, float v) { SharpPut(to, x0 + SH_PAD * SH_UP + x, y0 + SH_PAD * SH_UP + y, v, v); });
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
    g_drawn.clear();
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

// The letters in the game's own menus and in its display. All of its text comes from the nine pictures; when one is set (suits.h,
// hSetTex) a larger one with our letters is set instead. Places on it stay the same, so nothing else changes. Only while text is
// drawn larger than the game's own size. sharpsheets=0: off
struct Sheet {
    u32 sum;
    int up;
    IDirect3DTexture9* big;
};

static std::vector<Sheet> g_sheets;  // by what is in them: they are the same in every level
static std::map<void*, std::pair<u32, IDirect3DTexture9*>> g_sheetOf;  // the game's sheet: its sum, what is set instead
static int g_sheetUp;

static std::map<u32, std::vector<SheetBox>> g_sheetBox;  // the game's sheet by number: where its letters are
static LONG g_sheetNow = -9;  // the frame the list is of: between two levels it is worth nothing

// one picture, enlarged. 0: something in colour, or it cannot be read
static IDirect3DTexture9* SheetMake(IDirect3DTexture9* from, int up, const std::vector<SheetBox>& boxes, u32 id, u32& sum) {
    const int N = 128;
    static float a[N][N];
    IDirect3DDevice9* dev = 0;
    IDirect3DTexture9* big = 0;
    D3DLOCKED_RECT to;
    if (!(sum = LettersRead(from, a))) return 0;
    for (auto& s : g_sheets)
        if (s.sum == sum && s.up == up) return s.big;
    from->GetDevice(&dev);
    if (dev && SUCCEEDED(dev->CreateTexture(N * up, N * up, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &big, 0)) &&
        SUCCEEDED(big->LockRect(0, &to, 0, 0))) {
        for (int y = 0; y < N * up; y++)
            for (int x = 0; x < N * up; x++) *(u32*)((u8*)to.pBits + y * to.Pitch + x * 4) = 0xFFFFFF;
        const std::vector<u8>& ours = LettersDrawn(sum, from);
        int drawn = 0;
        for (const SheetBox& b : boxes) {
            const int w = (b.x1 - b.x0) * up, h = (b.y1 - b.y0) * up;
            drawn += LetterPut(a, ours, b, up, [&](int x, int y, float v) {
                // The outermost line stays empty: the card mixes it with the letter next door
                if (!x || !y || x == w - 1 || y == h - 1) return;
                *(u32*)((u8*)to.pBits + (b.y0 * up + y) * to.Pitch + (b.x0 * up + x) * 4) =
                    (u32)(v * 255 + 0.5f) << 24 | 0xFFFFFF;
            });
        }
        big->UnlockRect(0);
        g_sheets.push_back({ sum, up, big });
        Log("letters: picture %X (%08X) %d times larger, %d of %d letters are ours, %d kept", id, sum, up, drawn,
            (int)boxes.size(), (int)g_sheets.size());
    }
    if (dev) dev->Release();
    return big;
}

// once a frame: which sheets the fonts have now
static void SheetFrame(int, int) {
    static bool on = Ini("sharpsheets", 1) && Ini("sharpletters", 1);
    static std::set<u32> ids;
    static void* of[3];
    static LONG level = -1;
    const float s = MenuUp() ? UiScale() : HudScale();
    const int up = s < 1.05f ? 0 : min(6, (int)ceilf(s));
    void* f[3] = { OvFont(F_HEADER), OvFont(F_MENU), OvFont(F_TEXT) };
    if (!on || !up || !f[0]) {
        g_sheetOf.clear();
        ids.clear();
        return;
    }
    if (level != g_changes || memcmp(f, of, sizeof f) || ids.empty()) {
        level = g_changes;
        memcpy(of, f, sizeof f);
        ids.clear();
        g_sheetBox.clear();
        static bool log = Ini("letterlog", 0);  // the boxes, for drawing letters into them (art/letters.py)
        for (int k = 0; k < 3; k++)
            for (u32 ch = 33; f[k] && ch < 0x2600; ch++) {  // beyond that the fonts have nothing the game writes
                const Glyph* g = GlyphOf(f[k], ch);
                if (!g || g->icon || (ch > 255 && g->ch != ch)) continue;
                const SheetBox b = { g->a[0], g->a[1], (u8)g->b[0], (u8)g->b[1] };
                if (log)
                    Log("glyph %d %02X %X %d %d %d %d size %d %d", k, ch, g->tex, b.x0, b.y0, b.x1, b.y1, g->size[0], g->size[1]);
                ids.insert(g->tex);
                if (b.x0 >= 0 && b.y0 >= 0 && b.x1 <= 128 && b.y1 <= 128) g_sheetBox[g->tex].push_back(b);
            }
        log = false;
        g_sheetOf.clear();
    }
    if (up != g_sheetUp) g_sheetOf.clear(), g_sheetUp = up;
    std::map<void*, std::pair<u32, IDirect3DTexture9*>> now;
    int made = 0;  // one a frame, so nothing stutters
    void* texts = *(void**)(*(u8**)0x8ABA30 + 0x14);
    for (u32 id : ids) {
        u8* t = (*(u8 * (__fastcall***)(void*, void*, u32, u32)) texts)[1](texts, 0, id, 0);
        IDirect3DTexture9* d3 = t ? *(IDirect3DTexture9**)(t + 0x2C) : 0;
        if (!d3) continue;
        auto was = g_sheetOf.find(d3);
        if (was != g_sheetOf.end()) {
            now.insert(*was);
            continue;
        }
        if (made++) continue;
        u32 sum = 0;
        IDirect3DTexture9* big = SheetMake(d3, up, g_sheetBox[id], id, sum);
        now[d3] = { sum, big };
    }
    if (!made) g_drawn.clear();
    g_sheetOf.swap(now);
    g_sheetNow = g_frame;
}

static IDirect3DBaseTexture9* SheetTex(IDirect3DBaseTexture9* tex) {
    if (g_sheetOf.empty() || g_frame - g_sheetNow > 1) return tex;
    auto s = g_sheetOf.find(tex);
    return s == g_sheetOf.end() || !s->second.second ? tex : s->second.second;
}
