// The scopes of our own upgrades have marks of their own (drafts approved by the owner on 29 December): "Scope" 1 three posts
// and a red dot, 2 a scale with figures, 3 a broken red ring and the distance, "Night-vision scope" an arrow head and a rubber
// eyepiece.
// The tube, the glass, sway and zoom stay the game's. Its own lines (`aim` in scopes.inc) are left out while ours are drawn,
// never one without the other: ReticleHide says so for each view while the game draws it, ReticleText draws ours on the same
// picture. reticle=0: the game's lines as before. All sizes are those of the draft: the glass reaches from the middle to 327.
static struct {
    LONG hid;  // the picture in which the game's lines were left out last
    LONG first;  // and the first of them: the game's scope is drawn one picture later than its lines (report 278)
    DWORD at;  // the distance: when it was measured, in metres; below 0: nothing there
    float far_;
    int was;
    float open;  // the opening (MaskOpen, camera.h)
    bool tells;  // the scope has a distance of its own
    LONG tube;  // the picture in which something of the scope itself was drawn
    LONG part;  // or any part of it, its lines too
    LONG rubber, arch;  // the picture in which the eyepiece was drawn; in which a sight with an arched opening was
} g_ret[MAXP + 1];

static LONG g_retAlive = -100;  // the last picture in which ours could be drawn

static int ReticleOf(int v) {  // 0 none, 1 to 3 the steps of "Scope", 4 night vision
    static const bool on = Ini("reticle", 1) != 0;
    if (!on || v < 1 || v > g_n || !HudNew()) return 0;
    return HandStep(v, PLUS_NIGHT) ? 4 : HandStep(v, PLUS_SCOPE);
}

static int ReticleView() { return g_n > 1 ? g_camOf : 1; }  // whose view the game draws

static bool ReticleHide() {  // the game is about to draw what one aims with
    const int v = ReticleView();
    if (!ReticleOf(v) || !(Covered() || g_frame - g_retAlive <= 3)) return false;
    if (g_frame - g_ret[v].hid > 1) g_ret[v].first = g_frame;
    g_ret[v].hid = g_frame;
    if (u8* const m = MaskCam()) {
        g_ret[v].open = MaskOpen(m);
        g_ret[v].tells = *(u32*)(m + 0x190) && !strcmp(GeomName(*(u8**)(m + 0x190)), "Scope_Custom_SniperRifle_01");
    }
    return true;
}

static bool ReticleArch(int v) { return g_frame - g_ret[v].arch <= 1; }

static bool ReticleHid() { return g_frame == g_ret[ReticleView()].hid; }  // the cross of this view was left out just now

// How far away is what he aims at? As the game's better binoculars measure it (guide: ZHM3OverlayCameraClass::UpdateDigits and
// ZCAMERA::GetScreenSelect; PC 0x5E2A80, 0x4E3DF0): from 25 before the camera, mask 0x12, himself left out.
static float ReticleFar(int v) {
    const float* c = CamXf(v);
    Line l;
    memset(&l, 0, sizeof l);
    ((void(__fastcall*)(void*, void*))0x4283F0)(&l, 0);
    for (int k = 0; k < 3; k++) l.from[k] = c[9 + k] + c[k] * 25, l.dir[k] = c[k] * 30000;
    ((u8*)&l)[0x64] = 0;
    u8* const base = *(u8**)((u8*)P[v].geom + 4);
    const bool solid = (*(u32*)(base + 0x3C) & 2) != 0;
    typedef void(__fastcall * Control)(void*, void*, u32, u32);
    if (solid) ((Control)0x434030)(base, 0, 0, 2);
    u8* const root = RootGroup();
    const bool hit = ((bool(__fastcall*)(void*, void*, Line*, int, u32, int, int, int))(*(void***)root)[0x264 / 4])(
        root, 0, &l, 0, 0x12, -1, 1, 1);
    if (solid) ((Control)0x434030)(base, 0, 2, 0);
    if (!hit) return -1;
    const float d[3] = { l.hit[0] - c[9], l.hit[1] - c[10], l.hit[2] - c[11] };
    return sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / 100;
}

struct Reticle {  // lines with soft edges around the middle of a glass; f: dots of the screen for one of the draft
    float x, y, f;
    D3DCOLOR c;
    bool glow;  // the pass before the black lines: a little light beside them, so that they are seen on dark ground

    void Quad(const float (*p)[2], const float* a) const {
        for (int k : { 0, 1, 2, 2, 1, 3 }) {
            const u32 s = (u32)((c >> 24) * a[k]), g = (u32)((c & 255) * a[k]);
            const D3DCOLOR to = glow ? 0xFF000000 | g << 16 | g << 8 | g : s << 24 | (c & 0xFFFFFF);
            g_vert.push_back({ p[k][0] - .5f, p[k][1] - .5f, 0, 1, to, 0, 0 });
        }
    }

    // the part between two lines beside each other: b and e across (dots), each with how solid it is
    void Band(const float* p, const float* q, const float* n, float b, float sb, float e, float se) const {
        const float to[4][2] = { { p[0] + n[0] * b, p[1] + n[1] * b },
                                 { q[0] + n[0] * b, q[1] + n[1] * b },
                                 { p[0] + n[0] * e, p[1] + n[1] * e },
                                 { q[0] + n[0] * e, q[1] + n[1] * e } };
        const float a[4] = { sb, sb, se, se };
        Quad(to, a);
    }

    void Line_(float x0, float y0, float x1, float y1, float wide) const {
        const float p[2] = { x + x0 * f, y + y0 * f }, q[2] = { x + x1 * f, y + y1 * f };
        const float l = max(hypotf(q[0] - p[0], q[1] - p[1]), 1e-3f), n[2] = { (p[1] - q[1]) / l, (q[0] - p[0]) / l };
        const float half = wide * f / 2, full = min(1.0f, half * 2), in = max(0.0f, half - .5f), soft = glow ? 4 * f + .5f : 1;
        Band(p, q, n, -in - soft, 0, -in, full);
        if (in > 0) Band(p, q, n, -in, full, in, full);
        Band(p, q, n, in, full, in + soft, 0);
    }

    void Box(float x0, float y0, float x1, float y1) const {  // a line along its longer side
        if (x1 - x0 > y1 - y0)
            Line_(x0, (y0 + y1) / 2, x1, (y0 + y1) / 2, y1 - y0);
        else
            Line_((x0 + x1) / 2, y0, (x0 + x1) / 2, y1, x1 - x0);
    }

    void Arc(float r, float from, float to, float wide) const {  // degrees; wide 0: a dot of that size
        const int n = max(12, (int)(fabsf(to - from) / 4));
        const float half = wide * f / 2, in = wide ? max(0.0f, half - .5f) : 0;
        for (int k = 0; k < n; k++) {
            const float a = (from + (to - from) * k / n) * .01745329f, b = (from + (to - from) * (k + 1) / n) * .01745329f;
            const float u[2] = { cosf(a), sinf(a) }, w[2] = { cosf(b), sinf(b) };
            auto ring = [&](float r0, float s0, float r1, float s1) {
                const float p[4][2] = { { x + u[0] * r0, y + u[1] * r0 },
                                        { x + w[0] * r0, y + w[1] * r0 },
                                        { x + u[0] * r1, y + u[1] * r1 },
                                        { x + w[0] * r1, y + w[1] * r1 } };
                const float s[4] = { s0, s0, s1, s1 };
                Quad(p, s);
            };
            const float m = r * f;
            if (!wide)
                ring(0, 1, max(0.0f, m - .5f), 1), ring(max(0.0f, m - .5f), 1, m + .5f, 0);
            else
                ring(m - in - 1, 0, m - in, 1), ring(m - in, 1, m + in, 1), ring(m + in, 1, m + in + 1, 0);
        }
    }

    void Text(float mx, float my, float high, const char* t) const {  // the middle of capital letters `high` high
        if (glow) return;
        void* const o = OvFont(F_MENU);
        const Glyph* const h = o ? GlyphOf(o, 'H') : 0;
        if (!h || !h->size[1]) return;
        const float s = high * f / h->size[1];
        OvLetters(F_MENU, x + mx * f - OvWidth(F_MENU, t, s) / 2, y + (my - high / 2) * f, s, t, c);
        OvTex(0);
    }
};

static void ReticleBlack(const Reticle& r, int kind) {
    const float END = r.glow ? 300.0f : 326.0f;  // no light on the tube
    if (kind == 1) {
        for (int a : { -1, 1 }) r.Line_(a * 103.0f, 0, a * END, 0, 12), r.Line_(a * 95.0f, 0, a * 104.0f, 0, 6);
        r.Line_(0, 103, 0, END, 12), r.Line_(0, 95, 0, 104, 6);
        r.Box(-100, -1, -9, 1), r.Box(9, -1, 100, 1), r.Box(-1, 9, 1, 100), r.Box(-1, -END, 1, -9);
    } else if (kind == 2) {
        for (int a : { -1, 1 }) {
            r.Line_(a * 215.0f, 0, a * END, 0, 10), r.Line_(0, a * 215.0f, 0, a * END, 10);
            r.Line_(a * 14.0f, 0, a * 215.0f, 0, 2), r.Line_(0, a * 14.0f, 0, a * 215.0f, 2);
            for (int i = 1; i < 9; i++) {
                const float h = i % 2 ? 6.0f : 11.0f, at = a * i * 25.0f;
                r.Line_(at, -h, at, h, 2.6f), r.Line_(-h, at, h, at, 2.6f);
            }
        }
        for (int i = 2; i < 9; i += 2) {
            const char t[2] = { (char)('0' + i), 0 };
            for (int a : { -1, 1 }) r.Text(a * i * 25.0f, 25, 13, t);
            r.Text(24, i * 25.0f, 13, t);
        }
    } else if (kind == 3)
        for (int a : { -1, 1 }) {
            r.Line_(a * 190.0f, 0, a * END, 0, 7), r.Line_(0, a * 190.0f, 0, a * END, 7);
            r.Line_(a * 62.0f, 0, a * 190.0f, 0, 2), r.Line_(0, a * 62.0f, 0, a * 190.0f, 2);
            for (int i = 3; i < 8; i++) r.Line_(a * i * 25.0f, i % 2 ? -9.0f : -5.0f, a * i * 25.0f, i % 2 ? 9.0f : 5.0f, 2.4f);
        }
}

static void ReticleLight(const Reticle& r, int kind) {
    if (kind == 1)
        r.Arc(3.6f, 0, 360, 0);
    else if (kind == 2)
        r.Box(-9, -1.2f, 9, 1.2f), r.Box(-1.2f, -9, 1.2f, 9);
    else if (kind == 3) {
        for (int a : { 20, 110, 200, 290 }) r.Arc(50, (float)a, a + 50.0f, 3);
        r.Arc(3.2f, 0, 360, 0);
    } else {
        for (int a : { -1, 1 }) {
            r.Line_(0, 3, a * 13.0f, 24, 4), r.Line_(a * 95.0f, 0, a * 175.0f, 0, 2.6f);
            for (int q : { 95, 135, 175 }) r.Line_((float)a * q, -8, (float)a * q, 8, 2.6f);
        }
        r.Line_(0, 60, 0, 120, 2.4f);
    }
}

// The rubber eyepiece: round the glass, darker than the tube, with 84 ribs
static void ReticleRubber(const Reticle& r) {
    static const float AT[7] = { 1.12f, 1.19f, 1.25f, 1.31f, 1.37f, 1.43f, 1.49f };
    const float glass = 327 * r.f;
    for (int pass = 0; pass < 2; pass++) {
        const int n = pass ? 84 * 4 : 96;
        for (int k = 0; k < n; k++) {
            const float t[2] = { k * 6.2831853f / n, (k + 1) * 6.2831853f / n };
            for (int s = 0; s < 6; s++) {
                float p[4][2], a[4];
                for (int q = 0; q < 4; q++) {
                    const float o = AT[s + q / 2], z = expf(-powf((o - 1.307f) / .11f, 4)), w = t[q % 2];
                    p[q][0] = r.x + cosf(w) * o * glass, p[q][1] = r.y + sinf(w) * o * glass;
                    a[q] = s + q / 2 == 0 || s + q / 2 == 6 ? 0 : z * (pass ? (.5f + .5f * cosf(w * 84)) * .1f : .6f);
                }
                Reticle c = r;
                c.c = pass ? 0xFFFFFFFF : 0xFF000000;
                c.Quad(p, a);
            }
        }
    }
    Reticle line = r;  // the edge where glass and rubber meet
    line.c = 0x18FFFFFF;
    line.Arc(327 * 1.146f, 0, 360, 5);
}

// The eyepiece lies under the display, so it is drawn when the game begins with that (scopes.h), on the picture of one view: `w`
// and `h` are the whole of it, also if only half is shown later.
static bool ReticleRing(float w, float h, std::vector<Vert>& to) {
    const int v = ReticleView();
    auto& q = g_ret[v];
    if (q.rubber == g_frame || ReticleOf(v) != 4) return false;
    q.rubber = g_frame;
    const u8* const c = ScopeCam();
    const float* const port = c && *(u32*)(c + 0x2C) & 0x20 ? (float*)(c + 0x164) : 0;
    const float o = port && port[2] > .05f && port[3] > .05f ? min(port[2] * w, port[3] * h) / 2 : q.open * w / 2;
    if (o < 1) return false;
    const Reticle r = { w / 2, h / 2, o / 327, 0xFF000000, false };
    to.swap(g_vert);
    ReticleRubber(r);
    to.swap(g_vert);
    return true;
}

static void ReticleText(int W, int H) {
    g_retAlive = g_frame;
    for (int v = 1; v <= g_n; v++) {
        const int who = g_watch[v] ? g_watch[v] : v;  // who is out sees with the eyes of another
        auto& q = g_ret[who];
        // Only together with the scope: the game asks for its lines a picture before and after it as well, so they hung in the
        // blur while it was put away. A scope of which nothing is known: from the second picture on.
        const bool there = q.tube == g_frame || (q.tube - q.first < 0 && g_frame - q.first > 2);
        const int kind = g_frame - q.hid <= 1 && there && !HasMap(v) ? ReticleOf(who) : 0;
        if (who == v && kind != q.was) Log("reticle: player %d, marks %d instead of %d", v, kind, q.was), q.was = kind;
        if (!kind) continue;
        const RECT part = PartOf(v, W, H);
        const float w = (float)(part.right - part.left), h = (float)(part.bottom - part.top);
        // the picture behind the glass lies 3 or 4 dots beside the middle, the game's lines and dot do not
        float x = 0, y = 0, o = 0;
        if (!GlassOf(who, w, h, x, y, o))
            o = q.open > 0 ? q.open * w * (g_two && g_views == 2 && !Stacked() ? 1 : .5f) : min(w * .5f, h * .48f);
        Reticle r = { part.left + w / 2, part.top + h / 2, o / 327, 0xFF000000, false };
        OvFlush();
        OvTex(0);
        g_ovDev->SetScissorRect(&part);
        g_ovDev->SetRenderState(D3DRS_SCISSORTESTENABLE, 1);
        if (kind < 4) {
            r.glow = true, r.c = 0xFF3F3F3F;
            ReticleBlack(r, kind);
            g_ovDev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_MAX);
            OvFlush();
            g_ovDev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
            r.glow = false, r.c = 0xF8000000;
            ReticleBlack(r, kind);
        } else if (q.rubber != g_frame)
            ReticleRubber(r);
        r.c = kind == 4 ? 0xFFBEFFC8 : 0xFFE82218;
        ReticleLight(r, kind);
        if (HandStep(who, PLUS_SCOPE) == 3 && !q.tells) {
            if (GetTickCount() - q.at > 100) q.at = GetTickCount(), q.far_ = ReticleFar(who);
            char t[16];
            if (q.far_ < 0)
                strcpy_s(t, "---");
            else
                sprintf_s(t, "%.0f M", q.far_);
            r.Text(112, 52, 17, t);
        }
        OvFlush();
        g_ovDev->SetRenderState(D3DRS_SCISSORTESTENABLE, 0);
    }
}
