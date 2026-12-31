// The real 47 on the page with the colours (report 283: "is there no way to do the model turnaround in the menu?"). While that
// page is open in a mission, the level is drawn once more with a camera that goes round the player whose colours are chosen;
// only his own parts are drawn (hSuitParts), with an even light. The picture is kept, and the frame that was there is put back.
static struct {
    IDirect3DTexture9* tex;
    IDirect3DSurface9* keep;
    int w, h;
    LONG drawn;
    bool bad;
} g_port;

static float g_portTurn;
static DWORD g_portHeld;  // when somebody last turned him by hand

static void PortTurn(float by) { g_portTurn += by, g_portHeld = GetTickCount(); }

static float PortFront(const float* x) { return atan2f(-x[0], -x[2]); }

static void FlagsBack(u8* draw, int view);  // draw.h

static void PortDrop() {
    if (g_port.tex) g_port.tex->Release();
    if (g_port.keep) g_port.keep->Release();
    memset(&g_port, 0, sizeof g_port);
    g_port.drawn = -100;
}

static bool PortFresh() { return g_port.tex && g_frame - g_port.drawn < 3; }

static IDirect3DTexture9* PortTex() { return g_port.tex; }

// the share of its height that shows: the main menu has black bars above and below
static float PortHigh() { return !g_mission && !g_n ? .75f : 1; }

static bool PortRoom(IDirect3DDevice9* d, const D3DSURFACE_DESC& s) {
    if (g_port.tex && g_port.w == (int)s.Width && g_port.h == (int)s.Height) return true;
    if (g_port.bad) return false;
    PortDrop();
    if (FAILED(d->CreateTexture(s.Width, s.Height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &g_port.tex, 0)) ||
        FAILED(d->CreateRenderTarget(s.Width, s.Height, s.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &g_port.keep, 0))) {
        PortDrop();
        g_port.bad = true;
        Log("portrait: no room for the picture");
        return false;
    }
    g_port.w = s.Width, g_port.h = s.Height;
    return true;
}

static void PortDraw(u8* draw, void* e, void* rend, IDirect3DDevice9* d, IDirect3DSurface9* rt, const D3DSURFACE_DESC& s,
                     const Cam& cam) {
    static const int on = Ini("portrait", 1);
    static float away = 400;
    static const float see = (float)Ini("portsee", 103);
    const int who = g_suitOf;
    if (!on || g_naming != -4 || g_two || who < 1 || !cam.geom || !CamerasReady(draw)) return;
    // in the main menu: the 47 who lies in the church, seen from above, so that he stands
    const bool menu = !g_mission && !g_n;
    u8* const he = menu ? g_menu47 && g_frame - g_menu47At < 5 ? *(u8**)(g_menu47 + 0x60) : 0 : who <= g_n ? P[who].geom : 0;
    if (!he) return;
    u8* c = menu ? (u8*)cam.geom : g_n == 1 ? SoloCam() ? *(u8**)(SoloCam() + 0x24) : 0 : g_cam ? CamGeom() : 0;
    if (!c || c != cam.geom || !PortRoom(d, s) || FAILED(d->StretchRect(rt, 0, g_port.keep, 0, D3DTEXF_NONE))) return;
    float at[3], keep[12];
    WorldPos(he, at);
    static DWORD was;
    const DWORD now = GetTickCount();
    static LONG last;
    static int whose;
    if (g_frame - last > 5 || whose != who) {  // the page has just been opened: from the front
        float x[12];
        GetXf(he, x);
        g_portTurn = (menu ? 0 : PortFront(x)) - .5f, g_portHeld = 0;
    }
    last = g_frame, whose = who;
    if (now - g_portHeld > 2500) g_portTurn += min(100UL, now - was) * .0007f;
    static const int still = Ini("portstill", -1);
    if (still >= 0) g_portTurn = still / 57.3f;
    was = now;
    const float a = g_portTurn, back[3] = { sinf(a), 0, cosf(a) };
    // measured: the rows are forward, up and up x forward
    float xf[12] = {
        -back[0], 0, -back[2], 0, 1, 0, -back[2], 0, back[0], at[0] + back[0] * away, at[1] + 96, at[2] + back[2] * away
    };
    if (menu) {
        // measured in the church: his head points along x, his middle is there
        const float b[3] = { 0, cosf(a), sinf(a) };
        const float w[12] = {
            0, -b[1], -b[2], 1, 0, 0, 0, b[2], -b[1], at[0] - 5, at[1] + 100 + b[1] * away, at[2] - 1 + b[2] * away
        };
        memcpy(xf, w, sizeof w);
    }
    float* rec = (float*)(cam.entry + 0x48);
    memcpy(keep, rec, sizeof keep);
    memcpy(g_portXf, xf, sizeof xf);
    FlagsBack(draw, 2);
    g_pass = 2;
    g_side = g_n > 1 ? who : 0;
    if (g_n > 1) EnterView(who), P[who].geom[0x104C] = 0, P[who].geom[0x104B] = 1;
    float lens[6];
    memcpy(lens, c + 0x3C, sizeof lens);
    *(float*)(c + 0x40) = 2 * atanf((menu ? see / .75f : see) / away * s.Width / s.Height);
    *(u32*)(c + 0x2C) |= 2;
    memcpy(rec, xf, sizeof xf);
    g_portCam = cam.geom;
    g_portDrew = 0;
    // what is to be drawn is found as for his own view; only the drawing itself looks from the other side
    if (P[who].own && who > 1) g_turn = cam.geom;
    Relight(draw, 2);
    oDrawFrame(draw, e, rend);
    g_portCam = 0;
    g_turn = 0;
    memcpy(c + 0x3C, lens, sizeof lens);
    *(u32*)(c + 0x2C) |= 2;
    if (g_n > 1)
        LeaveView();
    else
        Planes(c);
    g_side = 0, g_pass = 0;
    if (MainCamera(draw, false).entry == cam.entry) memcpy(rec, keep, sizeof keep);
    // Something of the level may stand between them, or the camera in a wall: nearer then, and past that side quickly
    static bool near_;
    const bool seen = g_portDrew > 0;
    if (!seen) {
        if (near_) g_portTurn += .12f;
        away = 150, near_ = true;
    } else
        near_ = false, away += (400 - away) * .02f;
    IDirect3DSurface9* to = 0;
    HRESULT r = !seen ? 0 : g_port.tex->GetSurfaceLevel(0, &to);
    if (seen && SUCCEEDED(r)) r = d->StretchRect(rt, 0, to, 0, D3DTEXF_NONE), to->Release();
    static LONG saw;
    if (seen) saw = g_frame;
    if (SUCCEEDED(r) && g_frame - saw < 100) g_port.drawn = g_frame;
    if (g_shot && Ini("portsave", 0)) SaveSurf(rt, "portrait");
    d->StretchRect(g_port.keep, 0, rt, 0, D3DTEXF_NONE);
    static DWORD told;
    if (Ini("portlog", 0) && now - told > 700) {
        float x[12];
        GetXf(he, x);
        told = now;
        Log("portrait: turn %.2f, away %.0f, parts %d; he %.2f %.2f %.2f / %.2f %.2f %.2f / %.2f %.2f %.2f", g_portTurn, away,
            g_portDrew, x[0], x[1], x[2], x[3], x[4], x[5], x[6], x[7], x[8]);
    }
    static int said;
    if (said++ < 3) {
        Log("portrait: player %d at %.0f %.0f %.0f, lens %.2f %.2f %.2f %.2f %.2f %.2f, result %lx", who, at[0], at[1], at[2],
            lens[0], lens[1], lens[2], lens[3], lens[4], lens[5], r);
        Log("portrait: camera was at %.0f %.0f %.0f, %.2f %.2f %.2f / %.2f %.2f %.2f / %.2f %.2f %.2f", keep[9], keep[10],
            keep[11], keep[0], keep[1], keep[2], keep[3], keep[4], keep[5], keep[6], keep[7], keep[8]);
    }
}
