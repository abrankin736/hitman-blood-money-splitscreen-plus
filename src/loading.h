// The loading screen (guide: ZLoader_Sequence_Player, PC:
// engine\drawing\_wintel\renderd3d\loader_sequence_player_wintel_d3d.cpp).
// The game pulls its 4:3 pictures over the whole window, so faces are too wide on 16:9, and shifts the red bar by dots of the
// screen
// instead of dots of the picture, so it starts half full there. With "New display and menus" the pictures keep their shape in the
// middle, and beside them the dial goes on: ground in the picture's own colours, ticks and both rows of numbers
// (tools/loading.py).
// Titles and names are drawn with letters of our own, fitted to the game's (art/title.py). All of it runs in the game's thread
// for this screen;
// the game stops that thread before it draws anything else.
#include "loading.inc"
#include "loadtext.inc"

struct LoadTile {
    unsigned short w, h;
    u8 a[0x28];
    IDirect3DTexture9* tex;  // 2C
    u8 b[0x14];
    u32 x, y;  // 44: place in the picture
    IDirect3DVertexBuffer9* at;
};

struct LoadPicture {
    LoadTile* tile;
    int n;
};

struct LoadScreen {
    u32 vt[3];
    u8* script;  // 0C
    u32 a;
    float time;  // 14
    u32 b[2];
    LoadPicture* pic;  // 20
    int n;
};

static_assert(sizeof(LoadTile) == 0x50 && sizeof(LoadScreen) == 0x28, "loading screen");

struct LoadLetters {
    int kind;  // 0 not looked at, 1 a picture or a line that is not known, 2 a line of ours
    int line;
    u32 colour;
};

static struct {
    bool on;
    LoadScreen* of;
    const u32* ground;
    IDirect3DTexture9 *dial, *sheet;
    LoadLetters text[24];
    std::vector<Vert> v;
} g_loader;

static const float LOAD_R = 910, LOAD_X = 79, LOAD_Y = 384;  // the dial on the right, in the picture's dots
static const int LOAD_DIAL = 416, LOAD_SHEET = 417;

typedef float(__fastcall* LoadValue_t)(void* script, void*, int pic, float time);
static const LoadValue_t LoadOpacity = (LoadValue_t)0x4675E0, LoadMultiply = (LoadValue_t)0x4676C0,
                         LoadPosX = (LoadValue_t)0x467EE0, LoadPosY = (LoadValue_t)0x467500;

static IDirect3DDevice9* LoadDevice() {
    u32 h = *P_DeviceHolder;
    return h ? *(IDirect3DDevice9**)(h + 4) : 0;
}

// the picture's scale and where its left edge is; false: the window is not wider than the picture
static bool LoadPlace(float& k, float& left, float& w, float& h) {
    u8* view = *(u8**)(*(u8**)0x81F820 + 0x97C);
    if (!view) return false;
    typedef int(__fastcall * Size_t)(void*);
    w = (float)(*(Size_t**)view)[0xB8 / 4](view), h = (float)(*(Size_t**)view)[0xBC / 4](view);
    if (h < 1 || w / h < 1.34f) return false;
    k = h / 768, left = (float)(int)((w - 1024 * k) / 2);
    return true;
}

static void LoadDraw(IDirect3DDevice9* d, IDirect3DTexture9* t) {
    if (g_loader.v.empty()) return;
    d->SetTexture(0, t);
    const DWORD how = t ? D3DTOP_MODULATE : D3DTOP_SELECTARG2;
    d->SetTextureStageState(0, D3DTSS_COLOROP, how);
    d->SetTextureStageState(0, D3DTSS_ALPHAOP, how);
    d->DrawPrimitiveUP(D3DPT_TRIANGLELIST, (UINT)g_loader.v.size() / 3, g_loader.v.data(), sizeof(Vert));
    g_loader.v.clear();
}

static void LoadStates(IDirect3DDevice9* d) {
    static const DWORD R[][2] = { { D3DRS_ZENABLE, 0 },
                                  { D3DRS_ZWRITEENABLE, 0 },
                                  { D3DRS_ALPHATESTENABLE, 0 },
                                  { D3DRS_ALPHABLENDENABLE, 1 },
                                  { D3DRS_SRCBLEND, D3DBLEND_SRCALPHA },
                                  { D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA },
                                  { D3DRS_BLENDOP, D3DBLENDOP_ADD },
                                  { D3DRS_CULLMODE, D3DCULL_NONE },
                                  { D3DRS_FOGENABLE, 0 },
                                  { D3DRS_LIGHTING, 0 },
                                  { D3DRS_STENCILENABLE, 0 },
                                  { D3DRS_SCISSORTESTENABLE, 0 },
                                  { D3DRS_COLORWRITEENABLE, 15 } };
    for (auto& r : R) d->SetRenderState((D3DRENDERSTATETYPE)r[0], r[1]);
    d->SetVertexShader(0);
    d->SetPixelShader(0);
    d->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    static const DWORD T[][2] = { { D3DTSS_COLORARG1, D3DTA_TEXTURE }, { D3DTSS_COLORARG2, D3DTA_DIFFUSE },
                                  { D3DTSS_ALPHAARG1, D3DTA_TEXTURE }, { D3DTSS_ALPHAARG2, D3DTA_DIFFUSE },
                                  { D3DTSS_TEXCOORDINDEX, 0 },         { D3DTSS_TEXTURETRANSFORMFLAGS, 0 } };
    for (auto& t : T) d->SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE)t[0], t[1]);
    d->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    d->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    static const DWORD S[][2] = { { D3DSAMP_MINFILTER, D3DTEXF_LINEAR },
                                  { D3DSAMP_MAGFILTER, D3DTEXF_LINEAR },
                                  { D3DSAMP_MIPFILTER, D3DTEXF_LINEAR },
                                  { D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP },
                                  { D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP } };
    for (auto& s : S) d->SetSamplerState(0, (D3DSAMPLERSTATETYPE)s[0], s[1]);
}

static u32 LoadColour(const float* rgb, float mul, float alpha) {
    u32 c = (u32)(max(0.0f, min(1.0f, alpha)) * 255 + .5f);
    for (int j = 0; j < 3; j++) c = c << 8 | (u32)(max(0.0f, min(255.0f, rgb[j] * mul)) + .5f);
    return c;
}

// Both sides of the picture, from the dial's line to the edge of the window: rows by height, columns outwards.
static void LoadSides(IDirect3DDevice9* d, float k, float left, float w, float mul) {
    static const int ROWS = 48, COLS = 20;
    static Vert at[ROWS + 1][COLS + 1], dial[ROWS + 1][COLS + 1];
    static const float LINES[3] = { 63, 72, 75 };
    const float reach = left / k + 60, end = 1024 + left / k + 1;  // the edge of the window, in the picture's dots
    for (int side = 0; side < 2; side++) {
        for (int r = 0; r <= ROWS; r++) {
            const float y = 768.0f * r / ROWS, dy = y - LOAD_Y;
            const float h = max(0.0f, min(15.0f, (y - 24) / 48));
            const int n = min(14, (int)h);
            float rgb[3];
            for (int j = 0; j < 3; j++) {
                const float a = (float)(g_loader.ground[n] >> (16 - 8 * j) & 255),
                            b = (float)(g_loader.ground[n + 1] >> (16 - 8 * j) & 255);
                rgb[j] = a + (b - a) * (h - n);
            }
            for (int c = 0; c <= COLS; c++) {
                // the first two columns are the soft edge, one dot of the screen wide
                const float edge = c < 2 ? (c ? .5f : -.5f) / k : 0;
                float x = LOAD_X + sqrtf((LOAD_R + edge) * (LOAD_R + edge) - dy * dy);
                if (c > 1) x += (end - x) * (c - 1) / (COLS - 1);
                const float out = max(0.0f, min(1.0f, (sqrtf((x - LOAD_X) * (x - LOAD_X) + dy * dy) - LOAD_R) / reach));
                Vert p = { 0, y * k - .5f, 0, 1, LoadColour(rgb, mul * (1 - .8f * powf(out, 1.3f)), c ? 1.0f : 0.0f), 0, 0 };
                p.x = (side ? x : 1024 - x) * k + left - .5f;
                at[r][c] = p;
                // the same picture for both, the left one turned by half a circle
                const float dx = 876 + (1140 - 876.0f) * c / COLS, far1 = sqrtf((dx - LOAD_X) * (dx - LOAD_X) + dy * dy) - LOAD_R;
                p.x = (side ? dx : 1024 - dx) * k + left - .5f;
                p.c = LoadColour(LINES, mul, .6f * (1 - .55f * max(0.0f, min(1.0f, far1 / reach))));
                p.u = (dx - 880) / 256, p.v = side ? y / 768 : 1 - y / 768;
                dial[r][c] = p;
            }
        }
        for (auto* m : { &at, &dial }) {
            for (int r = 0; r < ROWS; r++)
                for (int c = 0; c < COLS; c++)
                    for (int q : { 0, 1, 2, 2, 1, 3 }) g_loader.v.push_back((*m)[r + (q >> 1)][c + (q & 1)]);
            LoadDraw(d, m == &dial ? g_loader.dial : 0);
        }
    }
}

// Which line of letters is this picture? Known by the place and the number of its dots.
static void LoadLook(const LoadPicture& p, LoadLetters& l) {
    static const int W = 1024, H = 768;
    l.kind = 1;
    int x0 = W, y0 = H, x1 = 0, y1 = 0, n = 0;
    float sum[3] = {};
    for (int j = 0; j < p.n; j++) {
        const LoadTile& t = p.tile[j];
        D3DSURFACE_DESC is;
        D3DLOCKED_RECT r;
        if (!t.tex || FAILED(t.tex->GetLevelDesc(0, &is)) || is.Format != D3DFMT_A8R8G8B8 || is.Width != t.w ||
            is.Height != t.h || FAILED(t.tex->LockRect(0, &r, 0, D3DLOCK_READONLY)))
            return Log("loading screen: a picture cannot be read (format %d)", t.tex ? is.Format : 0);
        for (int y = 0; y < t.h; y++) {
            const u32* row = (u32*)((u8*)r.pBits + y * r.Pitch);
            for (int x = 0; x < t.w; x++) {
                if (row[x] >> 24 < 128) continue;
                const int ax = (int)t.x + x, ay = (int)t.y + y;
                n++;
                x0 = min(x0, ax), x1 = max(x1, ax + 1), y0 = min(y0, ay), y1 = max(y1, ay + 1);
                for (int c = 0; c < 3; c++) sum[c] += row[x] >> (16 - 8 * c) & 255;
            }
        }
        t.tex->UnlockRect(0);
    }
    for (auto& k : LOADLINES)
        if (k.x0 == x0 && k.y0 == y0 && k.x1 == x1 && k.y1 == y1 && abs(k.dots - n) <= n / 50) {
            for (float& c : sum) c /= n;
            l.line = (int)(&k - LOADLINES), l.colour = LoadColour(sum, 1, 1), l.kind = 2;
        }
}

// Asked for each picture just before it is drawn. What is under it is there already: so the sides follow the ground, the third
// one.
static float __fastcall hLoadOpacity(void* script, void* e, int pic, float time) {
    const float is = LoadOpacity(script, 0, pic, time);
    LoadScreen* s = g_loader.of;
    float k, left, w, h;
    IDirect3DDevice9* d = LoadDevice();
    if (!g_loader.on || !s || s->script != script || !d || !LoadPlace(k, left, w, h)) return is;
    const bool sides = pic == 3 && g_loader.ground && g_loader.dial;
    LoadLetters* l = g_loader.sheet && pic > 2 && pic < 24 && pic < s->n ? &g_loader.text[pic] : 0;
    if (l && !l->kind) LoadLook(s->pic[pic], *l);
    const bool letters = l && l->kind == 2 && is > .002f;
    if (!sides && !letters) return is;
    IDirect3DStateBlock9* was = 0;
    if (FAILED(d->CreateStateBlock(D3DSBT_ALL, &was))) return is;
    LoadStates(d);
    if (sides) LoadSides(d, k, left, w, LoadMultiply(script, 0, 2, time));
    if (letters) {
        const float white[3] = { (float)(l->colour >> 16 & 255), (float)(l->colour >> 8 & 255), (float)(l->colour & 255) };
        const u32 c = LoadColour(white, LoadMultiply(script, 0, pic, time), is);
        const float px = left + LoadPosX(script, 0, pic, time) * k - .5f, py = LoadPosY(script, 0, pic, time) * k - .5f;
        D3DSURFACE_DESC size;
        g_loader.sheet->GetLevelDesc(0, &size);
        for (int j = 0; j < LOADLINES[l->line].n; j++) {
            const LoadLetter& a = LOADLETTERS[LOADLINES[l->line].first + j];
            const float* const at = LOADSHEET[a.is];
            // a little more than the letter, so its edge is not cut
            const float ox = 4 * a.w / at[2], oy = 4 * a.h / at[3];
            for (int q : { 0, 1, 2, 2, 1, 3 }) {
                const float u = (q & 1) ? at[0] + at[2] + 4 : at[0] - 4, v = (q >> 1) ? at[1] + at[3] + 4 : at[1] - 4;
                g_loader.v.push_back({ px + ((q & 1) ? a.x + a.w + ox : a.x - ox) * k,
                                       py + ((q >> 1) ? a.y + a.h + oy : a.y - oy) * k, 0, 1, c, u / size.Width,
                                       v / size.Height });
            }
        }
        LoadDraw(d, g_loader.sheet);
    }
    was->Apply();
    was->Release();
    return letters ? 0 : is;  // 0: the game leaves its own out
}

typedef bool(__fastcall* LoadPart_t)(LoadScreen*, void*, int pic, int part);

// the four corners of one part of a picture
static bool __fastcall hLoadPart(LoadScreen* s, void*, int pic, int part) {
    const LoadPart_t old = (LoadPart_t)0x4ADE70;
    float k, left, w, h;
    g_loader.of = s;
    if (!g_loader.on || !s->script || !LoadPlace(k, left, w, h)) return old(s, 0, pic, part);
    LoadTile& t = s->pic[pic].tile[part];
    Vert* v = 0;
    if (!t.at || FAILED(t.at->Lock(0, 0, (void**)&v, 0)) || !v) return false;
    const float x = left + (t.x + LoadPosX(s->script, 0, pic, s->time)) * k - .5f,
                y = (t.y + LoadPosY(s->script, 0, pic, s->time)) * k - .5f;
    for (int q = 0; q < 4; q++)  // top left, bottom left, top right, bottom right
        v[q] = { x + (q >> 1) * t.w * k, y + (q & 1) * t.h * k, 0, 1, 0xFFFFFFFF, (float)(q >> 1), (float)(q & 1) };
    t.at->Unlock();
    return true;
}

typedef void(__fastcall* LoadStep_t)(void*, void*);
static LoadStep_t oLoadStart, oLoadEnd;

static void LoadClear() {
    g_loader.on = false, g_loader.of = 0;
    for (auto& l : g_loader.text) l = LoadLetters();
    if (g_loader.sheet) g_loader.sheet->Release(), g_loader.sheet = 0;
    if (g_loader.dial) g_loader.dial->Release(), g_loader.dial = 0;
}

static void __fastcall hLoadStart(void* t, void* e) {
    LoadClear();
    float k, left, w, h;
    IDirect3DDevice9* d = LoadDevice();
    if (HudNew() && Ini("loadwide", 1) && d && LoadPlace(k, left, w, h)) {
        typedef const char*(__fastcall * Text_t)(void*);
        const char* scene = ((Text_t)0x6F1AF0)(*(u8**)0x81F820 + 0x2BC);
        int level = -1;  // the hideout
        for (const char* c = scene; c && *c; c++)
            if ((*c == 'M' || *c == 'm') && isdigit((u8)c[1]) && isdigit((u8)c[2])) {
                level = (c[1] - '0') * 10 + c[2] - '0';
                break;
            }
        g_loader.ground = 0;
        for (auto& g : LOADGROUND)
            if (g.level == level) g_loader.ground = g.at;
        if (const std::vector<Pixels>* dots = g_loader.ground ? SignDots(LOAD_DIAL) : 0) g_loader.dial = DotsTex(d, *dots);
        if (const std::vector<Pixels>* dots = g_loader.dial ? SignDots(LOAD_SHEET) : 0) g_loader.sheet = DotsTex(d, *dots);
        g_loader.on = g_loader.dial != 0;
        Log("loading screen: level %d, %s", level, g_loader.on ? "ours beside it" : "as the game draws it");
    }
    oLoadStart(t, e);
}

static void __fastcall hLoadEnd(void* t, void* e) {
    oLoadEnd(t, e);  // waits for its thread
    LoadClear();
}

static void LoadScreenHook() {
    void** v = (void**)0x764DBC;
    if ((u32)v[1] != 0x4AE5F0 || (u32)v[2] != 0x4AD8A0 || !PatchCall(0x4AE1B8, 0x4675E0, hLoadOpacity) ||
        !PatchCall(0x4AE164, 0x4ADE70, hLoadPart))
        return Log("loading screen: the program looks different");
    oLoadStart = (LoadStep_t)PatchSlot(v + 1, hLoadStart);
    oLoadEnd = (LoadStep_t)PatchSlot(v + 2, hLoadEnd);
}
