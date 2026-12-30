// The game's letters, clean at every size. The game has them as small pictures, which get soft when they are drawn larger. Ours
// are drawn new as shapes, fitted to the originals (art/letters.py; pictures in art/letters, one for each of the game's nine):
// same look, same place, no line of text moves. Letters not drawn there stay the game's own.
static const int SH_W = 1024, SH_H = 2048, SH_UP = 4, SH_PAD = 2;  // SH_PAD: empty dots of the game's picture around each letter
static IDirect3DDevice9* g_sharpDev;

static const int DRAWN = 8;  // dots of ours for each dot of the game's
static const u32 LETTERS[9] = { 0x18F59B85, 0xEF33AA15, 0x8B125935, 0x29D769C5, 0x0AD94585,
                                0x89599585, 0x73A79375, 0x76A18735, 0x81EB3A85 };  // the game's pictures, by what is in them
static std::map<u32, std::vector<u8>> g_drawn;  // ours, as long as something is made of them. Only for the thread of ahead.h

static void AheadIdle() { g_drawn.clear(); }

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
static const std::vector<u8>& LettersDrawn(u32 sum) {
    auto was = g_drawn.find(sum);
    if (was != g_drawn.end()) return was->second;
    std::vector<u8>& to = g_drawn[sum];
    for (int k = 0; k < 9; k++) {
        Pixels d;
        if (LETTERS[k] != sum || !Unpack(241 + k, 0, 0, d) || d.w != 128 * DRAWN || d.h != 128 * DRAWN) continue;
        to.resize(d.at.size());
        for (size_t i = 0; i < to.size(); i++) to[i] = (u8)(d.at[i] >> 8);
    }
    return to;
}

struct LetterDots {
    float v[128][128];
};

struct SheetBox {
    int x0, y0, x1, y1;
};

static float Cubic(float a, float b, float c, float d, float t) {
    return b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
}

// The letter in box b, up times larger: put(x, y, how much of the dot it covers), x and y from the corner of the box. Ours if
// it is drawn, or else the game's, enlarged smoothly and nothing more: that is how it looks without us. Nothing next to the box
// comes in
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

struct SharpGlyph {  // one letter to be drawn: from which of the game's pictures, where in it, and where in ours
    std::shared_ptr<LetterDots> of;
    u32 sum;
    SheetBox b;
    int x, y;
};

static struct {
    Later job;
    std::vector<Pixels> all;
    std::vector<SharpGlyph> list;
} g_sharpJob;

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
static void SharpPut(Pixels& to, int x, int y, float white, float whole) {
    u8* p = (u8*)&to.at[(size_t)y * to.w + x];
    whole = max(whole, white);
    p[0] = p[1] = p[2] = (u8)(whole > 0 ? white / whole * 255 + 0.5f : 255);
    p[3] = (u8)(whole * 255 + 0.5f);
}

// a letter gets its place; the game's picture of it is read once
static bool SharpPlan(void* f, u32 ch, SharpCell& c) {
    const Glyph* g = GlyphOf(f, ch);
    void* texts = *(void**)(*(u8**)0x8ABA30 + 0x14);
    u8* tex = g ? (*(u8 * (__fastcall***)(void*, void*, u32, u32)) texts)[1](texts, 0, g->tex, 0) : 0;
    IDirect3DTexture9* d3 = tex ? *(IDirect3DTexture9**)(tex + 0x2C) : 0;
    static std::map<void*, std::pair<u32, std::shared_ptr<LetterDots>>> read;
    if (g_sharpJob.list.empty()) read.clear();
    if (!d3 || g->icon) return false;
    auto at = read.find(d3);
    if (at == read.end()) {
        auto a = std::make_shared<LetterDots>();
        const u32 sum = LettersRead(d3, a->v);
        at = read.insert({ d3, { sum, a } }).first;
    }
    const SheetBox b = { g->a[0], g->a[1], (u8)g->b[0], (u8)g->b[1] };
    const int cw = (b.x1 - b.x0 + 2 * SH_PAD) * SH_UP, chh = (b.y1 - b.y0 + 2 * SH_PAD) * SH_UP;
    int x0, y0;
    if (!at->second.first || b.x0 < 0 || b.y0 < 0 || b.x1 > 128 || b.y1 > 128 || b.x1 <= b.x0 || b.y1 <= b.y0 ||
        !SharpRoom(cw, chh, x0, y0))
        return false;
    g_sharpJob.list.push_back({ at->second.second, at->second.first, b, x0, y0 });
    c = { (float)x0 / SH_W, (float)y0 / SH_H, (float)(x0 + cw) / SH_W, (float)(y0 + chh) / SH_H, true };
    return true;
}

// the tick of a box, 17 x 17 as the game's, from its line
static void SharpMakeTick(Pixels& to, int x0, int y0) {
    const int n = 20 * SH_UP;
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
}

// everything of the game's is read here, the drawing itself is done in the thread of ahead.h
static void SharpAsk() {
    auto& q = g_sharpJob;
    if (q.job || g_sharp || !OvFont(F_HEADER)) return;
    memset(g_sharpAt, 0, sizeof g_sharpAt);
    memset(&g_sharpTick, 0, sizeof g_sharpTick);
    g_sharpX = g_sharpY = g_sharpTall = 0;
    q.list.clear();
    for (int font : { F_HEADER, F_MENU, F_TEXT })
        for (u32 ch = 33; ch < 127 && OvFont(font); ch++) SharpPlan(OvFont(font), ch, g_sharpAt[font][ch]);
    const int n = 20 * SH_UP;
    int tx = -1, ty = -1;
    if (SharpRoom(n, n, tx, ty))
        g_sharpTick = { (float)tx / SH_W, (float)ty / SH_H, (float)(tx + n) / SH_W, (float)(ty + n) / SH_H, true };
    q.job = Soon([&q, tx, ty] {
        q.all.assign(1, {});
        Pixels& to = q.all[0];
        to.w = SH_W, to.h = SH_H;
        to.at.assign((size_t)SH_W * SH_H, 0);
        for (const SharpGlyph& g : q.list)
            LetterPut(g.of->v, LettersDrawn(g.sum), g.b, SH_UP,
                      [&](int x, int y, float v) { SharpPut(to, g.x + SH_PAD * SH_UP + x, g.y + SH_PAD * SH_UP + y, v, v); });
        if (tx >= 0) SharpMakeTick(to, tx, ty);
        q.all.push_back(Half(q.all[0]));
        q.all.push_back(Half(q.all[1]));
    });
}

static bool SharpReady() {
    static int faults;
    auto& q = g_sharpJob;
    if (g_sharp && g_sharpDev == g_ovDev) return true;
    if (g_sharp) g_sharp->Release(), g_sharp = 0;
    if (faults > 2) return false;
    SharpAsk();
    if (!Ready(q.job)) return false;  // the game's own until then
    g_sharpDev = g_ovDev;
    g_sharp = DotsTex(g_ovDev, q.all);
    Log("letters: %d sharp ones made, %d of %d lines used", (int)q.list.size(), g_sharpY + g_sharpTall, SH_H);
    q.job = 0;
    q.all.clear(), q.list.clear();
    if (!g_sharp) faults++;
    return g_sharp != 0;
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

struct SheetFrom {  // one of the game's pictures of letters: its dots and where the letters are
    std::shared_ptr<LetterDots> a;
    std::vector<SheetBox> boxes;
};

struct SheetJob {
    Later job;
    Pixels d;
    int drawn = 0, of = 0;
};

static std::map<u32, SheetFrom> g_sheetFrom;  // by its sum: the same in every level
static std::map<std::pair<u32, int>, std::shared_ptr<SheetJob>> g_sheetJobs;

// one picture is to be drawn up times larger, in the thread of ahead.h
static void SheetAsk(u32 sum, int up) {
    for (auto& s : g_sheets)
        if (s.sum == sum && s.up == up) return;
    auto& j = g_sheetJobs[{ sum, up }];
    if (j) return;
    j = std::make_shared<SheetJob>();
    const SheetFrom from = g_sheetFrom[sum];
    SheetJob* q = j.get();
    j->job = Soon([q, from, sum, up] {
        const int N = 128 * up;
        q->d.w = q->d.h = N;
        q->d.at.assign((size_t)N * N, 0xFFFFFF);
        const std::vector<u8>& ours = LettersDrawn(sum);
        q->of = (int)from.boxes.size();
        for (const SheetBox& b : from.boxes) {
            const int w = (b.x1 - b.x0) * up, h = (b.y1 - b.y0) * up;
            q->drawn += LetterPut(from.a->v, ours, b, up, [&](int x, int y, float v) {
                // The outermost line stays empty: the card mixes it with the letter next door
                if (!x || !y || x == w - 1 || y == h - 1) return;
                q->d.at[(size_t)(b.y0 * up + y) * N + b.x0 * up + x] = (u32)(v * 255 + 0.5f) << 24 | 0xFFFFFF;
            });
        }
    });
}

// ours, when it is ready
static IDirect3DTexture9* SheetTake(u32 sum, int up, IDirect3DTexture9* like) {
    for (auto& s : g_sheets)
        if (s.sum == sum && s.up == up) return s.big;
    SheetAsk(sum, up);
    auto j = g_sheetJobs[{ sum, up }];
    if (!Ready(j->job)) return 0;
    std::vector<Pixels> one(1);
    one[0] = std::move(j->d);
    g_sheetJobs.erase({ sum, up });
    IDirect3DDevice9* dev = 0;
    like->GetDevice(&dev);
    IDirect3DTexture9* big = DotsTex(dev, one);
    if (dev) dev->Release();
    g_sheets.push_back({ sum, up, big });
    Log("letters: picture %08X %d times larger, %d of %d letters are ours, %d kept", sum, up, j->drawn, j->of,
        (int)g_sheets.size());
    return big;
}

// How much larger the sheet is for letters drawn at s: as fine as the card can take without leaving dots out (it mixes two by
// two), so all pages come out alike (report 199)
static int SheetUp(float s) { return s < 0.95f ? 0 : max(2, min(6, (int)floorf(2 * s))); }

// a page will need them this large soon
static void SheetsAhead(int up) {
    static bool on = Ini("sharpsheets", 1) && Ini("sharpletters", 1);
    if (!on || up < 2) return;
    for (auto& f : g_sheetFrom) SheetAsk(f.first, up);
}

// once a frame: which sheets the fonts have now
static void SheetFrame(int, int) {
    static bool on = Ini("sharpsheets", 1) && Ini("sharpletters", 1);
    static std::set<u32> ids;
    static std::map<void*, u32> sums;  // of this level's pictures
    static void* of[3];
    static LONG level = -1;
    const float s = MenuUp() ? UiScale() : HudScale();
    // 1.04 on a Steam Deck: the game's get soft there too, and at 1 (the newspaper) they are softer than on every other page
    const int up = SheetUp(s);
    void* f[3] = { OvFont(F_HEADER), OvFont(F_MENU), OvFont(F_TEXT) };
    if (f[0] && Ini("sharpletters", 1)) SharpAsk();
    if (!on || !f[0]) {
        g_sheetOf.clear();
        ids.clear();
        return;
    }
    if (level != g_changes || memcmp(f, of, sizeof f) || ids.empty()) {
        level = g_changes;
        memcpy(of, f, sizeof f);
        ids.clear();
        g_sheetBox.clear();
        sums.clear();
        static bool log = Ini("letterlog", 0);  // the boxes, for drawing letters into them (art/letters.py)
        for (int k = 0; k < 3; k++)
            for (u32 ch = 33; f[k] && ch < 0x2600; ch++) {  // beyond that the fonts have nothing the game writes
                const Glyph* g = GlyphOf(f[k], ch);
                if (!g || g->icon || (ch > 255 && g->ch != ch)) continue;
                const SheetBox b = { g->a[0], g->a[1], (u8)g->b[0], (u8)g->b[1] };
                if (log)
                    Log("glyph %d %02X %X %d %d %d %d size %d %d start %d %d", k, ch, g->tex, b.x0, b.y0, b.x1, b.y1, g->size[0],
                        g->size[1], g->start[0], g->start[1]);
                ids.insert(g->tex);
                if (b.x0 >= 0 && b.y0 >= 0 && b.x1 <= 128 && b.y1 <= 128) g_sheetBox[g->tex].push_back(b);
            }
        log = false;
        g_sheetOf.clear();
    }
    if (up != g_sheetUp) g_sheetOf.clear(), g_sheetUp = up;
    std::map<void*, std::pair<u32, IDirect3DTexture9*>> now;
    void* texts = *(void**)(*(u8**)0x8ABA30 + 0x14);
    for (u32 id : ids) {
        u8* t = (*(u8 * (__fastcall***)(void*, void*, u32, u32)) texts)[1](texts, 0, id, 0);
        IDirect3DTexture9* d3 = t ? *(IDirect3DTexture9**)(t + 0x2C) : 0;
        if (!d3) continue;
        auto was = g_sheetOf.find(d3);
        u32 sum = 0;
        if (was != g_sheetOf.end()) {
            if (was->second.second || !was->second.first || !up) {
                now.insert(*was);
                continue;
            }
            sum = was->second.first;
        } else if (sums.count(d3)) {
            sum = sums[d3];
        } else {
            auto a = std::make_shared<LetterDots>();
            sum = sums[d3] = LettersRead(d3, a->v);
            if (sum && !g_sheetFrom.count(sum)) g_sheetFrom[sum] = { a, g_sheetBox[id] };
        }
        now[d3] = { sum, sum && up ? SheetTake(sum, up, d3) : 0 };
    }
    g_sheetOf.swap(now);
    g_sheetNow = g_frame;
}

static IDirect3DBaseTexture9* SheetTex(IDirect3DBaseTexture9* tex) {
    if (g_sheetOf.empty() || g_frame - g_sheetNow > 1) return tex;
    auto s = g_sheetOf.find(tex);
    return s == g_sheetOf.end() || !s->second.second ? tex : s->second.second;
}
