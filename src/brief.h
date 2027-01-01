// The briefing over the whole screen (wish of the owner, 27 December). Its background is one picture of 640x480, cut into two
// pieces of 512x512 and 128x512, in the middle of the screen; every page of the briefing and of the loadout fits into it
// (menu/briefing.xml, template HM3Briefing). Ours (art/page.py) goes from edge to edge. The first piece carries it, the second is
// left out, so its place in the order, its fades and all that lies over it stay the game's own. While it is up, everything in the
// menus is as large as makes these 480 lines fill the height of the screen, the mouse and the turning weapons too (UiScale).
// The pages for weapons before a mission (menu/weaponselect.xml) are made the same way and have three such pictures
// (art/load.py).
// Menu pictures have no names and other numbers in every level, so they are known by what is in them. Not known: as before.
// The pictures are in our dll (pics.rc), one for each shape of screen.
// brieflog=1: the numbers of what is seen of it
enum { BK_BRIEF, BK_SELECT, BK_FRAME, BK_UPGRADE, BK_N };

static const struct {
    const char* name;
    u32 sum[2];  // of the two pieces, measured in A Vintage Year
    int pic;  // the first of its five pictures
} BACK[BK_N] = {
    { "briefing", { 0x5A432391, 0x623BC4A7 }, 201 },
    { "weapons", { 0x6F3A80CD, 0xFACE0504 }, 211 },
    { "custom weapons", { 0x3EE0262C, 0x605D6E30 }, 221 },  // and the turning weapon
    { "upgrades", { 0xACD26F0B, 0xAC32BFEA }, 231 },
};

static const float BACK_SHAPE[5] = { 4 / 3.f, 1.6f, 16 / 9.f, 43 / 18.f, 32 / 9.f };

static struct {
    LONG look, now;  // frame: a likely piece was drawn; the frame the four lines below are of
    int fresh[2];  // likely pieces nobody knows yet, and the last of them
    u32 last[2];
    u32 set[2], bound[2];  // backgrounds whose picture was set, and those drawn by a number we know

    struct {
        u32 prim;
        int back, piece;
    } known[16];

    int n;

    struct {
        void* tex[2];
        bool bound[2], failed;
        LONG seen, wide;  // frame: a known piece, drawn wide
        IDirect3DTexture9* pic;
        int w, h;
        float shape;
    } back[BK_N];

    LONG level;  // the level all this is of, counted from 1
    bool on;  // the option when the level began, because the pages are laid out then
    float need;  // how wide the briefing's pages are, in their own units
    bool select;  // the words of the weapon page were moved to where our picture has room for them
} g_brief = { -9 };

static float BriefScale(), LoadoutScale();
static bool PreMission();
static void SheetsAhead(int up);  // letters.h
static int SheetUp(float s);

static bool BriefLog() {
    static bool on = Ini("brieflog", 0) != 0;
    return on;
}

static void BriefScreen(int& w, int& h) {
    int* s = (int*)(Sys() + 0x84);
    w = s[0], h = s[1];
}

static int BriefShape(int w, int h) {
    int best = 0;
    float shape = (float)w / h;
    for (int i = 1; i < 5; i++)
        if (fabsf(logf(shape / BACK_SHAPE[i])) < fabsf(logf(shape / BACK_SHAPE[best]))) best = i;
    return best;
}

// The icons of the upgrades, their numbers and stages lie behind their page, which is open there with a soft shadow at the edges
// (measured: how much of the page is left, one number for each unit from the edge). The original has five small openings each for
// numbers and stages, so while the row slides they went out between them and came back in slices (report 224): ours has one long
// opening for each, as for the icons. slidecut=1: the original's
static void LoadoutHoles(Pixels& d, float side) {
    static const float NEAR_[] = { 143, 128, 112, 93, 74, 56, 41, 28, 18, 10, 5, 2, 0 }, FAR_[] = { 33, 23, 13, 7, 2, 0 };
    auto at = [](const float* v, int n, float d) {
        d = max(0.0f, d - 0.5f);
        int i = (int)d;
        return i >= n - 1 ? 0.0f : v[i] + (v[i + 1] - v[i]) * (d - i);
    };
    const int w = d.w, h = d.h;
    const float unit = 480.0f / h;
    const bool cut = Ini("slidecut", 0) != 0;
    for (int i = 0; i < (cut ? 11 : 3); i++) {
        int row = cut ? (i - 1) / 5 : i - 1, k = (i - 1) % 5;
        float x0 = 87, x1 = 554, y0 = 135, y1 = 200, least = 0, part = 1;
        if (i && !cut)
            y0 = row ? 204 : 117, y1 = row ? 214 : 131, least = row ? 37 : 0, part = row ? 0.55f : 1;
        else if (i && !row)
            x0 = 122.0f + 92 * k, x1 = x0 + 26, y0 = 117, y1 = 131;
        else if (i)
            x0 = 110.0f + 92 * k, x1 = x0 + 50, y0 = 204, y1 = 214, least = 37, part = 0.55f;
        for (int py = max(0, (int)(y0 / unit)); py < h && (py + 0.5f) * unit < y1; py++)
            for (int px = max(0, (int)((x0 + side) / unit)); px < w && (px + 0.5f) * unit - side < x1; px++) {
                float x = (px + 0.5f) * unit - side, y = (py + 0.5f) * unit;
                if (x < x0 || y < y0) continue;
                float a = max(max(at(NEAR_, 13, x - x0), at(NEAR_, 13, y - y0)), max(at(FAR_, 6, x1 - x), at(FAR_, 6, y1 - y)));
                u32& to = d.at[(size_t)py * w + px];
                to = (to & 0xFFFFFF) | (u32)(u8)max(least, a * part) << 24;
            }
    }
}

// one of ours: the briefing's as large as the screen, the others in their own shape at the screen's height, none larger than it
// was drawn. Unpacked by the thread of ahead.h
static struct {
    Later job;
    Pixels all;
    int w, h;  // the screen it is for
    LONG asked;
} g_backDots[BK_N];

static void BriefAsk(int k) {
    auto& q = g_backDots[k];
    int w, h;
    BriefScreen(w, h);
    if (q.job && q.w == w && q.h == h) return;
    WaitFor(q.job);
    q.w = w, q.h = h, q.asked = g_frame;
    q.all = {};
    const int best = BriefShape(w, h), id = BACK[k].pic + best,
              high = min(h, (int)(480 * (k ? LoadoutScale() : BriefScale()) + 0.5f)),
              wide = k ? (int)(high * BACK_SHAPE[best] + 0.5f) : w;
    const float side = (BACK_SHAPE[best] * 480 - 640) / 2;
    q.job = Soon([&q, k, id, wide, high, side] {
        if (Unpack(id, wide, high, q.all) && k == BK_UPGRADE) LoadoutHoles(q.all, side);
    });
}

static void BriefLoad(int k, int) {
    auto& b = g_brief.back[k];
    auto& q = g_backDots[k];
    if (b.pic) b.pic->Release();
    b.pic = 0;
    BriefAsk(k);
    b.w = q.w, b.h = q.h;
    const int best = BriefShape(b.w, b.h);
    b.shape = BACK_SHAPE[best];
    WaitFor(q.job);
    std::vector<Pixels> one(1);
    if (Ready(q.job)) one[0] = std::move(q.all), q.all = {}, q.job = 0;
    IDirect3DDevice9* dev = 0;
    if (b.tex[0]) ((IDirect3DTexture9*)b.tex[0])->GetDevice(&dev);
    b.pic = DotsTex(dev, one, k == BK_UPGRADE ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8);
    if (dev) dev->Release();
    b.failed = !b.pic;
    Log("%s: picture %d, %dx%d for %dx%d %s", BACK[k].name, BACK[k].pic + best, one[0].w, one[0].h, b.w, b.h,
        b.failed ? "NOT made, the game's own stays" : "ready");
}

// the level with the pages for weapons begins to load
static void PremissionAhead(const char* scene) {
    char s[80];
    strncpy_s(s, scene, _TRUNCATE);
    _strlwr_s(s);
    if (!strstr(s, "premission")) {  // the display and the menus in the mission
        SheetsAhead(SheetUp(HudScale()));
        SheetsAhead(SheetUp(SizeOf(false) ? FitScale() * Larger(false) : 1));
        if (Opt(O_WIDEBRIEF)) SheetsAhead(SheetUp(LoadoutScale()));  // the briefing in the mission, and the results
        return;
    }
    if (!Opt(O_WIDEBRIEF)) return;
    SheetsAhead(SheetUp(LoadoutScale()));
    for (int k = 0; k < BK_N; k++) BriefAsk(k);
    SignsAhead();
}

static bool BriefOn() {
    auto& b = g_brief.back[BK_BRIEF];
    return g_brief.on && b.pic && g_frame - b.seen <= 1;
}

static float BriefScale() {
    int w, h;
    BriefScreen(w, h);
    return min(w / max(640.0f, g_brief.need), h / 480.0f);  // less when the screen was made narrower in the middle of a level
}

// One size for all the pages for weapons: the turning weapon is given its place once, when its page opens (run bw2). Nothing
// else is shown in these levels ("M01_premission").
// (its name is written "M01_Premission" as well)
static bool PreMission() {
    char s[80];
    strcpy_s(s, g_scene);
    _strlwr_s(s);
    return strstr(s, "premission") != 0;
}

static bool LoadoutOn() { return g_brief.on && !g_mission && PreMission(); }

static float LoadoutScale() {
    int w, h;
    BriefScreen(w, h);
    return min(w / 640.0f, h / 480.0f);
}

static void BriefForget() {
    auto& b = g_brief;
    for (auto& k : b.back) {
        if (k.pic) k.pic->Release();
        k = {};
        k.seen = k.wide = g_frame - 9;
    }
    b.n = 0;
    b.look = b.now = g_frame - 9;
    memset(b.fresh, 0, sizeof b.fresh);
    memset(b.set, 0, sizeof b.set);
    memset(b.bound, 0, sizeof b.bound);
}

// What the last frame told: one piece without a name and one picture that belongs to nobody are the same. The pictures are only
// set after the pieces were collected, so it cannot be known earlier; while one page fades into another it may take until later.
static void BriefLearn() {
    auto& b = g_brief;
    for (int k = 0; k < 2; k++) {
        u32 rest = b.set[k] & ~b.bound[k];
        if (b.fresh[k] == 1 && rest && !(rest & (rest - 1)) && b.n < 16) {
            int i = 0;
            while (!(rest >> i & 1)) i++;
            b.known[b.n++] = { b.last[k], i, k };
            b.back[i].bound[k] = true;
            Log("%s: piece %d of the background is known (number %X)", BACK[i].name, k + 1, b.last[k]);
        }
        b.fresh[k] = b.set[k] = b.bound[k] = 0;
    }
    b.now = g_frame;
}

static float g_loadoutX[2];  // the list of what is chosen, the right end of the words below it (solo.h)
static float g_loadoutBar[2];  // how much the bar of the weapons' page grows to the left and to the right (LoadoutMenu)

// The bar above the list of weapons ("WSSeperator") and the line below it: three pieces, 256, 64 and 32 wide, as wide as the
// list's column. On a wide screen the column is wider: both ends go along; the small square and the words stay where they are
static u8* LoadoutBar(const float* e, u32 mask) {
    static struct {
        u32 n, mask;
        float* at;
        float e[2][10];
    } mine[3][2];

    static const float WIDE[3] = { 256, 64, 32 }, FROM[3] = { 0, 256, 320 }, KEEP = 170;
    const float left = g_loadoutBar[0], right = g_loadoutBar[1];
    int k = 0;
    while (k < 3 && (e[7] != WIDE[k] || e[0] != FROM[k] + WIDE[k] / 2)) k++;
    if (k == 3 || left + right < 1 || (e[8] != 16 && e[8] != 1) || g_frame - g_brief.back[BK_SELECT].seen > 1) return 0;
    auto& m = mine[k][e[8] == 1];
    m = { 1, mask, m.e[0] };
    for (auto& v : m.e) memcpy(v, e, 40);
    if (k == 2) m.e[0][7] += right, m.e[0][0] += right / 2;
    if (k == 0) {
        const float cut = e[3] + (e[4] - e[3]) * KEEP / 256;
        m.n = 2;
        m.e[0][7] = KEEP + left, m.e[0][0] = (KEEP - left) / 2, m.e[0][4] = cut;
        m.e[1][7] = 256 - KEEP, m.e[1][0] = (256 + KEEP) / 2, m.e[1][3] = cut;
    }
    return (u8*)&m;
}

// A piece of a window is about to be drawn (display.h): 0 as it is, otherwise what is drawn instead.
// A list (guide: SSpriteArray): how many, a mask, where; each 40 bytes (SSpriteArrayElementUV): middle, left, right, bottom and
// top in the picture, width, height, colour
static u8* BriefPiece(u32 prim, u8* arr) {
    static const float LIKE[2][9] = { { 256, -240, 0, 0, 1, .9375f, 0, 512, 480 }, { 576, -240, 0, 0, 1, .9375f, 0, 128, 480 } };

    static struct {
        u32 n, mask;
        float* at;
        float e[3][10];
    } mine[BK_N][2];

    auto& b = g_brief;
    if (b.level != g_changes + 1) {
        BriefForget();
        b.level = g_changes + 1;
    }
    if (!Readable(arr, 12) || WordAt(arr) != 1) return 0;
    float* e = *(float**)(arr + 8);
    if (!Readable(e, 40)) return 0;
    int k = 0;
    while (k < 2 && memcmp(e, LIKE[k], sizeof LIKE[k])) k++;
    if (k == 2) {
        static u32 said[40];
        static int n;
        if (BriefLog() && e[7] > 90 && n < 40 && std::find(said, said + n, prim) == said + n) {
            said[n++] = prim;
            Log("briefing: number %X is %.1f x %.1f in the middle of %.1f %.1f, picture %.3f-%.3f %.3f-%.3f", prim, e[7], e[8],
                e[0], e[1], e[3], e[4], e[6], e[5]);
        }
        return LoadoutBar(e, ((u32*)arr)[1]);
    }
    b.look = g_frame;
    if (b.now != g_frame) BriefLearn();
    int at = 0;
    while (at < b.n && (b.known[at].prim != prim || b.known[at].piece != k)) at++;
    if (at == b.n) {
        if (!b.fresh[k] || b.last[k] != prim) b.fresh[k]++;
        b.last[k] = prim;
        return 0;
    }
    int i = b.known[at].back;
    auto& q = b.back[i];
    b.bound[k] |= 1u << i;
    q.seen = g_frame;
    if (!b.on || !q.bound[0] || !q.bound[1] || (i && !LoadoutOn()) || (i == BK_SELECT && !b.select)) return 0;
    int w, h;
    BriefScreen(w, h);
    if (!q.failed && (!q.pic || w != q.w || h != q.h)) Extra(X_BRIEF, BriefLoad, i, 0);
    if (!q.pic) return 0;
    auto& m = mine[i][k];
    m.n = 1;
    m.mask = ((u32*)arr)[1];
    m.at = m.e[0];
    for (auto& v : m.e) memcpy(v, e, 40);
    if (k) {
        m.e[0][7] = m.e[0][8] = 0;
        return (u8*)&m;
    }
    q.wide = g_frame;
    const float all = w / (i ? LoadoutScale() : BriefScale()), side = (all - 640) / 2, own = q.shape * 480;
    if (!i || side < 0.5f) {
        m.e[0][0] = 320;
        m.e[0][5] = 1;
        m.e[0][7] = i ? own : all;
        return (u8*)&m;
    }
    // the middle in exactly its size, because the icons and words lie on it; what is left of the screen's shape is taken by the
    // sides
    const float cut = (own - 640) / 2 / own;
    m.n = 3;
    for (int j = 0; j < 3; j++) {
        m.e[j][0] = j == 1 ? 320 : j ? 640 + side / 2 : -side / 2;
        m.e[j][3] = j == 1 ? cut : j ? 1 - cut : 0;
        m.e[j][4] = j == 1 ? 1 - cut : j ? 1 : cut;
        m.e[j][5] = 1;
        m.e[j][7] = j == 1 ? 640 : side;
    }
    return (u8*)&m;
}

static u32 BriefSum(IDirect3DBaseTexture9* tex, u32& wide) {
    D3DSURFACE_DESC d;
    IDirect3DTexture9* t = (IDirect3DTexture9*)tex;
    if (tex->GetType() != D3DRTYPE_TEXTURE || FAILED(t->GetLevelDesc(0, &d)) || d.Height != 512 ||
        (d.Width != 512 && d.Width != 128) || d.Format != D3DFMT_A8R8G8B8)
        return 0;
    D3DLOCKED_RECT r;
    if (FAILED(t->LockRect(0, &r, 0, D3DLOCK_READONLY))) return 0;
    u32 sum = 2166136261u;
    for (u32 y = 0; y < d.Height; y++)
        for (u32 x = 0; x < d.Width * 4; x++) sum = (sum ^ ((u8*)r.pBits)[y * r.Pitch + x]) * 16777619u;
    t->UnlockRect(0);
    wide = d.Width;
    return sum;
}

// A picture is set (suits.h, hSetTex): ours for the first of the two
static IDirect3DBaseTexture9* BriefTex(IDirect3DBaseTexture9* tex) {
    auto& b = g_brief;
    if (!tex || g_frame - b.look > 1) return tex;
    for (int i = 0; i < BK_N; i++)
        for (int k = 0; k < 2; k++)
            if (tex == b.back[i].tex[k]) {
                b.set[k] |= 1u << i;
                return !k && b.back[i].pic && g_frame - b.back[i].wide <= 1 ? b.back[i].pic : tex;
            }
    static std::set<void*> other;
    static LONG level = -1;
    if (level != g_changes) {
        level = g_changes;
        other.clear();
    }
    if (!other.insert(tex).second) return tex;
    u32 wide = 0, sum = BriefSum(tex, wide);
    if (sum && BriefLog()) Log("briefing: a picture %u wide, sum %08X", wide, sum);
    for (int i = 0; i < BK_N; i++)
        for (int k = 0; k < 2; k++)
            if (sum == BACK[i].sum[k]) {
                b.back[i].tex[k] = tex;
                b.set[k] |= 1u << i;
            }
    return tex;
}

// what is in a picture, as it lies in memory
static u32 PictureSum(IDirect3DTexture9* t, D3DSURFACE_DESC& d, u32 tall = 128) {
    D3DLOCKED_RECT r;
    if (FAILED(t->GetLevelDesc(0, &d)) || d.Width > 512 || d.Height > tall || FAILED(t->LockRect(0, &r, 0, D3DLOCK_READONLY)))
        return 0;
    const bool dxt = d.Format == D3DFMT_DXT1 || d.Format == D3DFMT_DXT3 || d.Format == D3DFMT_DXT5;
    const u32 row = d.Format == D3DFMT_DXT1 ? d.Width * 2 : dxt || d.Format == D3DFMT_A8R8G8B8 ? d.Width * 4 : 0;
    u32 sum = 2166136261u;
    for (u32 y = 0; y < (dxt ? d.Height / 4 : d.Height); y++)
        for (u32 x = 0; x < row; x++) sum = (sum ^ ((u8*)r.pBits)[y * r.Pitch + x]) * 16777619u;
    t->UnlockRect(0);
    return row ? sum : 0;
}

// The small pictures of the pages for weapons, drawn new (art/signs.py, four dots for each of the game's): ours for the game's
struct Sign {
    u32 sum;
    int pic, x, w, h;  // the resource, and which part of it: the game cuts a wide picture into pieces
};

static const Sign SIGNS[] = {
    { 0xB066A5B7, 415, 0, 128, 64 },  // the mouse pointer
#include "signs.inc"
};
static std::map<void*, IDirect3DTexture9*> g_signs;  // the game's picture: ours, or 0

static IDirect3DTexture9* SignMake(const Sign& s, IDirect3DTexture9* like) {
    const std::vector<Pixels>* d = SignDots(s.pic);
    const float scale = LoadoutScale();
    const u32 k = scale > 2.05f ? 0 : scale > 1.05f ? 1 : 2;  // four, two or one dot of ours for each of the game's
    const int up = 4 >> k;
    IDirect3DTexture9* to = 0;
    if (d && d->size() > k && (*d)[k].w >= (s.x + s.w) * up && (*d)[k].h >= s.h * up) {
        std::vector<Pixels> part(1);
        part[0].w = s.w * up, part[0].h = s.h * up;
        part[0].at.resize((size_t)part[0].w * part[0].h);
        for (int y = 0; y < part[0].h; y++)
            memcpy(&part[0].at[(size_t)y * part[0].w], &(*d)[k].at[(size_t)y * (*d)[k].w + s.x * up], part[0].w * 4);
        IDirect3DDevice9* dev = 0;
        like->GetDevice(&dev);
        to = DotsTex(dev, part);
        if (dev) dev->Release();
    }
    if (!to) Log("signs: picture %d NOT made, the game's own stays", s.pic);
    return to;
}

// The display while playing, the same way (art/hud.py). The pieces are made once, all together, for the size they are seen at,
// and stay; which of the game's pictures is which is looked up once a level.
struct HudSign {
    u32 sum;
    int pic, x, y, w, h;
    u8 round;  // 1: goes on sideways at its end (the compass), 2: also up and down (the grid of the map)
};

static const HudSign HUDSIGNS[] = {
#include "hud.inc"
    { 0x795F144B, 351, 0, 0, 128, 64, 0 }, { 0x0A6AA23B, 352, 0, 0, 128, 64, 0 }, { 0x9B410673, 353, 0, 0, 128, 64, 0 },
    { 0x4C8E4639, 354, 0, 0, 128, 64, 0 }, { 0x3B695839, 355, 0, 0, 128, 64, 0 },  // the weapons, as in the loadout
};
static const int HUDSIGN_N = sizeof HUDSIGNS / sizeof *HUDSIGNS;

static struct {
    IDirect3DTexture9* tex[HUDSIGN_N];
    IDirect3DDevice9* dev;
    int k;  // 0: four dots of ours for each of the game's, 1: two, 2: one; -1: not made
    bool failed;
} g_hudSigns = { {}, 0, -1, false };

static struct {
    void* tex;
    int sign;  // number in HUDSIGNS, or -1
} g_hudSeen[8192];

static bool HudNew() { return Opt(O_NEWHUD) && !g_hudSigns.failed; }

static float HudDots();  // display.h: dots of the screen for each of the game's

static int HudLevel() {
    const float s = HudDots();
    return s > 2.05f ? 0 : s > 1.05f ? 1 : 2;
}

static bool HudWants(int id) {
    if (id == 419 || id == 420) return HudNew() && !g_signDots[id - SIGN_1].made;  // the map's (ownmap.h), until it opens
    if (!HudNew() || (g_hudSigns.k >= 0 && g_hudSigns.k == HudLevel())) return false;
    for (auto& s : HUDSIGNS)
        if (s.pic == id) return true;
    return false;
}

static void HudSignsMake(IDirect3DTexture9* like) {
    auto& g = g_hudSigns;
    IDirect3DDevice9* dev = 0;
    like->GetDevice(&dev);
    if (!dev) return;
    dev->Release();
    const int k = HudLevel();
    if (g.k == k && g.dev == dev) return;
    LARGE_INTEGER a, b, f;
    QueryPerformanceCounter(&a);
    for (int n = 0; n < HUDSIGN_N; n++) {
        const HudSign& s = HUDSIGNS[n];
        const std::vector<Pixels>* d = SignDots(s.pic);
        std::vector<Pixels> part;
        for (int j = k; j < 3 && d && j < (int)d->size(); j++) {
            const int up = 4 >> j;
            const Pixels& all = (*d)[j];
            if (all.w < (s.x + s.w) * up || all.h < (s.y + s.h) * up) break;
            Pixels p;
            p.w = s.w * up, p.h = s.h * up;
            p.at.resize((size_t)p.w * p.h);
            for (int y = 0; y < p.h; y++)
                memcpy(&p.at[(size_t)y * p.w], &all.at[(size_t)(y + s.y * up) * all.w + s.x * up], p.w * 4);
            part.push_back(std::move(p));
        }
        while (!part.empty() && (part.back().w > 1 || part.back().h > 1)) part.push_back(Half(part.back()));
        IDirect3DTexture9* t = part.empty() ? 0 : DotsTex(dev, part);
        if (!t) {
            Log("display: picture %d NOT made, the game's own stay", s.pic);
            g.failed = true;
            return;
        }
        if (g.tex[n] && g.dev == dev) g.tex[n]->Release();
        g.tex[n] = t;
    }
    g.dev = dev, g.k = k;
    QueryPerformanceCounter(&b);
    QueryPerformanceFrequency(&f);
    Log("display: %d pictures made, %d dots for each of the game's, %.1f ms", HUDSIGN_N, 4 >> k,
        (b.QuadPart - a.QuadPart) * 1000.0f / f.QuadPart);
}

// The name of the game in the main menu (art/gamelogo.py; mainmenu.h), there only as long as the main menu
static const u32 LOGO_SUM[2] = { 0x5C412ABD, 0x4337A3BD };  // the original, 512x256: red or blue first
static IDirect3DTexture9* g_logoTex;
static bool g_logoBad;

static bool InMainMenu() { return !g_mission && SceneIs("HitmanBloodMoney"); }

static bool LogoWanted() { return InMainMenu() && HudNew(); }

static IDirect3DTexture9* LogoTex(IDirect3DTexture9* like) {
    if (g_logoTex || g_logoBad) return g_logoTex;
    g_logoBad = true;
    const std::vector<Pixels>* d = SignDots(LOGO_PIC);
    const int W = ScreenW();  // the picture is as wide there as 512 of 1280 dots
    const size_t k = W > 2560 ? 0 : W > 1280 ? 1 : 2;
    IDirect3DDevice9* dev = 0;
    like->GetDevice(&dev);
    if (d && d->size() > k) g_logoTex = DotsTex(dev, std::vector<Pixels>(d->begin() + k, d->end()));
    if (dev) dev->Release();
    auto& s = g_signDots[LOGO_PIC - SIGN_1];
    if (Ready(s.job)) s.job = 0, std::vector<Pixels>().swap(s.all);
    Log("main menu: the name of the game %s", g_logoTex ? "is ours" : "NOT made, the game's own stays");
    return g_logoTex;
}

static void LogoDrop() {
    if (g_logoTex) g_logoTex->Release();
    g_logoTex = 0, g_logoBad = false;
}

static bool CornerWaits();  // cornermap.h

// 0: not one of the display's; round: which way it goes round stays as the game wants it
static IDirect3DTexture9* HudTex(IDirect3DBaseTexture9* tex, u8* round) {
    static LONG level = -1;
    static int full;
    if (level != g_changes) level = g_changes, full = 0, memset(g_hudSeen, 0, sizeof g_hudSeen), LogoDrop();
    u32 at = ((u32)tex >> 4 ^ (u32)tex >> 17) & 8191, n = 0;
    while (g_hudSeen[at].tex && g_hudSeen[at].tex != tex && n < 64) at = (at + 1) & 8191, n++;
    auto& c = g_hudSeen[at];
    if (c.tex != tex) {
        if (c.tex || full > 6000 || tex->GetType() != D3DRTYPE_TEXTURE) return 0;
        full++;
        c.tex = tex, c.sign = -1;
        D3DSURFACE_DESC d;
        bool like = false;
        if (SUCCEEDED(((IDirect3DTexture9*)tex)->GetLevelDesc(0, &d)) && d.Pool != D3DPOOL_DEFAULT)
            for (auto& s : HUDSIGNS) like |= d.Width == (UINT)s.w && d.Height == (UINT)s.h;
        const bool logo = !like && d.Width == 512 && d.Height == 256 && d.Pool != D3DPOOL_DEFAULT && LogoWanted();
        const u32 sum = like || logo ? PictureSum((IDirect3DTexture9*)tex, d, 256) : 0;
        if (logo && (sum == LOGO_SUM[0] || sum == LOGO_SUM[1])) c.sign = HUDSIGN_N + 1;
        if (logo) Log("main menu: picture of 512x256, format %u, sum %08X", d.Format, sum);
        for (int k = 0; k < HUDSIGN_N && sum; k++)
            if (HUDSIGNS[k].sum == sum && d.Width == (UINT)HUDSIGNS[k].w && d.Height == (UINT)HUDSIGNS[k].h) c.sign = k;
        if (GrainOf(sum)) c.sign = HUDSIGN_N;
        if (c.sign >= 0 && c.sign < HUDSIGN_N) Log("display: the game's picture %08X is %d", sum, HUDSIGNS[c.sign].pic);
    }
    if (c.sign < 0) return 0;
    if (c.sign == HUDSIGN_N + 1) return LogoTex((IDirect3DTexture9*)tex);
    if (c.sign == HUDSIGN_N) return GrainTex((IDirect3DTexture9*)tex);
    if (g_hudSigns.k < 0 || g_hudSigns.k != HudLevel()) HudSignsMake((IDirect3DTexture9*)tex);
    if (g_hudSigns.failed) return 0;
    *round = HUDSIGNS[c.sign].round;
    return g_hudSigns.tex[c.sign + (*round > 1 && CornerWaits())];  // the small map gets the ground without its lines
}

static std::map<IDirect3DBaseTexture9*, bool> g_signPieces;  // the game's own small pictures, cut like the signs

static void SignsDrop() {
    g_signPieces.clear();
    for (auto& s : g_signs)
        if (s.second) s.second->Release();
    g_signs.clear();
}

// A sign is cut into pieces that lie side by side: the card must not mix the edge of one with its other end. Only while ours are
// set. The game sets everything through a helper of its own that remembers what is set (device at +4; slot 10: SetSamplerState)
static void SignEdge(void* helper, DWORD stage, int ours) {  // 1: sideways, 2: up and down

    static struct {
        int on;
        DWORD v[2];
    } was[4];

    if (stage > 3 || ours == was[stage].on) return;
    typedef HRESULT(__stdcall * Set)(void*, DWORD, D3DSAMPLERSTATETYPE, DWORD);
    IDirect3DDevice9* dev = *(IDirect3DDevice9**)((u8*)helper + 4);
    Set set = (*(Set**)helper)[10];
    auto& w = was[stage];
    for (int k = 0; k < 2; k++) {
        const D3DSAMPLERSTATETYPE what = k ? D3DSAMP_ADDRESSV : D3DSAMP_ADDRESSU;
        const bool want = ours >> k & 1;
        if (want == (bool)(w.on >> k & 1)) continue;
        DWORD now = D3DTADDRESS_WRAP;
        dev->GetSamplerState(stage, what, &now);
        if (want) w.v[k] = now;
        if (want || now == D3DTADDRESS_CLAMP) set(helper, stage, what, want ? D3DTADDRESS_CLAMP : w.v[k]);
    }
    w.on = ours;
}

static IDirect3DBaseTexture9* SignTex(IDirect3DBaseTexture9* tex, int* edge) {
    static LONG level = -1;
    if (tex && HudNew() && (g_mission || !LoadoutOn())) {
        u8 round = 0;
        IDirect3DTexture9* t = HudTex(tex, &round);
        *edge = t && t != g_grain ? round > 1 ? 0 : round ? 2 : 3 : 0;
        return t ? t : tex;
    }
    if (!tex || !LoadoutOn() || tex->GetType() != D3DRTYPE_TEXTURE) return tex;
    if (level != g_changes) level = g_changes, SignsDrop();
    auto was = g_signs.find(tex);
    if (was != g_signs.end()) {
        if (!was->second && HudNew() && g_signPieces.count(tex)) *edge = 7;  // no lines where two pieces meet
        return was->second ? was->second : tex;
    }
    D3DSURFACE_DESC d;
    const u32 sum = PictureSum((IDirect3DTexture9*)tex, d);
    IDirect3DTexture9* ours = 0;
    for (auto& s : SIGNS)
        if (sum && s.sum == sum && d.Width == (UINT)s.w && d.Height == (UINT)s.h) ours = SignMake(s, (IDirect3DTexture9*)tex);
    if (sum && BriefLog()) Log("signs: %ux%u format %u sum %08X %s", d.Width, d.Height, d.Format, sum, ours ? "ours" : "");
    g_signs[tex] = ours;
    if (!ours && SUCCEEDED(((IDirect3DTexture9*)tex)->GetLevelDesc(0, &d)) && d.Width <= 128 && d.Height <= 128)
        g_signPieces[tex] = true;
    return ours ? ours : tex;
}

// 47 behind the profiles (the owner's choice, 28 December). The game's is 1024x768 in four pieces, in the middle of the screen.
// Ours is one picture (art/profile47.jpg, the finer artwork of the game's box), as high as the screen: the first piece carries
// it, the other three are left out. The curtain and the bright picture of the main menu lie in pieces of the same sizes, so a
// piece is known when it is the only one of its kind in a frame and the faded picture was set in it. Until all four are known,
// and whenever something fails, the game's own stays.
static const u32 FACE_SUM[4][2] = {  // blue or red first
    { 0xA373C792, 0xACB78BE6 },
    { 0x91FEC8D0, 0x3C6B5238 },
    { 0x57D954EE, 0x1A35625A },
    { 0x6CCA8E3D, 0xC227D9FD }
};
static const int FACE_PIC = 250;

static struct {
    Later job;
    Pixels all;
    IDirect3DTexture9* pic;
    void* tex[4];
    u32 prim[4], last[4];  // the pieces: known, and seen last
    bool known[4], set[4], bad, asked;
    int fresh[4];
    LONG level, now, wide;  // frame: a likely piece was drawn; ours was drawn
} g_face = {};

static bool FacePage() { return !g_mission && HudNew() && (InMainMenu() || SceneIs("saveandcontinue")); }

static void FaceFrame() {  // once a frame (BriefFrame)
    auto& f = g_face;
    if (f.level != g_changes + 1) {
        if (f.job && !Ready(f.job)) return;
        if (f.pic) f.pic->Release();
        f = {};
        f.level = g_changes + 1, f.now = f.wide = g_frame - 9;
    }
    if (f.asked || !FacePage()) return;
    f.asked = true;
    int w, h;
    BriefScreen(w, h);
    f.job = Soon([h] { Unpack(FACE_PIC, (int)(h * 16 / 9.0f + 0.5f), h, g_face.all); });
}

static void FaceMake(int, int) {
    auto& f = g_face;
    f.bad = true;
    std::vector<Pixels> one(1);
    one[0] = std::move(f.all), f.all = {}, f.job = 0;
    IDirect3DDevice9* dev = 0;
    ((IDirect3DTexture9*)f.tex[0])->GetDevice(&dev);
    f.pic = DotsTex(dev, one, D3DFMT_X8R8G8B8);
    if (dev) dev->Release();
    f.bad = !f.pic;
    Log("profiles: the picture of 47, %dx%d, %s", one[0].w, one[0].h, f.pic ? "is ours" : "NOT made, the game's own stays");
}

// A piece of a window is about to be drawn (display.h), as BriefPiece
static u8* FacePiece(u32 prim, u8* arr, const float* m, const float* p) {
    static struct {
        u32 n, mask;
        float* at;
        float e[10];
    } mine[4];

    auto& f = g_face;
    if (f.bad || f.level != g_changes + 1 || !FacePage() || !Readable(arr, 12) || WordAt(arr) != 1) return 0;
    const float* e = *(float**)(arr + 8);
    if (!Readable((void*)e, 40)) return 0;
    int k = 0;
    for (; k < 4; k++) {
        const float like[9] = { k & 1 ? 768.0f : 256.0f, k & 2 ? -640.0f : -256.0f, 0, 0, 1, 1, 0, 512, k & 2 ? 256.0f : 512.0f };
        if (!memcmp(e, like, sizeof like)) break;
    }
    if (k == 4) return 0;
    if (f.now != g_frame) {  // what the last frame told
        for (int j = 0; j < 4; j++) {
            if (!f.known[j] && f.fresh[j] == 1 && f.set[j]) {
                f.known[j] = true, f.prim[j] = f.last[j];
                Log("profiles: piece %d of the background is known (number %X)", j + 1, f.prim[j]);
            }
            f.fresh[j] = 0, f.set[j] = false;
        }
        f.now = g_frame;
    }
    if (!f.known[k]) {
        if (!f.fresh[k] || f.last[k] != prim) f.fresh[k]++;
        f.last[k] = prim;
        return 0;
    }
    if (f.prim[k] != prim || !f.known[0] || !f.known[1] || !f.known[2] || !f.known[3]) return 0;
    if (!f.pic && Ready(f.job)) Extra(X_BRIEF, FaceMake, 0, 0);
    if (!f.pic) return 0;
    auto& q = mine[k];
    q.n = 1, q.mask = ((u32*)arr)[1], q.at = q.e;
    memcpy(q.e, e, 40);
    if (k) {
        q.e[7] = q.e[8] = 0;
        return (u8*)&q;
    }
    int w, h;
    BriefScreen(w, h);
    // the middle of the screen as the piece counts; a window is placed by its distance from there
    float x = 512, y = -384;
    if (fabsf(m[0]) > 1e-6f && fabsf(m[4]) > 1e-6f) {
        const float a = -p[0] / m[0], b = -p[1] / m[4];
        if (fabsf(a - x) < 300 && fabsf(b - y) < 300) x = a, y = b;
    }
    const float high = h / max(1.0f, UiScale());
    if (f.wide < g_frame - 1) Log("profiles: ours in the middle of %.1f %.1f, %.1f high", x, y, high);
    f.wide = g_frame;
    q.e[0] = x, q.e[1] = y, q.e[7] = high * 16 / 9, q.e[8] = high;
    return (u8*)&q;
}

// A picture is set (suits.h, hSetTex)
static IDirect3DBaseTexture9* FaceTex(IDirect3DBaseTexture9* tex) {
    static std::set<void*> other;
    static LONG level = -1;
    auto& f = g_face;
    if (!tex || g_frame - f.now > 1) return tex;
    if (level != g_changes) level = g_changes, other.clear();
    int k = 0;
    while (k < 4 && f.tex[k] != tex) k++;
    if (k == 4) {
        if (tex->GetType() != D3DRTYPE_TEXTURE || !other.insert(tex).second) return tex;
        D3DSURFACE_DESC d;
        if (FAILED(((IDirect3DTexture9*)tex)->GetLevelDesc(0, &d)) || d.Width != 512 || d.Pool == D3DPOOL_DEFAULT ||
            d.Format != D3DFMT_A8R8G8B8 || (d.Height != 512 && d.Height != 256))
            return tex;
        const u32 sum = PictureSum((IDirect3DTexture9*)tex, d, 512);
        for (k = 0; k < 4 && FACE_SUM[k][0] != sum && FACE_SUM[k][1] != sum;) k++;
        if (k == 4) return tex;
        f.tex[k] = tex;
    }
    f.set[k] = true;
    return !k && f.pic && g_frame - f.wide <= 1 ? f.pic : tex;
}

static void HudAhead() {  // unpacked before the display is seen
    static LONG level = -1;
    if (level == g_changes || !HudNew()) return;
    level = g_changes;
    if (LogoWanted() && !g_logoTex) SignAsk(LOGO_PIC);
    for (auto& s : HUDSIGNS)
        if (HudWants(s.pic)) SignAsk(s.pic);
    for (int id : { 419, 420 })
        if (HudWants(id)) SignAsk(id);
}

// once a frame: ours is let go when the page has been gone for a while (33 MB on a 4K screen)
static void BriefFrame() {
    if (!g_signs.empty() && !LoadoutOn()) SignsDrop();
    FaceFrame();
    if (PreMission()) return;  // there they stay, the pages are opened again and again
    HudAhead();
    if (g_mission) SignsRest();
    for (auto& b : g_brief.back)
        if (b.pic && g_frame - b.seen > 300) {
            b.pic->Release();
            b.pic = 0;
        }
    // the pause menu is open: the briefing may be next
    u8* g = g_mission ? GameData() : 0;
    const bool pause = g && Readable(*(u8**)(g + 0xA50), 0x54) && *(unsigned short*)(*(u8**)(g + 0xA50) + 0x50) & 4;
    if (pause && g_brief.on && !g_brief.back[BK_BRIEF].pic) BriefAsk(BK_BRIEF), g_backDots[BK_BRIEF].asked = g_frame;
    for (auto& q : g_backDots)
        if (Ready(q.job) && g_frame - q.asked > 300) q.job = 0, q.all = {};
}

// The pages themselves, wider (wish of the owner, 27 December: "make the small center briefing part take more of the screen").
// Their places are numbers in the menu's text (menu/briefing.xml, read at the start of a level, menu.h), four are in the program:
// how far "Not completed" is from its objective, the middle of the objectives' words, the details' distance from the text and the
// width of a hint. Everything is moved by the same amount, to both sides. The height is used up already by the two bars.
static struct {
    float done, middle, details;
} g_briefFar = { 220, 155, 218 };

static bool BriefPatch(u32 at, u32 want, u32 to) {  // four bytes in the program
    if (*(u32*)at != want && *(u32*)at != to) {
        Log("briefing: 0x%X looks different (%08X)", at, *(u32*)at);
        return false;
    }
    DWORD o;
    VirtualProtect((void*)at, 4, PAGE_EXECUTE_READWRITE, &o);
    *(u32*)at = to;
    VirtualProtect((void*)at, 4, o, &o);
    return true;
}

static bool BriefFar(int list, int text) {
    static bool ok =
        BriefPatch(0x684CCA, 0x7A3168, (u32)&g_briefFar.done) && BriefPatch(0x687201, 0x7A3480, (u32)&g_briefFar.details);
    if (!ok) return false;
    static u32 middle = 0x431B0000;
    float m = 155.0f + list;
    if (!BriefPatch(0x685143, middle, *(u32*)&m)) return false;
    middle = *(u32*)&m;
    g_briefFar.done = 220.0f + 2 * list;
    g_briefFar.details = 218.0f + 2 * text;
    return true;
}

struct BriefPut {
    const char *before, *after;  // the number stands between them
    int is, by;
};

// all of them or none; how many places, 0: one was not found
static int BriefPuts(std::string& s, const BriefPut* put, int n, const char* what) {
    std::string to = s;
    int all = 0;
    for (int i = 0; i < n; i++) {
        auto& p = put[i];
        const std::string old = p.before + std::to_string(p.is) + p.after, now = p.before + std::to_string(p.is + p.by) + p.after;
        int c = 0;
        for (size_t at = 0; (at = to.find(old, at)) != to.npos; at += now.size(), c++) to.replace(at, old.size(), now);
        if (!c) {
            Log("%s: '%s' is not in the menu, its pages stay as they are", what, old.c_str());
            return 0;
        }
        all += c;
    }
    s.swap(to);
    return all;
}

// true: s was changed
static bool BriefMenu(std::string& s) {
    if (s.find("<Window Name=\"BriefingStandalone\"") == s.npos) return false;
    g_brief.on = Opt(O_WIDEBRIEF);
    g_brief.need = 640;
    int w, h;
    BriefScreen(w, h);
    // how wide the screen is in units of the page, and how much wider the list and the middle of the three columns get on each
    // side
    const float all = max(640.0f, w / min(w / 640.0f, h / 480.0f));
    const int list = g_brief.on ? (int)(min(all * 0.72f, 680.0f) - 343) / 2 : 0,
              text = g_brief.on ? (int)min((all - 640) / 2 + 24, 150.0f) : 0;
    if (!BriefFar(list, text) || !g_brief.on) return false;

    const BriefPut PUT[] = {
        // the list of objectives
        { "X=\"", "\" Y=\"116\" W=\"343\"", 148, -list },
        { "Y=\"116\" W=\"", "\" H=\"287\"", 343, 2 * list },
        { "X=\"", "\" Y=\"116\" W=\"323\"", 158, -list },
        { "Y=\"116\" W=\"", "\" H=\"287\"", 323, 2 * list },
        { "Alignment=\"Center\" X=\"", "\" Y=\"", 151, -list },
        { "Alignment=\"Center\" X=\"", "\" Y=\"", 161, -list },
        { "TextOffsetX=\"", "\" TextOffsetY=\"-56\"", 152, list },
        { "TextOffsetX=\"", "\" TextOffsetY=\"-65\"", 168, list },
        { "Frame=\"True\" W=\"", "\" H=", 309, 2 * list },
        { "Frame=\"True\" W=\"", "\" H=", 313, 2 * list },
        { "Frame=\"True\" W=\"", "\" H=", 329, 2 * list },
        { "Frame=\"True\" W=\"", "\" H=", 331, 2 * list },
        { "Text=\"InfoList\" Alignment=\"Left\" X=\"", "\" Y=\"198\"", 100, -list },
        // Diana's words
        { "Name=\"DianaSpeechPos\" X=\"", "\"", 165, -list },
        { "Width=\"", "\"", 270, 2 * list * 5 / 6 },  // the letters are set wider than the game reckons, by a sixth (BreakAt)
        { "X=\"", "\" Y=\"410\"", 465, list },
        { "X=\"", "\" Y=\"390\"", 465, list },
        // "Select weapons" begins behind the little divider; a large sum of money ran into it (owner, 27 December)
        { "Alignment=\"Right\" X=\"", "\" Y=\"426\"", 480, 14 },
        // three columns: objectives, words, details
        { "X=\"", "\" Y=\"116\" W=\"254\"", 193, -text },
        { "Y=\"116\" W=\"", "\" H=\"287\"", 254, 2 * text },
        { "Name=\"BriefingInfoBackground\" Priority=\"9\" X=\"", "\"", 51, -text },
        { "Name=\"BriefingDetailsBackground\" Priority=\"9\" X=\"", "\"", 450, text },
        { "X=\"", "\" Y=\"134\"", 74, -text },
        { "X=\"", "\" Y=\"134\"", 472, text },
        { "Name=\"ObjectiveButtonPos\" X=\"", "\"", 56, -text },
        { "Name=\"BriefPos\" X=\"", "\"", 55, -text },
        { "Name=\"HintXPos\" X=\"", "\"", 314, text },
        { "LineSpace=\"18\" Width=\"", "\"", 200, 2 * text * 5 / 6 },
        { "X=\"", "\" Y=\"265\"", 285, text },
        { "X=\"", "\" Y=\"245\"", 285, text },
    };
    // the widths stand behind their places and are looked for with them, so places go first and in one pass each
    int places = BriefPuts(s, PUT, sizeof PUT / sizeof *PUT, "briefing");
    if (!places) {
        BriefFar(0, 0);
        return false;
    }
    g_brief.need = max(640.0f, max(343.0f + 2 * list, 540.0f + 2 * text) + 20);
    Log("briefing: list %d and text %d wider on each side (%d places)", list, text, places);
    return true;
}

// The page where weapons are chosen, wider like its picture (art/load.py): "t" is what it has more on each side. The list, its
// heading and the word above it move together, what is chosen and the buttons follow the right side. The other pages for weapons
// keep their places in the middle.
static bool LoadoutMenu(std::string& s) {
    if (s.find("<Window Name=\"WeaponSelectMenu\"") == s.npos) return false;
    g_brief.on = Opt(O_WIDEBRIEF);
    g_brief.select = false;
    g_loadoutBar[0] = g_loadoutBar[1] = 0;
    g_loadoutX[0] = 430, g_loadoutX[1] = 553;
    if (!g_brief.on || (g_want > 1 && Opt(O_OWNLOAD))) return false;  // our own page (loadout.h)
    int w, h;
    BriefScreen(w, h);
    const float side = (w / LoadoutScale() - 640) / 2, own = (BACK_SHAPE[BriefShape(w, h)] * 480 - 640) / 2, t = min(own, 170.0f);
    auto by = [&](int is, float more) {  // the sides of the picture are a little wider or narrower than it was drawn
        float x = is + more, k = own > 0 ? side / own : 1;
        x = x < 0 ? x * k : x > 640 ? 640 + (x - 640) * k : x;
        return (int)floorf(x + 0.5f) - is;
    };
    const BriefPut PUT[] = {
        { "X=\"", "\" Y=\"51\"", 144, by(144, -t) },         { "X=\"", "\" Y=\"71\"", 236, by(236, -t * 0.375f) },
        { "X=\"", "\" Y=\"90\"", 41, by(41, -t * 0.375f) },  { "X=\"", "\" Y=\"97\"", 430, by(430, t * 0.25f) },
        { "X=\"", "\" Y=\"127\"", 430, by(430, t * 0.25f) }, { "Name=\"WSL\" X=\"", "\"", 553, by(553, t) },
    };
    int places = BriefPuts(s, PUT, sizeof PUT / sizeof *PUT, "weapons");
    g_brief.select = places != 0;
    if (places) g_loadoutX[0] += by(430, t * 0.25f), g_loadoutX[1] += by(553, t);
    const int list = by(41, -t * 0.375f);
    if (places) g_loadoutBar[0] = (float)(list - by(41, -t)), g_loadoutBar[1] = (float)(by(394, t * 0.25f) - list);
    Log("weapons: the page is %.0f wider on each side (%d places)", t, places);
    return places != 0;
}
