// The picture effects of the game, each one original, half or off (wish of the owner, 30 December, report 192).
// Guide: ZPostFilter (the strengths), ZPostFilterEvent::MixPalettes (the colours). PC: the filter works through its effects in
// 0x4AB8F0 (table slot 0x764C3C), once for every view; the mixer 0x536400 writes its strengths and its colour tables before that.
// Strengths: +0x10 blur of things far away, +0x18 last picture, +0x30 glare (a blurred copy that makes light places lighter),
// +0x3C to +0x50 how far red, green
// and blue stand apart, +0x5C and +0x60 grain, +0x70 glow. An effect with the strength 0 is left out by the game itself.
// Colours: 4 stages (near, far, last picture, whole) of 3 tables with 256 entries, textures from +0x110 on. Sources are mixed by
// their importance: 0 = the level and its areas, above it scenes, the fade at the start and end of a mission, waking up in
// Requiem, the red picture of somebody dying. Only 0 is the colour correction, so only its share is replaced by plain colours.
// effectlog=1: strengths and some entries of the tables.
static const float EFFECT[] = { 1, .5f, 0 };  // the steps of the options

static float EffectOf(int opt) {
    int k = OptNum(opt);
    return k < 0 || k > 2 ? 1 : EFFECT[k];
}

static bool EffectLog() {
    static int on = Ini("effectlog", 0);
    return on != 0;
}

typedef void(__fastcall* Flush_t)(u8*, void*, void*);
static Flush_t oFlush;
static u8* g_fxBare;  // a filter that works without its pictures (FxFrame)

static void __fastcall hFlush(u8* f, void* e, void* view) {
    if (g_portCam) return;  // the picture of 47 on the page with the colours: none of them

    static const struct {
        int opt, at;
    } PART[] = { { O_FXFAR, 0x10 },  { O_FXLAST, 0x18 },  { O_FXSOFT, 0x30 },  { O_FXEDGE, 0x3C },
                 { O_FXEDGE, 0x40 }, { O_FXEDGE, 0x44 },  { O_FXEDGE, 0x48 },  { O_FXEDGE, 0x4C },
                 { O_FXEDGE, 0x50 }, { O_FXGRAIN, 0x5C }, { O_FXGRAIN, 0x60 }, { O_FXGLOW, 0x70 } };

    static const int N = sizeof PART / sizeof *PART;
    float was[N];
    for (int i = 0; i < N; i++) {
        float* v = (float*)(f + PART[i].at);
        was[i] = *v;
        *v *= EffectOf(PART[i].opt);
    }
    if (EffectLog()) {
        static DWORD at;
        if (GetTickCount() - at > 2000) {
            at = GetTickCount();
            Log("effects: far %.3f last %.3f soft %.3f edge %.4f grain %.3f %.3f glow %.3f, level %.0f", was[0], was[1], was[2],
                was[3], was[9], was[10], was[11], *(float*)(*(u8**)0x8ABA30 + 0x84));
        }
    }
    if (!*(void**)(f + 0xE0)) g_fxBare = f;
    oFlush(f, e, view);
    for (int i = 0; i < N; i++) *(float*)(f + PART[i].at) = was[i];
    PictureDraw();
}

// what a source of colours looks like (guide: ZPostFilterInfo): +0 strength, +0x24 importance, +0x28 data; its data +0x64 the
// numbers of its tables, 9 for each stage, 0xFFFF = none
static float ColourAbove(u8* ev, int stage) {  // how much of the picture the more important sources leave to the level
    float left = 1;
    u32 n = *(u32*)(ev + 0x38);
    for (int p = 3; p >= 1; p--) {
        float sum = 0;
        for (u32 i = 0; i < n && i < 32; i++) {
            u8* s = *(u8**)(ev + 0x3C + i * 4);
            u8* d = s && *(int*)(s + 0x24) == p ? *(u8**)(s + 0x28) : 0;
            if (d && *(unsigned short*)(d + 0x64 + stage * 18) != 0xFFFF) sum += *(float*)s;
        }
        left *= sum >= 1 ? 0 : sum <= 0 ? 1 : 1 - sum;
    }
    return left;
}

// a table is 256 wide or 256 high
template<class F> static bool ColourTable(u8* f, int stage, int c, F each) {
    IDirect3DTexture9* t = *(IDirect3DTexture9**)(f + 0x110 + stage * 12 + c * 4);
    D3DSURFACE_DESC d;
    D3DLOCKED_RECT r;
    if (!t || FAILED(t->GetLevelDesc(0, &d)) || d.Width * d.Height != 256 || d.Format != D3DFMT_A8R8G8B8 ||
        FAILED(t->LockRect(0, &r, 0, 0)))
        return false;
    for (UINT i = 0; i < 256; i++) each(i, d.Width == 256 ? ((u32*)r.pBits)[i] : *(u32*)((u8*)r.pBits + i * r.Pitch));
    t->UnlockRect(0);
    return true;
}

static Void1_t oMix;

static void __fastcall hMix(u8* ev, void* e) {
    static u32 low[4][3][256];
    u8* f = *(u8**)(ev + 0x30);
    const float part = 1 - EffectOf(O_FXCOLOUR);
    float share[4];
    bool any = false, above = false;
    for (int s = 0; s < 4; s++) {
        share[s] = s == 2 ? 0 : part * ColourAbove(ev, s);  // 2: the last picture has its own effect
        any |= share[s] > 0;
        above |= share[s] < part && s != 2;
    }
    u32& n = *(u32*)(ev + 0x38);
    if (f && any && above && n <= 32) {  // the level alone first, to know its share in the mixture
        u32 all[32], count = n;
        memcpy(all, ev + 0x3C, count * 4);
        n = 0;
        for (u32 i = 0; i < count; i++)
            if (all[i] && !*(int*)(all[i] + 0x24)) ((u32*)(ev + 0x3C))[n++] = all[i];
        oMix(ev, e);
        for (int s = 0; s < 4; s++)
            for (int c = 0; c < 3; c++) ColourTable(f, s, c, [&](u32 i, u32& v) { low[s][c][i] = v; });
        n = count;
        memcpy(ev + 0x3C, all, count * 4);
    }
    oMix(ev, e);
    static DWORD at;
    const bool say = EffectLog() && f && GetTickCount() - at > 2000;
    if (say) {
        at = GetTickCount();
        for (int s = 0; s < 4; s++) {
            u32 v[3][3] = {};
            for (int c = 0; c < 3; c++)
                ColourTable(f, s, c, [&](u32 i, u32& x) {
                    if (i == 64 || i == 128 || i == 255) v[c][i / 100] = x;
                });
            Log("effects: colours %d, share of the level %.2f: %06x %06x %06x | %06x %06x %06x | %06x %06x %06x", s,
                ColourAbove(ev, s), v[0][0], v[0][1], v[0][2], v[1][0], v[1][1], v[1][2], v[2][0], v[2][1], v[2][2]);
        }
    }
    if (!f || !any) return;
    for (int s = 0; s < 4; s++) {
        if (share[s] <= 0) continue;
        for (int c = 0; c < 3; c++)
            ColourTable(f, s, c, [&](u32 i, u32& v) {
                const u32 plain = i << (16 - 8 * c), from = above ? low[s][c][i] : v;
                u32 to = v & 0xFF000000;
                for (int b = 0; b < 24; b += 8) {
                    float x = (v >> b & 255) + share[s] * ((float)(plain >> b & 255) - (float)(from >> b & 255));
                    to |= (u32)(x < 0 ? 0 : x > 255 ? 255 : x + .5f) << b;
                }
                v = to;
            });
    }
}

// Report 172, the dark level or main menu, seen on a Steam Deck. The filter has its own pictures (three of the size of the
// screen,
// three of half, one of a quarter; +0xE0 the first), about 17 MB. Every level gets a new filter (0x4AE990), and the original
// makes
// its pictures (0x4A5BF0, slot 8) only when the size of the view differs from the one noted in the filter (0x4A93E0: +0x1B0 to
// +0x1BC). A new filter does not clear that note (0x4A5190). If it comes to lie where the last one was, the old size is still
// there
// and no pictures are made: a dark world. So the note is cleared (hFxNew; fxnew=0: as in the original).
// Test: fxstale=1 leaves the last size in the memory of every new filter. Below that a second net: a filter that works without
// its
// pictures gets them (fxagain=0: not).
typedef void(__fastcall* FxMake_t)(u8*, void*);
static FxMake_t oFxMake, oFxDrop;

static struct {
    u32 shaders;
    float level;
} g_fxGood;  // as they were when the pictures were made the last time

static u32 g_fxLast[4];  // where and how large the last filter was

static void FxSay(const char* what, u8* f) {
    static int n;
    if (n++ > 60) return;
    u8* const view = *(u8**)(f + 0x15C);
    const u8* const draw = *(u8**)0x8ABA30;
    const bool wanted = (*(bool(__fastcall***)(void*, void*)) * (void**)0x81F83C)[0x44 / 4](*(void**)0x81F83C, 0);
    Log("effects: %s, filter %p, view %p, first picture %p, %lux%lu | off %d, shaders %lx, wanted %d, level %.3f, device lost %d",
        what, f, view, *(void**)(f + 0xE0), *(u32*)(f + 0x1B8), *(u32*)(f + 0x1BC), view ? view[0x16AC] : -1,
        view ? *(u32*)(view + 0x15FC) : 0, wanted, draw ? *(float*)(draw + 0x84) : -1.0f, *(u8*)0x909F04);
}

static void __fastcall hFxMake(u8* f, void* e) {
    static int skip = Ini("fxskip", 0);  // test: the n-th time nothing is made
    if (skip && !--skip) {
        FxSay("pictures left out for a test", f);
        return;
    }
    oFxMake(f, e);
    memcpy(g_fxLast, f + 0x1B0, 16);
    if (*(void**)(f + 0xE0)) {
        g_fxGood.shaders = *(u32*)(*(u8**)(f + 0x15C) + 0x15FC);
        g_fxGood.level = *(float*)(*(u8**)0x8ABA30 + 0x84);
    }
    FxSay(*(void**)(f + 0xE0) ? "pictures made" : "NO pictures made", f);
}

typedef u8*(__fastcall* FxNew_t)(u8*, void*);

static u8* __fastcall hFxNew(u8* f, void* e) {
    static const int stale = Ini("fxstale", 0), clear = Ini("fxnew", 1);
    const u32* const last = g_fxLast;
    if (stale && last[2]) memcpy(f + 0x1B0, last, 16);
    g_fxBare = 0;
    ((FxNew_t)0x4A5190)(f, e);
    if (last[2] && !memcmp(f + 0x1B0, last, 16))
        Log("effects: a new filter with the size of the last one (%lux%lu)%s", last[2], last[3], clear ? ", cleared" : "");
    if (clear) memset(f + 0x1B0, 0, 16);
    return f;
}

static void __fastcall hFxDrop(u8* f, void* e) {
    if (g_fxBare == f) g_fxBare = 0;
    oFxDrop(f, e);
    // test: one of the three conditions is brought about when a mission is left
    static const int spoil = Ini("fxspoil", 0);
    static int n;
    u8* const view = *(u8**)(f + 0x15C);
    if (!spoil || !view || n++ != Ini("fxspoilat", 1)) return;
    if (spoil == 1) *(u32*)(view + 0x15FC) = 0;
    if (spoil == 2) view[0x16AC] = 1;
    if (spoil == 3) *(float*)(*(u8**)0x8ABA30 + 0x84) = 0;
    FxSay("condition brought about for a test", f);
}

static void FxFrame() {  // once a frame, outside of the drawing
    static const int on = Ini("fxagain", 1);
    static int tries;
    static LONG of;
    static DWORD at;
    if (of != g_changes) of = g_changes, tries = 0;
    u8* const f = g_fxBare;
    g_fxBare = 0;
    // it may be gone by now: the game lets go of it without our hook (0x4A947B), 0x90C668 is the one there is (report 172)
    if (!f || f != *(u8**)0x90C668 || tries >= 3 || GetTickCount() - at < 1000) return;
    at = GetTickCount(), tries++;
    FxSay("the filter works WITHOUT its pictures", f);
    if (!on) return;
    // what made the original skip it is put back to how it was when it last worked
    u8* const view = *(u8**)(f + 0x15C);
    u8* const draw = *(u8**)0x8ABA30;
    if (!view || !draw) return;
    if (g_fxGood.shaders && !(*(u32*)(view + 0x15FC) & 0xFFFF)) *(u32*)(view + 0x15FC) = g_fxGood.shaders;
    if (g_fxGood.shaders && view[0x16AC]) view[0x16AC] = 0;
    if (g_fxGood.level > 0 && *(float*)(draw + 0x84) <= 0) *(float*)(draw + 0x84) = g_fxGood.level;
    oFxMake(f, 0);
    FxSay("made again", f);
}

static void EffectHook() {
    static const u8 mix[] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    void** slot = (void**)0x764C3C;
    if ((u32)*slot != 0x4AB8F0) {
        Log("picture effects differ");
        return;
    }
    oFlush = (Flush_t)PatchSlot(slot, hFlush);
    if ((u32)slot[5] == 0x4A6890 && (u32)slot[6] == 0x4A5BF0) {
        oFxDrop = (FxMake_t)PatchSlot(slot + 5, (void*)hFxDrop);
        oFxMake = (FxMake_t)PatchSlot(slot + 6, (void*)hFxMake);
    } else
        Log("effects: pictures are made in another way");
    if (!PatchCall(0x4AE9F7, 0x4A5190, hFxNew)) Log("effects: filters are made in another way");
    if (!Detour(0x536400, mix, 6, hMix, (void**)&oMix)) Log("colour mixer differs");
}
