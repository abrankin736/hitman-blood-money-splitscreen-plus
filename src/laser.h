// Laser sights (guide: ZLaserAim; PC table 0x79BCF4: add 0x651AC0, draw 0x651B10, "where is the dot" 0x651600). The level has one
// object with one list of dots. It is drawn and emptied by the first view, so the others had no dot (and with a laser
// the game hides the crosshair), and a gun with a laser is fired at dot number 0 of that list (0x630800), the left one of a pair
// at number 1: with several players that was somebody else's. Here everybody has his own dots; those of the others are shown
// where they have landed.
static struct Dots {
    float a[2][6], at[2][3];
    int n;
    LONG frame;
    bool off;
} g_dots[MAXP + 1];

static u8* g_laser;
static const float NO_DOT = 1.0e38f;

static bool DotThere(const float* p) { return fabsf(p[0]) < 1e30f; }

static void LaserForget() {
    g_laser = 0;
    memset(g_dots, 0, sizeof g_dots);
    for (auto& d : g_dots)
        for (auto& p : d.at) p[0] = p[1] = p[2] = NO_DOT;
}

static void __fastcall hDotAdd(u8* t, void* e, float* from, float* to) {
    int i = g_n > 1 ? IndexOf(Current().ptr) : 0;
    if (!i) {
        ((void(__fastcall*)(void*, void*, float*, float*))0x651AC0)(t, 0, from, to);
        return;
    }
    g_laser = t;
    Dots& d = g_dots[i];
    if (d.frame != g_frame) d.frame = g_frame, d.n = 0;
    if (d.n < 2) {
        memcpy(d.a[d.n], from, 12);
        memcpy(d.a[d.n] + 3, to, 12);
        d.n++;
    }
}

static bool __fastcall hDotAt(u8* t, void* e, float* out, int k) {
    int i = g_n > 1 ? IndexOf(Current().ptr) : 0;
    bool r = ((bool(__fastcall*)(void*, void*, float*, int))0x651600)(t, 0, out, k);
    if (!i || k < 0 || k > 1) return r;
    float was[3];
    memcpy(was, out, 12);
    bool had = r;
    memcpy(out, g_dots[i].at[k], 12);
    r = DotThere(out);
    static int all = Ini("aimlog", 0);
    if (all) {
        float* q = *(float**)(P[i].geom + 0x814);
        Log("dot: p%d fires at dot %d %s %.0f %.0f %.0f, what lies under the middle is %.0f away from it", i, k,
            r ? "at" : "missing", out[0], out[1], out[2], q && r ? Gap(q + 11, out) : -1);
    }
    static int said;
    if (said < 20 && (had != r || (r && Gap(was, out) > 5))) {
        said++;
        Log("laser: player %d fires at his own dot %d at %.0f %.0f %.0f; the shared one was at %.0f %.0f %.0f", i, k, out[0],
            out[1], out[2], had ? was[0] : 0, had ? was[1] : 0, had ? was[2] : 0);
    }
    return r;
}

// at the end of his turn: "aiming, but not possible now", said anew every frame by whoever holds a laser
static void LaserTurn(int i) {
    if (g_laser && g_n > 1) g_dots[i].off = g_laser[0x10] != 0;
}

// aimlog=300 (tests): how far from the middle of the view, in degrees, the gun points and its dot lies
static void DotLog(int i, u8* t, const float* line, int n) {
    // as the game itself does it: the third axis of the camera is where he looks
    static int log = Ini("aimlog", 0);
    if (!log || !n) return;
    static DWORD at[MAXP + 1];
    DWORD now = GetTickCount();
    if (now - at[i] < (DWORD)log) return;
    at[i] = now;
    u8* p = (u8*)Current().ptr;
    u8* cam = CamGeom();
    auto local = [&](const float* w, float* o) {
        memcpy(o, w, 12);
        ((void(__fastcall*)(void*, void*, float*))0x4E5E00)(cam, 0, o);
    };
    for (int k = 0; k < n && k < 2; k++) {
        float *h = (float*)(t + 0x20 + k * 12), a[3], b[3], d[3] = {};
        local(line + k * 6, a);
        local(line + k * 6 + 3, b);
        bool hit = DotThere(h);
        if (hit) local(h, d);
        for (int m = 0; m < 3; m++) b[m] -= a[m];
        Log("dot: p%d.%d first %d state %d off %d, gun %.2f right %.2f up, dot %.2f right %.2f up, %.0f in front; muzzle %.0f right %.0f up %.0f in front of the eye",
            i, k, (int)((*(u32*)(cam + 0x2C) & 0x1000000) != 0), p ? State(p) : -1, t[0x10], atan2f(b[0], b[2]) * 57.3f,
            atan2f(b[1], b[2]) * 57.3f, hit ? atan2f(d[0], d[2]) * 57.3f : 999, hit ? atan2f(d[1], d[2]) * 57.3f : 999, d[2],
            a[0], a[1], a[2]);
    }
}

typedef u32(__fastcall* DotDraw_t)(u8*, void*, void*, void*);
static DotDraw_t oDotDraw;

static u32 __fastcall hDotDraw(u8* t, void* e, void* buf, void* space) {
    // asked several times for one view; as in the original only the first one draws
    int v = g_n > 1 ? Viewer() : 0;
    if (!v) {
        float keep[12];
        memcpy(keep, t + 0x58, sizeof keep);
        int had = min(2, *(int*)(t + 0x54));
        u32 r = oDotDraw(t, e, buf, space);
        DotLog(0, t, keep, had);
        return r;
    }
    static LONG done[MAXP + 1];
    if (done[v] == g_frame) {
        *(u32*)(t + 0x54) = 0;
        return oDotDraw(t, e, buf, space);
    }
    done[v] = g_frame;
    int n = 0, own = 0;
    float* list = (float*)(t + 0x58);
    auto fresh = [&](Dots& d) { return d.n && !d.off && g_frame - d.frame < 2; };
    if (fresh(g_dots[v]))
        for (; n < g_dots[v].n; n++) memcpy(list + n * 6, g_dots[v].a[n], 24);
    own = n;
    for (int j = 1; j <= g_n; j++)
        if (j != v && fresh(g_dots[j]))
            for (int k = 0; k < g_dots[j].n && n < 4; k++) {
                Dots& d = g_dots[j];
                if (!DotThere(d.at[k])) continue;
                float* s = d.a[k];
                float x[3] = { s[3] - s[0], s[4] - s[1], s[5] - s[2] },
                      l = sqrtf(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]) + .001f;
                for (int c = 0; c < 3; c++) {
                    list[n * 6 + c] = d.at[k][c] - x[c] / l * 8;
                    list[n * 6 + 3 + c] = d.at[k][c] + x[c] / l * 8;
                }
                n++;
            }
    *(u32*)(t + 0x54) = n;
    t[0x10] = 0;
    u32 r = oDotDraw(t, e, buf, space);
    if (own) DotLog(v, t, g_dots[v].a[0], own);
    if (own)
        for (int k = 0; k < 2; k++)
            if (k < own)
                memcpy(g_dots[v].at[k], t + 0x20 + k * 12, 12);
            else
                g_dots[v].at[k][0] = NO_DOT;
    static int said[MAXP + 1];
    if (n && said[v]++ < 3)
        Log("laser: view of player %d shows %d of his own dots and %d of others; his is at %.0f %.0f %.0f", v, own, n - own,
            g_dots[v].at[0][0] > 1e30f ? 0 : g_dots[v].at[0][0], g_dots[v].at[0][1] > 1e30f ? 0 : g_dots[v].at[0][1],
            g_dots[v].at[0][2] > 1e30f ? 0 : g_dots[v].at[0][2]);
    return r;
}

static void LaserHook() {
    LaserForget();
    void** s = (void**)(0x79BCF4 + 56 * 4);
    if ((u32)*s != 0x651B10) {
        Log("laser: code differs, left alone");
        return;
    }
    oDotDraw = (DotDraw_t)PatchSlot(s, hDotDraw);
    if (!PatchCall(0x62F5CD, 0x651AC0, (void*)hDotAdd) || !PatchCall(0x62F5E2, 0x651AC0, (void*)hDotAdd) ||
        !PatchCall(0x6308B4, 0x651600, (void*)hDotAt) || !PatchCall(0x5F72F1, 0x651600, (void*)hDotAt))
        Log("laser: calls differ");
}
