// The page round the newspaper after a mission (draft approved on 28 December; the paper itself stays the game's): the words with
// the signs of what was used last, "continue" can be clicked, the wheel zooms by the step the game has for a click, and the
// sticks move and zoom as on the consoles (guide: ZStatisticsTest; on the PC 0x65C720 only asks for keys, and a notch of the
// wheel was two parts in a hundred). This page has no letters of the menus: the words are a picture (art/newswords.py).
static const int NEWS_PIC = 427;

static struct {
    DWORD seen, born;  // when the page last asked, and first
    u8* page;
    LONG level;
    bool ready, hidden;
    float sign[4];  // where "continue" is on the screen
    float was[2][12];
} g_news;

static u8* NewsPart(int k) {
    static const char* const NAME[2] = { "PresssXToContinue", "ZoomPanIcons" };
    u8* group = GeomOf(*(u32*)(g_news.page + 0x184));
    return group ? (*(u8 * (__fastcall***)(void*, void*, const char*, int)) group)[0x1EC / 4](group, 0, NAME[k], 0) : 0;
}

static void NewsHide(bool hide) {  // the game's own words and signs
    if (hide == g_news.hidden) return;
    for (int k = 0; k < 2; k++) {
        u8* g = NewsPart(k);
        if (!g) continue;
        float away[3] = { -20000, -20000, 1 };
        if (hide)
            GetXf(g, g_news.was[k]), ((void(__fastcall*)(void*, void*, float*))(*(void***)g)[0x90 / 4])(g, 0, away);
        else
            SetXf(g, g_news.was[k]);
    }
    g_news.hidden = hide;
}

static bool NewsOn() { return HudNew() && g_news.page && g_news.level == g_changes && GetTickCount() - g_news.seen < 300; }

static bool NewsKey(int a, int b) { return KeysHere() && ((GetAsyncKeyState(a) | GetAsyncKeyState(b)) & 0x8000); }

// the step of a click (0x65D7A0), from where the last one was going
static void NewsZoom(u8* t, int way) {
    float *now = (float*)(t + 0x160), *to = (float*)(t + 0x154), *time = (float*)(t + 0x16C);
    if (*time) memcpy(now, to, 12);
    float v[3] = { now[0], now[1], now[2] * (way > 0 ? 1.15f : 1 / 1.15f) };
    ((void(__fastcall*)(void*, void*, float*))0x65CB40)(t, 0, v);
    if (v[2] != now[2]) memcpy(to, v, 12), *time = 1;
}

static u8* g_newsT;
static float* g_newsV;

static void NewsStep(int, int) {
    u8* t = g_newsT;
    float* v = g_newsV;
    auto& n = g_news;
    if (n.page != t || n.level != g_changes)
        memset(&n, 0, sizeof n), n.page = t, n.level = g_changes, n.born = GetTickCount(), g_newsClick = false;
    n.seen = GetTickCount();
    u8* sys = (*(u8 * (__fastcall***)(void*, void*)) t)[0x90 / 4](t, 0);
    if (!g_windows && Readable(sys, 0x200) && WordAt(sys) == 0x77C484) g_windows = sys;  // forgotten when the level came
    NewsHide(n.ready || GetTickCount() - n.born < 1500);  // "Press Enter" showed until ours was loaded (report 199)
    if (v[2]) NewsZoom(t, v[2] > 0 ? 1 : -1), v[2] = 0;  // wheel, cross
    for (int i = 1; i <= MAXP; i++) {
        const Pad& p = PadOf(i);
        if (!p.on) continue;
        // left moves, right zooms (report 280; the consoles have it the other way round). The size grows by (1 + v) to the power
        // of 8 a second and shrinks by (1 + v / 2) (measured, run np3: 0.3 went from one end to the other in a quarter of a
        // second); like this both ways take about one second
        if (fabsf(p.lx) > .1f) v[0] += p.lx;
        if (fabsf(p.ly) > .1f) v[1] -= p.ly;
        if (fabsf(p.ry) > .15f) v[2] += p.ry * (p.ry > 0 ? .06f : .12f);
    }
    v[0] += NewsKey(VK_RIGHT, VK_RIGHT) - NewsKey(VK_LEFT, VK_LEFT);
    v[1] += NewsKey(VK_DOWN, VK_DOWN) - NewsKey(VK_UP, VK_UP);
    v[2] += NewsKey(VK_ADD, VK_OEM_PLUS) - NewsKey(VK_SUBTRACT, VK_OEM_MINUS);
    for (int k = 0; k < 3; k++) v[k] = max(-1.0f, min(1.0f, v[k]));
    // a click on "continue" is not one on the paper: the game takes it for a drag, which does not zoom
    static bool was;
    const bool down = MouseHere() && g_windows[0x1DD];
    if (down && !was && n.hidden) {
        float at[2];
        MouseAt(at);
        if (at[0] >= n.sign[0] && at[0] < n.sign[2] && at[1] >= n.sign[1] && at[1] < n.sign[3]) g_newsClick = true;
    }
    was = down;
    if (g_newsClick) t[0x151] = 1;
}

// Test newspad=1: the left stick, then the right one, and what becomes of place and size
static void NewsPad(Pad& p) {
    static const bool on = Ini("newspad", 0) != 0;
    if (!on || !NewsOn()) return;
    const float at = (GetTickCount() - g_news.born) / 1000.0f, *now = (float*)(g_news.page + 0x160);
    static float said;
    if (at < said || at > said + .05f)
        said = at, Log("newspaper: %.1f s, seen from %.0f %.0f, size %.3f", at, now[0], now[1], now[2]);
    if (at > 3 && at < 3.4f) p.lx = 1;
    if (at > .3f && at < 1.6f) p.ry = 1;
    if (at > 1.7f && at < 3) p.ry = -1;
}

static void __fastcall hNewsInput(void* t, void* e, float* v) {
    ((void(__fastcall*)(void*, void*, float*))0x65C720)(t, e, v);
    if (!HudNew()) return;
    g_newsT = (u8*)t, g_newsV = v;
    Extra(X_NEWS, NewsStep);
}

static void NewsGone() {  // ours failed: the game's words come back
    if (g_news.page && g_news.level == g_changes) NewsHide(false);
}

// in dots of the font; art/newswords.py
static float NewsWord(int row, float x0, float wide, float x, float foot, float s, D3DCOLOR c) {
    const float D = 6, top = row * 14 * D, k = D / 1024;
    OvTex(g_newsTex);
    for (int shade = 1; shade >= 0; shade--) {
        const float o = shade * s, y1 = foot + s * .5f + o;
        OvQuad(x - s + o, y1 - 13 * s, x + (wide + 1) * s + o, y1, (x0 - 1) * k, (top + .5f * D) / 256, (x0 + wide + 1) * k,
               (top + 13.5f * D) / 256, shade ? 0xCC0E0E10 : c);
    }
    return wide * s;
}

static void NewsText(int W, int H) {
    auto& n = g_news;
    if (!NewsOn()) return;
    if (!g_newsTex || n.level != g_changes) g_newsTex = Sign(NEWS_PIC);
    n.ready = g_newsTex && ButtonsReady();
    if (!n.ready || !n.hidden) return;
    const int make = HandOf(1);
    const float u = H / 480.0f, left = floorf(W / 14.0f + 20 * H / 720.0f);  // the game's own place
    auto key = [&](int row, float x0, float wide, float x, float mid) {  // like KeyAt
        const float h = 11.2f * u, s = .59f * u, w = max(h, wide * s + h * .5f), e = h * .3f, a = mid - h / 2, b = mid + h / 2;
        ButtonCell(0, 3, x, a, x + e, b, 0xFFFFFFFF, 0, .3f);
        ButtonCell(0, 3, x + e, a, x + w - e, b, 0xFFFFFFFF, .3f, .7f);
        ButtonCell(0, 3, x + w - e, a, x + w, b, 0xFFFFFFFF, .7f, 1);
        NewsWord(row, x0, wide, x + (w - wide * s) / 2, mid + 5.75f * s, s, 0xFFFFFFFF);
        return w;
    };
    auto button = [&](int at, float x, float mid, float h) { return ButtonAt(make, at, x + h / 2, mid, h, 0xFFFFFFFF); };
    const float s = .88f * u, small_ = .76f * u, mid = H * 404 / 480.0f, low = H * 421 / 480.0f;
    float x = left;
    x += NewsWord(0, 2, 36, x, mid + 5.75f * s, s, 0xFFECF0F0) + 4.5f * u;
    x += (make ? button(4, x, mid, 13 * u) : key(1, 82, 36.1f, x, mid)) + 5 * u;
    x += NewsWord(0, 44, 78.5f, x, mid + 5.75f * s, s, 0xFFECF0F0);
    n.sign[0] = left - 4 * u, n.sign[1] = mid - 8 * u, n.sign[2] = x + 4 * u, n.sign[3] = mid + 8 * u;
    x = left;
    x += (make ? button(8, x, low, 12 * u) : key(2, 2, 31.5f, x, low)) + 4 * u;
    x += NewsWord(1, 2, 33.9f, x, low + 5.75f * small_, small_, 0xFFAAAEAE) + 13 * u;
    x += (make ? button(9, x, low, 12 * u) : key(2, 39, 39, x, low)) + 4 * u;
    NewsWord(1, 42, 33.9f, x, low + 5.75f * small_, small_, 0xFFAAAEAE);
}

static void NewsHook() {
    if (!PatchCall(0x65E08C, 0x65C720, (void*)hNewsInput)) Log("newspaper: its input is read in another way");
}
