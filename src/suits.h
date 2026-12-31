// The players' own colours on the body: jacket, trousers, shirt, tie, belt, gloves, shoes and skin (what each has: looks.h). The
// head is the same picture in every disguise; the rest only belongs to 47's own suit.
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
enum {
    CUT_NONE, CUT_OPEN, CUT_CLOSED, CUT_LEGS, CUT_TIE, CUT_HEAD, CUT_WEAR, CUT_WEARLEGS, CUT_WHITE, CUT_WHITELEGS, CUT_DULL = 16
};

// the copies: one for each picture and set of colours. Those not used for longest go when there are too many.
static struct SuitCopy {
    IDirect3DBaseTexture9* from;
    IDirect3DTexture9* to;
    int kind;
    u32 part[LK_N];
    LONG used;
} g_suitTex[128];

static int g_suitTexN;

// Pictures that are not his: a part begins with the picture of the one drawn before it (runs suit3, suit4)
static struct {
    IDirect3DBaseTexture9* tex;
    int kind;
} g_suitNot[1024];

static int g_suitNotN;

// Disguises (option "Disguise colours"; bare hands always, if his skin has a colour). Their pictures come from every mission and
// have no fixed places, so the rules are general: skin by its tone, light grey is a shirt, the rest is cloth. The first picture a
// part asks for is that of the part before it, so the last one counts, and it is remembered by the name of the material.
static struct {
    const char* part;
    IDirect3DBaseTexture9* tex[3];  // more than one: with only the last, one odd drawing took the colour away (report 297)
} g_wear[96];

static int g_wearN, g_wearSets;
static IDirect3DBaseTexture9* g_wearLast;

static void WearForget() { g_wearN = 0; }

static bool WearIs(const char* part, IDirect3DBaseTexture9* tex) {
    for (int k = 0; k < g_wearN; k++)
        if (g_wear[k].part == part) {
            for (auto t : g_wear[k].tex)
                if (t == tex) return true;
            return false;
        }
    return false;
}

static void WearLearn(const char* part) {
    if (!g_wearSets || !g_wearLast) return;
    for (int k = 0; k < g_wearN; k++)
        if (g_wear[k].part == part) {
            // set only once: the part before has the same picture (OperaWorker_01_TORSO and .._TORSO_color, run cs10), or nothing
            // new
            auto& w = g_wear[k];
            if (g_wearSets > 1 && !WearIs(part, g_wearLast)) w.tex[2] = w.tex[1], w.tex[1] = w.tex[0], w.tex[0] = g_wearLast;
            return;
        }
    if (g_wearN < 96) g_wear[g_wearN++] = { part, { g_wearLast } };
}

// the originals go with the level, and their places are used again
static void SuitsForget() {
    for (int k = 0; k < g_suitTexN; k++)
        if (g_suitTex[k].to) g_suitTex[k].to->Release();
    g_suitTexN = g_suitNotN = 0;
    WearForget();
}

static u8* TieOf(int i);
static bool SuitLeft(int i);

static bool TiesDyed() { return LookOf(1).part[LK_TIE] != 0; }

static bool SuitsOn() {
    for (int i = 1; i <= g_n; i++)
        if (LookAny(i) || OptNum(O_WEAR)) return true;
    return false;
}

static const char* PartName(u8* r) {
    u8* m = Readable(r, 12) ? *(u8**)(r + 4) : 0;
    m = m && Readable(m, 8) ? *(u8**)(m + 4) : 0;
    const char* n = m && Readable(m, 8) ? *(const char**)(m + 4) : 0;
    return n && Readable((void*)n, 8) ? n : "";
}

// His white suit (report 285): the one of Requiem and that of the main menu. Read off the pictures, in hundredths; the letters as
// in outfits.h
static const OutBox WHITE_TORSO[] = { { 'G', 0, 0, 50, 44, 0 },
                                      { 'S', 0, 46, 50, 100, 0 },
                                      { 'T', 18, 46, 26, 100, 'd' },
                                      { 'T', 16, 83, 26, 100, 'd' },
                                      { 'J', 50, 0, 100, 100, 0 } };
static const OutBox WHITE_M13[] = { { 'G', 0, 0, 50, 43, 0 },      { 'S', 0, 44, 50, 100, 0 }, { 'T', 18, 44, 26, 82, 0 },
                                    { 'T', 13, 82, 26, 100, 'd' }, { 'J', 26, 44, 50, 87, 0 }, { 'J', 50, 0, 100, 100, 0 } };
static const OutBox WHITE_LEGS[] = {
    { 'L', 0, 0, 79, 100, 0 }, { 'B', 0, 3, 79, 11, 0 }, { 'M', 34, 2, 41, 11, 'l' }, { 'F', 79, 0, 100, 51, 0 }
};
static const OutBox WHITE_LEGS13[] = {
    { 'L', 0, 0, 79, 100, 0 }, { 'B', 28, 2, 50, 10, 0 }, { 'M', 34, 2, 40, 10, 'l' }, { 'F', 79, 0, 100, 51, 0 }
};
static const Outfit WHITES[] = { { "TORSO_white", WHITE_TORSO, 5 },
                                 { "TORSO_M13", WHITE_M13, 6 },
                                 { "LEGS_white", WHITE_LEGS, 4 },
                                 { "LEGS_M13", WHITE_LEGS13, 4 } };

static const Outfit* WhiteOf(const char* n) {
    const char* p = n ? strstr(n, "/Hitman_01_") : 0;
    for (auto& w : WHITES)
        if (p && !strcmp(p + 11, w.name)) return &w;
    return 0;
}

static int CutOf(const char* n) {
    if (const Outfit* w = WhiteOf(n)) return *w->name == 'T' ? CUT_WHITE : CUT_WHITELEGS;
    const char* p = strstr(n, "/Hitman_01_");
    if (!p) return CUT_NONE;
    p += 11;
    return !strcmp(p, "TORSO_openjacket") ? CUT_OPEN
           : !strcmp(p, "TORSO")          ? CUT_CLOSED
           : !strcmp(p, "LEGS")           ? CUT_LEGS
           : !strncmp(p, "HEAD", 4)       ? CUT_HEAD  // and HEAD_dead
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

static float Soft(float x, float a, float b) {
    float t = max(0.0f, min(1.0f, (x - a) / (b - a)));
    return t * t * (3 - 2 * t);
}

// How strong the colours are (issue 112), in percent: how far they are pulled away from grey, and how much more light the dyed
// parts give back (BrightPart). 100 and 100: as before.
static float Vivid() {
    static const int v = Ini("suitvivid", 100);
    return v / 100.0f;
}

// how much of the folds is seen: the suit's own picture is nearly black (21 of 255), its shades lie close together
static float Folds() {
    static const int v = Ini("suitfolds", 120);
    return v / 100.0f;
}

static void Purer(const float* c, float* to) {
    const float grey = .3f * c[2] + .59f * c[1] + .11f * c[0], v = Vivid();
    for (int n = 0; n < 3; n++) to[n] = max(0.0f, grey + (c[n] - grey) * v);
    const float top = max(to[0], max(to[1], to[2]));
    if (top > 255)
        for (int n = 0; n < 3; n++) to[n] *= 255 / top;
}

// this spot in the colour c, as light as it is compared with the average of its part, by the share w. What is too bright for a
// picture goes towards white a little instead of losing its strongest part, which turned bright folds pale or gave them another
// colour.
static void Dye(u8* p, u32 c, float light, float avg, float power, float lo, float hi, float w) {
    if (w <= 0) return;
    const float k = max(lo, min(hi, powf(max(light, 1.0f) / avg, power)));
    const float raw[3] = { (float)(c & 255), (float)(c >> 8 & 255), (float)(c >> 16 & 255) };
    float q[3];
    Purer(raw, q);
    const float top = max(q[0], max(q[1], q[2])) * k, over = max(0.0f, top / 255 - 1), by = top > 255 ? 255 / top * k : k;
    for (int n = 0; n < 3; n++) {
        const float v = q[n] * by;
        p[n] = (u8)(p[n] * (1 - w) + (v + (255 - v) * min(0.35f, over * 0.5f)) * w + 0.5f);
    }
}

// Cloth in the colour c (issue 112). w: how much each spot belongs to it. One colour laid over everything looked like shading, so
// the weave, seams and small differences of tone of the original stay and are made clearer; the spot in the middle of all, by
// lightness, gets exactly the colour chosen. suitcloth=0: spot by spot, as before.
static bool ClothOn() {
    static const bool on = Ini("suitcloth", 1) != 0;
    return on;
}

// the average round each spot, twice over boxes of 2r+1
static void ClothBlur(std::vector<float>& x, int W, int H, int r) {
    std::vector<float> line(max(W, H));
    for (int pass = 0; pass < 4; pass++) {
        const bool down = pass & 1;
        const int n = down ? H : W, rows = down ? W : H, step = down ? W : 1;
        for (int i = 0; i < rows; i++) {
            float* p = &x[down ? i : i * W];
            for (int k = 0; k < n; k++) line[k] = p[k * step];
            float sum = 0;
            for (int k = -r; k <= r; k++) sum += line[max(0, min(n - 1, k))];
            for (int k = 0; k < n; k++) {
                p[k * step] = sum / (2 * r + 1);
                sum += line[min(n - 1, k + r + 1)] - line[max(0, k - r)];
            }
        }
    }
}

// Oil and soot on the clothes of the engine crew (M08): with the folds made stronger they were blotches (owner, 31 December)
static float g_dirty = 1;
static bool g_oneHue;  // a tie: nothing of its own colour is left, a red bow made it redder than the ties of the others

static void ClothDye(const D3DLOCKED_RECT& q, int W, int H, u32 c, const std::vector<float>& w, float by) {
    static const float detail = Ini("suitdetail", 180) / 100.0f, tones = Ini("suittones", 70) / 100.0f;
    std::vector<float> l(W * H), base(W * H), near_(w);
    double all = 0, mean[3] = {};
    auto spot = [&](int i) { return (u8*)q.pBits + i / W * q.Pitch + i % W * 4; };
    for (int i = 0; i < W * H; i++) {
        const u8* p = spot(i);
        l[i] = max(1.0f, .3f * p[2] + .59f * p[1] + .11f * p[0]);
        base[i] = l[i] * w[i];
        all += w[i];
        for (int n = 0; n < 3; n++) mean[n] += p[n] * w[i];
    }
    if (all < 16) return;
    for (double& m : mean) m /= all;
    const float ml = max(1.0f, (float)(.3 * mean[2] + .59 * mean[1] + .11 * mean[0]));
    // Nearly black cloth has only two or three shades in the game's pictures: brightened they were blotches. The darker it is,
    // the
    // wider the average and the less is made of its shades.
    // Half of the cloth is darker than this. Not the average: a few white letters on a black jacket lifted that (Eagles, M00)
    float half = ml;
    u32 dark[256] = {}, sum = 0, cloth = 0;
    for (int i = 0; i < W * H; i++)
        if (w[i] > .5f) dark[(int)min(255.0f, l[i])]++, cloth++;
    for (int k = 0; k < 256 && cloth; k++)
        if ((sum += dark[k]) * 2 >= cloth) {
            half = min(ml, (float)k);
            break;
        }
    // Dark cloth of nearly one shade (the caterer's trousers, M05): the rest are patches of the packed picture, no folds
    u32 most = 0;
    for (int k = 1; k < 47; k++) most = max(most, dark[k - 1] + dark[k] + dark[k + 1]);
    const float few = cloth ? Soft((float)most / cloth, .4f, .6f) * (1 - Soft(half, 32, 46)) : 0;
    // Dark cloth packed into four shades or less (the wedding's guards, M09: 48 and 56 are two thirds of it): each step is a hard
    // edge, streaks and no folds
    u32 four[4] = {};
    for (u32 n : dark) {
        for (u32& f : four)
            if (n > f) std::swap(n, f);
    }
    static const float packs = Ini("suitpacked", 100) / 100.0f;
    const float packed =
        cloth ? packs * Soft((float)(four[0] + four[1] + four[2] + four[3]) / cloth, .6f, .75f) * (1 - Soft(half, 60, 75)) : 0;
    const float fine = max(0.0f, min(1.0f, (half - 8) / 22)) * (1 - .8f * few),
                power = (.22f + .78f * fine) * (g_dirty < 1 ? .6f : 1),
                more = detail * (.2f + .8f * fine) * g_dirty * (1 - .4f * packed);
    const int r = max(2, (int)(H * (1 / 64.0f + (1 - fine) / 20)));
    // The few shades there are have hard edges: they are made soft first, or they are patches (report 297, the FBI's jacket)
    static const float soft = Ini("suitsoft", 100) / 100.0f;
    const float s = max(1 - fine, .85f * packed) * soft;
    static int said;
    if (packed > .5f && said++ < 40) Log("cloth: %s: few shades (%.2f), made smooth", g_suitPart, packed);
    if (s > 0) {
        const int near2 = max(1, H / 26);
        std::vector<float> smooth(base), share(w);
        ClothBlur(smooth, W, H, near2);
        ClothBlur(share, W, H, near2);
        for (int i = 0; i < W * H; i++)
            if (w[i] > 0 && share[i] > .02f) l[i] += (max(1.0f, smooth[i] / share[i]) - l[i]) * s, base[i] = l[i] * w[i];
    }
    ClothBlur(base, W, H, r);
    ClothBlur(near_, W, H, r);
    u32 many[256] = {}, count = 0;
    for (int i = 0; i < W * H; i++) {
        if (w[i] <= 0) continue;
        const float b = near_[i] > .02f ? max(1.0f, base[i] / near_[i]) : l[i];
        base[i] = powf(max(3.0f, b) / ml, power) * max(.25f, min(1.9f, 1 + more * (l[i] - b) / max(3.0f, b)));
        if (w[i] > .5f) many[(int)min(255.0f, base[i] * 64)]++, count++;
    }
    float middle = 1;
    for (u32 k = 0, sum = 0; k < 256; k++)
        if ((sum += many[k]) * 2 >= count && count) {
            middle = max(.2f, (k + .5f) / 64);
            break;
        }
    const float want[3] = { (float)(c & 255), (float)(c >> 8 & 255), (float)(c >> 16 & 255) };
    const float strong = g_oneHue ? 0 : tones * g_dirty * max(60.0f, .3f * want[2] + .59f * want[1] + .11f * want[0]);
    for (int i = 0; i < W * H; i++) {
        if (w[i] <= 0) continue;
        u8* p = spot(i);
        const float k = max(.1f, min(1.8f, base[i] / middle)), sure = min(1.0f, l[i] / 40) * strong, part = w[i] * by;
        float t[3];
        for (int n = 0; n < 3; n++) t[n] = max(0.0f, k * (want[n] + (p[n] / l[i] - (float)mean[n] / ml) * sure * fine));
        const float top = max(t[0], max(t[1], t[2])) / 255;
        for (int n = 0; n < 3; n++) {
            if (top > 1) t[n] /= top, t[n] += (255 - t[n]) * min(.5f, (top - 1) * .7f);
            p[n] = (u8)(p[n] * (1 - part) + t[n] * part + .5f);
        }
    }
}

// A disguise by its map (outfits.h): every part in its own colour
static int PartOf(char c) {
    static const char LETTER[] = "JLSTBGFNHOM";  // in the order of LK_*
    const char* at = strchr(LETTER, c & ~32);
    return at ? (int)(at - LETTER) : -1;
}

static float SkinTone(const u8* p, bool dark = false);
static float Light(const u8* p);
static bool SuitNew();
static bool HasWord(const char* n, const char* word);
static void Shade(u8* p, u32 c, float k, const float* tint, float w);

// light skin needs deeper shades, or there is nothing left to see of them
static float SkinDeep(u32 c) {
    return 1.1f + .7f * powf(max(c & 255, max(c >> 8 & 255, c >> 16 & 255)) / 255.0f, 4) *
                      min(c & 255, min(c >> 8 & 255, c >> 16 & 255)) / 255.0f;
}

// bare skin in deep shadow, inside a sleeve: too dark for SkinTone, but red over green over blue all the same
static float DarkSkin(const u8* p) {
    const float l = .3f * p[2] + .59f * p[1] + .11f * p[0];
    return p[2] > p[1] * 1.12f && p[1] >= p[0] ? Soft(l, 2, 6) * (1 - Soft(l, 90, 120)) : 0;
}

// Bare skin in one go, in the same way as the face (FaceDye), or head and body differ (issues 130 and 136): what skin is in this
// picture is measured first, light or dark. whose 'N': there is skin here; share: what is dyed as cloth already
static void SkinDye(const D3DLOCKED_RECT& q, int W, int H, u32 c, const std::vector<char>& whose,
                    const std::vector<float>& share) {
    static const bool ragged = Ini("suitedges", 1) != 0;
    auto spot = [&](int i) { return (u8*)q.pBits + i / W * q.Pitch + i % W * 4; };
    // Veins and shadows are not of the tone of skin and stayed as they were, thin lines and single spots: what has skin all
    // round it is skin too. And between skin and cloth are spots that are half of each: skin as well
    std::vector<float> around(W * H), cloth(W * H);
    std::vector<std::pair<float, u32>> mid;
    for (int i = 0; i < W * H; i++) {
        const u8* p = spot(i);
        around[i] = max(SkinTone(p), whose[i] == 'N' && ragged ? DarkSkin(p) : 0.0f);
        cloth[i] = whose[i] == 'N' || whose[i] == 'K' ? 0 : share[i];
        if (whose[i] == 'N' && around[i] > .5f && Light(p) > 14) mid.push_back({ Light(p), *(u32*)p });
    }
    ClothBlur(around, W, H, max(1, H / 100));
    ClothBlur(cloth, W, H, max(3, H / 50));
    const bool same = mid.size() > 50 && ragged;
    float mean[3] = {}, ml = 1;
    if (same) {
        std::sort(mid.begin(), mid.end());
        const size_t from = mid.size() * 4 / 10, to = mid.size() * 8 / 10;
        for (size_t k = from; k < to; k++)
            for (int n = 0; n < 3; n++) mean[n] += (mid[k].second >> n * 8 & 255) / (float)(to - from);
        ml = max(1.0f, .3f * mean[2] + .59f * mean[1] + .11f * mean[0]);
    }
    const float lum = .3f * (c >> 16 & 255) + .59f * (c >> 8 & 255) + .11f * (c & 255), deep = SkinDeep(c);
    for (int i = 0; i < W * H; i++) {
        u8* p = spot(i);
        const bool here = whose[i] == 'N';
        if ((!here && share[i] >= .5f) || whose[i] == '#') continue;
        const float l = max(1.0f, Light(p));
        // where it meets cloth the picture has a dark outline, not to be seen on dark skin but very much on the colour chosen
        const float near_ = here && ragged ? Soft(cloth[i], .02f, .1f) : 0;
        float skin = SkinTone(p);
        // a box that is all skin ('n'): yellowish skin too, which looks like cloth elsewhere (the Hausfrau, M05)
        if (here && ragged && share[i] > .9f) skin = max(skin, Soft((float)p[2] - p[0], 20, 45));
        if (here && ragged)
            skin = max(skin,
                       max(DarkSkin(p), max(Soft(around[i], .15f, .4f), near_ * Soft(around[i], .003f, .03f) * Soft(l, 3, 9))));
        if (skin <= 0) continue;
        if (!same) {
            Dye(p, c, l, 150, 0.95f, 0, 1.35f, skin);
            continue;
        }
        float tint[3];
        for (int n = 0; n < 3; n++) tint[n] = (p[n] / l - mean[n] / ml) * lum * .35f;
        Shade(p, c, max(near_ * .7f, powf(min(1.7f, l / ml), deep)), tint, skin);
    }
}

// 'e': an oval with full corners, the lens of a pair of glasses. The frame has the colour, glass stays glass: dyed with it, dark
// lenses were white in the middle with a black ring (owner, 31 December)
static float LensShare(float x, float y) {
    const float a = fabsf(x * 2 - 1), b = fabsf(y * 2 - 1);
    return 1 - Soft(a * a * a + b * b * b, .95f, 1.05f);
}

static void OutfitDye(const D3DLOCKED_RECT& q, int W, int H, const Outfit& o, const u32* part, float by) {
    static const bool legs = Ini("legsin", 1) != 0;
    // the holes for the arms in the fishing vest show its inside, pitch black as in trousers
    const bool vest = legs && o.box == OUT_VESTACC;
    std::vector<char> whose(W * H, 'K');
    std::vector<float> share(W * H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            const u8* p = (u8*)q.pBits + y * q.Pitch + x * 4;
            const float u = (x + .5f) * 100 / W, v = (y + .5f) * 100 / H, l = .3f * p[2] + .59f * p[1] + .11f * p[0],
                        skin = SkinTone(p);
            float w = 0;
            for (int k = 0; k < o.n; k++) {
                const OutBox& b = o.box[k];
                if (u < b.left || u >= b.right || v < b.top || v >= b.bottom) continue;
                const float t = b.how == 'e'   ? LensShare((u - b.left) / (b.right - b.left), (v - b.top) / (b.bottom - b.top))
                                : b.how == 'd' ? 1 - Soft(l, 95, 135)
                                : b.how == 'w' ? Soft((float)min(p[0], min(p[1], p[2])), 125, 165)
                                : b.how == 'p' ? max(Soft(l, 50, 90), Soft((float)p[1] - p[0], 4, 24))
                                : b.how == 'v' ? 1 - Soft(l, 40, 65)
                                : b.how == 'b' ? 1 - Soft((p[2] - (float)max(p[0], p[1])) / max(1.0f, (float)p[2]), .3f, .5f)
                                : b.how == 'm' ? 1 - Soft(l, 80, 120)
                                : b.how == 'g' ? 1 - Soft(l, 150, 180)
                                : b.how == 'y' ? 1 - Soft((float)p[2] - p[0], 14, 26)
                                : b.how == 'r' ? 1 - Soft((float)max(p[0], p[1]) / max(1.0f, (float)p[2]), .25f, .45f)
                                : b.how == 'l' ? Soft(l, 95, 135) * (1 - skin)
                                               : 1;
                if (b.how == 'b' && t < .98f) whose[y * W + x] = '#', w = t;  // blood: its pink edges are no skin
                if (t > .5f)
                    whose[y * W + x] = b.part,
                                  w = b.how == 'n' || b.how == 'b' || b.how == 'r' || b.how == 'y' ? t : t * (1 - skin);
            }
            // black: nothing there. The darkest folds are at 4 (report 297)
            const char it = whose[y * W + x];
            share[y * W + x] =
                it == 'T' || it == 't' || it == 'h' || vest || (legs && (it == 'L' || it == 'l')) ? w : w * Soft(l, 0.5f, 2.5f);
        }
    // Trousers: the inside of the legs is painted pitch black in some pictures (jeans, the singer's), and that stayed black
    // between
    // coloured legs (report 302). It becomes deep shade: half as bright as most of the cloth
    for (const char* c = vest ? "J" : "Ll"; legs && *c; c++) {
        u32 many[256] = {}, all = 0, sum = 0, half = 0;
        auto spot = [&](int i) { return (u8*)q.pBits + i / W * q.Pitch + i % W * 4; };
        for (int i = 0; i < W * H; i++)
            if (whose[i] == *c && share[i] > .5f && Light(spot(i)) > 3) many[(int)min(255.0f, Light(spot(i)))]++, all++;
        while (half < 255 && (sum += many[half]) * 2 < all) half++;
        for (int i = 0; all && i < W * H; i++) {
            if (whose[i] != *c) continue;
            u8* const p = spot(i);
            const float l = Light(p), up = max(0.0f, half * .5f - l) * (1 - Soft(l / max(1u, half), .1f, .3f));
            for (int n = 0; n < 3; n++) p[n] = (u8)min(255.0f, p[n] + up + .5f);
        }
    }
    static const bool ragged = Ini("suitedges", 1) != 0;
    std::vector<float> w(W * H);
    for (const char* c = "JjSsTtGLlBFHhOM"; *c; c++) {
        const int k = PartOf(*c);
        if (k < 0 || !part[k]) continue;
        for (int i = 0; i < W * H; i++) w[i] = whose[i] == *c ? share[i] : 0;
        if (ragged) ClothBlur(w, W, H, 1);  // no steps where two parts meet
        g_oneHue = k == LK_TIE;
        ClothDye(q, W, H, part[k], w, by);
        g_oneHue = false;
    }
    if (part[LK_SKIN]) SkinDye(q, W, H, part[LK_SKIN], whose, share);
}

// Which spot belongs to which part, and what is the average there (seen in run tie2; tried out on the saved pictures first):
//   jacket's picture, twice as wide as high: the gloves left above; below them the shirt (all that is light), the knot and the
//   strip of the tie (red); the right half is cloth. In that of the closed jacket the tie is further left and the rest below is
//   cloth too.
//   trousers' picture: the belt in the middle at the top, its buckle is light and stays; right the shoes, their soles below stay.
//   head: skin is red over green over blue; eyes and teeth lie in boxes at the sides, brows and barcode are dark and stay so.
//   Lips and ears keep a little of their red.
// cloth: the share of jacket or trousers is written there instead of dyeing them (ClothDye)
static void DyeSpot(u8* p, float u, float v, int kind, const u32* part, bool dull, float* cloth) {
    const float r = p[2], g = p[1], b = p[0], top = max(r, max(g, b)), low = min(r, min(g, b));
    if (kind == CUT_HEAD) {
        const float light = .3f * r + .59f * g + .11f * b;
        if ((u < 0.15f || u > 0.85f) && v > 0.2f && v < 0.5f) {
            // the iris is blue
            if (u > 0.85f && part[LK_EYES]) Dye(p, part[LK_EYES], light, 85, 0.8f, 0.1f, 1.6f, Soft(b - r, 4, 26));
            return;
        }
        // places read off the picture (512x512, all missions have the same)
        if (part[LK_BARCODE] && v > 0.205f && v < 0.25f && u > 0.42f && u < 0.585f)
            Dye(p, part[LK_BARCODE], 1, 1, 1, 1, 1, 1 - Soft(light, 80, 120));
        if (part[LK_BROWS] && v > 0.575f && v < 0.65f && ((u > 0.31f && u < 0.48f) || (u > 0.53f && u < 0.7f)))
            Dye(p, part[LK_BROWS], light + 40, 70, 1, 0.5f, 1.3f, 1 - Soft(light, 40, 80));
        const float lu = (u - 0.503f) / 0.082f, lv = (v - 0.797f) / 0.024f,
                    lip = part[LK_LIPS] ? 1 - Soft(lu * lu + lv * lv, 0.6f, 1.1f) : 0;
        if (lip > 0) {
            Dye(p, part[LK_LIPS], light, 105, 1, 0.2f, 1.6f, lip * 0.9f);
            return;
        }
        float skin = Soft(r - b, 12, 40) * Soft(g, 18, 45) * Soft(r - g, 4, 16),
              red = Soft((r - g) / max(r, 1.0f), 0.36f, 0.62f) * 0.45f;
        if (part[LK_SKIN]) Dye(p, part[LK_SKIN], light, 150, 0.95f, 0, 1.35f, skin * (1 - red));
    } else if (kind == CUT_LEGS) {
        if (u > 0.79f && v < 0.505f) {
            if (part[LK_SHOES])
                Dye(p, part[LK_SHOES], top, 17, 0.8f, 0.3f, 1.6f, max(0.0f, min(1.0f, (9 - (r - b)) / 5)) * Soft(top, 2, 8));
        } else if (v < 0.11f && u > 0.27f && u < 0.49f) {
            if (part[LK_METAL]) Dye(p, part[LK_METAL], top, 130, 0.9f, 0.3f, 1.5f, Soft(top, 55, 80));
            if (part[LK_BELT]) Dye(p, part[LK_BELT], top, 24, 0.8f, 0.35f, 1.6f, (1 - Soft(top, 55, 80)) * Soft(top, 2, 8));
        } else if (u < 0.785f && part[LK_LEGS] && cloth)
            *cloth = 1 - Soft(top, 40, 60);
        else if (u < 0.785f && part[LK_LEGS])
            Dye(p, part[LK_LEGS], top, 21, Folds(), 0.2f, 1.7f, 1 - Soft(top, 40, 60));
    } else {
        const bool open = kind == CUT_OPEN;
        if (u < 0.5f && v < 0.44f) {
            if (part[LK_GLOVES]) Dye(p, part[LK_GLOVES], top, 17, 0.8f, 0.3f, 1.5f, Soft(top, 2, 8) * (1 - Soft(top, 50, 70)));
            return;
        }
        if (v > 0.42f && (open ? u > 0.21f && u < 0.5f : u > 0.12f && u < 0.28f) && r > 22 && r > 1.2f * max(g, b)) {
            // the tie; its stripes only just visible if it is meant to have one colour
            if (part[LK_TIE]) Dye(p, part[LK_TIE], r, 67, 1, dull ? 0.88f : 0, dull ? 1.08f : 1.6f, 1);
            return;
        }
        if (u < 0.5f && part[LK_SHIRT] && low > 40) Dye(p, part[LK_SHIRT], low, 205, 1, 0.1f, 1.2f, Soft(low, 40, 90));
        if ((u >= 0.5f || (!open && low <= 40)) && part[LK_JACKET]) {
            if (cloth)
                *cloth = 1 - Soft(top, 40, 60);
            else
                Dye(p, part[LK_JACKET], top, 21, Folds(), 0.2f, 1.7f, 1 - Soft(top, 40, 60));
        }
    }
}

static float g_wearAvg = 80;  // how light the cloth of this picture is on average

// Measured on the pictures of M06, M11 and M12: skin is redder than any cloth of the same lightness. A guard's beige shirt in M11
// lies closest: red over green 0.15, green over blue 0.10; an arm 0.23 and 0.06, a hand 0.36 and 0.11.
// dark: the tone alone, however dark it is
static float SkinTone(const u8* p, bool dark) {
    const float r = max((float)p[2], 1.0f), q = (r - p[1]) / r, d = (p[1] - p[0]) / r;
    return max(Soft(q - d, 0.08f, 0.14f), Soft(q, 0.24f, 0.29f)) * Soft(q, 0.15f, 0.19f) * (1 - Soft(q, 0.5f, 0.62f)) *
           Soft(d, -0.07f, -0.03f) * (1 - Soft(d, 0.2f, 0.26f)) *
           Soft(.3f * r + .59f * p[1] + .11f * p[0], dark ? 8.0f : 45.0f, dark ? 16.0f : 75.0f);
}

static float Light(const u8* p) { return .3f * p[2] + .59f * p[1] + .11f * p[0]; }

// The main cloth of a disguise (report 244): the colour that covers most of the picture, skin and black background left out. Only
// what is like it is dyed; belts, boots, badges, stripes, ties and gloves differ in tone or in lightness and stay. Tried out on
// the
// pictures of seven missions first. wearmain=0: everything but the skin, as before.
static struct {
    float light, a, b;  // how light it is, red over green, blue over green
} g_wearMain;

static bool WearByCloth() {
    static const bool on = Ini("wearmain", 1) != 0;
    return on;
}

static void WearTone(const u8* p, float* light, float* a, float* b) {
    *light = Light(p);
    *a = (p[2] - p[1]) / (*light + 25);
    *b = (p[0] - p[1]) / (*light + 25);
}

static void WearMain(const D3DLOCKED_RECT& q, u32 W, u32 H) {
    enum { NL = 10, NT = 12 };

    static u32 many[NL][NT][NT];
    memset(many, 0, sizeof many);
    auto place = [](const u8* p, int* at) {
        float l, a, b;
        WearTone(p, &l, &a, &b);
        at[0] = max(0, min(NL - 1, (int)(log2f(max(l, 8.0f) / 8) * 2)));
        at[1] = max(0, min(NT - 1, (int)((a + .6f) * 10)));
        at[2] = max(0, min(NT - 1, (int)((b + .6f) * 10)));
    };
    auto each = [&](auto what) {
        for (u32 y = 0; y < H; y += 2)
            for (u32 x = 0; x < W; x += 2) {
                const u8* p = (u8*)q.pBits + y * q.Pitch + x * 4;
                if (Light(p) > 7 && SkinTone(p) < .3f) what(p);
            }
    };
    each([&](const u8* p) {
        int at[3];
        place(p, at);
        many[at[0]][at[1]][at[2]]++;
    });
    u32 most = 0;
    int best[3] = {};
    for (int l = 0; l < NL; l++)
        for (int a = 1; a < NT - 1; a++)
            for (int b = 1; b < NT - 1; b++) {
                u32 sum = 0;
                for (int i = max(0, l - 1); i <= min(NL - 1, l + 1); i++)
                    for (int j = a - 1; j <= a + 1; j++)
                        for (int k = b - 1; k <= b + 1; k++) sum += many[i][j][k];
                if (sum > most) most = sum, best[0] = l, best[1] = a, best[2] = b;
            }
    double sum[3] = {}, n = 0;
    each([&](const u8* p) {
        int at[3];
        place(p, at);
        for (int k = 0; k < 3; k++)
            if (abs(at[k] - best[k]) > 1) return;
        for (int k = 0; k < 3; k++) sum[k] += p[k];
        n++;
    });
    u8 mean[4] = { 80, 80, 80, 255 };
    for (int k = 0; k < 3 && n; k++) mean[k] = (u8)(sum[k] / n);
    WearTone(mean, &g_wearMain.light, &g_wearMain.a, &g_wearMain.b);
    g_wearMain.light = max(8.0f, g_wearMain.light);
}

// how much this spot belongs to the main cloth
static float WearIn(const u8* p, float u, float v, bool legs) {
    if (legs && (u > 0.755f || v < 0.09f)) return 0;  // shoes and belt: the same places in all trousers' pictures
    float l, a, b;
    WearTone(p, &l, &a, &b);
    a -= g_wearMain.a;
    b -= g_wearMain.b;
    const float far_ = sqrtf(a * a + b * b), k = max(l, 1.0f) / g_wearMain.light;
    // tones say little in what is nearly black
    if (g_wearMain.light < 40) return (1 - Soft(far_, .3f, .5f)) * (1 - Soft(k, 2, 3)) * Soft(l, 3, 8);
    return (1 - Soft(far_, .13f, .24f)) * Soft(k, .28f, .5f) * (1 - Soft(k, 1.7f, 2.4f));
}

// part[LK_TIE] says how: 1 lightly, 2 in full: then the cloth has the very colour that was chosen (owner, 31 December: "coloured
// as per what the user puts in"), light uniforms too
static void WearSpot(u8* p, const u32* part, float u, float v, bool legs, float* cloth) {
    const float skin = SkinTone(p), light = Light(p);
    const u32 how = part[LK_TIE], c = part[LK_JACKET];
    if (how && c && skin < 1) {
        const float low = min(p[0], min(p[1], p[2])), top = max(p[0], max(p[1], p[2])),
                    shirt = Soft(low, 120, 170) * (1 - Soft(top - low, 25, 50));
        const bool main = WearByCloth();
        const float in = main ? WearIn(p, u, v, legs) : 1, avg = main ? g_wearMain.light : g_wearAvg,
                    power = main && avg < 40 ? 0.7f : 0.9f;
        if (cloth && main) {
            *cloth = (1 - skin) * in;
            if (how == 2 && avg < 85 && shirt > 0 && part[LK_SHIRT] && *cloth < .5f)
                Dye(p, part[LK_SHIRT], low, 205, 1, 0.1f, 1.2f, shirt);
        } else if (how == 1)
            Dye(p, c, light, avg, power, 0.1f, 1.5f, 0.4f * (1 - skin) * in);
        else {
            const u32 s = part[LK_SHIRT];
            u8 as[4] = { p[0], p[1], p[2], p[3] };
            Dye(p, c, light, avg, power, 0.1f, 1.5f, (main ? 1 : 0.88f) * (1 - skin) * in);
            if (avg < 85 && shirt > 0) {  // something light on darker cloth: a shirt, a badge
                if (s) Dye(as, s, low, 205, 1, 0.1f, 1.2f, 1);
                for (int n = 0; n < 3; n++) p[n] = (u8)(p[n] * (1 - shirt) + as[n] * shirt);
            }
        }
    }
    if (skin > 0 && part[LK_SKIN] && !SuitNew()) Dye(p, part[LK_SKIN], light, 150, 0.95f, 0, 1.35f, skin);
}

// The head in one go (issue 130). Before, every spot was judged by its own tone: spots and thin lines stayed as they were, the
// lips were an oval with a ring of undyed skin round it, the eyelids went with the brows, and white skin had no shades left.
// Now the picture's own base colour is taken out and the chosen one put in its place, with the shades (the light of a spot
// against that of all skin) laid over it. The places are read off the picture; all missions have the same. headnew=0: as before
static bool HeadNew() {
    static const bool on = Ini("headnew", 1) != 0;
    return on;
}

// colour c, k times as light; what would be brighter than the picture can show is eased in, so that highlights keep their shape
static void Shade(u8* p, u32 c, float k, const float* tint, float w) {
    if (w <= 0) return;
    float q[3], top = 0;
    for (int n = 0; n < 3; n++) q[n] = max(0.0f, ((float)(c >> n * 8 & 255) + (tint ? tint[n] : 0)) * k), top = max(top, q[n]);
    const float t = top / 255, to = t > .7f ? .7f + .3f * (1 - expf((.7f - t) / .3f)) : t;
    for (int n = 0; n < 3; n++) p[n] = (u8)(p[n] * (1 - w) + (t > 0 ? q[n] * to / t : 0) * w + .5f);
}

static void HeadDye(const D3DLOCKED_RECT& q, int W, int H, const u32* part) {
    auto spot = [&](int x, int y) { return (u8*)q.pBits + y * q.Pitch + x * 4; };
    auto light = [](const u8* p) { return .3f * p[2] + .59f * p[1] + .11f * p[0]; };
    auto inset = [](float u, float v) { return (u < .15f || u > .85f) && v > .2f && v < .5f; };  // teeth and eye
    double sum[3] = {}, all = 0;
    for (int y = H * 3 / 10; y < H * 9 / 10; y++)
        for (int x = W * 3 / 10; x < W * 7 / 10; x++) {
            const u8* p = spot(x, y);
            if (light(p) < 60) continue;
            for (int n = 0; n < 3; n++) sum[n] += p[n];
            all++;
        }
    if (all < 100) return;
    const float mean[3] = { (float)(sum[0] / all), (float)(sum[1] / all), (float)(sum[2] / all) };
    const float ml = .3f * mean[2] + .59f * mean[1] + .11f * mean[0], e = 1.0f / H;
    static const float own = Ini("skintones", 35) / 100.0f;
    // light skin needs deeper shades, or there is nothing left to see of his face
    const u32 sc = part[LK_SKIN];
    const float deep = 1.1f + .7f * powf(max(sc & 255, max(sc >> 8 & 255, sc >> 16 & 255)) / 255.0f, 4) *
                                  min(sc & 255, min(sc >> 8 & 255, sc >> 16 & 255)) / 255.0f;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            u8* p = spot(x, y);
            const float u = (x + .5f) / W, v = (y + .5f) / H, l = max(1.0f, light(p));
            if (inset(u, v)) {
                // the iris is blue
                if (u > .85f && part[LK_EYES]) Dye(p, part[LK_EYES], l, 85, .8f, .1f, 1.6f, Soft((float)p[0] - p[2], 4, 26));
                continue;
            }
            const u8 was[3] = { p[0], p[1], p[2] };
            if (const u32 c = part[LK_SKIN]) {
                const float lum = .3f * (c >> 16 & 255) + .59f * (c >> 8 & 255) + .11f * (c & 255);
                float tint[3];
                for (int n = 0; n < 3; n++) tint[n] = (was[n] / l - mean[n] / ml) * lum * own;
                Shade(p, c, powf(l / ml, deep), tint, Soft(l, 6, 20));
            }
            // t: from the middle of the mouth (0) to its corners (1)
            const float t = fabsf(u - .5f) / .067f;
            if (part[LK_LIPS] && t < 1.1f) {
                const float up = .779f + .020f * powf(t, 2.2f), low = .812f - .013f * powf(t, 2.5f);
                Shade(p, part[LK_LIPS], powf(l / 105, .9f), 0,
                      .92f * Soft(v, up - 1.5f * e, up + 1.5f * e) * (1 - Soft(v, low - 2 * e, low + 2 * e)) *
                          (1 - Soft(t, .94f, 1.06f)));
            }
            if (part[LK_BROWS] && v > .575f && v < .63f && ((u > .32f && u < .475f) || (u > .525f && u < .68f)))
                Shade(p, part[LK_BROWS], .55f + l / 160, 0, (1 - Soft(l, 48, 88)) * (1 - Soft(v, .621f, .626f)));
            if (part[LK_BARCODE] && v > .205f && v < .25f && u > .42f && u < .585f)
                Shade(p, part[LK_BARCODE], 1, 0, 1 - Soft(l, 80, 120));
        }
}

// The head of somebody else (issue 136). All 110 have one of two layouts, men's and women's; only the teeth's place differs. The
// middle of the face says what skin is in this picture; what is like it is dyed. Painted hair, beards, paint and blood stay.
// Tried out on the saved pictures first. facenew=0: spot by spot as before
static bool FaceOf(const char* n) {
    static const bool on = Ini("facenew", 1) != 0;
    return on && n && !strstr(n, "/Hitman_01_") &&
           (strstr(n, "_HEAD") || strstr(n, "_Head") || strstr(n, "_head") || strstr(n, "_FACE") || strstr(n, "_Face") ||
            strstr(n, "_face"));
}

static void FaceDye(const D3DLOCKED_RECT& q, int W, int H, u32 c) {
    auto spot = [&](int x, int y) { return (u8*)q.pBits + y * q.Pitch + x * 4; };
    std::vector<std::pair<float, u32>> mid;
    for (int y = H * 68 / 100; y < H * 78 / 100; y++)
        for (int x = W * 38 / 100; x < W * 62 / 100; x++) mid.push_back({ Light(spot(x, y)), *(u32*)spot(x, y) });
    if (mid.size() < 20) return;
    std::sort(mid.begin(), mid.end());
    double sum[3] = {};
    const size_t from = mid.size() * 4 / 10, to = mid.size() * 8 / 10;
    for (size_t k = from; k < to; k++)
        for (int n = 0; n < 3; n++) sum[n] += mid[k].second >> n * 8 & 255;
    float mean[3];
    for (int n = 0; n < 3; n++) mean[n] = (float)(sum[n] / (to - from));
    const float ml = .3f * mean[2] + .59f * mean[1] + .11f * mean[0];
    if (ml < 12) return;
    static const float facelight = Ini("facelight", 100) / 100.0f;
    // women's teeth reach further down
    int teeth = 0, all = 0;
    for (int y = H / 2; y < H * 575 / 1000; y++)
        for (int x = 0; x < W * 14 / 100; x++) {
            const u8* p = spot(x, y);
            teeth += min(p[0], min(p[1], p[2])) > 110 || p[2] > 2.6f * p[1] + 8, all++;
        }
    const float end = teeth > all * .3f ? .59f : .5f, often = ml < 75 || ml > 165 ? 1.9f : 1;
    std::vector<float> w(W * H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            const u8* p = spot(x, y);
            const float u = (x + .5f) / W, v = (y + .5f) / H, l = max(1.0f, Light(p)),
                        off = fabsf((p[2] - p[1]) / l - (mean[2] - mean[1]) / ml) +
                              fabsf((p[1] - p[0]) / l - (mean[1] - mean[0]) / ml);
            const bool sure = v > end && (u < .24f || u > .76f || (u > .3f && u < .7f && v > .58f && v < .9f));  // ears and face
            w[y * W + x] = (1 - Soft(off / (often * (sure ? 2 : 1)), .28f, .5f)) * (1 - Soft(l / ml, 1.45f, 1.9f));
        }
    ClothBlur(w, W, H, max(1, H / 100));
    const float lum = .3f * (c >> 16 & 255) + .59f * (c >> 8 & 255) + .11f * (c & 255), deep = SkinDeep(c);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            u8* p = spot(x, y);
            const float u = (x + .5f) / W, v = (y + .5f) / H, l = max(1.0f, Light(p));
            if ((u < .16f || u > .84f) && v > .2f && v < end) continue;  // teeth and eye
            float tint[3];
            for (int n = 0; n < 3; n++) tint[n] = (p[n] / l - mean[n] / ml) * lum * .35f;
            Shade(p, c, facelight * powf(min(1.7f, l / ml), deep), tint,
                  Soft(w[y * W + x], .25f, .7f) * Soft(l / ml, .18f, .42f));
        }
}

static bool HasWord(const char* n, const char* word);

// a part of its own for the hair; not "Wheelchair"
// "M02/fur" is hair too: the picture of the women's hair in light red
static bool HairPart(const char* n) {
    return n && ((HasWord(n, "hair") && !HasWord(n, "chair")) || HasWord(n, "M02/fur") || HasWord(n, "AssassinAlbino_01_Access"));
}

// a body that is not his, or a disguise, with hair he has a colour for
static bool Hairy() {
    return g_suit && (g_suitKind == CUT_WEAR || g_suitKind == CUT_WEARLEGS) && LookOf(g_suit).part[LK_HAIR] &&
           HairPart(g_suitPart);
}

// Hair as a part: the picture is grey and gets its colour by a number (c7), which Untinted takes away. The Albino's glasses are
// in the same picture, at the bottom
static void HairDye(const D3DLOCKED_RECT& q, int W, int H, u32 c, bool glasses) {
    u32 many[256] = {}, all = 0, sum = 0, half = 0;
    auto spot = [&](int i) { return (u8*)q.pBits + i / W * q.Pitch + i % W * 4; };
    const int end = glasses ? W * (H * 62 / 100) : W * H;
    for (int i = 0; i < end; i++)
        if (Light(spot(i)) > 12) many[(int)Light(spot(i))]++, all++;
    while (half < 255 && (sum += many[half]) * 2 < all) half++;
    for (int i = 0; i < end; i++) {
        const float l = Light(spot(i));
        // beards and braids of M00 and M01 are all but black in it (3 of 255): they need the colour as well
        Shade(spot(i), c, max(.5f + min(.2f, l / 80), min(1.35f, powf(l / max(1u, half), .5f))), 0, 1);
    }
}

// Hair, beard, eyebrows, eyes and lips in the face of somebody else (issue 141). The places are the same in all men's and in all
// women's pictures. Whether there is painted hair is asked at the top of the head: is it of another colour than the forehead?
// Tried out on all 104 saved heads first. was: the picture before the skin was dyed
static void FaceMore(const D3DLOCKED_RECT& q, int W, int H, const std::vector<u32>& was, const u32* part) {
    struct Tone {
        float r, g, b, l;
    };

    auto tone = [](const u32* s) {
        const u8* p = (const u8*)s;
        return Tone{ (float)p[2], (float)p[1], (float)p[0], max(1.0f, Light(p)) };
    };
    auto mid = [&](float top, float end, float left, float right, float from, float to) {
        std::vector<std::pair<float, u32>> s;
        for (int y = (int)(H * top); y < (int)(H * end); y++)
            for (int x = (int)(W * left); x < (int)(W * right); x++) s.push_back({ Light((u8*)&was[y * W + x]), was[y * W + x] });
        std::sort(s.begin(), s.end());
        Tone t = {};
        const size_t a = (size_t)(s.size() * from), b = max(a + 1, (size_t)(s.size() * to));
        for (size_t k = a; k < b && k < s.size(); k++) {
            const Tone n = tone(&s[k].second);
            t.r += n.r / (b - a), t.g += n.g / (b - a), t.b += n.b / (b - a);
        }
        t.l = max(1.0f, .3f * t.r + .59f * t.g + .11f * t.b);
        return t;
    };
    auto apart = [](const Tone& a, const Tone& b) {
        return fabsf((a.r - a.g) / a.l - (b.r - b.g) / b.l) + fabsf((a.g - a.b) / a.l - (b.g - b.b) / b.l);
    };
    // women's eye lies lower: where is the white of it?
    int white[2] = {};
    for (int k = 0; k < 2; k++)
        for (int y = (int)(H * (k ? .375f : .225f)); y < (int)(H * (k ? .405f : .255f)); y++)
            for (int x = (int)(W * .86f); x < (int)(W * .97f); x++) {
                const u8* p = (const u8*)&was[y * W + x];
                white[k] += min(p[0], min(p[1], p[2])) > 75 && p[2] - p[0] < 45;
            }
    const bool woman = white[1] > white[0];
    const Tone cheek = mid(.68f, .78f, .38f, .62f, .4f, .8f);
    Tone brow = woman ? mid(.54f, .58f, .42f, .58f, .3f, .7f) : mid(.50f, .53f, .42f, .58f, .3f, .7f);
    // blond hair falls over the forehead there (Afrikaner, M10): the cheek stands for it
    const bool fringe = !woman && apart(brow, cheek) > .25f && brow.l > 1.12f * cheek.l;
    if (fringe) brow = cheek;
    static const float TOP[3][4] = { { .23f, .33f, .34f, .46f }, { .36f, .44f, .34f, .46f }, { .30f, .38f, .55f, .66f } };
    Tone top = {};
    bool has = false;
    for (int k = 0; k < (woman ? 1 : 3) && !has; k++) {
        top = woman ? mid(.2f, .45f, .28f, .4f, .3f, .7f) : mid(TOP[k][0], TOP[k][1], TOP[k][2], TOP[k][3], .3f, .7f);
        // as bright as the forehead: then only a clear difference is hair (bald dark-skinned agent, M05)
        has = apart(top, brow) > (woman ? .2f : top.l > .92f * brow.l ? .25f : .13f) || top.l < (woman ? .6f : .79f) * brow.l;
    }
    // A Dance with the Devil: the organiser is bald between her red braids; the angels' two buns lie beside the hair in the
    // picture
    const bool braids = HasWord(g_suitPart, "PartyArranger01_Head"), angel = HasWord(g_suitPart, "M11/PartyGirl_01_Head");
    if (braids) has = false;
    // Requiem: strands beside the journalist's eyes, and hair over the forehead of the man in the wheelchair
    const bool strands = HasWord(g_suitPart, "M13/Journalist_01_Head"), over = HasWord(g_suitPart, "M13/WheelchairGuy_01_Head");
    // shaved hair is lighter above the forehead than further back (agent with sunglasses, M05)
    const Tone front = woman ? top : mid(TOP[1][0], TOP[1][1], TOP[1][2], TOP[1][3], .3f, .7f);
    const bool two = has && !woman && brow.b / brow.l - front.b / front.l > .035f && front.l < .88f * brow.l;
    const bool redhead = has && top.r > 1.9f * max(1.0f, top.g);
    // Men's upper lip alone is painted darker, the lower one hangs from .8 to .83 and looks like skin in the picture
    auto lip = [&](float u, float v) {
        const float x = (u - .5f) / (woman ? .08f : .078f), y = v - (woman ? .834f : .797f),
                    e = y / (woman   ? .038f
                             : y < 0 ? .025f
                                     : .035f);
        return x * x + e * e;
    };
    const float ev = woman ? .352f : .283f, bv0 = woman ? .612f : .575f, bv1 = woman ? .645f : .632f;
    std::vector<float> hair(W * H), beard(W * H);
    std::vector<float> lips, iris, locks, stubble;
    int sure = 0;
    auto away = [&](const Tone& p, const Tone& t) { return apart(p, t) * 1.2f + fabsf(logf(p.l / t.l)) * .5f; };
    for (int i = 0; i < W * H; i++) {
        const float u = (i % W + .5f) / W, v = (i / W + .5f) / H;
        const Tone p = tone(&was[i]);
        if (has)
            hair[i] = max(
                Soft(min(away(p, brow), away(p, cheek)) - (two ? min(away(p, top), away(p, front)) : away(p, top)), -.06f, .14f),
                1 - Soft(p.l / min(brow.l, cheek.l), .32f, .5f));
        const float d = lip(u, v);
        if (d < .6f) lips.push_back(p.l);
        if ((u - .912f) * (u - .912f) + (v - ev) * (v - ev) < .03f * .03f && p.l > 30) iris.push_back(p.l);
    }
    if (has) ClothBlur(hair, W, H, max(1, H / 128));
    // Women's lips are drawn with a clear edge, which is followed: an oval looked like smudged lipstick (owner, 31 December)
    std::vector<float> mouth(W * H);
    for (int i = 0; i < W * H; i++) {
        const float d = lip((i % W + .5f) / W, (i / W + .5f) / H);
        if (d > 1.4f) continue;
        const Tone p = tone(&was[i]);
        mouth[i] = woman ? max(Soft(away(p, cheek), .16f, .3f) * (1 - Soft(d, 1, 1.4f)), 1 - Soft(d, .2f, .35f))
                         : 1 - Soft(d, .8f, 1.02f);
    }
    auto middle = [](std::vector<float>& s, float low, float none) {
        if (s.empty()) return none;
        std::nth_element(s.begin(), s.begin() + s.size() / 2, s.end());
        return max(low, s[s.size() / 2]);
    };
    for (int i = 0; i < W * H; i++) {
        const float u = (i % W + .5f) / W, v = (i / W + .5f) / H, side = fabsf(u - .5f);
        const Tone p = tone(&was[i]);
        // the darkest beards on dark skin are red over green too, but far from as red as blood
        const float blood = redhead ? 0
                                    : Soft(p.r / max(1.0f, p.g), 2.1f, 2.8f) * Soft(p.l, 14, 24) *
                                          Soft(p.r, cheek.l < 75 ? 70.0f : 50.0f, cheek.l < 75 ? 110.0f : 80.0f);
        float where = woman ? Soft(u, .15f, .165f) * (1 - Soft(u, .83f, .845f)) * (1 - Soft(v, .585f, .6f))
                            : Soft(u, .165f, .18f) * (1 - Soft(u, .82f, .835f)) * Soft(v, .03f, .05f);
        if (!woman && v > .5f)
            where *= max(Soft(side, v < .565f ? .14f : .2f, v < .565f ? .17f : .23f) * (1 - Soft(v, .72f, .75f)),
                         1 - Soft(v, over ? .555f : .5f, over ? .58f : .54f));
        if (strands && side > .165f && v > .5f && v < .73f) where = 1;
        // grey at the temples of dark hair (the Don): neither like the top nor like skin
        if (has) hair[i] = max(hair[i], Soft(cheek.r / cheek.l - p.r / p.l, .16f, .28f) * (1 - Soft(v, .6f, .63f)));
        hair[i] *= where * (1 - blood);
        if (!woman) {
            const float d = lip(u, v);
            beard[i] = Soft(v, .748f, .756f) * Soft(d, .8f, 1.1f) * Soft(u, .2f, .22f) * (1 - Soft(u, .78f, .8f)) *
                       (1 - Soft(v, .9f, .93f)) * (1 - blood) *
                       max(1 - Soft(p.l / cheek.l, .36f, .56f), Soft(cheek.r / cheek.l - p.r / p.l, .16f, .28f));
        }
        if (beard[i] > .5f && side > .03f && side < .13f && v < .87f) sure++;  // below is the shadow of the chin
        // braids are a strip of their own in the same picture: women's beside the eye, the gangster boss's at the lower right.
        // Light women have a red one there, which only the organiser of the party is seen to use
        const bool braid = woman ? u > .772f && u < .842f && v > .34f && v < .592f
                                 : u > .655f && v > .944f && p.l > 3 && HasWord(g_suitPart, "GangsterBoss");
        if (braid && (braids || p.r < 1.9f * p.g + 12))
            hair[i] = max(hair[i], woman ? 1 - Soft(p.l / cheek.l, .5f, .72f) : Soft(v, .944f, .95f));
        if (angel && u < .145f && v > .17f && v < .296f && p.l < 90) hair[i] = 1;
        if (hair[i] > .5f) locks.push_back(p.l);
        if (beard[i] > .5f) stubble.push_back(p.l);
    }
    // A beard is one piece: spot by spot it was patchy, light skin between dark strokes (owner, 31 December)
    ClothBlur(beard, W, H, max(1, H / 170));
    ClothBlur(hair, W, H, max(1, H / 170));
    for (float& x : hair) x = Soft(x, .2f, .5f);  // so is painted hair
    for (int i = 0; strands && i < W * H; i++) {  // their tips are too thin for that
        const float side = fabsf((i % W + .5f) / W - .5f), v = (i / W + .5f) / H;
        if (side > .165f && side < .29f && v > .56f && v < .73f)
            hair[i] = max(hair[i], 1 - Soft(tone(&was[i]).l / cheek.l, .7f, .85f));
    }
    // dark only under the nose: that is the shadow of the nose
    for (float& x : beard) x = sure > W * H / 6000 ? Soft(x, .2f, .5f) : 0;
    const bool enough = locks.size() > (size_t)(W * H / 100);
    const float hl = middle(locks, 6, 30), bl = middle(stubble, 4, 20), ll = middle(lips, 6, 60), il = middle(iris, 20, 60);
    for (int i = 0; i < W * H; i++) {
        u8* const s = (u8*)q.pBits + i / W * q.Pitch + i % W * 4;
        const float u = (i % W + .5f) / W, v = (i / W + .5f) / H, side = fabsf(u - .5f);
        const Tone p = tone(&was[i]);
        // black hair: next to nothing between its strokes, so the skin mixed in at its edge made bright rags (the assistant, M03)
        const float deep = angel ? 1 : 1 - Soft(hl, 6, 16);
        const float k = min(1.3f - .22f * deep, max(.6f + .2f * deep, powf(p.l / (enough ? hl : 30), angel ? .15f : .35f)));
        if (part[LK_HAIR]) Shade(s, part[LK_HAIR], k, 0, hair[i] * .97f);
        if (part[LK_HAIR]) Shade(s, part[LK_HAIR], min(1.05f, max(.7f, .85f * powf(p.l / bl, .2f))), 0, beard[i] * .97f);
        if (part[LK_BROWS])
            Shade(s, part[LK_BROWS], min(1.4f, max(.5f, powf(p.l / (cheek.l * .4f), .55f))), 0,
                  .95f * Soft(v, bv0, bv0 + .006f) * (1 - Soft(v, bv1 - .006f, bv1)) * Soft(side, .03f, .045f) *
                      (1 - Soft(side, .16f, .18f)) * (1 - Soft(p.l / cheek.l, .45f, .72f)));
        if (part[LK_EYES]) {
            const float r = sqrtf((u - .912f) * (u - .912f) + (v - ev) * (v - ev));
            Shade(s, part[LK_EYES], min(1.9f, max(.3f, powf(p.l / il, .8f))), 0, (1 - Soft(r, .03f, .036f)) * Soft(p.l, 16, 34));
        }
        if (part[LK_LIPS])
            Shade(s, part[LK_LIPS], .8f * min(1.5f, max(.25f, powf(p.l / ll, .8f))), 0, .95f * mouth[i] * (1 - beard[i]));
    }
    static int said;
    if (said++ < 40)
        Log("face: %s: %s, %s (%.2f, %.2f), beard %d of %d", g_suitPart, woman ? "woman's" : "man's",
            fringe && has ? "painted hair over the forehead"
            : two         ? "painted hair of two shades"
            : has         ? "painted hair"
                          : "no painted hair",
            apart(top, brow), top.l / brow.l, sure, W * H / 6000);
}

// Women whose face is in the same picture as their clothes: hair, brows, eyes and lips lie elsewhere in each (issue 141)
struct FacePlace {
    const char* name;
    float iris[4], lips[4];  // middle and half size
    float brow[2][4];  // left, top, right, bottom
    float hair[2][5];  // the same, and how bright hair can be there: lighter is skin
    float eye[4];  // left, top, right, bottom: its white was taken for cloth
};

static const FacePlace FACEPLACES[] = {
    { "M04/NurseFemale_01_BODY",
      { .236f, .681f, .0125f, .027f },
      { .823f, .651f, .024f, .021f },
      {},
      {},
      { .2f, .6f, .274f, .757f } },
    { "M01/CivilianTouristFemale_01_BODY",
      { .21f, .397f, .0078f, .0145f },
      { .837f, .697f, .02f, .014f },
      { { .785f, .558f, .82f, .582f }, { .845f, .558f, .885f, .582f } },
      { { .7f, .1f, .97f, .8f, 26 } } },
    { "CivilianTouristFemale_01_BODY",
      { .21f, .397f, .0078f, .0145f },
      { .837f, .697f, .02f, .014f },
      { { .785f, .558f, .82f, .582f }, { .845f, .558f, .885f, .582f } },
      { { .705f, .1f, .968f, .4f, 96 }, { .7f, .4f, .935f, .8f, 84 } } },
    { "TouristFemale_0",
      { .9685f, .448f, .0098f, .0215f },
      { .797f, .741f, .023f, .016f },
      { { .72f, .578f, .772f, .612f }, { .805f, .578f, .855f, .612f } },
      {} },
    { "M12/1stLady_01_BODY",
      { .2365f, .681f, .0118f, .0255f },
      { .823f, .647f, .026f, .022f },
      { { .765f, .455f, .813f, .482f }, { .833f, .455f, .885f, .482f } },
      { { .665f, 0, 1, .346f, 200 }, { .7f, .346f, .945f, .52f, 40 } } },
};

static const FacePlace* PlaceOf(const char* n) {
    if (!n) return 0;
    if (HasWord(n, "M12/CivilianTouristFemale")) return &FACEPLACES[3];  // that of A New Life
    for (const FacePlace& p : FACEPLACES)
        if (HasWord(n, p.name)) return &p;
    return 0;
}

static void PlaceDye(const D3DLOCKED_RECT& q, int W, int H, const std::vector<u32>& was, const FacePlace& f, const u32* part) {
    auto l = [&](int i) { return max(1.0f, Light((const u8*)&was[i])); };
    auto far_ = [](const float* e, float u, float v) {
        return (u - e[0]) * (u - e[0]) / (e[2] * e[2]) + (v - e[1]) * (v - e[1]) / (e[3] * e[3]);
    };
    std::vector<float> hair(W * H);
    float hl = 0, ll = 0, il = 0, hn = 1, ln = 1, in_ = 1;
    for (int i = 0; i < W * H; i++) {
        const float u = (i % W + .5f) / W, v = (i / W + .5f) / H;
        for (const auto& b : f.hair)
            if (u >= b[0] && v >= b[1] && u < b[2] && v < b[3]) hair[i] = 1 - Soft(l(i), b[4] * .82f, b[4]);
        if (hair[i] > .5f) hl += l(i), hn++;
        if (far_(f.lips, u, v) < .8f) ll += l(i), ln++;
        if (far_(f.iris, u, v) < 1 && l(i) > 30) il += l(i), in_++;
    }
    hl = max(6.0f, hl / hn), ll = max(6.0f, ll / ln), il = max(20.0f, il / in_);
    ClothBlur(hair, W, H, max(1, H / 256));
    for (int i = 0; i < W * H; i++) {
        u8* const s = (u8*)q.pBits + i / W * q.Pitch + i % W * 4;
        const float u = (i % W + .5f) / W, v = (i / W + .5f) / H, p = l(i);
        if (u >= f.eye[0] && v >= f.eye[1] && u < f.eye[2] && v < f.eye[3]) memcpy(s, &was[i], 4);
        if (part[LK_HAIR]) Shade(s, part[LK_HAIR], min(1.7f, max(.35f, powf(p / hl, .7f))), 0, Soft(hair[i], .2f, .7f));
        if (part[LK_BROWS])
            for (const auto& b : f.brow)
                if (u >= b[0] && v >= b[1] && u < b[2] && v < b[3])
                    Shade(s, part[LK_BROWS], min(1.4f, max(.5f, powf(p / 50, .55f))), 0, .95f * (1 - Soft(p, 72, 108)));
        if (part[LK_EYES]) {
            const float d = far_(f.iris, u, v);
            Shade(s, part[LK_EYES], min(1.9f, max(.3f, powf(p / il, .8f))), 0, (1 - Soft(d, .9f, 1.3f)) * Soft(p, 16, 34));
        }
        if (part[LK_LIPS])
            Shade(s, part[LK_LIPS], .8f * min(1.5f, max(.25f, powf(p / ll, .8f))), 0,
                  .9f * (1 - Soft(far_(f.lips, u, v), .7f, 1.2f)));
    }
}

// The tie and the shoes of his own suit (issue 130). The tie was found spot by spot, by its red: dark threads were left out, the
// edge was ragged and all of it one flat colour. Now it is one piece, its pattern faint, a little darker towards both sides
// as if it were round. The shoes are nearly black in the picture; they are dyed like dark cloth. suitnew=0: as before
static bool SuitNew() {
    static const bool on = Ini("suitnew", 1) != 0;
    return on;
}

// shirt, gloves, belt and buckle of his own suit like all other cloth; the places are those of DyeSpot
// was: the picture before the tie was dyed, which is found by its red
static void OwnDye(const D3DLOCKED_RECT& q, int W, int H, int kind, u32* rest, const std::vector<u32>& was) {
    const int which[2][2] = { { LK_SHIRT, LK_GLOVES }, { LK_BELT, LK_METAL } };
    std::vector<float> w[2] = { std::vector<float>(W * H), std::vector<float>(W * H) };
    const bool legs = kind == CUT_LEGS, open = kind == CUT_OPEN;
    for (int i = 0; i < W * H; i++) {
        const u8* p = (const u8*)&was[i];
        const float u = (i % W + .5f) / W, v = (i / W + .5f) / H, top = max(p[2], max(p[1], p[0])),
                    low = min(p[2], min(p[1], p[0]));
        if (legs) {
            if (v >= .11f || u <= .27f || u >= .49f) continue;
            w[1][i] = Soft(top, 55, 80);
            w[0][i] = (1 - w[1][i]) * Soft(top, 2, 8);
        } else if (u < .5f && v < .44f)
            w[1][i] = Soft(top, 2, 8) * (1 - Soft(top, 50, 70));
        else if (u < .5f && !(v > .42f && (open ? u > .21f : u > .12f && u < .28f) && p[2] > 22 && p[2] > 1.2f * max(p[1], p[0])))
            w[0][i] = Soft(low, 40, 90);
    }
    for (int k = 0; k < 2; k++) {
        u32& c = rest[which[legs][k]];
        if (c) ClothDye(q, W, H, c, w[k], 1);
        c = 0;
    }
}

static void TieDye(const D3DLOCKED_RECT& q, int W, int H, bool open, u32 c, bool dull) {
    auto spot = [&](int x, int y) { return (u8*)q.pBits + y * q.Pitch + x * 4; };
    const int left = (int)(W * (open ? .21f : .12f)), right = (int)(W * (open ? .5f : .28f)), top = (int)(H * .42f);
    std::vector<float> red(W * H), w;
    double sum = 0, all = 0;
    for (int y = top; y < H; y++)
        for (int x = left; x < right; x++) {
            const u8* p = spot(x, y);
            const float r = p[2], other = max(1.0f, (float)max(p[0], p[1]));
            red[y * W + x] = Soft(r / other, 1.1f, 1.3f) * Soft(r, 12, 24);
            if (red[y * W + x] > .5f) sum += r, all++;
            if (open && x >= W * .484f) red[y * W + x] = 1;  // the seam beside it, a bright line along its edge
        }
    if (all < 50) return;
    const float mean = (float)(sum / all), much = dull ? .06f : .14f;
    w = red;
    ClothBlur(w, W, H, 1);
    const int knot = open ? (int)(W * .3675f) : left;  // left of it the knot, right of it the tie itself
    for (int y = top; y < H; y++)
        for (int from = left; from < right; from = from < knot ? knot : right) {
            const int to = from < knot ? knot : right;
            int a = to, b = from;
            for (int x = from; x < to; x++)
                if (w[y * W + x] > .4f) a = min(a, x), b = max(b, x);
            for (int x = from; x < to; x++) {
                const float in = Soft(w[y * W + x], .25f, .6f);
                if (in <= 0) continue;
                u8* p = spot(x, y);
                const float side = b - a > 6 ? min(1.0f, fabsf((x - (a + b) * .5f) / ((b - a) * .5f))) : 0;
                const float pattern = max(-much, min(much, (p[2] / mean - 1) * much));
                const float k = min(1.0f, 1 - much * .5f + pattern) * (1 - .3f * side * side * side);
                for (int n = 0; n < 3; n++) p[n] = (u8)(p[n] * (1 - in) + (c >> n * 8 & 255) * k * in + .5f);
            }
        }
}

static void ShoeDye(const D3DLOCKED_RECT& q, int W, int H, u32 c) {
    std::vector<float> w(W * H), l(W * H);
    const int left = (int)(W * .79f) + 1, low = (int)(H * .505f);
    double sum = 0, all = 0;
    for (int y = 0; y < low; y++)
        for (int x = left; x < W; x++) {
            const u8* p = (u8*)q.pBits + y * q.Pitch + x * 4;
            const float top = max(p[0], max(p[1], p[2]));
            w[y * W + x] = max(0.0f, min(1.0f, (9 - ((float)p[2] - p[0])) / 5)) * Soft(top, 1, 4);  // not the brown sole
            l[y * W + x] = top;
            if (w[y * W + x] > .5f) sum += top, all++;
        }
    if (all < 50) return;
    ClothBlur(w, W, H, 1);
    ClothBlur(l, W, H, 1);  // single dots made leather look like snow
    const float mean = (float)(sum / all);
    for (int y = 0; y < low; y++)
        for (int x = left; x < W; x++)
            Shade((u8*)q.pBits + y * q.Pitch + x * 4, c, max(.25f, min(1.7f, powf(max(1.0f, l[y * W + x]) / mean, .8f))), 0,
                  Soft(w[y * W + x], .25f, .6f));
}

// is this the picture of that part of his at all?
static bool HisPicture(const D3DLOCKED_RECT& q, u32 W, u32 H, int kind) {
    u32 good = 0, all = 0;
    if (kind >= CUT_WEAR && kind < CUT_DULL) return true;
    if (kind == CUT_HEAD) {
        // the barcode on the neck: a row of dark lines, on skin (seen in run tie2)
        u32 y = (u32)(H * 0.228f), turns = 0;
        const u8* p = (u8*)q.pBits + y * q.Pitch;
        float light = 0, was = 0;
        for (u32 x = (u32)(W * 0.42f); x < (u32)(W * 0.58f); x++) light = max(light, (float)p[x * 4 + 1]);
        for (u32 x = (u32)(W * 0.42f); x < (u32)(W * 0.58f); x++) {
            float dark = p[x * 4 + 1] < light * 0.72f ? 1.0f : 0.0f;
            turns += dark != was;
            was = dark;
        }
        return light > 60 && turns >= 8;
    }
    for (u32 y = 0; y < H; y += 2)
        for (u32 x = 0; x < W; x += 2) {
            const u8* p = (u8*)q.pBits + y * q.Pitch + x * 4;
            float u = (x + 0.5f) / W, v = (y + 0.5f) / H;
            if (kind == CUT_OPEN     ? u < 0.5f
                : kind == CUT_CLOSED ? u < 0.5f && v < 0.45f
                                     : u > 0.785f || (v < 0.11f && u > 0.27f && u < 0.49f))
                continue;
            int hi = max(p[0], max(p[1], p[2])), lo = min(p[0], min(p[1], p[2]));
            all++;
            good += hi <= 60 && hi - lo <= 10;
        }
    return good >= all * (kind == CUT_CLOSED ? 0.35f : 0.8f);
}

// a copy in his colours; 0: this is not the picture of that part
static IDirect3DTexture9* SuitDye(IDirect3DTexture9* from, int kind, const u32* part, bool dull, const Outfit* map) {
    typedef HRESULT(WINAPI * Load)(IDirect3DSurface9*, const PALETTEENTRY*, const RECT*, IDirect3DSurface9*, const PALETTEENTRY*,
                                   const RECT*, DWORD, D3DCOLOR);
    typedef HRESULT(WINAPI * Filter)(IDirect3DBaseTexture9*, const PALETTEENTRY*, UINT, DWORD);
    HMODULE x = GetModuleHandleA("d3dx9_27.dll");
    Load load = x ? (Load)GetProcAddress(x, "D3DXLoadSurfaceFromSurface") : 0;
    Filter filter = x ? (Filter)GetProcAddress(x, "D3DXFilterTexture") : 0;
    if (!load || !filter) return 0;
    const bool wear = kind == CUT_WEAR || kind == CUT_WEARLEGS;
    D3DSURFACE_DESC d;
    if (FAILED(from->GetLevelDesc(0, &d)) || (d.Usage & (D3DUSAGE_RENDERTARGET | D3DUSAGE_DEPTHSTENCIL)) ||
        d.Pool != D3DPOOL_MANAGED || d.Width < 32 || d.Height < 32 ||
        (!wear && d.Width != d.Height * (kind == CUT_LEGS || kind == CUT_HEAD || kind == CUT_WHITELEGS ? 1 : 2)))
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
    bool his = HisPicture(q, d.Width, d.Height, kind);
    const FacePlace* const place =
        wear && (part[LK_HAIR] || part[LK_BROWS] || part[LK_EYES] || part[LK_LIPS]) ? PlaceOf(g_suitPart) : 0;
    std::vector<u32> plain(place ? d.Width * d.Height : 0);
    for (u32 y = 0; place && y < d.Height; y++) memcpy(&plain[y * d.Width], (u8*)q.pBits + y * q.Pitch, d.Width * 4);
    if (map)
        g_dirty = HasWord(g_suitPart, "M08/CrewEngine") || HasWord(g_suitPart, "M10/Sheik_01_TORSO") ||
                          HasWord(g_suitPart, "M10/Afrikaner_01_T") || HasWord(g_suitPart, "M12/MuseumStaffMale_01_TORSO")
                      ? Ini("suitcalm", 25) / 100.0f
                      : 1,
        OutfitDye(q, d.Width, d.Height, *map, part, wear && OptNum(O_WEAR) == 1 ? .4f : 1), g_dirty = 1;
    else if (wear) {
        double sum = 0, n = 1;
        for (u32 y = 0; y < d.Height; y += 2)
            for (u32 k = 0; k < d.Width; k += 2) {
                const u8* p = (u8*)q.pBits + y * q.Pitch + k * 4;
                if (Light(p) > 6 && SkinTone(p) < 0.3f) sum += Light(p), n++;
            }
        g_wearAvg = max(12.0f, (float)(sum / n));
        if (WearByCloth()) WearMain(q, d.Width, d.Height);
    }
    const bool more = part[LK_HAIR] || part[LK_BROWS] || part[LK_EYES] || part[LK_LIPS],
               face = wear && !map && (part[LK_SKIN] || more) && FaceOf(g_suitPart),
               locks = wear && !map && !face && part[LK_HAIR] && HairPart(g_suitPart),
               head = face || locks || (his && !map && kind == CUT_HEAD && HeadNew());
    if (face) {
        std::vector<u32> was(d.Width * d.Height);
        for (u32 y = 0; y < d.Height; y++) memcpy(&was[y * d.Width], (u8*)q.pBits + y * q.Pitch, d.Width * 4);
        if (part[LK_SKIN]) FaceDye(q, d.Width, d.Height, part[LK_SKIN]);
        if (more && d.Width >= 64) FaceMore(q, d.Width, d.Height, was, part);
        his = true;
    } else if (locks)
        HairDye(q, d.Width, d.Height, part[LK_HAIR],
                HasWord(g_suitPart, "AssassinLeader") || HasWord(g_suitPart, "AssassinAlbino_01_Access")),
            his = true;
    else if (head)
        HeadDye(q, d.Width, d.Height, part);
    std::vector<float> bare;
    u32 rest[LK_N];
    memcpy(rest, part, sizeof rest);
    if (his && !map && !wear && !head && kind != CUT_HEAD && SuitNew()) {
        std::vector<u32> was(d.Width * d.Height);
        for (u32 y = 0; y < d.Height; y++) memcpy(&was[y * d.Width], (u8*)q.pBits + y * q.Pitch, d.Width * 4);
        if (kind == CUT_LEGS) {
            if (part[LK_SHOES]) ShoeDye(q, d.Width, d.Height, part[LK_SHOES]);
            rest[LK_SHOES] = 0;
        } else if (part[LK_TIE]) {
            TieDye(q, d.Width, d.Height, kind == CUT_OPEN, part[LK_TIE], dull);
            rest[LK_TIE] = 0;
        }
        OwnDye(q, d.Width, d.Height, kind, rest, was);
    }
    // a picture without a map: skin is where most is skin
    if (wear && !map && !head && part[LK_SKIN] && SuitNew() && !HairPart(g_suitPart)) {
        const int all = d.Width * d.Height;
        std::vector<float> much(all), none(all);
        std::vector<char> where(all);
        // Dark skin: a lot of its tone, but hardly any of it light. Else it was cloth to us, in patches (issue 136)
        int light = 0, dark = 0;
        for (int i = 0; i < all; i++) {
            const u8* p = (u8*)q.pBits + i / d.Width * q.Pitch + i % d.Width * 4;
            if (SkinTone(p, true) > .5f) (Light(p) > 60 ? light : dark)++;
        }
        const bool deep = dark > all / 4 && light < all / 10;
        for (int i = 0; i < all; i++) much[i] = SkinTone((u8*)q.pBits + i / d.Width * q.Pitch + i % d.Width * 4, deep);
        ClothBlur(much, d.Width, d.Height, max(2, (int)d.Height / 64));
        for (int i = 0; i < all; i++) where[i] = much[i] > .45f ? 'N' : 'K';
        bare = much;
        SkinDye(q, d.Width, d.Height, part[LK_SKIN], where, none);
    }
    std::vector<float> cloth(his && !map && !head && ClothOn() ? d.Width * d.Height : 0);
    for (u32 y = 0; his && !map && !head && y < d.Height; y++)
        for (u32 k = 0; k < d.Width; k++) {
            u8* p = (u8*)q.pBits + y * q.Pitch + k * 4;
            const float u = (k + .5f) / d.Width, v = (y + .5f) / d.Height;
            float* w = cloth.empty() ? 0 : &cloth[y * d.Width + k];
            if (!bare.empty() && bare[y * d.Width + k] > .45f) continue;
            if (wear)
                WearSpot(p, part, u, v, kind == CUT_WEARLEGS && d.Width == d.Height, w);
            else
                DyeSpot(p, u, v, kind, rest, dull, w);
        }
    if (const u32 c = cloth.empty() ? 0 : part[kind == CUT_LEGS ? LK_LEGS : LK_JACKET])
        ClothDye(q, d.Width, d.Height, c, cloth, wear && part[LK_TIE] == 1 ? .4f : 1);
    if (place) PlaceDye(q, d.Width, d.Height, plain, *place, part);
    // tests: hunt=1 accessories, 2 hair, 3 heads, 4 trousers, 5 tops: red says how far right in the picture a spot is, green how
    // far down
    static const int hunt = Ini("hunt", 0);
    if (hunt && HasWord(g_suitPart, hunt == 1   ? "Accessor"
                                    : hunt == 2 ? "Hair_"
                                    : hunt == 3 ? "Head"
                                    : hunt == 4 ? "Legs"
                                                : "Torso"))
        for (u32 i = 0; i < d.Width * d.Height; i++) {
            u8* const p = (u8*)q.pBits + i / d.Width * q.Pitch + i % d.Width * 4;
            p[2] = (u8)(i % d.Width * 255 / d.Width), p[1] = (u8)(i / d.Width * 255 / d.Height), p[0] = 255, p[3] = 255;
        }
    to->UnlockRect(0);
    if (!his) {
        to->Release();
        return 0;
    }
    filter(to, 0, 0, (DWORD)-1);
    return to;
}

static IDirect3DTexture9* TieDull(IDirect3DTexture9* from, int kind);

static u32 WearColour(int i, u32 own) {  // of the cloth of a disguise; own: that of the same part of his suit
    if (OptNum(O_WEAR) == 2 && own) return own;
    u32 c = LookMain(i);
    if (c) return c;
    const u32 n = ColourOf(i);
    for (int k = 0; k < 24; k += 8) c |= (u32)((n >> k & 255) * 0.75f) << k;
    return c | LOOK_SET;
}

static bool HasWord(const char* n, const char* word) {
    const size_t len = strlen(word);
    for (; *n; n++)
        if (!_strnicmp(n, word, len)) return true;
    return false;
}

// parts of a disguise without cloth: heads, badges, glasses, tools, and the bare body
static bool WearBare(const char* n) {
    for (const char* w : { "/_Nude/", "Accessor", "head", "glasses", "_ARMS", "Transp" })
        if (HasWord(n, w)) return true;
    return HairPart(n);
}

// cloth whose picture is grey and gets its colour from a number (c7): GuardHospitalMale_01_TORSO_Color02, Janitor_01_Body_color01
static bool WearGrey(const char* n) { return HasWord(n, "_color"); }

static IDirect3DBaseTexture9* SuitTex(IDirect3DBaseTexture9* tex, int kind, const Look& l) {
    static const u8 HAS[][5] = { { LK_JACKET, LK_SHIRT, LK_TIE, LK_GLOVES, LK_N },
                                 { LK_LEGS, LK_BELT, LK_SHOES, LK_METAL, LK_N },
                                 { LK_SKIN, LK_EYES, LK_BROWS, LK_LIPS, LK_BARCODE },
                                 { LK_TIE, LK_N, LK_N, LK_N, LK_N } };
    const bool wear = kind == CUT_WEAR || kind == CUT_WEARLEGS;
    const bool white = kind == CUT_WHITE || kind == CUT_WHITELEGS;
    const Outfit* map = white ? WhiteOf(g_suitPart) : wear && WearByCloth() ? OutfitOf(g_suitPart) : 0;
    if (white && !map) return tex;
    u32 part[LK_N] = {};
    bool any = kind >= CUT_DULL;
    if (kind == CUT_WEAR || kind == CUT_WEARLEGS) {
        part[LK_SKIN] = l.part[LK_SKIN];
        if (map && OptNum(O_WEAR)) {
            // all parts he has a colour for; the cloth always gets one, and a cap goes with the jacket
            memcpy(part, l.part, sizeof part);
            part[LK_JACKET] = WearColour(g_suit, l.part[LK_JACKET]);
            part[LK_LEGS] = WearColour(g_suit, l.part[LK_LEGS]);
            if (!part[LK_HAT]) part[LK_HAT] = part[LK_JACKET];
            for (int n = LK_EYES; n < LK_N; n++)
                if (n == LK_BARCODE || !PlaceOf(g_suitPart)) part[n] = 0;
            any = true;
        } else if (int how = OptNum(O_WEAR)) {
            part[LK_JACKET] = WearColour(g_suit, l.part[kind == CUT_WEAR ? LK_JACKET : LK_LEGS]);
            part[LK_SHIRT] = how == 2 ? l.part[LK_SHIRT] : 0;
            part[LK_TIE] = how;
            if (WearByCloth() && WearBare(g_suitPart)) part[LK_JACKET] = part[LK_SHIRT] = part[LK_TIE] = 0;
        }
        if ((!map && FaceOf(g_suitPart)) || PlaceOf(g_suitPart))
            for (int n : { LK_HAIR, LK_BROWS, LK_EYES, LK_LIPS }) part[n] = l.part[n], any |= part[n] != 0;
        else if (!map && HairPart(g_suitPart))
            memset(part, 0, sizeof part), part[LK_HAIR] = l.part[LK_HAIR], any |= part[LK_HAIR] != 0;
        any |= part[LK_SKIN] || part[LK_TIE];
    } else if (!any)
        for (int n : HAS[kind == CUT_LEGS || kind == CUT_WHITELEGS ? 1 : kind == CUT_HEAD ? 2 : kind == CUT_TIE ? 3 : 0])
            if (n < LK_N) part[n] = l.part[n], any |= part[n] != 0;
    if (!any) return tex;
    if (wear && map && OptNum(O_WEAR) == 1) part[LK_BARCODE] = 1;  // lightly: another copy
    if (part[LK_TIE] > 2 && l.dull) part[LK_TIE] |= LOOK_SET << 1;  // another copy then
    if (kind == CUT_TIE) kind = CUT_OPEN;
    for (int k = 0; k < g_suitTexN; k++) {
        SuitCopy& c = g_suitTex[k];
        if (c.from == tex && c.kind == kind && !memcmp(c.part, part, sizeof part)) {
            c.used = g_frame;
            return c.to;
        }
    }
    for (int k = 0; k < g_suitNotN; k++)
        if (g_suitNot[k].tex == tex && g_suitNot[k].kind == kind) return tex;
    IDirect3DTexture9 *flat = tex->GetType() == D3DRTYPE_TEXTURE ? (IDirect3DTexture9*)tex : 0,
                      *to = !flat              ? 0
                            : kind >= CUT_DULL ? TieDull(flat, kind - CUT_DULL)
                                               : SuitDye(flat, kind, part, l.dull, map);
    if (!to) {
        if (g_suitNotN < 1024) g_suitNot[g_suitNotN++] = { tex, kind };
        return tex;
    }
    int at = g_suitTexN;
    if (at < 128)
        g_suitTexN++;
    else {
        at = 0;
        for (int k = 1; k < 128; k++)
            if (g_suitTex[k].used < g_suitTex[at].used) at = k;
        g_suitTex[at].to->Release();
    }
    SuitCopy& c = g_suitTex[at];
    c = { tex, to, kind };
    memcpy(c.part, part, sizeof part);
    c.used = g_frame;
    static int saved = 50, said;
    if (g_suitLog && g_suitLog != 5 && saved < 90) SuitSave(to, saved++);
    if (said++ < 60) Log("suit: a copy of picture %p for part %d of player %d, %d copies", tex, kind, g_suit, g_suitTexN);
    return to;
}

// How much each spot shines is a picture of its own (stage 2, one byte each, twice the size of the cloth's; run tie2). The
// stripes of the tie shine more than twice as much as the rest: they stayed bright over any colour. A tie in the suit's colour
// shines like the cloth. 0: not such a picture.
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

static IDirect3DBaseTexture9* SheetTex(IDirect3DBaseTexture9* tex);

// Players 2 to 4 come about a second after player 1. Their colours were made in the frame they came in: 12 pictures, 140 ms in
// one go (log of 28 December). So they are made in that second already, one a frame, from the pictures 47 is drawn with; nothing
// is shown of it. How a suit looks depends on how many play (LookFresh), so it is asked as if all were there.
static int g_suitSoon;  // the part of 47 being drawn meanwhile

static void SuitSoon(IDirect3DBaseTexture9* tex, int kind) {
    static u32 done;
    if (done == g_frame) return;
    g_looksSoon = true;
    for (int i = 1; i <= g_want && done != g_frame; i++) {
        const Look& l = LookOf(i);
        if (kind >= CUT_DULL && !(l.dull && l.part[LK_TIE])) continue;
        const int had = g_suitTexN, not_ = g_suitNotN;
        g_suit = i;
        SuitTex(tex, kind, l);
        if (g_suitTexN != had || g_suitNotN != not_) done = g_frame;
    }
    g_suit = 0;
    g_looksSoon = false;
}

static HRESULT __stdcall hSetTex(void* t, DWORD stage, IDirect3DBaseTexture9* tex) {
    if (g_suitSoon && tex) {
        const int k = g_suitSoon;
        g_suitSoon = 0;  // making a picture may set one itself
        if (stage == 0) SuitSoon(tex, k);
        if (stage == 0 && k == CUT_OPEN) SuitSoon(tex, CUT_TIE);  // the tie is a piece of its own with the same picture
        if (stage == 2 && (k == CUT_OPEN || k == CUT_CLOSED)) SuitSoon(tex, CUT_DULL + k);
        g_suitSoon = k;
    }
    if (g_suit && g_suitLog && tex) {
        static struct {
            void* tex;
            const char* part;
            int who;
        } seen[600];

        static int n, saved;
        bool old = false, pic = false;
        for (int k = 0; k < n; k++) {
            old |= seen[k].tex == tex && seen[k].part == g_suitPart && seen[k].who == g_suit;
            pic |= seen[k].tex == tex;
        }
        if (!old && n < 600) {
            seen[n++] = { tex, g_suitPart, g_suit };
            D3DSURFACE_DESC d = {};
            bool flat = tex->GetType() == D3DRTYPE_TEXTURE;
            if (flat) ((IDirect3DTexture9*)tex)->GetLevelDesc(0, &d);
            int no = -1;
            if (flat && !pic && !(d.Usage & D3DUSAGE_RENDERTARGET) && (g_suitLog == 5 ? !stage && saved < 100 : saved < 40))
                SuitSave(tex, no = saved++);
            Log("suit: p%d %s, stage %lu: picture %p %lux%lu format %x pool %d levels %lu file %d", g_suit, g_suitPart, stage,
                tex, (u32)d.Width, (u32)d.Height, d.Format, d.Pool, (u32)tex->GetLevelCount(), no);
        }
    }
    if (g_suit && stage == 0) {
        g_wearSets++;
        g_wearLast = tex;
        if (g_suitKind && tex && (g_suitKind < CUT_WEAR || WearIs(g_suitPart, tex)))
            tex = SuitTex(tex, g_suitKind, LookOf(g_suit));
    }
    if (g_suit && tex && stage == 2 && (g_suitKind == CUT_TIE || g_suitKind == CUT_OPEN || g_suitKind == CUT_CLOSED)) {
        const Look& l = LookOf(g_suit);
        if (l.dull && l.part[LK_TIE]) tex = SuitTex(tex, CUT_DULL + (g_suitKind == CUT_TIE ? CUT_OPEN : g_suitKind), l);
    }
    tex = SheetTex(tex);  // letters.h
    IDirect3DBaseTexture9* own = tex;
    int edge = 3;
    tex = SignTex(FaceTex(BriefTex(tex)), &edge);  // in every stage: a second one takes the transparency from it
    SignEdge(t, stage, tex != own ? edge : edge == 7 ? 3 : 0);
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
    if (!g_suit || !HasWord(g_suitPart, g_suitLog == 2 ? "torso" : g_suitLog == 3 ? "head" : g_suitLog == 4 ? "legs" : "_1st"))
        return;
    for (UINT r = 0; r < n; r++) {
        bool old = false;
        int same = 0;
        for (int j = 0; j < k; j++)
            if (seen[j].part == g_suitPart && seen[j].what == what && seen[j].at == at + r) {
                same++;
                old |= !memcmp(seen[j].f, f + r * 4, 16);
            }
        if (old || same >= 12 || k >= 600) continue;
        seen[k].part = g_suitPart;
        seen[k].what = what;
        seen[k].at = at + r;
        memcpy(seen[k].f, f + r * 4, 16);
        k++;
        Log("suit: p%d %s %c%u of %u: %.3f %.3f %.3f %.3f", g_suit, g_suitPart, what, at + r, n, f[r * 4], f[r * 4 + 1],
            f[r * 4 + 2], f[r * 4 + 3]);
    }
}

// The colour that the game puts over a part by a number is in our picture already. Bare skin and faces only if a colour for skin
// is
// chosen: the tan of the TV crew is such a number too (run v1g)
static bool Untinted() {
    if (HairPart(g_suitPart)) return Hairy();
    const bool face = FaceOf(g_suitPart);
    if (face || !strncmp(g_suitPart, "Characters/_Nude/", 17))
        return LookOf(g_suit).part[LK_SKIN] && (face || OutfitOf(g_suitPart));
    return OutfitOf(g_suitPart) != 0;
}

// The arms he sees in first person are parts of their own: ..._1st_black, _yellow and so on the sleeve, ..._1st the cuff of the
// shirt. Both are one light grey picture (197 bright on average) that gets its colour by numbers: c7 all round, v94 for each
// lamp. Now
// these are his colours, in the same light as the clothes (report 300; before, the lamps kept the old colour and the sleeve was
// darker than the coat). armsnew=0: as before
// Which of the two is the sleeve is told by its shape: 126 faces, the cuff has 56 (runs h0, h5). The names do not tell: the
// chemist's white coat is the plain one and his shirt the yellow one. Known from the first time it is drawn
static signed char g_armCuff[MAXP + 1][2];  // of each player: the plain one, the other; 1 cuff, -1 sleeve, 0 not seen yet

static const char* ArmPart() { return g_suit ? strstr(g_suitPart, "/Hitman_01_1st") : 0; }

static void ArmLearn(UINT faces) {
    if (const char* a = ArmPart()) g_armCuff[g_suit][a[14] != 0] = faces < 90 ? 1 : -1;
}

static u32 ArmColour() {
    static const bool on = Ini("armsnew", 1) != 0;
    const char* a = ArmPart();
    if (!on || !a || !SuitNew()) return 0;
    const int learned = g_armCuff[g_suit][a[14] != 0];
    const bool cuff = learned ? learned > 0 : !a[14], other = SuitLeft(g_suit);
    if (other && OptNum(O_WEAR) != 2) return 0;
    const u32 c = LookOf(g_suit).part[cuff ? LK_SHIRT : LK_JACKET];
    return other && !cuff ? WearColour(g_suit, c) : c;
}

// does he see himself through his own eyes in the view that is being drawn? The game lights the arms more strongly there
static bool OwnEyes() { return g_suit && (g_side ? g_side : 1) == g_suit && CamMode(g_suit) == 2; }

static float g_tintWas[4], g_sunWas[4];
static bool g_sunSet;
static bool g_tintSet;

static void SunOn();

// is this part drawn in our colours at full strength?
static bool Dyed() {
    if (ArmColour()) return true;
    if (Hairy()) return true;
    if (g_suitKind == CUT_WEAR || g_suitKind == CUT_WEARLEGS) return WearByCloth() && OptNum(O_WEAR) == 2 && Untinted();
    const u32* part = LookOf(g_suit).part;
    return g_suitKind == CUT_HEAD                                  ? part[LK_SKIN] != 0
           : g_suitKind == CUT_LEGS || g_suitKind == CUT_WHITELEGS ? part[LK_LEGS] != 0
           : g_suitKind == CUT_TIE                                 ? part[LK_TIE] != 0
                                                                   : g_suitKind >= CUT_OPEN && part[LK_JACKET];
}

static HRESULT __stdcall hSetVC(void* t, UINT at, const float* f, UINT n) {
    if (g_suitLog && n < 30) ConstSay('v', at, f, n);
    // v99 is the colour of the sun. The game sends it when it changes, not for each part: it is kept, and put in place in SunOn
    if (at <= 99 && at + n > 99) memcpy(g_sunWas, f + (99 - at) * 4, 16), g_sunSet = false;
    if (at == 99 && n == 1 && g_suit && Dyed()) {
        SunOn();
        if (g_sunSet) return 0;
    }
    if (at == 94 && n == 1 && f[3] == 1)
        if (const u32 c = ArmColour()) {
            float own[4] = { 0, 0, 0, 1 };
            for (int k = 0; k < 3; k++) own[k] = (c >> (16 - k * 8) & 255) / 197.0f;
            if (!g_tintSet) memcpy(g_tintWas, f, 16);
            g_tintSet = true;
            return oSetVC(t, at, own, n);
        }
    // The colour of the cloth again, for each lamp: it is in the picture now (the Don's shirt stayed pink, run v1c)
    if (at == 94 && n == 1 && g_suit && (g_suitKind == CUT_WEAR || g_suitKind == CUT_WEARLEGS) && WearByCloth() && SuitNew() &&
        OptNum(O_WEAR) == 2 && Untinted() && f[3] == 1 && f[0] + f[1] + f[2] < 2.99f) {
        static const float white[4] = { 1, 1, 1, 1 };
        memcpy(g_tintWas, f, 16);
        g_tintSet = true;
        return oSetVC(t, at, white, n);
    }
    return oSetVC(t, at, f, n);
}

// In first person he sees sleeves made for that view only: material ..._1st_black, a light grey picture (197 bright on average)
// that the pixel shader makes dark with one number, 0.098 for red, green and blue (register 7 in run hn2; found here by its
// value). In his colour that number is his colour (report 59). Black disguises have the same sleeves: only while he wears his own
// suit. ..._1st, the cuff, has 1.0 there and stays.
// In a disguise the sleeves (..._1st_yellow and so on, the same light grey picture) take the colour of "Disguise colours", as
// much as the clothes (report 244).
// A picture cannot be brighter than white, and most levels light 47 with little and bluish light: yellow became mustard. So the
// dyed parts of his own suit give back more light. The numbers come in two sets (runs wo3, st1): for the light all round (c2 is
// 0 1 0, c3 nothing), where c7 is the colour of the cloth, and for each lamp (c3 is 1 0 0), where c4 is the lamp's colour. On the
// head c4 is a red glow of the skin (0.99 0.29 0.29) and the lamp comes in c6; with dyed skin the glow takes its colour. Often
// only c0 to c6 are sent and c7 stays from the part before: so what was changed is put back after each part (BrightEnd).
// suitgain=100: as before.
static float g_brightWas[8][4], g_brightC7[4];
static u32 g_brightSet;

// The sun is far stronger than the game's dark cloth needs: of a strong colour the largest of red, green and blue was at its end
// while the others went on, and blue became cyan in the sun and blue again in the shade (report 297, run sun). How much of the
// sun is let through, so that the colour gets lighter but stays what it is; grey and white lose nothing. suncap=0: all of it
static float SunCap(float lamp) {
    static const float cap = Ini("suncap", 28) / 100.0f;
    const u32* part = LookOf(g_suit).part;
    const u32 arm = ArmColour(),
              c = arm       ? arm
                  : Hairy() ? part[LK_HAIR]
                            : part[FaceOf(g_suitPart) || g_suitKind == CUT_HEAD || !strncmp(g_suitPart, "Characters/_Nude/", 17)
                                       ? LK_SKIN
                                   : g_suitKind == CUT_LEGS || g_suitKind == CUT_WEARLEGS || g_suitKind == CUT_WHITELEGS ? LK_LEGS
                                   : g_suitKind == CUT_TIE                                                               ? LK_TIE
                                                           : LK_JACKET];
    const float top = (float)max(c & 255, max(c >> 8 & 255, c >> 16 & 255)),
                low = (float)min(c & 255, min(c >> 8 & 255, c >> 16 & 255));
    if (!cap || top < 1 || lamp <= 0) return 1;
    const float full = min(1.0f, cap * 255 / top / lamp), strong = Soft((top - low) / top, .1f, .5f);
    return 1 + (full - 1) * strong;
}

// the sun without its orange and only as strong as this colour can bear
static void SunOn() {
    const float lamp = .3f * g_sunWas[0] + .59f * g_sunWas[1] + .11f * g_sunWas[2];
    if (g_suitKind == CUT_HEAD || FaceOf(g_suitPart)) return;  // heads use it in another way, they became white (run sw20)
    if (g_sunSet || !SuitNew() || lamp < .01f || g_sunWas[3] != 1 || !oSetVC) return;
    const float to = lamp * SunCap(lamp), own[4] = { to, to, to, 1 };
    oSetVC(*(void**)0x909F0C, 99, own, 1);
    g_sunSet = true;
}

static bool BrightPart(void* t, UINT at, const float* f, UINT n) {
    // As much for a disguise as for his suit: with 110 the same blue was a third darker on the FBI's jacket (report 297, run fb1)
    static const int gainSuit = Ini("suitgain", 130), gainWear = Ini("weargain", 130);
    const int gain = OwnEyes() ? 100 : g_suit && SuitLeft(g_suit) ? gainWear : gainSuit;
    if (at <= 7 && at + n > 7) memcpy(g_brightC7, f + (7 - at) * 4, 16), g_brightSet &= ~0x80u;
    // The colour of the cloth sent alone, after all the others (the Don's shirt, "TORSO_pink", run v1c): it is in the picture now
    const bool hairy = Hairy();
    if (at == 7 && n == 1 && g_suit && (g_suitKind == CUT_WEAR || g_suitKind == CUT_WEARLEGS) && WearByCloth() && SuitNew() &&
        (hairy || OptNum(O_WEAR) == 2) && Untinted() && f[3] == 1 && f[0] + f[1] + f[2] < 2.99f) {
        const float own[4] = { gain / 100.0f, gain / 100.0f, gain / 100.0f, 1 };
        memcpy(g_brightWas[7], f, 16);
        g_brightSet |= 0x80;
        oSetPC(t, 7, own, 1);
        return true;
    }
    static const float plain = Ini("suitplain", 100) / 100.0f;
    static const int shine = Ini("suitshine", 100);
    const bool wear = g_suitKind == CUT_WEAR || g_suitKind == CUT_WEARLEGS;
    // heads of other people too: without it they kept the yellow light of the level and did not go with neck and arms
    static const Look none = {};
    const Look& l0 = g_suit ? LookOf(g_suit) : none;
    if ((gain == 100 && !plain) || at || n < 7 || n > 32 || !g_suit || g_suitKind < CUT_OPEN ||
        (g_suitKind == CUT_TIE && (g_portCam || !SuitNew())) ||
        (wear && !hairy &&
         (!WearByCloth() || OptNum(O_WEAR) != 2 ||
          (!OutfitOf(g_suitPart) && WearBare(g_suitPart) && !(l0.part[LK_SKIN] && FaceOf(g_suitPart))))))
        return false;
    const Look& l = LookOf(g_suit);
    const u32 skin = g_suitKind == CUT_HEAD ? l.part[LK_SKIN] : 0;
    if (!wear && !(skin                                                    ? skin
                   : g_suitKind == CUT_LEGS || g_suitKind == CUT_WHITELEGS ? l.part[LK_LEGS]
                   : g_suitKind == CUT_HEAD                                ? 0
                   : g_suitKind == CUT_TIE                                 ? l.part[LK_TIE]
                                                                           : l.part[LK_JACKET]))
        return false;
    float own[32 * 4];
    memcpy(own, f, n * 16);
    const bool lamp = f[12] == 1 && !f[13] && !f[14];
    auto change = [&](int r) {
        memcpy(g_brightWas[r], r == 7 && n < 8 ? g_brightC7 : f + r * 4, 16);
        g_brightSet |= 1u << r;
        // the light keeps its strength but loses its tint, by the share suitplain: the colour chosen is the colour seen
        const float* w = g_brightWas[r];
        const float grey = .3f * w[0] + .59f * w[1] + .11f * w[2];
        for (int k = 0; k < 3; k++) own[r * 4 + k] = (w[k] + (grey - w[k]) * plain) * (r == 6 && !lamp ? 100 : gain) / 100.0f;
        if (r == 7) own[31] = g_brightWas[7][3];
    };
    if (lamp) {
        const bool glow = n > 7 && f[28] > .19f && f[28] < .21f && !f[29] && f[20] > .19f && f[20] < .21f;
        change(glow ? 6 : 4);
        if (!glow && shine != 100) {  // c1: the white shine of this lamp
            memcpy(g_brightWas[1], f + 4, 16);
            g_brightSet |= 2;
            for (int k = 0; k < 3; k++) own[4 + k] *= shine / 100.0f;
        }
        if (glow) {
            memcpy(g_brightWas[4], f + 16, 16);
            g_brightSet |= 0x10;
            const float top = (float)max(1u, max(skin & 255, max(skin >> 8 & 255, skin >> 16 & 255)));
            for (int k = 0; k < 3; k++) own[16 + k] = (skin >> (16 - k * 8) & 255) / top * 0.6f;
        }
    } else if (!f[8] && f[9] == 1 && !f[10] && !f[12] && !f[13] && !f[14]) {
        const float* c = n < 8 ? g_brightC7 : f + 28;
        // the colour is in the picture now, not in this number any more
        const bool grey = wear && (WearGrey(g_suitPart) || (Untinted() && (n > 7 || SuitNew()) && c[0] + c[1] + c[2] < 2.99f));
        if (!grey && (c[0] != 1 || c[1] != 1 || c[2] != 1)) return false;
        change(6);
        change(7);
        if (grey)
            for (int k = 0; k < 3; k++) own[28 + k] = gain / 100.0f;
        if (n < 8) {
            oSetPC(t, at, own, n);
            oSetPC(t, 7, own + 28, 1);
            return true;
        }
    } else
        return false;
    oSetPC(t, at, own, n);
    return true;
}

static bool BrightArm(void* t, UINT at, const float* f, UINT n) {
    const u32 c = at <= 7 && at + n > 4 && n <= 32 ? ArmColour() : 0;
    if (!c) return false;
    float own[32 * 4];
    memcpy(own, f, n * 16);
    auto keep = [&](u32 r) {
        if (!(g_brightSet >> r & 1)) memcpy(g_brightWas[r], f + (r - at) * 4, 16);
        g_brightSet |= 1u << r;
        return own + (r - at) * 4;
    };
    auto grey = [&](float* q) { q[0] = q[1] = q[2] = .3f * q[0] + .59f * q[1] + .11f * q[2]; };
    const bool lamp = !at && n >= 7 && f[12] == 1 && !f[13] && !f[14],
               round = !at && n >= 7 && !f[8] && f[9] == 1 && !f[10] && !f[12] && !f[13] && !f[14];
    if (lamp)
        grey(keep(4));
    else if (round || (at == 7 && n == 1)) {
        if (round) grey(keep(6));
        if (at + n > 7 && f[(7 - at) * 4 + 3] == 1) {
            float* const q = keep(7);
            for (int k = 0; k < 3; k++) q[k] = (c >> (16 - k * 8) & 255) / 197.0f;
        }
    } else
        return false;
    oSetPC(t, at, own, n);
    return true;
}

static void BrightEnd() {
    if (g_sunSet && oSetVC && *(void**)0x909F0C) oSetVC(*(void**)0x909F0C, 99, g_sunWas, 1);
    g_sunSet = false;
    if (g_tintSet && oSetVC && *(void**)0x909F0C) oSetVC(*(void**)0x909F0C, 94, g_tintWas, 1);
    g_tintSet = false;
    void* sm = g_brightSet && oSetPC ? *(void**)0x909F0C : 0;
    for (int r = 0; sm && r < 8; r++)
        if (g_brightSet >> r & 1) oSetPC(sm, r, g_brightWas[r], 1);
    g_brightSet = 0;
}

static HRESULT __stdcall hSetPC(void* t, UINT at, const float* f, UINT n) {
    if (g_suitLog && g_portCam && g_portPart && g_suitKind == CUT_TIE) {
        static int said;
        if (said++ < 24) {
            char l[400];
            int k = 0;
            for (UINT r = 0; r < n && r < 9; r++)
                k += sprintf_s(l + k, sizeof l - k, " c%u %.2f %.2f %.2f |", at + r, f[r * 4], f[r * 4 + 1], f[r * 4 + 2]);
            Log("suit: the tie on the page:%s", l);
        }
    }
    if (g_suitLog) ConstSay('c', at, f, n);
    if (g_portCam && g_portPart && !at && n >= 7 && n <= 32 && f[12] == 1 && !f[13] && !f[14]) {  // lamps: only a little of them
        float half[32 * 4];
        memcpy(half, f, n * 16);
        const bool glow = n > 7 && f[28] > .19f && f[28] < .21f && !f[29] && f[20] > .19f && f[20] < .21f;
        for (int k = 0; k < 3; k++) half[(glow ? 24 : 16) + k] *= .2f;
        return BrightPart(t, at, half, n) ? 0 : oSetPC(t, at, half, n);
    }
    if (g_portCam && g_portPart && !at && n >= 7 && !f[8] && f[9] == 1 && !f[10] && !f[12] && !f[13] && !f[14] && n <= 32) {
        // the picture on the page with the colours: the same light everywhere
        static const float light = Ini("portlight", 36) / 100.0f;
        float even[32 * 4];
        memcpy(even, f, n * 16);
        even[24] = even[25] = even[26] = g_suitKind == CUT_TIE ? .95f : g_suitKind == CUT_HEAD ? .48f : light;
        return BrightPart(t, at, even, n) ? 0 : oSetPC(t, at, even, n);
    }
    if (BrightArm(t, at, f, n) || BrightPart(t, at, f, n)) return 0;
    if (g_suitLog && !at && n >= 5 && g_suit && g_suitKind != CUT_NONE) {  // lights that BrightPart does not know (report 297)

        static struct {
            const char* part;
            UINT n;
            float key[6];
        } seen[80];

        static int many;
        const float key[6] = { f[8], f[9], f[10], f[12], f[13], f[14] };
        bool old = false;
        for (int k = 0; k < many; k++)
            old |= seen[k].part == g_suitPart && seen[k].n == n && !memcmp(seen[k].key, key, sizeof key);
        if (!old && many < 80) {
            seen[many].part = g_suitPart, seen[many].n = n, memcpy(seen[many++].key, key, sizeof key);
            char l[700];
            int k = 0;
            for (UINT r = 0; r < n && r < 10; r++)
                k += sprintf_s(l + k, sizeof l - k, " c%u %.2f %.2f %.2f %.2f|", r, f[r * 4], f[r * 4 + 1], f[r * 4 + 2],
                               f[r * 4 + 3]);
            Log("suit: light not known: p%d %s, %u:%s", g_suit, g_suitPart, n, l);
        }
    }
    if (const int how = g_suit && strstr(g_suitPart, "/Hitman_01_1st_") && SuitLeft(g_suit) ? OptNum(O_WEAR) : 0)
        if (at <= 7 && at + n > 7 && n <= 32) {
            float own[32 * 4];
            memcpy(own, f, n * 16);
            float* const q = own + (7 - at) * 4;
            const u32 c = WearColour(g_suit, LookOf(g_suit).part[LK_JACKET]);
            const float by = how == 1 ? .4f : .88f, light = .3f * q[0] + .59f * q[1] + .11f * q[2];
            if (q[3] == 1 && light > .02f && light <= 1)
                for (int k = 0; k < 3; k++) q[k] = q[k] * (1 - by) + (c >> (16 - k * 8) & 255) / 197.0f * by;
            return oSetPC(t, at, own, n);
        }
    u32 c = g_suit && strstr(g_suitPart, "/Hitman_01_1st") && !SuitLeft(g_suit) ? LookOf(g_suit).part[LK_JACKET] : 0;
    float own[32 * 4];
    if (c && n <= 32) {
        bool any = false;
        for (UINT r = 0; r < n; r++) {
            const float* q = f + r * 4;
            if (q[0] < 0.09f || q[0] > 0.106f || q[1] != q[0] || q[2] != q[0] || q[3] != 1) continue;
            if (!any) memcpy(own, f, n * 16);
            any = true;
            for (int k = 0; k < 3; k++) own[r * 4 + k] = (c >> (16 - k * 8) & 255) / 197.0f;
        }
        if (any) return oSetPC(t, at, own, n);
    }
    return oSetPC(t, at, f, n);
}

static int g_suitOf;  // suitpick.h

// The main menu has a 47 of its own but no player: he is known by the names of his parts
static u8* g_menu47;
static LONG g_menu47At = -100;

static void Menu47(u8** list, u32 n) {
    static int said;
    for (u32 k = 0; k < n; k++) {
        u8* const b = *(u8**)(list[k] + 8);
        if (!b || (b == g_menu47 && said > 40)) continue;
        const char* name = PartName(list[k]);
        if (!strstr(name, "/Hitman_01_")) continue;
        if (said < 40) {
            said++;
            u8* g = Readable(b, 0x64) ? *(u8**)(b + 0x60) : 0;
            float x[12] = {};
            if (g && Readable(g, 8)) GetXf(g, x);
            Log("menu's 47: %s, base %p, thing '%s' at %.0f %.0f %.0f, %.2f %.2f %.2f / %.2f %.2f %.2f", name, b,
                g ? GeomName(g) : "", x[9], x[10], x[11], x[0], x[1], x[2], x[3], x[4], x[5]);
        }
        if (CutOf(name)) g_menu47 = b, g_menu47At = g_frame;
    }
}

static void __fastcall hSuitParts(void* t, void* e, u8** list, u32 n, u32 c, void* ctx) {
    static bool ready;
    if (!ready) {
        ready = true;
        g_suitLog = Ini("suitlog", 0);
        void** sm = *(void***)0x909F0C;
        if (sm) oSetTex = (SetTex_t)PatchSlot(*(void***)sm + 8, hSetTex);
        if (sm) oSetPC = (SetConst_t)PatchSlot(*(void***)sm + 18, hSetPC);
        if (sm) oSetVC = (SetConst_t)PatchSlot(*(void***)sm + 14, hSetVC);
    }
    static const bool soon = Ini("suitsoon", 1) != 0;
    if (soon && !g_n && g_spawnAt && g_alive > 0 && g_want > 1 && oSetTex) {
        void* now = Current().ptr;
        u8* b47 = now ? *(u8**)((u8*)now + 4) : 0;
        for (u32 a = 0; a < n;) {
            auto kindOf = [&](u8* r) { return b47 && *(u8**)(r + 8) == b47 ? CutOf(PartName(r)) : 0; };
            const int kind = kindOf(list[a]);
            u32 b = a + 1;
            while (b < n && kindOf(list[b]) == kind) b++;
            g_suitSoon = kind;
            g_suitPart = PartName(list[a]);  // the white suit is known by its name (run rw1)
            ((SuitParts_t)0x473770)(t, e, list + a, b - a, c, ctx);
            g_suitSoon = 0;
            a = b;
        }
        return;
    }
    if (!g_n && !g_mission && !g_portCam) Menu47(list, n);
    static u8* own[256];
    if (g_portCam) {  // the picture on the page with the colours: only what belongs to him
        u8 *g = P[g_suitOf].geom, *body = !g_mission && !g_n ? g_menu47 : g ? *(u8**)(g + 4) : 0, *tie = g ? TieOf(g_suitOf) : 0;
        u32 m = 0;
        for (u32 k = 0; k < n && m < 256; k++)
            if (u8* b = *(u8**)(list[k] + 8))
                if (b == body || (tie && b == *(u8**)(tie + 4))) own[m++] = list[k];
        list = own, n = m, g_portDrew += m;
        if (!n) return;
    }

    struct Part {
        Part() { g_portPart = true; }

        ~Part() { g_portPart = false; }
    } part;

    // nobody has a colour: exactly as the game does it
    const bool church = g_portCam && !g_n;  // the 47 of the main menu, on the page with the colours
    if ((!g_n && !church) || !oSetTex || (!g_suitLog && !church && !SuitsOn())) {
        ((SuitParts_t)0x473770)(t, e, list, n, c, ctx);
        return;
    }
    u8 *body[MAXP + 1] = {}, *tie[MAXP + 1] = {};
    for (int i = 1; i <= g_n; i++)
        if (P[i].geom) {
            if (g_suitLog || LookAny(i) || OptNum(O_WEAR)) body[i] = *(u8**)(P[i].geom + 4);
            if (g_suitLog || LookOf(i).part[LK_TIE])
                if (u8* t = TieOf(i)) tie[i] = *(u8**)(t + 4);
        }
    const int last = church ? g_suitOf : g_n;
    if (church) body[g_suitOf] = g_menu47;
    auto mine = [&](u8* r, const char*& name, int& kind) {
        name = "";
        kind = 0;
        u8* b = *(u8**)(r + 8);
        if (b)
            for (int i = 1; i <= last; i++)
                if (b == tie[i]) {
                    name = "tie";
                    kind = CUT_TIE;
                    return i;
                } else if (b == body[i]) {
                    name = PartName(r);
                    kind = CutOf(name);
                    // Bullet holes and wounds are parts of the body too ("Effects/Bullet_Holes/Bullet_Hole_Flesh_01", run wo2);
                    // they were dyed like cloth (report 240). woundsdyed=1: as before.
                    static const bool wounds = Ini("woundsdyed", 0) != 0;
                    if (!kind && *name && (wounds || strncmp(name, "Effects/", 8)) && !strstr(name, "/Hitman_01_") &&
                        !strstr(name, "Eyes") && (OptNum(O_WEAR) || LookOf(i).part[LK_SKIN]))
                        // a dog keeps its coat: its belly turned purple (Till Death Do Us Part)
                        kind = HasWord(name, "/Animals/") || HasWord(name, "/Mask_plain") || HasWord(name, "/Devil_mask")
                                   ? CUT_NONE
                               : HasWord(name, "LEGS") ? CUT_WEARLEGS
                                                       : CUT_WEAR;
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
        g_wearSets = 0;
        // tests: 1 accessories, 2 hair, 3 heads, 4 trousers, 5 tops, 6 all are not drawn
        static const int out = Ini("huntout", 0);
        if (!out || !who ||
            (out < 6 && !HasWord(name, out == 1   ? "Accessor"
                                       : out == 2 ? "Hair_"
                                       : out == 3 ? "Head"
                                       : out == 4 ? "Legs"
                                                  : "Torso")))
            ((SuitParts_t)0x473770)(t, e, list + a, b - a, c, ctx);
        BrightEnd();
        if (kind >= CUT_WEAR) WearLearn(name);
        g_suit = g_suitKind = 0;
        a = b;
    }
}

static void SuitsHook() { Log("suits: %s", PatchCall(0x4B0C53, 0x473770, hSuitParts) ? "ready" : "not possible"); }
