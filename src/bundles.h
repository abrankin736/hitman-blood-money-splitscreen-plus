// Clothes on the floor (reports 62 and 64). Whoever changes leaves what he wore as a bundle. An outfit has no bundle of its own:
// it takes one from a small stock (a group, HMAS +0x4C), and if none is free the one farthest from
// the 47 who is changing (guide: ZHM3HmAs::GetClothBundle, PC 0x5D0260). 47's suit has a stock of ONE (run bd1): enough for one
// 47, but with four the second who changed took the first one's suit off the floor, and whoever put it on again took it from all.
// Now a stock holds as many for each player as the original has for its one 47. bundles=0: as before.
// Clothes that lie ready in a mission are there once. They stay until every player has taken them once, otherwise only one can
// use that way in (Flatline: the patient's clothes in the changing room).
// Bundle (guide: ZHM3ClothBundle, PC table 0x7876B4): +0x10 the outfit (0: free), +0x14 bloody, +0x18 the group it belongs to,
// +0x20 its entry among the actions, +0x24 hats, +0x3C how many. HMAS: table 0x78A4D4. PlaceOnLevel 0x5B4090.
struct Lying {
    u32 suit, hat[6];
    float at[12];
    bool bloody;
    char hats;
};

static struct {
    Lying l[40];
    int n;
} g_lyingKept[8];

static struct {
    u8* b;
    Lying l;
    u32 took;
} g_ready[24];

static int g_readyN;
static u32 g_wore[MAXP + 1];

static bool BundlesOn() {
    static int on = Ini("bundles", 1);
    return on != 0;
}

static void BundlesForget() {
    g_readyN = g_moreN = 0;
    memset(g_wore, 0, sizeof g_wore);
}

static u8* BundleStock(u8* hmas) {
    return hmas && Readable(hmas, 0x50) && *(u32*)hmas == 0x78A4D4 ? GeomOf(*(u32*)(hmas + 0x4C)) : 0;
}

template<class F> static int EachBundle(u8* stock, F f) {
    int n = 0;
    for (u8* b = stock ? *(u8**)(stock + 0x3C) : 0; b && n < 200; b = ((u8 * (__fastcall*)(u8*, void*))0x431830)(b, 0)) {
        u8* o = *(u8**)(b + 0x60);
        if (o && *(u32*)o == 0x7876B4) f(o), n++;
    }
    return n;
}

template<class F> static void EachOf(u32 table, F f) {
    Table* g = Geoms();
    if (!g || g->step != 112) return;
    for (u32 k = 0; k < g->n; k++) {
        if (g->id[k] < 0) continue;
        u8* o = *(u8**)(g->data + k * 112 + 0x60);
        if (o && Readable(o, 0x50) && *(u32*)o == table) f(o);
    }
}

static void BundleRead(u8* b, Lying& l) {
    l.suit = *(u32*)(b + 0x10);
    l.bloody = b[0x14] != 0;
    l.hats = max(0, min(3, *(char*)(b + 0x3C)));
    memcpy(l.hat, b + 0x24, sizeof l.hat);
    GetXf(b, l.at);
}

static void BundlePlace(u8* b, const Lying& l, bool hats) {
    float at[12];
    memcpy(at, l.at, sizeof at);
    *(u32*)(b + 0x10) = l.suit;
    ((void(__fastcall*)(void*, void*, float*, float*))0x5B4090)(b, 0, at, at + 9);
    b[0x14] = l.bloody;
    b[0x3C] = hats ? l.hats : 0;
    if (hats) memcpy(b + 0x24, l.hat, sizeof l.hat);
}

static u8* __fastcall hBundle(u8* hmas, void*) {
    int free = 0, all = 0;
    u32 was[200];
    u8* o[200];
    EachBundle(BundleStock(hmas), [&](u8* b) {
        o[all] = b;
        was[all++] = *(u32*)(b + 0x10);
        free += !*(u32*)(b + 0x10);
    });
    u8* r = ((u8 * (__fastcall*)(u8*, void*))0x5D0260)(hmas, 0);
    if (g_n)
        for (int k = 0; k < all; k++)
            if (o[k] == r) {
                float p[3];
                WorldPos(r, p);
                u8* old = GeomOf(was[k]);
                Log("clothes: player %d leaves '%s': bundle %d of %d, %d were free%s%s", IndexOf(Current().ptr), GeomName(hmas),
                    k + 1, all, free, old ? "; TAKEN FROM THE FLOOR: " : "", old ? GeomName(old) : "");
                if (old) Log("clothes:   it lay at %.0f %.0f %.0f", p[0], p[1], p[2]);
            }
    return r;
}

static u8* BundleCopy(u8* stock, u8* like, int no) {
    char name[24];
    sprintf_s(name, "Cloth%d", no);
    u8* c = ((u8 * (__fastcall*)(void*, void*, void*, const char*, int))(*(void***)like)[100])(like, 0, stock, name, 1);
    if (!c || *(u32*)c != 0x7876B4) return 0;
    // setup; without an outfit it hides itself (guide: PostClassInit)
    memset(c + 0x10, 0, 0x2D);
    return ((bool(__fastcall*)(void*, void*))(*(void***)c)[16])(c, 0) ? c : 0;
}

static void BundlesStart(int from) {  // all players are in the level; from: the save it comes from, or -1
    BundlesForget();
    if (g_n < 2) return;
    u8* seen[40];
    int n = 0;
    u8* like[40];
    EachOf(0x78A4D4, [&](u8* h) {
        u8* s = BundleStock(h);
        bool old = !s;
        for (int k = 0; k < n; k++) old |= seen[k] == s;
        if (old || n >= 40) return;
        u8* first = 0;
        EachBundle(s, [&](u8* b) {
            if (!first) first = b;
        });
        if (first) like[n] = first, seen[n++] = s;
    });
    if (BundlesOn())
        for (int k = 0; k < n; k++) {
            int had = EachBundle(seen[k], [](u8*) {}), want = had * g_n;
            for (int j = had; j < want && g_moreN < 160; j++) {
                u8* c = BundleCopy(seen[k], like[k], j);
                if (!c) {
                    Log("clothes: no copy for '%s'", GeomName(seen[k]));
                    break;
                }
                g_more[g_moreN++] = c;
            }
            Log("clothes: '%s' had %d bundles, now %d", GeomName(seen[k]), had, EachBundle(seen[k], [](u8*) {}));
        }
    EachOf(0x7876B4, [&](u8* b) {
        u32 up = *(u32*)(b + 0x18);
        for (int k = 0; k < n; k++)
            if (IdOf(*(u8**)(seen[k] + 4)) == up) return;
        if (!GeomOf(*(u32*)(b + 0x10)) || g_readyN >= 24) return;
        auto& r = g_ready[g_readyN++];
        r.b = b;
        r.took = 0;
        BundleRead(b, r.l);
        Log("clothes: '%s' lies ready at %.0f %.0f %.0f", GeomName(b), r.l.at[9], r.l.at[10], r.l.at[11]);
    });
    if (from >= 0 && from < 8)
        for (int k = 0; k < g_lyingKept[from].n; k++) {
            Lying& l = g_lyingKept[from].l[k];
            u8* h = GeomOf(l.suit);
            u8* spare = 0;
            EachBundle(BundleStock(h), [&](u8* b) {
                if (!*(u32*)(b + 0x10)) spare = b;
            });
            if (spare) BundlePlace(spare, l, true);
            Log("clothes: '%s' lies at %.0f %.0f %.0f again: %s", h ? GeomName(h) : "-", l.at[9], l.at[10], l.at[11],
                spare ? "yes" : "no bundle free");
        }
}

// the bundles that are not in the mission file are left out of a save, like the other players
static void BundlesKeep(int slot) {
    if (slot < 0 || slot >= 8) return;
    auto& k = g_lyingKept[slot];
    k.n = 0;
    for (int j = 0; j < g_moreN && k.n < 40; j++)
        if (*(u32*)(g_more[j] + 0x10)) BundleRead(g_more[j], k.l[k.n++]);
    Log("clothes: %d of the added bundles are in use", k.n);
}

static void BundlesFrame() {
    if (g_n < 2 || !g_readyN) return;
    int by = 0;
    for (int i = 1; i <= g_n; i++) {
        u32 now = SuitOf(i);
        if (g_wore[i] && now != g_wore[i]) by = i;
        g_wore[i] = now;
    }
    if (by)
        for (int k = 0; k < g_readyN; k++) {
            auto& r = g_ready[k];
            if (*(u32*)(r.b + 0x10) || r.l.suit != g_wore[by]) continue;
            r.took |= 1 << by;
            int left = 0;
            for (int i = 1; i <= g_n; i++) left += !(r.took >> i & 1) && !Gone(i);
            Log("clothes: player %d took '%s', %d have not", by, GeomName(r.b), left);
            if (left && BundlesOn()) BundlePlace(r.b, r.l, false);
            break;
        }
}

static void BundleHook() {
    if (!PatchCall(0x605D3B, 0x5D0260, hBundle)) Log("clothes on the floor: code differs");
}

// differ=1
static void TestLying() {
    u8* h = 0;
    EachOf(0x78A4D4, [&](u8* o) {
        if (!strcmp(GeomName(o), "HitmanTemplate")) h = o;
    });
    for (int i = 2; h && i <= g_n; i++) {
        u8* b = hBundle(h, 0);
        if (!b) continue;
        Lying l = {};
        l.suit = IdOf(*(u8**)(h + 4));
        GetXf(P[i].geom, l.at);
        BundlePlace(b, l, true);
        Log("test: a suit lies at %.0f %.0f %.0f", l.at[9], l.at[10], l.at[11]);
    }
}
