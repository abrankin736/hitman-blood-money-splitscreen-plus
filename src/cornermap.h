// A small map in the corner of every view while playing (wish of the owner, 27 December; option, off at first). It turns
// nothing and hides nothing: the reader in the middle, his floor around him, the same signs as on the large one.
// The floors come from the game's own window: when somebody comes to a floor for the first time, the window is opened for nobody
// as for the live map (livemap.h), shows that floor as a whole, and its picture is kept. The view it is drawn in stands still for
// that one picture; with one player the picture before is shown once more. Then the window closes. So nothing is drawn twice
// while playing.
struct CornerPic {
    LONG level, used;
    u32 plan;
    IDirect3DTexture9* tex;
    int w, h;
    float at[3], f;  // where its camera stood; dots for something one unit wide one unit away
};

static CornerPic g_cornerPic[5];
static IDirect3DSurface9* g_cornerKeep;  // one player: the picture before
static int g_cornerW, g_cornerH;

static struct {
    MapFloor* want;
    int ready;
    LONG bad;
} g_corner = { 0, 0, -1 };

static bool CornerOn() {
    return Opt(O_CORNER) && MapNew() && g_mission && g_n == g_want && g_corner.bad != g_changes && !Special(SR_BLACKOUT);
}

static CornerPic* CornerFind(u32 plan) {
    for (auto& p : g_cornerPic)
        if (p.tex && p.plan == plan && p.level == g_changes) return &p;
    return 0;
}

static void CornerDrop() {  // the device is made anew, or the pictures are of another size
    for (auto& p : g_cornerPic) {
        if (p.tex) p.tex->Release();
        memset(&p, 0, sizeof p);
    }
    if (g_cornerKeep) g_cornerKeep->Release();
    g_cornerKeep = 0;
    g_corner.ready = 0;
}

static bool CornerWaits() { return g_corner.want != 0; }

static void CornerWatch(int, int) {  // once a frame: does somebody stand on a floor there is no picture of?
    MapFloor* was = g_corner.want;
    u8* map = CornerOn() ? MapObject() : 0;
    g_corner.want = 0;
    if (!map) return;
    FloorsSeen(map);
    for (int i = 1; i <= g_n && !g_corner.want; i++)
        if (MapFloor* f = Gone(i) ? 0 : g_floorOf[i])
            if (f->plan && !CornerFind(f->plan)) g_corner.want = f;
    if (g_corner.want != was) g_corner.ready = 0;
}

// the window's turn, open for nobody: that floor as a whole. false: nothing is wanted
static bool CornerFrame() {
    if (!g_corner.want) return false;
    if (*(MapFloor**)(g_map + 0x2AC) != g_corner.want)
        ((void(__fastcall*)(void*, void*, void*, u32))0x6673E0)(g_map, 0, g_corner.want, 0), g_corner.ready = 0;
    const float *lo = (float*)(g_map + 0x234), *hi = (float*)(g_map + 0x240), see = 16 * tanf(MapAngle() / 2);
    const int* s = (int*)(Sys() + 0x84);
    MapGo((lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2, max(hi[0] - lo[0], (hi[2] - lo[2]) * s[0] / max(1, s[1])) * 1.1f / see);
    g_corner.ready++;
    return true;
}

static bool CornerReady() { return g_corner.want && g_live == 2 && g_corner.ready > 3; }

static void CornerBad(const char* why) {
    Log("corner map: %s, none in this level", why);
    g_corner.bad = g_changes, g_corner.want = 0;
}

static void CornerTake(IDirect3DDevice9* d, IDirect3DSurface9* rt, const D3DSURFACE_DESC& s) {  // the floor has just been drawn
    CornerPic* p = &g_cornerPic[0];
    for (auto& q : g_cornerPic)
        if (!q.tex || q.level != g_changes || (p->tex && p->level == g_changes && q.used < p->used)) {
            p = &q;
            if (!q.tex || q.level != g_changes) break;
        }
    const u32 plan = g_corner.want->plan;
    const int w = s.MultiSampleType ? s.Width : min(1920, (int)s.Width), h = w * s.Height / s.Width;
    g_corner.want = 0, g_corner.ready = 0;
    if (p->tex && (p->w != w || p->h != h)) p->tex->Release(), p->tex = 0;
    if (!p->tex && FAILED(d->CreateTexture(w, h, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &p->tex, 0))) {
        p->tex = 0;
        return CornerBad("no room for the picture");
    }
    IDirect3DSurface9* to = 0;
    HRESULT r = p->tex->GetSurfaceLevel(0, &to);
    if (SUCCEEDED(r)) r = d->StretchRect(rt, 0, to, 0, s.MultiSampleType ? D3DTEXF_NONE : D3DTEXF_LINEAR), to->Release();
    float x[12];
    u8* c = MapCam(0xC4);
    if (FAILED(r) || !c) return CornerBad("the picture cannot be copied");
    GetXf(c, x);
    memcpy(p->at, x + 9, 12);
    p->w = w, p->h = h, p->f = w / 2.0f / tanf(MapAngle() / 2);
    p->plan = plan, p->level = g_changes, p->used = g_frame;
    Log("corner map: picture of floor %lx, %dx%d, from %.0f %.0f %.0f", plan, w, h, x[9], x[10], x[11]);
}

// one player: his picture is kept while one of a floor is wanted, and shown once more in place of it
static void CornerSolo(IDirect3DDevice9* d, IDirect3DSurface9* rt, const D3DSURFACE_DESC& s, bool shot) {
    if (shot) {
        CornerTake(d, rt, s);
        d->StretchRect(g_cornerKeep, 0, rt, 0, D3DTEXF_NONE);
    } else if (g_corner.want && g_live == 2) {
        if (g_cornerKeep && (g_cornerW != (int)s.Width || g_cornerH != (int)s.Height)) g_cornerKeep->Release(), g_cornerKeep = 0;
        if (!g_cornerKeep &&
            FAILED(d->CreateRenderTarget(s.Width, s.Height, s.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &g_cornerKeep, 0))) {
            g_cornerKeep = 0;
            return CornerBad("no room to keep a picture");
        }
        g_cornerW = s.Width, g_cornerH = s.Height;
        if (FAILED(d->StretchRect(rt, 0, g_cornerKeep, 0, D3DTEXF_NONE))) CornerBad("the view cannot be kept");
    } else if (g_cornerKeep)
        g_cornerKeep->Release(), g_cornerKeep = 0;
}

static bool CornerSoloReady() { return CornerReady() && g_cornerKeep; }

// the signs that lie on a floor (guide: CIngameMap::IsIconVisible), without the window
static void CornerIcons(int v, u8* map, MapFloor* f) {
    auto& m = g_ourMap[v];
    u8* tab = map + 0x1D4;
    void** t = *(void***)tab;
    u32 run[8] = {};
    m.n = 0;
    ((void(__fastcall*)(void*, void*, u32*))t[0x50 / 4])(tab, 0, run);
    for (Icon* q; m.n < 256 && (q = ((Icon * (__fastcall*)(void*, void*, u32*)) t[0x68 / 4])(tab, 0, run)) != 0;)
        if (q->kind < (u32)MAPSIGN_N && !IndexOf(GeomOf(q->ref)) &&
            ((bool(__fastcall*)(void*, void*, void*, void*))0x6667E0)(map, 0, q, f))
            m.sign[m.n].kind = q->kind, m.sign[m.n++].ref = q->ref;
}

static bool CornerSeen() { return CornerOn() && !Paused() && !FilmAll() && (g_n < 2 || g_two); }

static void CornerText(int W, int H) {
    u8* map = CornerSeen() ? MapObject() : 0;
    if (!map) return;
    static float up[MAXP + 1];
    static LONG icons[MAXP + 1];
    static u32 of[MAXP + 1];
    const float d = HudDots();
    for (int v = 1; v <= g_n; v++) {
        MapFloor* f = g_floorOf[v];
        CornerPic* pic = f && P[v].geom && !Gone(v) ? CornerFind(f->plan) : 0;
        if (!pic || HasMap(v) || InvOpen(v) || Watching(v) || !HudLow(g_n > 1 ? v : 0)) continue;
        const RECT r = PartOf(v, W, H);
        const float want = InHand(v) ? 1.0f : 0.0f;  // the weapon box shows: above it
        up[v] += max(-.12f, min(.12f, want - up[v]));
        // in line with the weapon box, which is 132 wide and 70 high, 48 from the side and 30 from below (report 255)
        float x1 = r.right - 48 * d, y1 = r.bottom - (30 + 78 * up[v]) * d;
        const RECT strip = EventStrip(v, W, H);  // the event picture: beside it
        if (strip.right > strip.left) {
            if (strip.bottom - strip.top > strip.right - strip.left || strip.left > r.left + 4)
                x1 = min(x1, strip.left - 12 * d);
            else
                y1 = min(y1, strip.top - 12 * d);
        }
        const RECT c = { (LONG)(x1 - 132 * d), (LONG)(y1 - 88 * d), (LONG)x1, (LONG)y1 };
        if (c.left < r.left || c.top < r.top) continue;
        pic->used = g_frame;
        g_cornerAt[v] = c, g_cornerSeen[v] = g_frame;
        SpotTaken("minimap", (float)c.left, (float)c.top, 132 * d, 88 * d);
        if (g_frame - icons[v] > 30 || of[v] != f->plan || g_frame < icons[v])
            icons[v] = g_frame, of[v] = f->plan, CornerIcons(v, map, f);
        auto& m = g_ourMap[v];
        auto& l = g_look[v];
        float p[3];
        WorldPos(P[v].geom, p);
        const float per = .05f * d, y = FloorY(f->plan, p[1]);  // dots of the screen for one unit
        m.floor = f, m.xf[9] = p[0], m.xf[10] = y + 80000, m.xf[11] = p[2];  // as high as a map of the usual size stands
        l.r = c, l.cx = (c.left + c.right) / 2.0f, l.cy = (c.top + c.bottom) / 2.0f, l.f = per * 80000, l.u = d;
        MapCut(&c);
        const float k = pic->f / max(100.0f, pic->at[1] - y), a = (c.right - c.left) / 2 / per * k,
                    b = (c.bottom - c.top) / 2 / per * k, px = pic->w / 2.0f + (p[0] - pic->at[0]) * k,
                    py = pic->h / 2.0f - (p[2] - pic->at[2]) * k;
        OvTex(pic->tex);
        OvQuad((float)c.left, (float)c.top, (float)c.right, (float)c.bottom, (px - a) / pic->w, (py - b) / pic->h,
               (px + a) / pic->w, (py + b) / pic->h, 0xEBFFFFFF);
        MapLight(c);
        MapThings(v, .52f);
        MapFolk(v, .52f, 0, 0);
        MapFrame(c, .45f * d);
        MapCut(0);
    }
}

static void CornerGone() {
    g_corner.bad = g_changes, g_corner.want = 0;
    if (g_ovDev) MapShine(false), MapCut(0);
}
