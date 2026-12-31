// A camera, scope and weapon box per player; SwitchTo.

// ---- a camera per player ----
// 47's camera is one event object (47+0xB50) with eight camera modes of fixed size hanging off it. The game object always holds
// the contents of the player whose turn it is; the others' are kept in P[].cam. SwitchTo changes the turn: who "the current 47"
// is, whose controller is read, whose camera is in place.
static const struct {
    u32 at, size;
} MODES[] = { { 0x9C, 0x84 }, { 0xA0, 0x24 },  { 0xA4, 0x1D0 }, { 0xA8, 0x64 },
              { 0xAC, 0x38 }, { 0xB0, 0x1D0 }, { 0xB4, 0xD4 },  { 0xB8, 0x80 } };

// g_camOf: whose contents are in the game object
static const u32 CAM_FROM = 0x28, CAM_SIZE = 0x14C;
static u8* g_cam;
static int g_camOf = 1;

static u32 CamCopy(u8* buf, bool save) {
    u32 n = 0;
    auto move = [&](u8* at, u32 size) {
        if (save)
            memcpy(buf + n, at, size);
        else
            memcpy(at, buf + n, size);
        n += size;
    };
    move(g_cam + CAM_FROM, CAM_SIZE - CAM_FROM);
    for (auto& m : MODES) {
        u8* o = *(u8**)(g_cam + m.at);
        if (o) move(o, m.size);
    }
    // the camera object itself (guide: ZCAMERA): first person flag,
    u8* c = *(u8**)(g_cam + 0x24);
    u32& f = *(u32*)(c + 0x2C);
    u32 first = f & 0x1000000;
    move((u8*)&first, 4);
    if (!save) f = (f & ~0x1000000) | first;
    // perspective, field of view, near, far; the room it is in
    move(c + 0x3C, 0x18);
    move(c + 0x15C, 4);
    move(c + 0x180, 4);
    return n;
}

static u8* CamGeom() { return *(u8**)(g_cam + 0x24); }

// 47's camera when he plays alone: nothing is swapped then and g_cam stays empty
static u8* SoloCam() {
    u8* c = g_n == 1 && !g_cam && P[1].geom ? *(u8**)(P[1].geom + 0xB50) : 0;
    return c && Readable(c, 0xD4) && WordAt(c) == 0x78C99C ? c : 0;
}

// The mode a player's camera is in (guide: ZHM3Camera; 1 over the shoulder, 2 his own eyes, 3 scope, 4 keyhole, 5 out of a
// closet,
// 9 binoculars). All 47s share one camera object, which holds the values of g_camOf; what the others have is put away in
// P[].cam, which begins at CAM_FROM.
static int CamMode(int i) {
    if (i < 1 || i > MAXP || !P[i].geom) return 0;
    if (g_cam && i != g_camOf && P[i].own) return *(int*)(P[i].cam + 0xD0 - CAM_FROM);
    u8* const c = g_cam ? g_cam : *(u8**)(P[i].geom + 0xB50);
    return c && Readable(c, 0xD4) ? *(int*)(c + 0xD0) : 0;
}

static u8* BotCam() { return g_cam ? g_cam : g_want == 1 ? SoloCam() : 0; }  // for the test bot; it leaves g_cam as it is

// Option "Field of view", as in the guide's port (fieldofviewsdl.cpp): only what 47 sees over his shoulder (camera mode 1) and
// through his own eyes (2); scopes, binoculars, keyholes, closets and conversations set their own. The game's usual angle is 1.5
// (86 degrees across the whole picture); the option says how wide that one becomes, and every other angle grows in proportion.
static float FovBy(int who) {
    static const float FOVS[] = { 0, 70, 80, 90, 95, 100, 105, 110 };
    const int k = OptNum(O_FOV);
    if (k < 1 || k > 7) return 1;
    const int mode = CamMode(who);
    if (mode != 1 && mode != 2) return 1;
    return tanf(FOVS[k] * 3.14159265f / 360) / tanf(.75f);
}

static void GetXf(u8* geom, float* x) { GetXf(geom, x, x + 9); }

static void SetXf(u8* geom, float* x) {
    typedef void(__fastcall * F)(void*, void*, float*, float*);
    (*(F**)geom)[0x9C / 4](geom, 0, x, x + 9);
}

// up to date matrix and position of a player's camera
static float* CamXf(int who) {
    if (g_cam && who == g_camOf) GetXf(CamGeom(), P[who].xf);
    if (u8* c = SoloCam()) GetXf(*(u8**)(c + 0x24), P[who].xf);
    return P[who].xf;
}

// Where something lies seen from a player's camera. The rows of the matrix are the camera's own axes: along the view, up, right
// (observed: the player himself is always at 287, -5, -15).
static void FromCamera(int i, const float* d, float& front, float& right, float& up) {
    float* c = CamXf(i);
    front = d[0] * c[0] + d[1] * c[1] + d[2] * c[2];
    up = d[0] * c[3] + d[1] * c[4] + d[2] * c[5];
    right = d[0] * c[6] + d[1] * c[7] + d[2] * c[8];
}

// The display keeps one weapon box and one crosshair (guide: ZOSD, ZWeaponDisplay). Their values are exchanged with the current
// player, so the game's own code fills in his. Only the text objects are shared: BoxTexts.
static int g_boxType[MAXP + 1];  // kind of item named in his box

static u8* Osd() {
    u8* g = GameData();
    return g ? *(u8**)(g + 0xA4C) : 0;
}

static u8* Off(u8* osd, int menu) {
    u8* m = *(u8**)(osd + menu);
    return m ? m + 0x4B : 0;
}

static void BoxCopy(u8* b, bool save) {
    // draw crosshair, draw box, hide crosshair, carries something else, symbol height, symbol; crosshair picture; name fading;
    // bullets, spare, shown, bullets shown
    static const struct {
        short at, n;
        bool wd;
    } F[] = { { 0x14, 1, 0 }, { 0x1A, 1, 0 },   { 0x1F, 1, 0 },  { 0xA0, 1, 0 }, { 0x90, 4, 0 },
              { 0xA4, 4, 0 }, { 0x654, 32, 0 }, { 0x6C, 20, 1 }, { 0x98, 16, 1 } };

    u8* o = Osd();
    u8* wd = o ? *(u8**)(o + 0x9C) : 0;
    if (!wd) return;
    u8* gui = *(u8**)(GameData() + 0xA50);
    u8* inv = gui ? *(u8**)(gui + 0x5C) : 0;
    if (inv) {
        if (save)
            memcpy(b + 80, inv + 0x194, 4);
        else
            memcpy(inv + 0x194, b + 80, 4);
    }
    // while he looks through a scope: interface, inventory and the small menus are off, only health is shown
    u8* off[] = { gui ? gui + 0x4D : 0, gui ? gui + 0x4E : 0, o + 0x20, Off(o, 0x1C0), Off(o, 0x1D4), Off(o, 0x1E8) };
    for (int k = 0; k < 6; k++)
        if (off[k]) {
            if (save)
                b[84 + k] = *off[k];
            else
                *off[k] = b[84 + k];
        }
    // what "draw" takes out next
    for (auto& f : F) {
        u8* q = (f.wd ? wd : o) + f.at;
        if (save)
            memcpy(b, q, f.n);
        else
            memcpy(q, b, f.n);
        b += f.n;
    }
}

// 0x26: the fibre wire, as the game does it
static void EmptyBox(u8* b) {
    BoxCopy(b, true);
    b[0] = b[2] = b[3] = 0;
    b[1] = 1;
    *(int*)(b + 8) = 18;
    memset(b + 44, 0, 20);
    *(int*)(b + 64) = *(int*)(b + 68) = -1;
    memset(b + 72, 0, 8);
    *(int*)(b + 80) = 0x26;
    memset(b + 84, 0, 6);
}

// Scope, binoculars, keyhole and wardrobe: one mask camera for everybody (guide: ZHM3OverlayCameraClass, camera+0xBC). Its state
// goes with the player; in a view it is switched on (+0x2C, 0x20) only if that player looks through it.
static u8* MaskCam() {
    u8* c = g_cam ? g_cam : SoloCam();
    return c ? *(u8**)(c + 0xBC) : 0;
}

static void MaskCopy(Player& p, bool save) {
    static const struct {
        int at, n;
    } F[] = { { 0x190, 0x14 }, { 0x1C8, 0xC }, { 0x1D8, 0x50 } };

    u8* geom = CamGeom();
    float *fov = (float*)(geom + 0x40), *nr = (float*)(geom + 0x4C);
    // the picture's frame: black bars during a conversation, only for him who talks
    u32 *type = (u32*)(geom + 0x1C), *port = (u32*)(geom + 0x164);
    if (save) {
        p.frame[0] = *type;
        memcpy(p.frame + 1, port, 20);
    } else if (p.lens[0] && (*type != p.frame[0] || memcmp(port, p.frame + 1, 20))) {
        *type = p.frame[0];
        memcpy(port, p.frame + 1, 20);
        *(u32*)(geom + 0x2C) |= 2;
    }
    // 2: work the projection out again
    if (save) {
        p.lens[0] = *fov;
        p.lens[1] = *nr;
    } else if (p.lens[0] && (*fov != p.lens[0] || *nr != p.lens[1])) {
        *fov = p.lens[0];
        *nr = p.lens[1];
        *(u32*)(geom + 0x2C) |= 2;
    }
    u8 *m = MaskCam(), *b = p.mask;
    if (m)
        for (auto& f : F) {
            if (save)
                memcpy(b, m + f.at, f.n);
            else
                memcpy(m + f.at, b, f.n);
            b += f.n;
        }
}

static u8* ScopeCam();
static bool ShapesOn();
static bool Stacked();
static float g_maskBlack[2];  // how far the mask's own black reaches from the middle, in halves of the width; 0: far enough

static const struct {
    const char* name;
    float w, h, z;  // the opening: half as wide, half as high, how far behind the middle
    float bw, bh, bz;  // its black, the same way
} SCOPE_FIT[] = {

#include "scopefit.inc"
};

// The game sizes masks by the width of the picture: angle +0x40, eye at +0x198 (m_fOverlayDistance, -495), a scope (type 1) moves
// 25 nearer (UpdateOverlayEaseIn). So a view that is lower or narrower than a whole screen cuts off a scope or the binoculars
// (2).
// There the eye goes back until as much of the opening is seen as on a screen of 16:9. What is seen of an opening is its half
// size / (eye + place); all numbers are those of the level files and of the camera. How much further away. Not where a second
// camera shows the enlarged picture: its place is fixed.
static float MaskFit(u8* m) {
    g_maskBlack[0] = g_maskBlack[1] = 0;
    const float w = (float)ScreenW(), h = (float)ScreenH();
    const float angle = *(float*)(m + 0x40), t = tanf(angle / 2);
    const int type = *(int*)(m + 0x1D8);
    const bool half = g_two && g_views == 2, second = ScopeCam() && *(u32*)(ScopeCam() + 0x2C) & 0x20;
    if (w < 1 || h < 1 || !(angle > .1f && angle < 3) || (type != 2 && (type != 1 || second)) || !ShapesOn()) return 0;
    const char* name = GeomName(*(u8**)(m + 0x190));
    for (auto& f : SCOPE_FIT) {
        if (strcmp(f.name, name)) continue;
        const float eye = fabsf(*(float*)(m + 0x198)) - (type == 1 ? 25 : 0), from = eye + f.z;
        const float seenX = half && !Stacked() ? t / 2 : t, seenY = t * h / w * (half && Stacked() ? .5f : 1);
        const float x = min(f.w * 1.02f / from, t), y = min(f.h * 1.02f / from, t * 9 / 16);  // and a little of the rim
        const float to = max(1.0f, max(x / seenX, y / seenY)) * from - f.z;
        if (to <= eye + .5f) return 0;
        g_maskBlack[0] = f.bw * .95f / (to + f.bz) / t, g_maskBlack[1] = f.bh * .95f / (to + f.bz) / t;
        static const bool tell = Ini("scopelog", 0) != 0;
        static int said;
        if (tell && said++ % 120 == 0) Log("scope: '%s' seen from %.1f instead of %.1f", name, to, eye);
        return to - eye;
    }
    return 0;
}

// How large the opening of the scope is in the view being drawn: from the middle, in halves of the (whole) width; 0: not known
static float MaskOpen(u8* m) {
    const char* name = m && *(u32*)(m + 0x190) ? GeomName(*(u8**)(m + 0x190)) : "";
    const float t = m ? tanf(*(float*)(m + 0x40) / 2) : 0, black[2] = { g_maskBlack[0], g_maskBlack[1] };
    for (auto& f : SCOPE_FIT) {
        if (!(t > .05f) || strcmp(f.name, name)) continue;
        const float* at = (float*)(m + 0x198);  // the eye; a shot throws it back, looking through it draws it near
        const float eye = fabsf(at[0] + at[1] + at[2]) + MaskFit(m);
        g_maskBlack[0] = black[0], g_maskBlack[1] = black[1];
        return f.w / max(eye + f.z, 1.0f) / t;
    }
    return 0;
}

typedef void(__fastcall* MaskUpdate_t)(void*, void*);
static MaskUpdate_t oMaskUpdate;

// with several players it runs before each view (MaskView)
static void __fastcall hMaskUpdate(void* t, void* e) {
    if (g_n > 1) return;
    float& away = *(float*)((u8*)t + 0x198);
    const float was = away;
    if (*(u32*)((u8*)t + 0x190)) away -= MaskFit((u8*)t);
    oMaskUpdate(t, e);
    away = was;
}

// The game takes the mask camera out of the window's list when one player puts his scope away. With several players it stays
// there: another may still be looking, and
// taking it out and putting it back within one frame leaves it without a drawing number (crash at 0x4B0267). Bit 0x20 decides
// whether it is drawn.
static void __fastcall hMaskOut(void* win, void*, void* cam, u32 view) {
    if (g_n < 2) ((void(__fastcall*)(void*, void*, void*, u32))(*(u32**)win)[0x9C / 4])(win, 0, cam, view);
}

static void* g_digits[2];
static u8* g_maskLast;

static void Digits(u8* m, bool on) {  // distance and zoom numbers: drawn without a visibility check, two at most
    for (int k = 0; k < 2; k++) {
        if (g_digits[k]) {
            ((bool(__fastcall*)(void*, void*, void*))(*(u32**)m)[0x228 / 4])(m, 0, g_digits[k]);
            g_digits[k] = 0;
        }
        u8* geom = on ? *(u8**)(m + 0x1E8 + k * 4) : 0;
        if (geom) {
            g_digits[k] = *(void**)(geom + 4);
            ((void(__fastcall*)(void*, void*, void*))(*(u32**)m)[0x224 / 4])(m, 0, g_digits[k]);
        }
    }
}

extern bool g_liveView;  // livemap.h

static bool MaskView(int side) {  // side 0: after the view
    u8* m = g_cam ? MaskCam() : 0;
    if (!m || !oMaskUpdate) return false;
    u32& f = *(u32*)(m + 0x2C);
    bool on = side && *(u32*)(m + 0x190) && !g_liveView;  // not over the live map in the fourth view
    if (g_maskLast != m) {
        g_maskLast = m;
        g_digits[0] = g_digits[1] = 0;
    } else
        Digits(m, false);
    // on again after the view if anybody uses it, so that the next frame prepares it
    if (!on) {
        bool any = *(u32*)(m + 0x190) != 0;
        for (int i = 1; i <= g_n && !side; i++)
            if (i != g_camOf && *(u32*)P[i].mask) any = true;
        f = !side && any ? f | 0x20 : f & ~0x20u;
        return false;
    }
    // AddCamera: nothing happens if it is there already
    f |= 0x20;
    void* win = Drawer();
    ((void(__fastcall*)(void*, void*, void*, u32, float))(*(u32**)win)[0x90 / 4])(win, 0, m, 0, 1200.0f);
    void* group = *(void**)(m + 0x190);
    ((void(__fastcall*)(void*, void*, u32))(*(u32**)m)[0x244 / 4])(m, 0, RefOf(group));
    Digits(m, true);
    float& away = *(float*)(m + 0x198);
    const float was = away;
    away -= MaskFit(m);
    oMaskUpdate(m, 0);
    away = was;
    return true;
}

// Some rifles show the enlarged picture through a second camera in the middle (guide: ZHM3CameraScope, "USECENTER"; camera+0xC0),
// and blur what is around it (the inventory's filter set, mode object+0x7C).
// Camera, zoom, place in the picture and blur go with the player; the blur is worked out again before each view, but only while
// somebody aims like that.
static u8* ScopeCam() {
    u8* c = g_cam ? g_cam : SoloCam();
    return c ? *(u8**)(c + 0xC0) : 0;
}

static float LensOf(int v) {  // his camera's angle; alone nobody else keeps it
    u8* c = SoloCam();
    return c ? *(float*)(*(u8**)(c + 0x24) + 0x40) : P[v].lens[0];
}

static void ScopeCopy(Player& p, bool save) {
    u8* c = ScopeCam();
    if (!c) return;
    u32& f = *(u32*)(c + 0x2C);
    u8* b = p.scope;
    auto move = [&](int at, int n) {
        if (save)
            memcpy(b, c + at, n);
        else
            memcpy(c + at, b, n);
        b += n;
    };
    move(0x3C, 0x18);
    move(0x164, 0x14);
    if (save) {
        p.scopeOn = f & 0x20;
        if (p.scopeOn) GetXf(c, p.scopeXf);
    } else {
        f = (f & ~0x20u) | p.scopeOn | 2;
        if (p.scopeOn) SetXf(c, p.scopeXf);
    }
}

// Where something lies in a player's picture: -1 to 1 from the middle, to the right and up. Seen through a second camera (above)
// it lies elsewhere: tags and marks hung beside the one they belong to, so the scope showed a name and nobody under it.
// What such a scope does not show is put far outside: no name, and an arrow at the edge for marks.
static void Spot(int v, float f, float rt, float up, float w, float h, float& nx, float& ny) {
    // of two views only half of the picture is shown: measured on the whole, then on what is shown
    Player& p = P[v];
    const float lens = LensOf(v);
    float half = tanf(Wider(lens > 0.01f && lens < 3 ? lens : 1.0f, v) / 2);
    const bool two = g_two && g_views == 2;
    float cutX = two && !Stacked() ? 2.0f : 1, cutY = Stacked() ? 2.0f : 1;
    w *= cutX;
    h *= cutY;

    struct Cut {
        float &x, &y, a, b;

        ~Cut() {
            x *= a;
            y *= b;
        }
    } cut = { nx, ny, cutX, cutY };

    nx = rt / f / half;
    ny = up / f / half * w / h;
    u8* c = ScopeCam();
    if (!c) return;
    bool live = v == g_camOf || SoloCam();
    if (!(live ? *(u32*)(c + 0x2C) & 0x20 : p.scopeOn)) return;
    float fov = *(float*)(live ? c + 0x40 : p.scope + 4), *port = (float*)(live ? c + 0x164 : p.scope + 0x18);
    if (!(fov > .001f && fov < 3 && port[2] > .05f && port[3] > .05f)) return;
    half = tanf(fov / 2);
    float x = rt / f / half * port[2], y = up / f / half * port[2] * w / h, r = min(port[2] * w, port[3] * h) / h;
    nx = 2 * port[0] + port[2] - 1 + x;
    ny = 1 - 2 * port[1] - port[3] + y;
    if (x * x * w * w / h / h + y * y > r * r) nx = x * 99, ny = y * 99;
}

// The glass of such a scope in a view w wide and h high: how far from the middle, and its radius
static bool GlassOf(int v, float w, float h, float& x, float& y, float& r) {
    u8* c = ScopeCam();
    const bool live = v == g_camOf || SoloCam();
    if (!c || !(live ? *(u32*)(c + 0x2C) & 0x20 : P[v].scopeOn)) return false;
    const float* port = (float*)(live ? c + 0x164 : P[v].scope + 0x18);
    if (!(port[2] > .05f && port[3] > .05f)) return false;
    if (g_two && g_views == 2) (Stacked() ? h : w) *= 2;
    x = (2 * port[0] + port[2] - 1) * w / 2, y = (2 * port[1] + port[3] - 1) * h / 2;
    r = min(port[2] * w, port[3] * h) / 2;
    return true;
}

static u8* g_blur;  // the filter set, from whoever aims like that in this level (a player who never did has none)

// always: work it out even if the strength is already right (the game itself just set it to 0)
static void Blur(bool on, bool always) {
    // +0x34: how strong it is now
    u8* set = g_blur;
    if (!set || !*(u32*)(set + 0x60)) return;
    float v = on ? 1.0f : 0.0f;
    if (!always && *(float*)(set + 0x34) == v) return;
    // message "ForceUpdatePostFilter"
    ((void(__fastcall*)(void*, void*, float*))0x535340)(set, 0, &v);
    u8* geom = GeomOf(*(u32*)(set + 0x60));
    u32 id = *(unsigned short*)0x99EDAC;
    if (geom && id) ((int(__fastcall*)(void*, void*, u32, void*, void*))(*(u32**)geom)[0x120 / 4])(geom, 0, id, 0, 0);
}

static void ScopeView(int side) {  // side 0: after the views
    u8* c = g_cam ? ScopeCam() : 0;
    if (!c) return;
    bool mine = (*(u32*)(c + 0x2C) & 0x20) != 0, any = mine;
    for (int i = 1; i <= g_n; i++)
        if (i != g_camOf && P[i].scopeOn) any = true;
    if (mine) {
        u8* m = *(u8**)(g_cam + 0x9C);
        if (m && *(u8**)(m + 0x7C)) g_blur = *(u8**)(m + 0x7C);
    }
    static bool was;
    if (!any && !was) return;
    was = any;
    Blur(side ? mine : any, !any);
}

// The red picture of a dying 47 (guide: ZPostFilterAnimEvent, 47+0x1414): the event sends two strengths (+0x30, +0x5C) with the
// message UpdatePostFilter to the filter all views share (+0x88). Only player 1 has such an event (it is found by name when the
// level loads); the others borrow it (dying.h).
static bool Red(int i) {
    u8* g = P[i].geom;
    return g[0x1418] && (g[0x13F4] || (*(u32*)(g + 0x3D8) & 0x40000));
}

// side 0: after the view. Only while somebody is dying; other uses of the filter (waking up in the last mission) stay in every
// view
extern bool g_liveView;  // a picture of the map, not of somebody's eyes (draw.h)

static void RedView(int side) {
    static u8* off;
    static float keep[2];
    u8* a = g_n > 1 || (g_n == 1 && (!Opt(O_RED) || off || g_liveView)) ? *(u8**)(P[1].geom + 0x1414) : 0;
    bool any = false;
    for (int i = 1; i <= g_n; i++) any |= Red(i);
    if (a != off && off) off = 0;
    bool hide = a && any && side && (!Red(side) || !Opt(O_RED) || g_liveView);
    if (!a || hide == (off != 0)) return;
    float *x = (float*)(a + 0x30), *y = (float*)(a + 0x5C);
    if (hide) {
        keep[0] = *x;
        keep[1] = *y;
        *x = *y = 0;
        off = a;
    } else {
        *x = keep[0];
        *y = keep[1];
        off = 0;
    }
    u8* geom = *(u32*)(a + 0x88) ? GeomOf(*(u32*)(a + 0x88)) : 0;
    u32 set = *(unsigned short*)0x99ED70, now = *(unsigned short*)0x99EDAC;
    if (!geom || !set || !now) return;
    auto send = [&](u32 id, void* data) {
        ((int(__fastcall*)(void*, void*, u32, void*, void*))(*(u32**)geom)[0x120 / 4])(geom, 0, id, data, 0);
    };
    send(set, x);
    send(set, y);
    send(now, 0);
    if (g_shot) Log("  red picture %s for the view of p%d (%.2f %.2f)", hide ? "off" : "on again", side, keep[0], keep[1]);
}

// Two syringes of each kind for a mission are counted in the level (guide: m_iSyringeUsed_HeartAttack, _Poison, _Anastetic; PC
// game data +0xA48, +0x2FC), so four players shared them. Now everybody has his own two. syringes=0: shared.
static u32 g_syringe[MAXP + 1][3];
static u8* g_syringeOf;

static void Syringes(int was, int who) {
    static int own = Ini("syringes", 1);
    u8* lc = *(u8**)(GameData() + 0xA48);
    if (!own || !lc) return;
    u32* at = (u32*)(lc + 0x2FC);
    if (lc != g_syringeOf) {
        g_syringeOf = lc;
        for (int i = 0; i <= MAXP; i++) memcpy(g_syringe[i], at, 12);
        return;
    }
    memcpy(g_syringe[was], at, 12);
    memcpy(at, g_syringe[who], 12);
}

// for a save, and back: the level itself only holds those of whoever's turn it is (saves.h, always player 1)
static void SyringesKeep(int i, u32* to) {
    u8* lc = *(u8**)(GameData() + 0xA48);
    if (lc) memcpy(to, i == g_player || lc != g_syringeOf ? (u32*)(lc + 0x2FC) : g_syringe[i], 12);
}

static void SyringesBack(const u32* from) {  // his turn
    u8* lc = *(u8**)(GameData() + 0xA48);
    if (lc && lc == g_syringeOf) memcpy(lc + 0x2FC, from, 12);
}

// how many people he has put to sleep with a syringe
static int Drugged(int i) {
    u8* lc = *(u8**)(GameData() + 0xA48);
    if (!lc || lc != g_syringeOf) return 0;
    return max(0, 2 - (int)(i == g_player ? *(u32*)(lc + 0x304) : g_syringe[i][2]));
}

static void ArmsUse(int who);  // arms.h

static int SwitchTo(int who) {  // returns whose turn it was
    int was = g_player;
    if (who == was) return was;
    if (was >= 1 && was <= g_n && who >= 1 && who <= g_n) {
        BoxCopy(P[was].box, true);
        BoxCopy(P[who].box, false);
        Syringes(was, who);
        // What a 47 climbs is one value for the whole game (guide: ZHM3MovementGuideTools::m_pActiveGuide and m_pPreviousGuide,
        // PC 0x9AFB24 and 28; g_SuperDuperInputVect behind it), and "is there one that is a pipe" is all his code asks (PC
        // 0x6251F0): as soon as one player climbed a pipe, all the others were put on it.
        static u32* const G = (u32*)0x9AFB24;
        memcpy(P[was].guide, G, 16);
        memcpy(G, P[who].guide, 16);
        // Where the room he is in was last looked up is one place for all (guide: ZHitman3::UpdateClearance, vLastPosition; PC
        // 0x5F4420, 0x9AF8F8): looked up again after 50 units, so somebody who walked close to another player kept his old room,
        // and with it the wrong answer to "may he be here?".
        static float* const Z = (float*)0x9AF8F8;
        memcpy(P[was].zoneAt, Z, 12);
        memcpy(Z, P[who].zoneAt, 12);
        // How fast he looks round while zoomed in (guide: g_fZoomInputScale, hm3camerascope.cpp; PC 0x801B20: 1, and 0.5 to 0.2
        // in a scope) and "was he on the net of paths a moment ago?" (guide: ZHitman3::SetGroupPos, static bInsidePathfinderInfo;
        // PC 0x800A2F, 1 = yes) are one value each for all: whoever used a scope slowed everybody down,
        // and of two players who walk at once the second was not looked up any more, so scripts sent guards to a place where he
        // had been. zoomown=0, netown=0: as before.
        static float* const T = (float*)0x801B20;
        static u8* const N = (u8*)0x800A2F;
        P[was].zoomTurn = *T;
        *T = P[who].zoomTurn > 0 ? P[who].zoomTurn : 1;
        P[was].offNet = !*N;
        *N = !P[who].offNet;
    }
    g_player = who;
    Current() = { P[who].geom, P[who].ref };
    if (g_slot0 && Slot0()) Slot0() = P[who].geom;
    if (P[who].own && g_camOf != who) {
        u8* geom = CamGeom();
        GetXf(geom, P[g_camOf].xf);
        MaskCopy(P[g_camOf], true);
        ScopeCopy(P[g_camOf], true);
        CamCopy(P[g_camOf].cam, true);
        CamCopy(P[who].cam, false);
        MaskCopy(P[who], false);
        ScopeCopy(P[who], false);
        SetXf(geom, P[who].xf);
        g_camOf = who;
    }
    FilmTurn(who);
    ArmsUse(who);
    return was;
}

static void StartCam(int who) {  // he starts with a copy of player 1's camera, moved to him
    g_cam = *(u8**)(P[1].geom + 0xB50);
    Player& p = P[who];
    if (!g_cam || *(u32*)g_cam != 0x78C99C || !CamGeom()) {
        Log("camera object is not the expected kind, not shared out");
        g_cam = 0;
        return;
    }
    P[1].own = true;
    memcpy(p.xf, CamXf(1), sizeof p.xf);
    float a[3], b[3];
    WorldPos(P[1].geom, a);
    WorldPos(p.geom, b);
    for (int i = 0; i < 3; i++) p.xf[9 + i] += b[i] - a[i];
    // m_rFollowGeom
    u32 n = CamCopy(p.cam, true);
    int set = 0;
    for (u32 o = 0x34; o <= 0x3C; o += 4) {
        u32* f = (u32*)(p.cam + o - CAM_FROM);
        if (*f == P[1].ref) {
            *f = p.ref;
            set++;
        }
    }
    // not looking through anything
    g_blur = 0;
    ScopeCopy(p, true);
    p.scopeOn = 0;
    memcpy(p.scopeXf, p.xf, sizeof p.xf);
    MaskCopy(p, true);
    memset(p.mask, 0, 0x14);
    memset(p.mask + 0x14, 0, 0x10);
    p.own = true;
    Log("player %d has his own camera: %lu bytes, mode %d, follows him in %d fields", who, n, *(int*)(g_cam + 0xD0), set);
}

static void UiSwap(int who);
int g_uiOf = 1;
// ZHitman3 slot 0x15C; ZHM3Camera slot 0x6C; both every frame
typedef void(__fastcall* Update_t)(void*, void*);
static Update_t oUpdate, oCamUpdate;

static void __fastcall hCamUpdate(void* t, void* e) {
    // A scope sways when it is swung about: with a stick beyond 0.7, with the mouse above 20 steps a frame (guide:
    // ZHM3CameraScope::UpdatePerturbation; PC 0x5E5070, only reader of these two). A controller is handed over as a mouse and
    // never got there. sway=0: as before.
    auto swing = [](int i) {
        Pad& p = PadOf(i);
        if (!p.on) return;
        bool far_ = fabsf(p.rx) > 0.7f || fabsf(p.ry) > 0.7f;
        if (far_ || i > 1) *(float*)0x9AFB2C = *(float*)0x9AFB30 = far_ ? 100.0f : 0.0f;
    };
    auto tell = [&](int i) {  // test
        static int log = Ini("swaylog", 0);
        static DWORD at;
        if (!log || *(int*)((u8*)t + 0xD0) != 3 || GetTickCount() - at <= 300) return;
        at = GetTickCount();
        u8* c = *(u8**)((u8*)t + 0x9C);
        Log("sway: player %d, stick %.2f %.2f, sways %.4f", i, PadOf(i).rx, PadOf(i).ry,
            c && Readable(c, 0x80) ? *(float*)(c + 0x58) : -1);
    };
    const bool first = t && t == (g_cam ? g_cam : SoloCam());
    if (g_n > 0 && first) swing(g_base);
    oCamUpdate(t, e);
    if (g_n > 0 && first) tell(g_base);
    if (!g_cam || t != g_cam || g_player != g_base) return;
    // his own display while somebody reads the map: "is the map open" kept the others from putting scope and binoculars away
    for (int i = 1; i <= g_n; i++)
        if (i != g_base && P[i].own) {
            SwitchTo(i);
            swing(i);
            int ui = g_uiOf;
            if (g_mapOf) UiSwap(i);
            oCamUpdate(t, e);
            tell(i);
            if (g_uiOf != ui) UiSwap(ui);
            SwitchTo(g_base);
        }
}
