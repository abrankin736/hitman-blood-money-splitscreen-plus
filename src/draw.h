// One frame, several views.

// test: pink that is still there afterwards = a place the game does not draw
static void WipeTest() {
    static int on = Ini("wipetest", 0);
    IDirect3DSurface9* rt = 0;
    IDirect3DDevice9* d = on ? Device() : 0;
    if (d && SUCCEEDED(d->GetRenderTarget(0, &rt)) && rt) {
        HRESULT h = d->ColorFill(rt, 0, 0xFFFF00FF);
        if (g_shot) Log("pink before the view: %lx", h);
        rt->Release();
    }
}

static double g_cost[2];  // of the first view and of the others, ms
static int g_twice;  // frames with several views

// Report 172 (twice on a Steam Deck, not brought about here): the whole level and 47 black, only the sky and what glows by
// itself is seen. The game draws what can be seen from the room the camera is in (guide:
// ZOldViewBase, ZCAMERA::FindCurrentRoom, +0x15C) and lights 47 by his: which are they, and how much was drawn?
static void RoomLine(int frames) {
    if (!g_mission || !P[1].geom || Paused()) return;
    u8* const c = *(u8**)(P[1].geom + 0xB50);
    u8* const cam = c && Readable(c, 0xD4) ? *(u8**)(c + 0x24) : 0;
    u8* const b = *(u8**)(P[1].geom + 4);
    u8* const at = cam && Readable(cam, 0x184) ? *(u8**)(cam + 0x15C) : 0;
    u8* const his = b ? ((u8 * (__fastcall*)(void*, void*))0x432900)(b, 0) : 0;
    auto name = [](u8* r) { return !r ? "none" : r == RootGroup() ? "ROOT" : Readable(r, 8) ? GeomName(r) : "?"; };
    char a[80];
    strcpy_s(a, name(at));
    Log("drawn a frame: %d models, %d triangles; the camera is in '%s', player 1 in '%s'; in all of them lights looked up %d times, %d found, %d times none",
        (int)(g_modelsDrawn[0] / max(frames, 1)), (int)(g_modelsDrawn[1] / max(frames, 1)), a, name(his), (int)g_lit[0],
        (int)g_lit[1], (int)g_lit[2]);
    memset(g_lit, 0, sizeof g_lit);
}

static void FrameLine(DWORD now) {  // every five seconds in the log
    static DWORD ft;
    static int fn;
    fn++;
    if (now - ft > 5000) {
        char l[200];
        int k = 0;
        for (int i = 1; i <= g_n; i++) {
            k += sprintf_s(l + k, sizeof l - k, " p%d %d times, health %.0f;", i, P[i].huds, Health(P[i].geom));
            P[i].huds = 0;
        }
        if (k) Log("display drawn:%s", l);
        MEMORYSTATUSEX ms = { sizeof ms };
        GlobalMemoryStatusEx(&ms);
        Log("fps %.1f, frames with %d views %d, cpu ms view 1 %.2f, each further view %.2f; address space left %lu MB",
            fn * 1000.0 / (now - ft), g_views, g_twice, g_cost[0] / fn, g_twice ? g_cost[1] / g_twice / (g_views - 1) : 0.0,
            (u32)(ms.ullAvailVirtual >> 20));
        RoomLine(fn);
        g_modelsDrawn[0] = g_modelsDrawn[1] = 0;
        ft = now;
        fn = g_twice = 0;
        g_cost[0] = g_cost[1] = 0;
    }
}

static void AbFrame(bool draws) {  // A/B timing: whole frames, only while the mission camera draws
    static double last, sum, worst;
    static int cnt, win;
    static bool was;
    double nw = Ms();
    bool on = draws && g_frame > 60 && !g_shot;
    if (on && was) {
        double f = nw - last;
        sum += f;
        if (f > worst) worst = f;
        cnt++;
    }
    if (sum >= 4000) {
        Log("AB window %d views %d: %.1f fps, average %.2f ms, worst %.1f ms, %d frames", win, g_mode == 1 ? 2 : 1,
            cnt * 1000 / sum, sum / cnt, worst, cnt);
        win++;
        g_mode ^= 1;
        sum = worst = 0;
        cnt = 0;
        on = false;
        if (win == g_ab) {
            g_mode = 1;
            g_ab = 0;
            g_shotMs = 1;
        }
    }
    last = nw;
    was = on;
}

// What is to be drawn, and its marks before the first view: drawing changes them, and the next view needs them as they were
static struct {
    u32 n, ent[8192];
    unsigned short is[8192];
} g_flags;

static void FlagsKeep(u8* draw, bool on) {
    u32& m = g_flags.n = *(u32*)(draw + 0x27F84);
    if (m > 8192) m = 0;
    for (u32 i = 0; i < m && on; i++) {
        g_flags.ent[i] = *(u32*)(draw + 0x27F88 + i * 4);
        g_flags.is[i] = *(unsigned short*)(g_flags.ent[i] + 0x30);
    }
}

// 0x30: its lights must be worked out when it is next drawn. That stays: it may be visible in another view only
// (otherwise walls went black after shots). 0x400: its bullet holes or wounds have changed and are to be built
// again (0x477780, 0x477BD0 clear it): once is enough, it used to happen in every view
static void FlagsBack(u8* draw, int view) {
    const u32 m = g_flags.n;
    const u32* const ent = g_flags.ent;
    const unsigned short* const fl = g_flags.is;
    u32 m2 = *(u32*)(draw + 0x27F84);
    int cleared = 0;
    u32 up = 0, dn = 0;
    for (u32 i = 0; i < m && i < m2; i++)
        if (*(u32*)(draw + 0x27F88 + i * 4) == ent[i]) {
            unsigned short& f = *(unsigned short*)(ent[i] + 0x30);
            const unsigned short stay = Stay();
            unsigned short back = (fl[i] & ~stay) | (f & stay);
            up |= f & ~fl[i];
            dn |= fl[i] & ~f;
            if (f != back) {
                cleared++;
                f = back;
            }
        }
    if (g_shot)
        Log("view %d: entries %lu -> %lu, flags restored %d (set by the view before: %lx, cleared: %lx)", view, m, m2, cleared,
            up, dn);
}

static HRESULT PutViews(IDirect3DDevice9* d, IDirect3DSurface9* rt, const D3DSURFACE_DESC& s) {  // all views into one picture
    HRESULT hr = 0;
    LONG w = s.Width / 2, hh = s.Height / 2;
    RECT mid = { w / 2, 0, w / 2 + w, (LONG)s.Height };
    const bool stack = Stacked();
    if (stack) mid = { 0, hh / 2, (LONG)s.Width, hh / 2 + hh };
    auto shown = [](int v) {
        int w = v < g_n ? g_watch[v + 1] : 0;
        return g_view[w ? w - 1 : v];
    };
    for (int v = 0; v < g_views; v++) {
        RECT to = { v % 2 * w, v / 2 * hh, v % 2 * w + w, v / 2 * hh + hh };
        if (g_views == 2) {
            if (stack)
                to = { 0, v * hh, (LONG)s.Width, v * hh + hh };
            else
                to.bottom = s.Height;
            hr |= d->StretchRect(shown(v), &mid, rt, &to, D3DTEXF_NONE);
        } else
            hr |= d->StretchRect(shown(v), 0, rt, &to, D3DTEXF_LINEAR);
    }
    if (g_views == 3) {
        RECT rest = { w, hh, (LONG)s.Width, (LONG)s.Height };
        d->ColorFill(rt, &rest, 0);
    }
    return hr;
}

static void __fastcall hDrawFrame(void* t, void* e, void* rend) {
    SharpFrame();
    TurnSet();
    Falls();
    TenseLine();
    Extra(X_MUSIC, MineFrame);
    HideLine();
    static int n;
    DWORD now = GetTickCount();
    FrameLine(now);
    g_verbose = false;
    if (g_shotMs && (int)(now - g_shotFrom) >= 0 && now - g_lastShot > (DWORD)g_shotMs) {
        g_lastShot = now;
        if (g_shot) g_shotNo++;
        g_verbose = g_logFrames > 0;
        g_shot = true;
    } else
        g_shot = false;
    IDirect3DDevice9* d = Device();
    if (d) HookDevice(d);
    if (!n++) LogStack(_AddressOfReturnAddress());
    if (g_verbose) {
        Log("---- DrawFrame");
        __try {
            DumpDraw((u8*)t, (u8*)rend);
        } __except (1) { Log(" dump failed"); }
    }
    Slim(g_two, g_views);
    Poke();
    VbLine();
    AbTest();
    MeshWatch();
    u8* draw = (u8*)t;
    g_draw = draw;
    Cam cam = MainCamera(draw, g_shot);
    if (g_ab) AbFrame(cam.geom != 0);
    FlagsKeep(draw, g_mode == 1 && cam.geom);
    g_two = g_mode == 1 && cam.geom && g_n > 1 && !Paused() && !g_plain;
    g_views = g_two ? min(MAXP, max(g_n + LiveShown(), MinViews())) : 1;
    g_side = g_two ? 1 : 0;
    double a = Ms();
    g_pass = 1;
    bool mine = g_n > 1 && cam.geom, soloShot = false;
    g_oneView = g_base == 1 && mine && g_watch[1] ? g_watch[1] : g_base;
    if (mine)
        EnterView(g_two ? 1 : g_oneView);
    else if (cam.geom && g_n == 1) {
        soloShot = CornerSoloReady();
        g_liveView = soloShot;
        RedView(1);
        MapView(1);
        SoloView(true);
    }
    Relight(draw, 1);
    WipeTest();
    oDrawFrame(t, e, rend);
    if (g_two) ArmsNote(1);
    if (mine)
        LeaveView();
    else if (cam.geom && g_n == 1) {
        SoloView(false);
        MapView(0);
        RedView(0);
        g_liveView = false;
    }
    g_pass = 0;
    double b = Ms();
    g_cost[0] += b - a;
    IDirect3DSurface9 *rt = 0, *bb = 0;
    D3DSURFACE_DESC s;
    if (d && SUCCEEDED(d->GetRenderTarget(0, &rt)) && rt) {
        rt->GetDesc(&s);
        d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb);
        if (g_shot) {
            Log("target %p %ux%u fmt %d ms %d, backbuffer %p, camera %s", rt, s.Width, s.Height, s.Format, s.MultiSampleType, bb,
                cam.geom ? "yes" : "no");
        }
        if (g_n == 1) CornerSolo(d, rt, s, soloShot);
        PortDraw(draw, e, rend, d, rt, s, cam);
        if (g_two && MakeViews(d, s, g_views)) {
            HRESULT hr = d->StretchRect(rt, 0, g_view[0], 0, D3DTEXF_NONE);
            float keep[12];
            bool have = false;
            g_verbose = false;
            b = Ms();
            for (int v = 1; v < g_views; v++) {
                // dead: he is shown somebody else's view
                const bool pane = v == 3 && LiveShown(),
                           floor = CornerReady() && (LiveShown() ? pane : v == g_views - 1),  // for the map in the corner
                    live = pane || floor;
                if (!live && g_watch[v % g_n + 1]) continue;
                Cam c2 = MainCamera(draw, false);
                if (c2.geom != cam.geom || !CamerasReady(draw)) {
                    static int no;
                    if (no++ < 20) Log("view %d: camera %p not ready (was %p), old picture stays", v + 1, c2.geom, cam.geom);
                    continue;
                }
                float* rec = (float*)(c2.entry + 0x48);
                if (c2.entry != cam.entry) {
                    static int nw;
                    if (nw++ < 20) Log("view %d: new camera record %p (was %p)", v + 1, c2.entry, cam.entry);
                    cam.entry = c2.entry;
                    have = false;
                }
                if (!have) {
                    memcpy(keep, rec, sizeof keep);
                    have = true;
                }
                // more views than players (views= in the ini) only to measure speed
                g_side = v % g_n + 1;
                if (P[g_side].own)
                    memcpy(rec, g_side == 1 ? keep : P[g_side].xf, sizeof keep);
                else {
                    memcpy(rec, keep, sizeof keep);
                    Turn(rec);
                }
                g_turn = P[g_side].own ? 0 : cam.geom;
                FlagsBack(draw, v + 1);
                g_pass = v + 1;
                g_liveView = live;
                EnterView(g_side);
                Relight(draw, v + 1);
                WipeTest();
                oDrawFrame(t, e, rend);
                if (!live) ArmsNote(g_side);
                LeaveView();
                g_liveView = false;
                g_pass = 0;
                if (floor)
                    CornerTake(d, rt, s);
                else if (!pane || !CornerWaits())
                    hr |= d->StretchRect(rt, 0, g_view[v], 0, D3DTEXF_NONE);
            }
            CleanLate(draw);
            ArmsBack();
            g_side = 0;
            g_turn = 0;
            g_cost[1] += Ms() - b;
            if (have && MainCamera(draw, false).entry == cam.entry) memcpy(cam.entry + 0x48, keep, sizeof keep);
            if (g_shot && g_viewPics)
                for (int v = 0; v < g_views; v++) {
                    char tag[8];
                    sprintf_s(tag, "view%d", v + 1);
                    SaveSurf(g_view[v], tag);
                }
            hr |= PutViews(d, rt, s);
            if (g_shot || FAILED(hr)) Log("several views: %lx", hr);
            g_twice++;
        }
        Overlay(d, rt, s.Width, s.Height);
        if (g_plain && --g_plain == 0) {
            g_shotNo--;
            SaveSurf(rt, "plain");
            g_shotNo++;
        } else if (g_shot && g_two && g_compare)
            g_plain = 4;
        if (g_shot && cam.geom && g_frame > 60 && (g_n > 1 || !SpawnAfter())) {
            SaveSurf(rt, "target");
            g_saved = true;
            static int got;
            if (++got == Ini("shots", 4)) Log("DONE");
        }
        if (bb) bb->Release();
        rt->Release();
    }
    if (g_shot && !oScPresent) {
        g_shot = false;
        g_shotNo++;
    }
    g_verbose = false;
    Extra(X_SHAKE, [](int, int) { ShakeFrame(); });
    PoolFrame();
    InterlockedIncrement(&g_frame);
}
