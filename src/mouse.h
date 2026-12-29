// The mouse on our own pages (options, loadout, pause, "Mission failed"). The game's windows are enlarged around the middle of
// the screen, so hMouse (display.h) keeps the pointer in the part of its plane that is seen then, and hSprites enlarges what is
// drawn of it. Our pages are as wide as the screen: there the pointer could not leave the place of the game's window and stood
// somewhere else than it was seen (report 144). While one of them is open it has the whole screen, the game's arrow is put
// away, ours is drawn on top, and the game's window below gets neither pointer nor clicks. mousewide=0: as before.
// g_naming: this page is open. The game gets no buttons meanwhile
static const int OWNMENU = -5, LOADOUT = -6, PAUSEPAGE = -7, LISTEN = -8;
static bool g_mouseFull;  // the pointer is ours
static u8* g_mouseOf;  // the window system this holds for: each level has its own
static DWORD g_mouseMoved;  // when somebody moved it last
static u32 g_mouseSteps;  // how often it has moved

// While player 1 uses his controller the mouse rests: no pointer, and nothing is chosen by it (report 150). A clear movement, a
// click or a key brings it back (HandKeys, hud.h). mouserests=0: never, 2: also in tests
static bool MouseRests() {
    static const int how = Ini("mouserests", 1);
    if (how == 2) return true;
    return how && !g_bot && !g_mouseTest.on && g_dev[1] >= 0 && HandOf(1) != 0;
}

static bool MouseHere() { return g_windows && (g_mouseTest.on || KeysHere()) && !MouseRests(); }

// where something of the game's plane is seen on the screen, or the other way round
static void MousePlane(float* at, bool seen) {
    const float k = MenuUp() ? UiScale() : 1;
    const int* s = (int*)(Sys() + 0x84);
    if (k <= 1) return;
    for (int i = 0; i < 2; i++) {
        const float m = s[i] / 2.0f, c = i ? m + MenuHangs() * (m - m / k) : m;
        at[i] = seen ? m + (at[i] - c) * k : c + (at[i] - m) / k;
    }
}

static void MouseAt(float* at) {  // on the screen, also while the game has it
    at[0] = *(float*)(g_windows + 0x60), at[1] = *(float*)(g_windows + 0x64);
    if (!g_mouseFull) MousePlane(at, true);
}

static void MouseGo(float x, float y) {
    float* at = (float*)(g_windows + 0x60);
    const int* s = (int*)(Sys() + 0x84);
    x = max(0.0f, min(s[0] - 1.0f, x)), y = max(0.0f, min(s[1] - 1.0f, y));
    if (x != at[0] || y != at[1]) g_mouseMoved = GetTickCount(), g_mouseSteps++;
    at[0] = x, at[1] = y;
}

// from hMouse: true, it was for us. by: the caller; UpdateMouse adds the way of the hand to the place it had
static bool MouseOurs(void* t, const float* v, u32 by) {
    if (!g_mouseFull || t != g_windows || !v) return false;
    float q[2] = { v[0], v[1] };
    if (by == 0x55210A) {  // as fast as over the enlarged windows
        const float* at = (float*)(g_windows + 0x60);
        const float k = MenuUp() ? max(1.0f, UiScale()) : 1;
        for (int i = 0; i < 2; i++) q[i] = at[i] + (v[i] - at[i]) * k;
    } else
        MousePlane(q, true);
    MouseGo(q[0], q[1]);
    return true;
}

static void MouseAway() {  // the game's arrow, out of sight
    float far_[3] = { -20000, -20000, 1 };
    if (u8* arrow = GeomOf(*(u32*)(g_windows + 0x5C)))
        ((void(__fastcall*)(void*, void*, float*))(*(void***)arrow)[0x90 / 4])(arrow, 0, far_);
}

static void MouseFrame() {  // once a frame, after our pages
    static int on = Ini("mousewide", 1);
    if (g_mouseOf != g_windows) g_mouseOf = g_windows, g_mouseFull = false;
    if (!g_windows || !on) return;
    // +0x78: the place its arrow was put to last. -2 is ours for "away", so the next real movement brings it back
    if (MouseRests() && !g_mouseFull && *(float*)(g_windows + 0x78) != -2) MouseAway(), *(float*)(g_windows + 0x78) = -2;
    const bool page = (g_naming == OWNMENU || g_naming == LOADOUT || g_naming == PAUSEPAGE || g_naming == -4 || g_naming == -2 ||
                       g_naming == LISTEN || g_naming == ASKPADS || g_naming > 0) &&
                      !g_nameEnds;
    // the button that closed the page is not for the game's window either
    const bool want = page || (g_mouseFull && g_windows[0x1DD]);
    if (want == g_mouseFull) return;
    float* at = (float*)(g_windows + 0x60);
    MousePlane(at, want);
    g_mouseFull = want;
    if (want) {
        const int* s = (int*)(Sys() + 0x84);
        for (int i = 0; i < 2; i++) at[i] = max(0.0f, min(s[i] - 1.0f, at[i]));
        g_mouseMoved = 0;
        MouseAway();
    }
    *(float*)(g_windows + 0x78) = -1;  // the place its arrow was put to last: it is put there again
    g_windows[0x1E1] = 1;  // it looks what lies under the pointer, also when it stands still
    static int said;
    if (said++ < 12) Log("mouse: %s, at %.0f %.0f", want ? "ours" : "the game's", at[0], at[1]);
}

// test: ownmousex, ownmousey (with mousetest=1): moved there, clicks once after four seconds
static void MouseAim(DWORD open) {
    static const int x = Ini("ownmousex", 0), y = Ini("ownmousey", 0);
    if (!x || open < 1500 || open > 4300) return;
    g_mouseTest.on = true, g_mouseTest.to[0] = (float)x, g_mouseTest.to[1] = (float)y;
    g_mouseTest.down = open > 4000 && open < 4150;
}

static bool MouseStep(u32& known) {  // moved since the page asked last
    const bool is = known != g_mouseSteps;
    known = g_mouseSteps;
    return is;
}

static void MouseArrow(const float* at, int H) {
    IDirect3DTexture9* t = Sign(415);  // 22 of its 128 x 64 dots are the arrow, its tip is at 1, 2
    if (!t) return;
    const float m = max(1.0f, H / 720.0f), a = floorf(at[0] - m), b = floorf(at[1] - 2 * m);
    OvTex(t);
    OvQuad(a, b, a + 22 * m, b + 22 * m, 0, 0, 22 / 128.0f, 22 / 64.0f, 0xFFFFFFFF);
}

static void MouseDraw(int H, bool always) {
    if (MouseHere() && g_mouseFull && (always || (g_mouseMoved && GetTickCount() - g_mouseMoved < 4000)))
        MouseArrow((float*)(g_windows + 0x60), H);
}

static struct {
    float at[4];
    LONG drawn;
} g_foot;

static void FootWords(const Pop& p, float mid, const char* t, int H) {
    const float wide = p.put(14, mid, t, FootOver() ? 0xFFFFD060 : C_WHITE, 0, F_MENU);
    const float at[4] = { p.X(4), p.Y(mid - 11), p.X(24 + wide), p.Y(mid + 11) };
    memcpy(g_foot.at, at, sizeof at);
    g_foot.drawn = g_frame;
    MouseDraw(H, false);
}

static bool FootOver() {
    if (!MouseHere() || !g_mouseFull || g_frame - g_foot.drawn > 2) return false;
    const float *at = (float*)(g_windows + 0x60), *f = g_foot.at;
    return at[0] >= f[0] && at[0] < f[2] && at[1] >= f[1] && at[1] < f[3];
}

static bool FootDown() { return FootOver() && g_windows[0x1DD]; }

static bool WinAsks();  // windows.h

typedef u32(__fastcall* MouseUpdate_t)(void*, void*);
static MouseUpdate_t oMouseUpdate;

static u32 __fastcall hMouseUpdate(void* t, void* e) {
    u8* w = (u8*)t;
    if (g_mouseTest.on && w == g_windows) {  // only in tests: a hand that moves the mouse
        float at[2] = { *(float*)(w + 0x60), *(float*)(w + 0x64) };
        if (!g_mouseFull) MousePlane(at, true);
        const float speed = *(float*)(w + 0x80), k = MenuUp() ? max(1.0f, UiScale()) : 1;
        for (int i = 0; i < 2 && speed > 0; i++)
            *(float*)(w + 0x70 + 4 * i) = max(-60.0f, min(60.0f, g_mouseTest.to[i] - at[i])) / (speed * k);
        w[0x1DD] = g_mouseTest.down;
    }
    if (w == g_windows) {
        g_mouseWay += (fabsf(*(float*)(w + 0x70)) + fabsf(*(float*)(w + 0x74))) * fabsf(*(float*)(w + 0x80));
        if (MouseRests()) *(float*)(w + 0x70) = *(float*)(w + 0x74) = 0, w[0x1E1] = w[0x1DD] = 0;
    }
    // The game chooses what lies under the pointer as soon as a window opens. A question may come up with "Yes" just there, and
    // a second click would answer it: in one of those the pointer counts from when it is moved.
    if (w == g_windows && !g_mouseFull && w[0x1E1] && !*(float*)(w + 0x70) && !*(float*)(w + 0x74) && WinAsks()) w[0x1E1] = 0;
    return oMouseUpdate(t, e);
}

static void MapPointer(bool on) {  // "mouse active" (guide: ZWINDOWS::m_bMouseActive)
    if (g_windows) g_windows[0x1DE] = on;
}

static void MouseHook() {
    if (Ini("mousewide", 1) || Ini("mousetest", 0))
        oMouseUpdate = (MouseUpdate_t)PatchSlot((void**)(0x77C484 + 0x2A4), (void*)hMouseUpdate);
}
