// Text and windows of our own on the finished picture (dying players, a player's own inventory), in the lettering of the game.
// Its fonts are pictures with a table of letters (guide: ZTTFONT, SGlyph, ZCHAROBJ::CreateGeometry); the menu system finds them
// at the start of a level (SetupResourceGroups 0x5647E0) and keeps them: "Header", "Menu", "Text".
// the inventory's own colours (inventor.xml: InvColorSet, LightBluegreen)
enum { F_HEADER, F_MENU, F_TEXT };

static const D3DCOLOR C_WHITE = 0xFFECECEC, C_BLUE = 0xFFBED4D4;
static const D3DCOLOR C_ENTRY = 0xFFFDFDFD;  // what can be chosen on the game's menus is brighter than their headings
static u8 *g_letters, *g_windows;  // and the window system (guide: ZWINDOWS)

static void __fastcall hGroups(void* t, void* e, void* win, void* fonts) {
    ((void(__fastcall*)(void*, void*, void*, void*))0x5647E0)(t, e, win, fonts);
    g_letters = (u8*)t;
    // the window system (guide: ZWINDOWS, table 0x77C484) from the menu's root window (ZWINGROUP::m_pSystem)
    g_windows = 0;
    for (int k = 0x40; k < 0x64 && win && !g_windows; k += 4) {
        u8* p = *(u8**)((u8*)win + k);
        if (Readable(p, 0x200) && WordAt(p) == 0x77C484) g_windows = p;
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
// letters.h, hud.h: drawn much smaller than they are
static IDirect3DTexture9 *g_vertTex, *g_sharp, *g_buttons, *g_items, *g_mapSigns, *g_newsTex;
static IDirect3DDevice9* g_ovDev;
static IDirect3DStateBlock9* g_ovState;
static IDirect3DVertexBuffer9* g_ovFrom;  // the game's buffer and the place in it (StreamKeep, device.h)
static UINT g_ovAt, g_ovStride;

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
        auto fine = [](IDirect3DTexture9* q) {
            return q && (q == g_sharp || q == g_buttons || q == g_items || q == g_mapSigns || q == g_newsTex);
        };
        if (fine(t) != fine(g_vertTex)) g_ovDev->SetSamplerState(0, D3DSAMP_MIPFILTER, fine(t) ? D3DTEXF_LINEAR : D3DTEXF_NONE);
        // Letters: the one copy that is at least as large as they are drawn, as the game's own pages have them (SheetFrame).
        // Mixed with the next smaller one they were softer than there (report 199). evenletters=0: mixed
        static const bool even = Ini("evenletters", 1) != 0;
        if (even && (t == g_sharp) != (g_vertTex == g_sharp)) {
            const float less = t && t == g_sharp ? -0.5f : 0.0f;
            g_ovDev->SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, *(const DWORD*)&less);
            if (t && t == g_sharp)
                g_ovDev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
            else if (fine(t))
                g_ovDev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
        }
        g_vertTex = t;
    }
}

static bool OvBegin(IDirect3DDevice9* d, bool letters = true) {  // everything we change is put back by OvEnd
    if (letters && (!OvFont(F_MENU) || !OvFont(F_TEXT))) {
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
    if (g_ovFrom) g_ovFrom->Release(), g_ovFrom = 0;
    if (FAILED(d->GetStreamSource(0, &g_ovFrom, &g_ovAt, &g_ovStride))) g_ovFrom = 0;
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
    static const DWORD S[][2] = { { D3DSAMP_MINFILTER, D3DTEXF_LINEAR },
                                  { D3DSAMP_MAGFILTER, D3DTEXF_LINEAR },
                                  { D3DSAMP_MIPFILTER, D3DTEXF_NONE },
                                  { D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP },
                                  { D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP },
                                  { D3DSAMP_SRGBTEXTURE, 0 },
                                  { D3DSAMP_MIPMAPLODBIAS, 0 },
                                  { D3DSAMP_MAXMIPLEVEL, 0 } };
    for (auto& s : S) d->SetSamplerState(0, (D3DSAMPLERSTATETYPE)s[0], s[1]);
    return true;
}

static void OvEnd() {
    OvFlush();
    g_ovState->Apply();
    if (g_ovFrom) g_ovDev->SetStreamSource(0, g_ovFrom, g_ovAt, g_ovStride), g_ovFrom->Release(), g_ovFrom = 0;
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

static float OvLetters(int font, float x, float top, float s, const char* t, D3DCOLOR c, const char* end = 0) {
    void* f = OvFont(font);
    u32 was = 0;
    void* texts = *(void**)(*(u8**)0x8ABA30 + 0x14);
    const float up = GlyphOf(f, 'H')->start[1] * s;
    // ours: the capitals begin half a dot of the game's below that, and there a whole dot of the screen begins
    float y = top - up, fine = floorf(top + .5f * s + .5f) - .5f * s - up;
    // Every word begins on a whole dot: one line of a list was sharp and the next, a third of a dot further, soft (report 199)
    static const bool whole = Ini("wholewords", 1) != 0;
    float on = 0;
    bool begins = true;
    while (!end || t < end) {
        u32 ch = NextChar(t);
        if (!ch || ch == '\n') break;
        const Glyph* g = GlyphOf(f, ch);
        if (ch == ' ') {
            x += g->step[0] * s;
            was = 0;
            begins = true;
            continue;
        }
        x -= Kern(f, was, ch) * s;
        was = ch;
        if (begins && whole) {
            const float at = x + g->start[0] * s;
            on = floorf(at + .5f) - at;
        }
        begins = false;
        if (SharpDraw(font, ch, g, x + on, fine, s, c)) {  // at every size: also a little larger or smaller the game's are soft
            x += g->step[0] * s;
            continue;
        }
        u8* tex = (*(u8 * (__fastcall***)(void*, void*, u32, u32)) texts)[1](texts, 0, g->tex, 0);
        IDirect3DTexture9* d3 = tex ? *(IDirect3DTexture9**)(tex + 0x2C) : 0;
        // half a dot less on every side, or the letters beside it in the picture show
        if (d3) {
            if (g_dumpLetters) LetterDump(font, ch, g, d3);
            OvTex(d3);
            float gx = x + on + g->start[0] * s, gy = y + g->start[1] * s, w = g->size[0], h = g->size[1], u = g->a[0] / 128.0f,
                  v = g->a[1] / 128.0f, du = g->b[0] / 128.0f - u, dv = g->b[1] / 128.0f - v, ex = 0.5f / max(w, 1.0f),
                  ey = 0.5f / max(h, 1.0f);
            OvQuad(gx + w * ex * s, gy + h * ey * s, gx + w * (1 - ex) * s, gy + h * (1 - ey) * s, u + du * ex, v + dv * ey,
                   u + du * (1 - ex), v + dv * (1 - ey), g->icon ? c | 0xFFFFFF : c);
        }
        x += g->step[0] * s;
    }
    return x;
}

// The game's own rule for its menus (guide: ZResourceManager::AddLineObj): everything written has a black copy of itself one dot
// further right and down. Ours the same, wherever it is written, and signs, arrows and sliders too (issue 37). oneshadow=0: off
static float OvShade(float s) {
    static const bool on = Ini("oneshadow", 1) != 0;
    return on ? max(1.0f, floorf(s + .5f)) : 0;
}

static bool g_ovBare;  // what is written now has a shadow of its own kind

static float OvLine(int font, float x, float top, float s, const char* t, D3DCOLOR c, const char* end = 0) {
    const float d = g_ovBare ? 0 : OvShade(s);
    // dark letters stand on something light and have none
    if (d && max(c >> 16 & 255, max(c >> 8 & 255, c & 255)) > 0x50) OvLetters(font, x + d, top + d, s, t, c & 0xFF000000, end);
    return OvLetters(font, x, top, s, t, c, end);
}

// How strongly the chosen entry is seen: it goes out within half a second and is back in a quarter (guide:
// ZWINDOWS::UpdateAlpha).
// The game's own value, so its pages and ours beat alike and together; by the clock should it stand still
static u32 MenuBeat() {
    static float was;
    static DWORD at;
    const DWORD now = GetTickCount();
    if (g_windows && Readable(g_windows + 0x1EC, 4)) {
        const float f = *(float*)(g_windows + 0x1EC);
        if (f != was) was = f, at = now;
        if (now - at < 200 && f >= 0 && f <= 2) return (u32)(fabsf(f - 1) * 200 + 50);
    }
    const u32 t = now % 750;
    return t < 500 ? 250 - t * 2 / 5 : 50 + (t - 500) * 4 / 5;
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

// The ground and the lines of the display while playing (art/hud.py, BACK_X and LINE_X: measured on the original): how strong
// each is, by dots of the game's picture. Beyond 57 dots they fade out; a wider strip is the same with more in the middle.
static const float FADE_LINE[][2] = { { 0, 1 },      { 46, .98f }, { 54, .94f }, { 58, .86f }, { 61, .79f }, { 64, .69f },
                                      { 67, .565f }, { 70, .43f }, { 73, .30f }, { 76, .18f }, { 79, .09f }, { 84, 0 } };
static const float FADE_BACK[][2] = { { 0, .425f },  { 12, .40f },  { 57, .392f }, { 63, .365f }, { 66, .34f }, { 68, .275f },
                                      { 71, .205f }, { 74, .135f }, { 77, .08f },  { 80, .04f },  { 84, 0 } };

static D3DCOLOR Fainter(D3DCOLOR c, float k) { return (c & 0xFFFFFF) | (DWORD)((c >> 24) * max(0.0f, min(1.0f, k))) << 24; }

// x: where the words' side begins, wide: up to where the words go, both in dots of the screen; d: dots of the screen for each of
// the game's; both: fades to the left as well (words in the middle)
static void OvFade(float x, float y, float wide, float h, float d, const float (*f)[2], int n, D3DCOLOR c, bool both) {
    OvTex(0);
    auto piece = [&](float x0, float a0, float x1, float a1) {
        if (x1 <= x0) return;
        const D3DCOLOR l = Fainter(c, a0), r = Fainter(c, a1);
        const Vert q[4] = { { x0 - .5f, y - .5f, 0, 1, l, 0, 0 },
                            { x1 - .5f, y - .5f, 0, 1, r, 0, 0 },
                            { x0 - .5f, y + h - .5f, 0, 1, l, 0, 0 },
                            { x1 - .5f, y + h - .5f, 0, 1, r, 0, 0 } };
        for (int k : { 0, 1, 2, 2, 1, 3 }) g_vert.push_back(q[k]);
    };
    int from = 0;  // the first of the values that belong to the end
    while (from < n && f[from][0] < 46) from++;
    if (from >= n) return;
    const float mid = x + wide / 2;
    auto at = [&](int k) { return max(both ? mid : x, x + wide + (f[k][0] - 57) * d); };
    if (both)
        piece(2 * mid - at(from), f[from][1], at(from), f[from][1]);
    else
        piece(x, f[0][1], at(from), f[from][1]);
    for (int k = from; k + 1 < n; k++) {
        piece(at(k), f[k][1], at(k + 1), f[k + 1][1]);
        if (both) piece(2 * mid - at(k + 1), f[k + 1][1], 2 * mid - at(k), f[k][1]);
    }
}

// A strip like the health display: dark ground, a white line at each of the heights (dots of the screen, from y). first: another
// colour for the uppermost line
static void OvStrip(float x, float y, float wide, float d, const float* rows, int n, bool both, float k = 1, D3DCOLOR first = 0) {
    const float one = max(1.0f, floorf(d + .5f));
    y = floorf(y + .5f);
    OvFade(x, y, wide, floorf(rows[n - 1] + .5f), d, FADE_BACK, 11, Fainter(0xFF000000, k), both);
    for (int j = 0; j < n; j++) {
        const float at = y + floorf(rows[j] + .5f);
        OvFade(x, at + one, wide, one, d, FADE_LINE, 12, Fainter(0x38000000, k), both);
        OvFade(x, at, wide, one, d, FADE_LINE, 12, Fainter(!j && first ? first : 0xFFEEF0F0, k), both);
    }
}

static float OvCapital(int font) { return GlyphOf(OvFont(font), 'H')->size[1]; }  // how high the capital letters are

// a line of the display: capital letters around the height mid, with a small shadow; gives back where it ends
static float OvWord(float x, float mid, float s, const char* t, D3DCOLOR c, bool middle = false) {
    char up[300];
    strncpy_s(up, t, _TRUNCATE);
    _strupr_s(up);
    if (middle) x -= OvWidth(F_MENU, up, s) / 2;
    const float top = floorf(mid - OvCapital(F_MENU) * s / 2 + .5f), off = max(1.0f, floorf(s * .9f + .3f));
    OvLetters(F_MENU, x + off, top + off, s, up, Fainter(0xFF000000, (c >> 24) / 255.0f * .7f));
    return OvLetters(F_MENU, x, top, s, up, c);
}

static float OvWordWide(const char* t, float s) {
    char up[300];
    strncpy_s(up, t, _TRUNCATE);
    _strupr_s(up);
    return OvWidth(F_MENU, up, s);
}

// What lies where on the display in this frame, so that nothing of ours covers another part (report 185). The game's own parts
// are
// noted in SpotsOf (display.h). uiclash=1 (test): the log names every two that touch
struct Spotted {
    const char* what;
    float x0, y0, x1, y1;
};

static std::vector<Spotted> g_spots;

static void SpotTaken(const char* what, float x, float y, float wide, float high) {
    static bool test = Ini("uiclash", 0) != 0;
    const Spotted n = { what, x, y, x + wide, y + high };
    if (test)
        for (auto& q : g_spots) {
            static std::set<std::pair<const char*, const char*>> said;
            if (n.x0 < q.x1 - 1 && q.x0 < n.x1 - 1 && n.y0 < q.y1 - 1 && q.y0 < n.y1 - 1 && said.insert({ q.what, what }).second)
                Log("clash: %s (%.0f %.0f to %.0f %.0f) and %s (%.0f %.0f to %.0f %.0f)", q.what, q.x0, q.y0, q.x1, q.y1, what,
                    n.x0, n.y0, n.x1, n.y1);
        }
    g_spots.push_back(n);
}

// how much further down a notice has to begin to be clear of all that is there; its place is taken then
static float NoteDown(float x, float y, float wide, float high, float gap) {
    float at = y;
    for (int again = 0; again < 8; again++) {
        bool hit = false;
        for (auto& q : g_spots)
            if (x < q.x1 && q.x0 < x + wide && at < q.y1 + gap && q.y0 < at + high) at = q.y1 + gap + .1f, hit = true;
        if (!hit) break;
    }
    SpotTaken("notice", x, at, wide, high);
    return at - y;
}

// A message of the new display: a small heading, the words, a line below; head and under may be empty. r: the view, from where on
static void OvMessage(const RECT& r, float s, const char* head, const char* big, const char* under, D3DCOLOR c) {
    char t[3][600] = {};
    strncpy_s(t[0], head ? head : "", _TRUNCATE), strncpy_s(t[1], big, _TRUNCATE), strncpy_s(t[2], under ? under : "", _TRUNCATE);
    const float w = (r.right - r.left) * .8f, x = r.left + w / 8, k[3] = { s * .72f, s, s * .78f }, high = OvCapital(F_MENU);
    const D3DCOLOR col[3] = { 0xFFA0A8A8, c, 0xFFEEF0F0 };
    float wide = 0, y = r.top + 5 * s;
    for (int pass = 0; pass < 2; pass++) {  // first only measured
        float at = y;
        bool any = false;
        for (int j = 0; j < 3; j++) {
            if (!*t[j]) continue;
            _strupr_s(t[j]);
            if (any) at += 1.5f * s;
            any = true;
            const float step = (high + 5.5f) * k[j];
            if (!pass)
                at = OvWords(F_MENU, x, at, w, k[j], step, t[j], 0, true, &wide);
            else {
                const float off = max(1.0f, floorf(k[j] * .9f + .3f));
                g_ovBare = true;
                OvWords(F_MENU, x + off, at + off, w, k[j], step, t[j], 0xB2000000, true);
                at = OvWords(F_MENU, x, at, w, k[j], step, t[j], col[j], true);
                g_ovBare = false;
            }
        }
        if (!pass) {
            const float rows[2] = { 0, at - y + 5 * s }, down = NoteDown(x + (w - wide) / 2, (float)r.top, wide, rows[1], 4 * s);
            y += down;
            OvStrip(x + (w - wide) / 2, r.top + down, wide, s, rows, 2, true);
        }
    }
}

// in the middle, on a dark strip between two thin lines as in the game's own displays
static void OvNotice(const RECT& r, float s, const char* t, D3DCOLOR c) {
    if (HudNew()) return OvMessage(r, s, 0, t, 0, c);
    float w = (r.right - r.left) * 0.9f, x = r.left + w / 18, top = (float)r.top, wide = 0,
          end = OvWords(F_MENU, x, top, w, s, 18 * s, t, c, true, &wide), bx = x + (w - wide) / 2 - 10 * s, bw = wide + 20 * s,
          by = top - 5 * s, bh = end - top + 4 * s;
    const float down = NoteDown(bx, by, bw, bh, 4 * s);
    top += down, by += down;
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

// The game's own window in its tones, measured on its pages in a mission and on those of the profiles (28 December): a grey bar
// with a light upper edge, a body that lets a little of the picture through, a strip for the buttons below. Only its small
// questions ("SaveLoadDialog") and the inventory are black. s: dots of the screen for each of the game's
static const D3DCOLOR WIN_ROW = 0xFF585656, WIN_CARD = 0xF23A3A3C, WIN_RULE = 0xFF141414, WIN_DIM = 0xFF9A9999;

static void OvFrame(float x, float y, float w, float h, float s, float head, float foot, D3DCOLOR mark = 0xFFA9A8A7) {
    const float one = max(1.0f, floorf(s + .5f)), top = floorf(head * s);
    OvBox(x, y, w, top, 0xFF504F4F);
    OvBox(x, y, w, one, 0xFF7C7B7B), OvBox(x, y + one, w, one, 0xFF646464), OvBox(x, y + 2 * one, w, one, 0xFF595858);
    OvBox(x, y + top, w, h - top, 0xF02D2A2A);
    OvBox(x, y + top, w, one, WIN_RULE);
    if (foot > 0) OvBox(x, floorf(y + h - foot * s) - one, w, one, WIN_RULE);
    OvBox(x, y + one, one, h - one, 0xFF6C6B6B), OvBox(x + one, y + top, one, h - top, 0xFF565453),
        OvBox(x + 2 * one, y + top, one, h - top, 0xFF3C3B3B);
    OvBox(x + 8 * s, y + (head / 2 - 4) * s, 8 * s, 8 * s, mark);
}

static float UiScale();

// a page of ours in such a window, in the middle of the screen; its places are counted in the game's dots from its corner
struct Pop {
    float s, x, y, w, h;

    Pop(int W, int H, float wide, float high, const char* title, const char* right = 0, D3DCOLOR of = C_WHITE) {
        s = min(UiScale(), min(W / (wide + 20), H / (high + 20)));
        w = floorf(wide * s), h = floorf(high * s), x = floorf((W - w) / 2), y = floorf((H - h) / 2);
        OvBox(0, 0, (float)W, (float)H, 0x70000000);
        OvFrame(x, y, w, h, s, 23, 23);
        put(25, 11.5f, title, C_WHITE, 0, F_HEADER);  // as in the game: only the title is in the larger letters
        if (right) put(wide - 12, 11.5f, right, of, 2, F_MENU);
    }

    Pop(float left, float top, float size) : s(size), x(left), y(top), w(0), h(0) {}  // only the measures

    float X(float a) const { return x + a * s; }

    float Y(float a) const { return y + a * s; }

    // in capitals around the height mid; how: 0 from at to the right, 1 in the middle of it, 2 up to it. Gives back how wide it
    // is
    float put(float at, float mid, const char* t, D3DCOLOR c, int how = 0, int font = F_MENU, float most = 0, float z = 1) const {
        char b[120];
        strncpy_s(b, t, _TRUNCATE);
        _strupr_s(b);
        const float wide = OvWidth(font, b, 1);
        if (most && wide * z > most) z = most / wide;
        const float l = X(at - how * wide * z / 2), up = Y(mid - (font == F_HEADER ? 7.25f : 5.25f) * z);
        OvLine(font, l, up, z * s, b, c);
        return wide * z;
    }
};

// the sign for "back", "accept" and so on in front of a word in the strip (hud.h): the button of the controller that was used
// last, or the key. Gives back the room it takes, 0: none is drawn
static float FootSign(const Pop& p, float at, float mid, int button, const char* key);
static int HandOf(int i);
// The words in that strip by which a small page is left, for the mouse as well (mouse.h): drawn, and is the pointer on them?
static void FootWords(const Pop& p, float mid, const char* t, int H);
static bool FootOver();
static bool FootDown();
