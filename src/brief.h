// The briefing over the whole screen (wish of the owner, 27 December). Its background is one picture of 640x480, cut into two
// pieces of 512x512 and 128x512, in the middle of the screen; every page of the briefing and of the loadout fits into it
// (menu/briefing.xml, template HM3Briefing). Ours (art/page.py) goes from edge to edge. The first piece carries it, the second is
// left out, so its place in the order, its fades and all that lies over it stay the game's own. While it is up, everything in the
// menus is as large as makes these 480 lines fill the height of the screen, the mouse and the turning weapons too (UiScale).
// Menu pictures have no names and other numbers in every level, so they are known by what is in them. Not known: as before.
// The pictures are in our dll (pics.rc), one for each shape of screen.
// brieflog=1: the numbers of what is seen of it
static const u32 BRIEF_SUM[2] = { 0x5A432391, 0x623BC4A7 };  // measured in the briefing of A Vintage Year

static struct {
    LONG level, look, seen, wide;  // the level the numbers are of; frame: a likely piece, a known piece, drawn wide
    u32 prim[2];
    void* tex[2];
    IDirect3DTexture9* pic;
    int w, h;
    bool failed;
} g_brief = { -1, -9, -9, -9 };

static bool BriefLog() {
    static bool on = Ini("brieflog", 0) != 0;
    return on;
}

static void BriefScreen(int& w, int& h) {
    int* s = (int*)(*(u8**)0x81F820 + 0x84);
    w = s[0], h = s[1];
}

// one of ours, in exactly the size of the screen
static void BriefLoad(int w, int h) {
    static const struct {
        int id;
        float shape;
    } PIC[] = { { 201, 4 / 3.f }, { 202, 1.6f }, { 203, 16 / 9.f }, { 204, 43 / 18.f }, { 205, 32 / 9.f } };

    typedef HRESULT(WINAPI * Load)(IDirect3DDevice9*, const void*, UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, DWORD,
                                   DWORD, D3DCOLOR, void*, PALETTEENTRY*, IDirect3DTexture9**);
    auto& b = g_brief;
    if (b.pic) b.pic->Release();
    b.pic = 0;
    b.w = w, b.h = h;
    int best = 0;
    float shape = (float)w / h;
    for (int i = 1; i < 5; i++)
        if (fabsf(logf(shape / PIC[i].shape)) < fabsf(logf(shape / PIC[best].shape))) best = i;
    HMODULE x = GetModuleHandleA("d3dx9_27.dll");
    Load load = x ? (Load)GetProcAddress(x, "D3DXCreateTextureFromFileInMemoryEx") : 0;
    HRSRC r = FindResourceA(g_self, MAKEINTRESOURCEA(PIC[best].id), (LPCSTR)RT_RCDATA);
    HGLOBAL g = r ? LoadResource(g_self, r) : 0;
    IDirect3DDevice9* dev = 0;
    if (b.tex[0]) ((IDirect3DTexture9*)b.tex[0])->GetDevice(&dev);
    int high = min(h, w * 3 / 4);  // narrower than 4:3: black above and below
    HRESULT ok = E_FAIL;
    if (load && g && dev)
        ok = load(dev, LockResource(g), SizeofResource(g_self, r), w, high, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, 3, 1, 0, 0, 0,
                  &b.pic);
    if (dev) dev->Release();
    b.failed = FAILED(ok) || !b.pic;
    if (b.failed) b.pic = 0;
    Log("briefing: picture %d for %dx%d %s (%08lX)", PIC[best].id, w, high, b.failed ? "NOT made, the game's own stays" : "ready",
        ok);
}

static bool BriefOn() { return Opt(O_WIDEBRIEF) && g_brief.pic && g_frame - g_brief.seen <= 1; }

static float BriefScale() {
    int w, h;
    BriefScreen(w, h);
    return min(w / 640.0f, h / 480.0f);
}

static void BriefForget() {
    auto& b = g_brief;
    if (b.pic) b.pic->Release();
    b.pic = 0;
    b.failed = false;
    b.tex[0] = b.tex[1] = 0;
    b.prim[0] = b.prim[1] = 0;
    b.look = b.seen = b.wide = g_frame - 9;
}

// A piece of a window is about to be drawn (display.h): 0 as it is, otherwise what is drawn instead.
// A list (guide: SSpriteArray): how many, a mask, where; each 40 bytes: middle, left, right, bottom and top in the picture,
// width,
// height, order
static u8* BriefPiece(u32 prim, u8* arr) {
    static const float LIKE[2][9] = { { 256, -240, 0, 0, 1, .9375f, 0, 512, 480 }, { 576, -240, 0, 0, 1, .9375f, 0, 128, 480 } };

    static struct {
        u32 n, mask;
        float* at;
        float e[10];
    } mine[2];

    auto& b = g_brief;
    if (b.level != g_changes) {
        BriefForget();
        b.level = g_changes;
    }
    if (!Readable(arr, 12) || *(u32*)arr != 1) return 0;
    float* e = *(float**)(arr + 8);
    if (!Readable(e, 40)) return 0;
    int k = 0;
    while (k < 2 && memcmp(e, LIKE[k], sizeof LIKE[k])) k++;
    if (k == 2) return 0;
    b.look = g_frame;
    if (!b.tex[0] || !b.tex[1]) {  // its picture will tell (BriefTex)
        b.prim[k] = prim;
        return 0;
    }
    if (b.prim[k] != prim) return 0;
    b.seen = g_frame;
    int w, h;
    BriefScreen(w, h);
    if (!b.failed && Opt(O_WIDEBRIEF) && (!b.pic || w != b.w || h != b.h)) Extra(X_BRIEF, BriefLoad, w, h);
    if (!BriefOn()) return 0;
    auto& m = mine[k];
    m.n = 1;
    m.mask = ((u32*)arr)[1];
    m.at = m.e;
    memcpy(m.e, e, 40);
    if (k) {
        m.e[7] = m.e[8] = 0;
    } else {
        m.e[0] = 320;
        m.e[5] = 1;
        m.e[7] = w / BriefScale();
        b.wide = g_frame;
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
    if (tex == b.tex[0]) return b.pic && g_frame - b.wide <= 1 ? b.pic : tex;
    if (b.tex[0] && b.tex[1]) return tex;
    static std::set<void*> other;
    static LONG level = -1;
    if (level != g_changes) {
        level = g_changes;
        other.clear();
    }
    if (tex == b.tex[1] || !other.insert(tex).second) return tex;
    u32 wide = 0, sum = BriefSum(tex, wide);
    if (sum && BriefLog()) Log("briefing: a picture %u wide, sum %08X", wide, sum);
    for (int k = 0; k < 2; k++)
        if (sum == BRIEF_SUM[k]) {
            b.tex[k] = tex;
            Log("briefing: piece %d of its background is known (number %X)", k + 1, b.prim[k]);
        }
    return tex;
}

// once a frame: ours is let go when the page has been gone for a while (33 MB on a 4K screen)
static void BriefFrame() {
    auto& b = g_brief;
    if (b.pic && g_frame - b.seen > 300) {
        b.pic->Release();
        b.pic = 0;
    }
}
