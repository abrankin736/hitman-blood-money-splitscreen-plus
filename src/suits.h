// A colour for each player's own suit (wish 33, page "Suit colours"): the cloth of jacket and trousers, the tie, and by option
// the
// gloves and shoes. Skin, shirt and belt stay, and so does every disguise.
// PC: the picture is first written down as a list (0x4B1950 for a body) and drawn afterwards by 0x4B0360; entry 0x11 of the list
// is a row of parts and goes through 0x473770 (only called at 0x4B0C53).
// A part: +4 its place in the material (+4 again: the layer, whose +4 is the name of the material), +8 the base of the object it
// belongs to. Seen in run suit1: "Characters/Hitman_01/Hitman_01_HEAD" with the base of player 1.
// Every picture (texture) the materials ask for goes through the game's own state manager (*0x909F0C, ID3DXEffectStateManager,
// SetTexture = slot 8). While a part of a coloured suit is drawn, the cloth picture is replaced there by a copy in his colour. No
// file of the game is changed.
// The jackets are called ..._TORSO (closed) and ..._TORSO_openjacket, the trousers ..._LEGS, in all missions; the white suit of
// M13 (_M13, _white) is left alone. suitlog=1: which pictures belong to which part, each saved once; the copies are saved too.
typedef void(__fastcall* SuitParts_t)(void*, void*, u8**, u32, u32, void*);
typedef HRESULT(__stdcall* SetTex_t)(void*, DWORD, IDirect3DBaseTexture9*);
static SetTex_t oSetTex;
static int g_suit, g_suitLog, g_suitKind;
static const char* g_suitPart;

// The tie (wish 57) is an object of its own (ZHitman3 +0xFD8) in M04 to M06 and M09, and part of the jacket in M02, M03, M08, M10
// and M11. Both take their colour from the picture of the jacket: the dark red strip and the knot, left below, further right for
// the open jacket (runs tie31, tie70). It has the very colour of the suit (owner, 26 December: "the same
// colour"), its stripes only just visible; with the black suit that of its owner's name; one player alone in the black suit keeps
// the red one. It keeps that colour in the shade, where the original's turns black (tielight, lights.h). ties=0: red for
// everybody.
// in the order of SUITWORDS: how the cloth looks where the original is at its usual darkness
enum { CUT_NONE, CUT_OPEN, CUT_CLOSED, CUT_LEGS, CUT_TIE };

static const u8 SUITS[][3] = { { 0, 0, 0 },       { 48, 49, 53 },   { 84, 86, 92 },   { 144, 146, 152 }, { 205, 203, 196 },
                               { 170, 148, 112 }, { 24, 38, 92 },   { 30, 62, 170 },  { 74, 134, 180 },  { 40, 150, 146 },
                               { 16, 78, 84 },    { 24, 70, 38 },   { 104, 160, 36 }, { 78, 80, 34 },    { 84, 56, 32 },
                               { 150, 114, 40 },  { 204, 170, 36 }, { 196, 92, 20 },  { 168, 24, 24 },   { 98, 20, 32 },
                               { 196, 92, 140 },  { 160, 30, 116 }, { 66, 32, 92 },   { 140, 112, 180 } };

static struct {
    IDirect3DBaseTexture9* from;
    IDirect3DTexture9* to;
    int colour, kind, tie;
} g_suitTex[96];

static int g_suitTexN;

// the originals go with the level, and their places are used again
static void SuitsForget() {
    for (int k = 0; k < g_suitTexN; k++)
        if (g_suitTex[k].to) g_suitTex[k].to->Release();
    g_suitTexN = 0;
}

static int SuitColour(int i) {
    return i >= 1 && i <= MAXP ? max(0, min((int)(sizeof SUITS / 3) - 1, OptNum(O_SUIT + i - 1))) : 0;
}

static u8* TieOf(int i);
static bool SuitLeft(int i);

// Gloves and shoes (wish 79) have the colour of the tie. The gloves are painted above the shirt in the picture of the jacket, the
// shoes on the right of that of the trousers, their soles below them (seen in run tie2): those stay. On average 17 bright.
static const int GLOVES = 0x4000000;  // goes with the tie's colour

static const int DULL = -1;  // instead of a tie's colour: the picture of what shines

static int TieColour(int i) {
    static int on = Ini("ties", 1);
    const int suit = SuitColour(i);
    if (!on || (g_n < 2 && !suit)) return 0;
    if (!suit) return (ColourOf(i) & 0xFFFFFF) | 0x1000000;
    const u8* c = SUITS[suit];
    return D3DCOLOR_XRGB(c[0], c[1], c[2]) & 0xFFFFFF | 0x2000000;
}

static bool TiesDyed() { return TieColour(1) != 0; }

static bool SuitsOn() {
    for (int i = 1; i <= g_n; i++)
        if (SuitColour(i) || TieColour(i)) return true;
    return false;
}

static const char* PartName(u8* r) {
    u8* m = Readable(r, 12) ? *(u8**)(r + 4) : 0;
    m = m && Readable(m, 8) ? *(u8**)(m + 4) : 0;
    const char* n = m && Readable(m, 8) ? *(const char**)(m + 4) : 0;
    return n && Readable((void*)n, 8) ? n : "";
}

static int CutOf(const char* n) {
    const char* p = strstr(n, "/Hitman_01_");
    if (!p) return CUT_NONE;
    p += 11;
    return !strcmp(p, "TORSO_openjacket") ? CUT_OPEN
           : !strcmp(p, "TORSO")          ? CUT_CLOSED
           : !strcmp(p, "LEGS")           ? CUT_LEGS
                                          : CUT_NONE;
}

static void SuitSave(IDirect3DBaseTexture9* tex, int no) {
    typedef HRESULT(WINAPI * Save)(LPCSTR, int, IDirect3DBaseTexture9*, const void*);
    HMODULE x = GetModuleHandleA("d3dx9_27.dll");
    Save save = x ? (Save)GetProcAddress(x, "D3DXSaveTextureToFileA") : 0;
    char p[MAX_PATH];
    sprintf_s(p, "%s\\shot_9%02d_suit.bmp", g_dir, no);
    if (save) save(p, 0, tex, 0);
}

// a copy with the cloth in another colour; 0: this is not the picture of his suit
static IDirect3DTexture9* SuitDye(IDirect3DTexture9* from, int colour, int kind, int tie) {
    typedef HRESULT(WINAPI * Load)(IDirect3DSurface9*, const PALETTEENTRY*, const RECT*, IDirect3DSurface9*, const PALETTEENTRY*,
                                   const RECT*, DWORD, D3DCOLOR);
    typedef HRESULT(WINAPI * Filter)(IDirect3DBaseTexture9*, const PALETTEENTRY*, UINT, DWORD);
    HMODULE x = GetModuleHandleA("d3dx9_27.dll");
    Load load = x ? (Load)GetProcAddress(x, "D3DXLoadSurfaceFromSurface") : 0;
    Filter filter = x ? (Filter)GetProcAddress(x, "D3DXFilterTexture") : 0;
    if (!load || !filter) return 0;
    // a part begins with the picture of the one before it: that one is not his jacket (runs suit3, suit4)
    D3DSURFACE_DESC d;
    if (FAILED(from->GetLevelDesc(0, &d)) || (d.Usage & (D3DUSAGE_RENDERTARGET | D3DUSAGE_DEPTHSTENCIL)) ||
        d.Pool != D3DPOOL_MANAGED || d.Width < 32 || d.Height < 32 || d.Width != d.Height * (kind == CUT_LEGS ? 1 : 2))
        return 0;
    IDirect3DDevice9* dev = 0;
    IDirect3DTexture9* to = 0;
    IDirect3DSurface9 *a = 0, *b = 0;
    from->GetDevice(&dev);
    if (!dev) return 0;
    HRESULT h = dev->CreateTexture(d.Width, d.Height, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &to, 0);
    dev->Release();
    if (FAILED(h)) return 0;
    from->GetSurfaceLevel(0, &a);
    to->GetSurfaceLevel(0, &b);
    h = a && b ? load(b, 0, 0, a, 0, 0, 1, 0) : E_FAIL;
    if (a) a->Release();
    if (b) b->Release();
    D3DLOCKED_RECT q;
    if (FAILED(h) || FAILED(to->LockRect(0, &q, 0, 0))) {
        to->Release();
        return 0;
    }
    u32 cloth = 0, all = 0;
    bool jacket = kind == CUT_OPEN || kind == CUT_CLOSED;
    for (u32 y = 0; y < d.Height; y++) {
        u8* p = (u8*)q.pBits + y * q.Pitch;
        float v = (y + 0.5f) / d.Height;
        for (u32 k = 0; k < d.Width; k++, p += 4) {
            float u = (k + 0.5f) / d.Width;
            if (tie & GLOVES) {
                int top = max(p[0], max(p[1], p[2]));
                float much = jacket ? (u < 0.5f && v < 0.44f && top > 2 && top < 60 ? 1.0f : 0)
                             : kind == CUT_LEGS && u > 0.79f && v < 0.505f
                                 ? max(0.0f, min(1.0f, (9 - (p[2] - p[0])) / 5.0f))  // not the brown rim of the sole
                                 : 0;
                if (much > 0) {
                    float w = min(1.5f, top / 17.0f) * (tie & 0x2000000 ? 1 : 0.62f);
                    for (int c = 0; c < 3; c++) p[c] = (u8)min(255.0f, p[c] * (1 - much) + (tie >> c * 8 & 255) * w * much);
                    continue;
                }
            }
            // the painted tie: on average 67 bright
            if (tie && jacket && (kind == CUT_OPEN ? u > 0.21f && u < 0.5f : u > 0.12f && u < 0.28f) && v > 0.42f && p[2] > 22 &&
                p[2] > 1.2f * max(p[1], p[0])) {
                float w = tie & 0x2000000 ? max(0.92f, min(1.06f, p[2] / 67.0f)) : min(1.6f, p[2] / 67.0f) * 0.62f;
                for (int c = 0; c < 3; c++) p[c] = (u8)min(255.0f, (tie >> c * 8 & 255) * w);
                continue;
            }
            if (kind == CUT_OPEN     ? u < 0.5f
                : kind == CUT_CLOSED ? u < 0.5f && v < 0.45f
                : kind == CUT_LEGS   ? u > 0.785f || (v < 0.11f && u > 0.27f && u < 0.49f)
                                     : false)
                continue;
            all++;
            int hi = max(p[0], max(p[1], p[2])), lo = min(p[0], min(p[1], p[2]));
            if (hi > 60 || hi - lo > 10) continue;
            cloth++;
            if (!colour) continue;
            float w = hi <= 34 ? 1 : (60 - hi) / 26.0f, k2 = min(1.35f, hi / 21.0f);
            for (int c = 0; c < 3; c++) p[c] = (u8)min(255.0f, p[c] * (1 - w) + SUITS[colour][2 - c] * k2 * w);
        }
    }
    to->UnlockRect(0);
    if (cloth < all * (kind == CUT_CLOSED ? 0.35f : 0.8f)) {
        to->Release();
        return 0;
    }
    filter(to, 0, 0, (DWORD)-1);
    return to;
}

static IDirect3DTexture9* TieDull(IDirect3DTexture9* from, int kind);

static IDirect3DBaseTexture9* SuitTex(IDirect3DBaseTexture9* tex, int colour, int kind, int tie) {
    for (int k = 0; k < g_suitTexN; k++)
        if (g_suitTex[k].from == tex && g_suitTex[k].colour == colour && g_suitTex[k].kind == kind && g_suitTex[k].tie == tie)
            return g_suitTex[k].to ? g_suitTex[k].to : tex;
    if (g_suitTexN >= 96) return tex;
    IDirect3DTexture9 *flat = tex->GetType() == D3DRTYPE_TEXTURE ? (IDirect3DTexture9*)tex : 0,
                      *to = !flat         ? 0
                            : tie == DULL ? TieDull(flat, kind)
                                          : SuitDye(flat, colour, kind, tie);
    g_suitTex[g_suitTexN++] = { tex, to, colour, kind, tie };
    if (to) {
        static int saved = 50;
        if (g_suitLog && saved < 90) SuitSave(to, saved++);
        Log("suit: picture %p in colour %d for part %d", tex, colour, kind);
    }
    return to ? to : tex;
}

// How much each spot shines is a picture of its own (stage 2, one byte each, twice the size of the cloth's; run tie2). The
// stripes
// of the tie shine more than twice as much as the rest: they stayed bright over any colour. A tie in the suit's colour shines
// like
// the cloth. 0: not such a picture.
static IDirect3DTexture9* TieDull(IDirect3DTexture9* from, int kind) {
    static const u8 CLOTH = 8;  // the average of the jacket
    D3DSURFACE_DESC d;
    IDirect3DDevice9* dev = 0;
    IDirect3DTexture9* to = 0;
    if (FAILED(from->GetLevelDesc(0, &d)) || d.Format != D3DFMT_L8 || d.Pool != D3DPOOL_MANAGED || d.Width != 2 * d.Height ||
        d.Height < 32)
        return 0;
    from->GetDevice(&dev);
    if (!dev) return 0;
    HRESULT h = dev->CreateTexture(d.Width, d.Height, from->GetLevelCount(), 0, d.Format, D3DPOOL_MANAGED, &to, 0);
    dev->Release();
    if (FAILED(h)) return 0;
    for (DWORD l = 0; l < from->GetLevelCount(); l++) {
        D3DLOCKED_RECT a, b;
        from->GetLevelDesc(l, &d);
        if (FAILED(from->LockRect(l, &a, 0, D3DLOCK_READONLY))) continue;
        if (SUCCEEDED(to->LockRect(l, &b, 0, 0))) {
            for (u32 y = 0; y < d.Height; y++) {
                u8 *p = (u8*)a.pBits + y * a.Pitch, *q = (u8*)b.pBits + y * b.Pitch;
                for (u32 x = 0; x < d.Width; x++) {
                    float u = (x + 0.5f) / d.Width, v = (y + 0.5f) / d.Height;
                    bool tie = v > 0.42f && (kind == CUT_CLOSED ? u > 0.12f && u < 0.28f : u > 0.21f && u < 0.5f);
                    q[x] = tie ? min(p[x], CLOTH) : p[x];
                }
            }
            to->UnlockRect(l);
        }
        from->UnlockRect(l);
    }
    return to;
}

static HRESULT __stdcall hSetTex(void* t, DWORD stage, IDirect3DBaseTexture9* tex) {
    if (g_suit && g_suitLog && tex) {
        static struct {
            void* tex;
            const char* part;
            int who;
        } seen[200];

        static int n, saved;
        bool old = false, pic = false;
        for (int k = 0; k < n; k++) {
            old |= seen[k].tex == tex && seen[k].part == g_suitPart && seen[k].who == g_suit;
            pic |= seen[k].tex == tex;
        }
        if (!old && n < 200) {
            seen[n++] = { tex, g_suitPart, g_suit };
            D3DSURFACE_DESC d = {};
            bool flat = tex->GetType() == D3DRTYPE_TEXTURE;
            if (flat) ((IDirect3DTexture9*)tex)->GetLevelDesc(0, &d);
            int no = -1;
            if (flat && !pic && !(d.Usage & D3DUSAGE_RENDERTARGET) && saved < 40) SuitSave(tex, no = saved++);
            Log("suit: p%d %s, stage %lu: picture %p %lux%lu format %x pool %d levels %lu file %d", g_suit, g_suitPart, stage,
                tex, (u32)d.Width, (u32)d.Height, d.Format, d.Pool, (u32)tex->GetLevelCount(), no);
        }
    }
    if (g_suit && g_suitKind && tex && stage == 0) {
        bool hangs = g_suitKind == CUT_TIE;
        int c = hangs ? 0 : SuitColour(g_suit), own = TieColour(g_suit), more = own && !hangs && Opt(O_GLOVES) ? GLOVES : 0,
            tie = g_suitKind == CUT_LEGS && !more ? 0 : own | more;
        if (c || tie) tex = SuitTex(tex, c, hangs ? CUT_OPEN : g_suitKind, tie);
    }
    if (g_suit && tex && stage == 2 && (g_suitKind == CUT_TIE || g_suitKind == CUT_OPEN || g_suitKind == CUT_CLOSED) &&
        TieColour(g_suit) & 0x2000000)
        tex = SuitTex(tex, 0, g_suitKind == CUT_TIE ? CUT_OPEN : g_suitKind, DULL);
    return oSetTex(t, stage, tex);
}

// suitlog=1: the numbers the first-person sleeves are drawn with (slot 14 for the points, 18 for the colours)
typedef HRESULT(__stdcall* SetConst_t)(void*, UINT, const float*, UINT);
static SetConst_t oSetVC, oSetPC;

static void ConstSay(char what, UINT at, const float* f, UINT n) {
    static struct {
        const char* part;
        char what;
        UINT at;
        float f[4];
    } seen[600];

    static int k;
    if (!g_suit || !strstr(g_suitPart, "_1st")) return;
    for (UINT r = 0; r < n; r++) {
        bool old = false;
        int same = 0;
        for (int j = 0; j < k; j++)
            if (seen[j].part == g_suitPart && seen[j].what == what && seen[j].at == at + r) {
                same++;
                old |= !memcmp(seen[j].f, f + r * 4, 16);
            }
        if (old || same >= 5 || k >= 600) continue;
        seen[k].part = g_suitPart;
        seen[k].what = what;
        seen[k].at = at + r;
        memcpy(seen[k].f, f + r * 4, 16);
        k++;
        Log("suit: p%d %s %c%u of %u: %.3f %.3f %.3f %.3f", g_suit, g_suitPart, what, at + r, n, f[r * 4], f[r * 4 + 1],
            f[r * 4 + 2], f[r * 4 + 3]);
    }
}

static HRESULT __stdcall hSetVC(void* t, UINT at, const float* f, UINT n) {
    if (n < 30) ConstSay('v', at, f, n);
    return oSetVC(t, at, f, n);
}

// In first person he sees sleeves made for that view only: material ..._1st_black, a light grey picture (197 bright on average)
// that the pixel shader makes dark with one number, 0.098 for red, green and blue (register 7 in run hn2; found here by its
// value). In his colour that number is his colour (report 59). Black disguises have the same sleeves: only while he wears his own
// suit. ..._1st, the cuff, has 1.0 there and stays.
static HRESULT __stdcall hSetPC(void* t, UINT at, const float* f, UINT n) {
    if (g_suitLog) ConstSay('c', at, f, n);
    int c = g_suit && strstr(g_suitPart, "/Hitman_01_1st") && !SuitLeft(g_suit) ? SuitColour(g_suit) : 0;
    float own[32 * 4];
    if (c && n <= 32) {
        bool any = false;
        for (UINT r = 0; r < n; r++) {
            const float* q = f + r * 4;
            if (q[0] < 0.09f || q[0] > 0.106f || q[1] != q[0] || q[2] != q[0] || q[3] != 1) continue;
            if (!any) memcpy(own, f, n * 16);
            any = true;
            for (int k = 0; k < 3; k++) own[r * 4 + k] = SUITS[c][k] / 197.0f;
        }
        if (any) return oSetPC(t, at, own, n);
    }
    return oSetPC(t, at, f, n);
}

static void __fastcall hSuitParts(void* t, void* e, u8** list, u32 n, u32 c, void* ctx) {
    static bool ready;
    if (!ready) {
        ready = true;
        g_suitLog = Ini("suitlog", 0);
        void** sm = *(void***)0x909F0C;
        if (sm) oSetTex = (SetTex_t)PatchSlot(*(void***)sm + 8, hSetTex);
        if (sm) oSetPC = (SetConst_t)PatchSlot(*(void***)sm + 18, hSetPC);
        if (sm && g_suitLog) oSetVC = (SetConst_t)PatchSlot(*(void***)sm + 14, hSetVC);
    }
    // nobody has a colour: exactly as the game does it
    if (!g_n || !oSetTex || (!g_suitLog && !SuitsOn())) {
        ((SuitParts_t)0x473770)(t, e, list, n, c, ctx);
        return;
    }
    u8 *body[MAXP + 1] = {}, *tie[MAXP + 1] = {};
    for (int i = 1; i <= g_n; i++)
        if (P[i].geom) {
            if (g_suitLog || SuitColour(i) || TieColour(i)) body[i] = *(u8**)(P[i].geom + 4);
            if (g_suitLog || TieColour(i))
                if (u8* t = TieOf(i)) tie[i] = *(u8**)(t + 4);
        }
    auto mine = [&](u8* r, const char*& name, int& kind) {
        name = "";
        kind = 0;
        u8* b = *(u8**)(r + 8);
        if (b)
            for (int i = 1; i <= g_n; i++)
                if (b == tie[i]) {
                    name = "tie";
                    kind = CUT_TIE;
                    return i;
                } else if (b == body[i]) {
                    name = PartName(r);
                    kind = CutOf(name);
                    if (*name && (g_suitLog || kind || strstr(name, "/Hitman_01_1st"))) return i;
                    name = "";
                    kind = 0;
                    return 0;
                }
        return 0;
    };
    for (u32 a = 0; a < n;) {
        const char *name, *next;
        int kind, k2, who = mine(list[a], name, kind);
        u32 b = a + 1;
        while (b < n && mine(list[b], next, k2) == who && (!who || !strcmp(next, name))) b++;
        g_suit = who;
        g_suitPart = name;
        g_suitKind = kind;
        ((SuitParts_t)0x473770)(t, e, list + a, b - a, c, ctx);
        g_suit = g_suitKind = 0;
        a = b;
    }
}

static void SuitsHook() { Log("suits: %s", PatchCall(0x4B0C53, 0x473770, hSuitParts) ? "ready" : "not possible"); }
