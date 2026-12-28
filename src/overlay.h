// Text and windows of our own on the finished picture (dying players, a player's own inventory), in the lettering of the game.
// Its fonts are pictures with a table of letters (guide: ZTTFONT, SGlyph, ZCHAROBJ::CreateGeometry); the menu system finds them
// at the start of a level (SetupResourceGroups 0x5647E0) and keeps them: "Header", "Menu", "Text".
// the inventory's own colours (inventor.xml: InvColorSet, LightBluegreen)
enum { F_HEADER, F_MENU, F_TEXT };

static const D3DCOLOR C_WHITE = 0xFFECECEC, C_BLUE = 0xFFBED4D4;
static u8 *g_letters, *g_windows;  // and the window system (guide: ZWINDOWS)

static void __fastcall hGroups(void* t, void* e, void* win, void* fonts) {
    ((void(__fastcall*)(void*, void*, void*, void*))0x5647E0)(t, e, win, fonts);
    g_letters = (u8*)t;
    // the window system (guide: ZWINDOWS, table 0x77C484) from the menu's root window (ZWINGROUP::m_pSystem)
    g_windows = 0;
    for (int k = 0x40; k < 0x64 && win && !g_windows; k += 4) {
        u8* p = *(u8**)((u8*)win + k);
        if (Readable(p, 0x200) && *(u32*)p == 0x77C484) g_windows = p;
    }
    if (!g_windows) Log("letters: the window system is not where it should be, our pages have no mouse");
}

static void LettersHook() {
    if (!PatchCall(0x565F64, 0x5647E0, hGroups)) Log("no text of our own: the menu system looks different");
}

struct Glyph {
    u32 ch, tex;
    signed char a[2], b[2];
    u8 size[2];
    signed char start[2], step[2];
    u8 icon, rest;
};

static void* OvFont(int k) {
    void* f = g_letters ? *(void**)(g_letters + 0x20 + 4 * k) : 0;
    return f && (*(u32*)f == 0x77EBA4 || *(u32*)f == 0x77E94C) ? f : 0;
}

static const Glyph* GlyphOf(void* f, u32 ch) { return (*(const Glyph*(__fastcall***)(void*, void*, u32))f)[0x238 / 4](f, 0, ch); }

static float Kern(void* f, u32 a, u32 b) {
    return a ? (float)(*(int(__fastcall***)(void*, void*, u32, u32))f)[0x244 / 4](f, 0, a, b) : 0;
}

static u32 NextChar(const char*& t) { return ((u32(__cdecl*)(const char**))0x439110)(&t); }

struct Vert {
    float x, y, z, w;
    D3DCOLOR c;
    float u, v;
};

static std::vector<Vert> g_vert;
static IDirect3DTexture9 *g_vertTex, *g_sharp, *g_buttons, *g_items;  // letters.h, hud.h: drawn much smaller than they are
static IDirect3DDevice9* g_ovDev;
static IDirect3DStateBlock9* g_ovState;

static void OvDrop() {
    if (g_ovState) {
        g_ovState->Release();
        g_ovState = 0;
    }
    g_ovDev = 0;
}  // before the device is reset

static void OvFlush() {
    if (g_vert.empty()) return;
    IDirect3DDevice9* d = g_ovDev;
    d->SetTexture(0, g_vertTex);
    DWORD how = g_vertTex ? D3DTOP_MODULATE : D3DTOP_SELECTARG2;
    d->SetTextureStageState(0, D3DTSS_COLOROP, how);
    d->SetTextureStageState(0, D3DTSS_ALPHAOP, how);
    d->DrawPrimitiveUP(D3DPT_TRIANGLELIST, (UINT)g_vert.size() / 3, g_vert.data(), sizeof(Vert));
    g_vert.clear();
}

static void OvTex(IDirect3DTexture9* t) {
    if (t != g_vertTex) {
        OvFlush();
        auto fine = [](IDirect3DTexture9* q) { return q && (q == g_sharp || q == g_buttons || q == g_items); };
        if (fine(t) != fine(g_vertTex)) g_ovDev->SetSamplerState(0, D3DSAMP_MIPFILTER, fine(t) ? D3DTEXF_LINEAR : D3DTEXF_NONE);
        g_vertTex = t;
    }
}

static bool OvBegin(IDirect3DDevice9* d) {  // everything we change is put back by OvEnd
    if (!OvFont(F_MENU) || !OvFont(F_TEXT)) {
        static bool said;
        if (!said) Log("no text of our own: the game's letters are not there");
        said = true;
        return false;
    }
    if (g_ovDev != d) OvDrop();
    if (!g_ovState && FAILED(d->CreateStateBlock(D3DSBT_ALL, &g_ovState))) {
        g_ovState = 0;
        return false;
    }
    g_ovDev = d;
    g_ovState->Capture();
    g_vert.clear();
    g_vertTex = 0;
    static const DWORD R[][2] = { { D3DRS_ZENABLE, 0 },
                                  { D3DRS_ZWRITEENABLE, 0 },
                                  { D3DRS_ALPHATESTENABLE, 0 },
                                  { D3DRS_ALPHABLENDENABLE, 1 },
                                  { D3DRS_SRCBLEND, D3DBLEND_SRCALPHA },
                                  { D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA },
                                  { D3DRS_BLENDOP, D3DBLENDOP_ADD },
                                  { D3DRS_SEPARATEALPHABLENDENABLE, 0 },
                                  { D3DRS_CULLMODE, D3DCULL_NONE },
                                  { D3DRS_FILLMODE, D3DFILL_SOLID },
                                  { D3DRS_SHADEMODE, D3DSHADE_GOURAUD },
                                  { D3DRS_FOGENABLE, 0 },
                                  { D3DRS_LIGHTING, 0 },
                                  { D3DRS_SPECULARENABLE, 0 },
                                  { D3DRS_STENCILENABLE, 0 },
                                  { D3DRS_SCISSORTESTENABLE, 0 },
                                  { D3DRS_CLIPPLANEENABLE, 0 },
                                  { D3DRS_COLORWRITEENABLE, 15 },
                                  { D3DRS_SRGBWRITEENABLE, 0 },
                                  { D3DRS_TEXTUREFACTOR, 0xFFFFFFFF },
                                  { D3DRS_WRAP0, 0 } };
    for (auto& r : R) d->SetRenderState((D3DRENDERSTATETYPE)r[0], r[1]);
    d->SetVertexShader(0);
    d->SetPixelShader(0);
    d->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
    static const DWORD T[][2] = { { D3DTSS_COLORARG1, D3DTA_TEXTURE }, { D3DTSS_COLORARG2, D3DTA_DIFFUSE },
                                  { D3DTSS_ALPHAARG1, D3DTA_TEXTURE }, { D3DTSS_ALPHAARG2, D3DTA_DIFFUSE },
                                  { D3DTSS_TEXCOORDINDEX, 0 },         { D3DTSS_TEXTURETRANSFORMFLAGS, 0 },
                                  { D3DTSS_RESULTARG, D3DTA_CURRENT } };
    for (auto& t : T) d->SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE)t[0], t[1]);
    d->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    d->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    static const DWORD S[][2] = { { D3DSAMP_MINFILTER, D3DTEXF_LINEAR },   { D3DSAMP_MAGFILTER, D3DTEXF_LINEAR },
                                  { D3DSAMP_MIPFILTER, D3DTEXF_NONE },     { D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP },
                                  { D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP }, { D3DSAMP_SRGBTEXTURE, 0 } };
    for (auto& s : S) d->SetSamplerState(0, (D3DSAMPLERSTATETYPE)s[0], s[1]);
    return true;
}

static void OvEnd() {
    OvFlush();
    g_ovState->Apply();
}

static void OvQuad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, D3DCOLOR c) {
    Vert q[4] = {
        { x0, y0, 0, 1, c, u0, v0 }, { x1, y0, 0, 1, c, u1, v0 }, { x0, y1, 0, 1, c, u0, v1 }, { x1, y1, 0, 1, c, u1, v1 }
    };
    for (int k : { 0, 1, 2, 2, 1, 3 }) {
        g_vert.push_back(q[k]);
        g_vert.back().x -= 0.5f;
        g_vert.back().y -= 0.5f;
    }
}

static void OvBox(float x, float y, float w, float h, D3DCOLOR c) {
    OvTex(0);
    OvQuad(x, y, x + w, y + h, 0, 0, 0, 0, c);
}

// the point is on the side w goes to
static void OvArrow(float x, float y, float w, float h, D3DCOLOR c) {
    OvTex(0);
    float p[3][2] = { { x, y }, { x, y + h }, { x + w, y + h / 2 } };
    for (auto& a : p) g_vert.push_back({ a[0] - 0.5f, a[1] - 0.5f, 0, 1, c, 0, 0 });
}

static float OvWidth(int font, const char* t, float s, const char* end = 0) {
    void* f = OvFont(font);
    float x = 0;
    u32 was = 0;
    while (!end || t < end) {
        u32 ch = NextChar(t);
        if (!ch || ch == '\n') break;
        const Glyph* g = GlyphOf(f, ch);
        x += g->step[0] - (ch == ' ' ? 0 : Kern(f, was, ch));
        was = ch == ' ' ? 0 : ch;
    }
    return x * s;
}

// Test dumpletters=1: the pictures the letters come from, each saved once, and where each letter is in them
static int g_dumpLetters = -1;

static void LetterDump(int font, u32 ch, const Glyph* g, IDirect3DTexture9* t) {
    static std::set<u32> had, pics;
    if (g_dumpLetters < 0) g_dumpLetters = Ini("dumpletters", 0);
    if (!g_dumpLetters || !had.insert(font << 24 | ch).second) return;
    typedef HRESULT(WINAPI * Save)(const char*, int, IDirect3DBaseTexture9*, const PALETTEENTRY*);
    HMODULE x = GetModuleHandleA("d3dx9_27.dll");
    Save save = x ? (Save)GetProcAddress(x, "D3DXSaveTextureToFileA") : 0;
    D3DSURFACE_DESC d;
    t->GetLevelDesc(0, &d);
    char f[MAX_PATH];
    sprintf_s(f, "%s\\letters_%08X.png", g_dir, g->tex);
    if (save && pics.insert(g->tex).second) save(f, 3, t, 0);
    Log("letter: font %d '%c' %u in %08X (%ux%u format %u pool %d): %d %d to %d %d, size %d %d, start %d %d, step %d %d, icon %d",
        font, ch < 127 ? ch : '?', ch, g->tex, d.Width, d.Height, d.Format, d.Pool, g->a[0], g->a[1], g->b[0], g->b[1],
        g->size[0], g->size[1], g->start[0], g->start[1], g->step[0], g->step[1], g->icon);
}

// top: of the capital letters; gives back where the line ends
static bool SharpDraw(int font, u32 ch, const Glyph* g, float x, float y, float s, D3DCOLOR c);

static float OvLine(int font, float x, float top, float s, const char* t, D3DCOLOR c, const char* end = 0) {
    void* f = OvFont(font);
    u32 was = 0;
    void* texts = *(void**)(*(u8**)0x8ABA30 + 0x14);
    float y = top - GlyphOf(f, 'H')->start[1] * s;
    while (!end || t < end) {
        u32 ch = NextChar(t);
        if (!ch || ch == '\n') break;
        const Glyph* g = GlyphOf(f, ch);
        if (ch == ' ') {
            x += g->step[0] * s;
            was = 0;
            continue;
        }
        x -= Kern(f, was, ch) * s;
        was = ch;
        if (s > 1.05f && SharpDraw(font, ch, g, x, y, s, c)) {
            x += g->step[0] * s;
            continue;
        }
        u8* tex = (*(u8 * (__fastcall***)(void*, void*, u32, u32)) texts)[1](texts, 0, g->tex, 0);
        IDirect3DTexture9* d3 = tex ? *(IDirect3DTexture9**)(tex + 0x2C) : 0;
        // half a dot less on every side, or the letters beside it in the picture show
        if (d3) {
            if (g_dumpLetters) LetterDump(font, ch, g, d3);
            OvTex(d3);
            float gx = x + g->start[0] * s, gy = y + g->start[1] * s, w = g->size[0], h = g->size[1], u = g->a[0] / 128.0f,
                  v = g->a[1] / 128.0f, du = g->b[0] / 128.0f - u, dv = g->b[1] / 128.0f - v, ex = 0.5f / max(w, 1.0f),
                  ey = 0.5f / max(h, 1.0f);
            OvQuad(gx + w * ex * s, gy + h * ey * s, gx + w * (1 - ex) * s, gy + h * (1 - ey) * s, u + du * ex, v + dv * ey,
                   u + du * (1 - ex), v + dv * (1 - ey), g->icon ? c | 0xFFFFFF : c);
        }
        x += g->step[0] * s;
    }
    return x;
}

// broken at blanks to fit into w; gives back where the next line would be. With wide it only measures
static float OvWords(int font, float x, float top, float w, float s, float step, const char* t, D3DCOLOR c, bool middle = false,
                     float* wide = 0) {
    while (*t) {
        const char *from = t, *cut = 0, *p = t;
        for (;;) {
            const char* at = p;
            u32 ch = NextChar(p);
            if (!ch || ch == '\n') {
                cut = at;
                t = ch ? p : at;
                break;
            }
            if (OvWidth(font, from, s, p) > w && ch != ' ') {
                if (!cut) {
                    cut = at > from ? at : p;
                    t = cut;
                } else
                    t = cut + 1;
                break;
            }
            if (ch == ' ') cut = at;
        }
        if (wide)
            *wide = max(*wide, OvWidth(font, from, s, cut));
        else
            OvLine(font, middle ? x + (w - OvWidth(font, from, s, cut)) / 2 : x, top, s, from, c, cut);
        top += step;
    }
    return top;
}

// in the middle, on a dark strip between two thin lines as in the game's own displays
static void OvNotice(const RECT& r, float s, const char* t, D3DCOLOR c) {
    float w = (r.right - r.left) * 0.9f, x = r.left + w / 18, top = (float)r.top, wide = 0,
          end = OvWords(F_MENU, x, top, w, s, 18 * s, t, c, true, &wide), bx = x + (w - wide) / 2 - 10 * s, bw = wide + 20 * s,
          by = top - 5 * s, bh = end - top + 4 * s;
    OvBox(bx, by, bw, bh, 0xB0000000);
    OvBox(bx, by, bw, s, 0xFFC0C0C0);
    OvBox(bx, by + bh, bw, s, 0xFFC0C0C0);
    OvWords(F_MENU, x, top, w, s, 18 * s, t, c, true);
}

// the part of the screen a player looks at, and how large our text is there (1 = as the game's at 1280x720)
static RECT PartOf(int i, int W, int H) {
    if (!g_two || g_views < 2) return { 0, 0, W, H };
    int v = i - 1, w = W / 2, h = H / 2;
    if (Stacked()) return { 0, v * h, W, v * h + h };
    if (g_views == 2) return { v * w, 0, v * w + w, H };
    return { v % 2 * w, v / 2 * h, v % 2 * w + w, v / 2 * h + h };
}

static float OvScale(int H) { return H / 720.0f * (g_two && g_views > 2 ? 0.9f : 1.0f) * Larger(!MenuUp()); }
