// The screen on which a player's look is put together (rows "Colours of player 1"; issue 112): the theme, one colour for
// everything,
// or each of the fifteen parts by itself, from the list or mixed with three sliders; a look by lot, that of another player, looks
// of
// his own to keep, and one step back. Beside it a little figure that shows it at once. Stick, D-pad or arrow keys move, A or
// Enter
// opens and keeps, B or Esc goes back; the mouse points, clicks and draws the sliders. The game gets no buttons meanwhile
// (g_naming = -4).
static const int SUIT_ALL = sizeof SUITS / 3, SUIT_WIDE = 10, LOOKS_KEPT = 8;
static_assert(SUIT_ALL == 36, "four rows of nine");

enum { SP_THEME, SP_COLOUR, SP_PART, SP_LOT = SP_PART + LK_N, SP_COPY, SP_KEEP, SP_UNDO, SP_ROWS };

// places in the list of colours after the squares
enum { SPA_HUE = 100, SPA_STRONG, SPA_BRIGHT };

static int g_suitOf, g_suitRowAt, g_suitAt;
static bool g_suitIn;  // in the list of colours or themes
static LookOwn g_suitWas;

static struct {  // what the mouse can be on: rows (k), fields of the list (100 + k), the signs below (KEEP, LEAVE)
    float x0, y0, x1, y1;
    int what;
} g_suitHit[120];

static int g_suitHits;
static int g_suitWasColour;
static float g_suitHsv[3] = { 0, 1, 1 };  // hue, strength and brightness of the mixed colour, each 0 to 1
static int g_suitCopy, g_suitKeep;  // whose look is taken; which place his own is kept in
static int g_suitDrag;  // the slider the mouse holds

// how the original looks, for the figure and the small squares
static const u32 LOOK_OLD[LK_N] = { 0x1B1B1E, 0x1B1B1E, 0xD8D8D4, 0x7A1210, 0x262628, 0x18181A, 0x18181A, 0xC48C74,
                                    0x202024, 0x141416, 0xC8C8C0, 0x4868B0, 0x2A1C18, 0xA05C50, 0x4A3A34 };

static D3DCOLOR LookShown(int i, int part) {
    u32 c = LookOf(i).part[part];
    return 0xFF000000 | ((c ? c : LOOK_OLD[part]) & 0xFFFFFF);
}

static u32 HsvRgb(const float* h) {
    float c[3];
    for (int k = 0; k < 3; k++) {
        const float x = fmodf(h[0] * 6 + (k == 0 ? 0 : k == 1 ? 4 : 2), 6), a = max(0.0f, min(1.0f, fabsf(x - 3) - 1));
        c[k] = h[2] * (1 + h[1] * (a - 1)) * 255 + .5f;
    }
    return (u32)c[0] << 16 | (u32)c[1] << 8 | (u32)c[2];
}

static void RgbHsv(u32 c, float* h) {
    const float r = (c >> 16 & 255) / 255.0f, g = (c >> 8 & 255) / 255.0f, b = (c & 255) / 255.0f, top = max(r, max(g, b)),
                d = top - min(r, min(g, b));
    if (d > 0.004f) {  // grey has no hue: the one before stays
        const float x = top == r ? (g - b) / d : top == g ? (b - r) / d + 2 : (r - g) / d + 4;
        h[0] = fmodf(x / 6 + 1, 1);
    }
    h[1] = top > 0 ? d / top : 0;
    h[2] = top;
}

// Looks of his own: own1 to own8 in options.ini, the colour of the suit, the theme and the parts
static struct {
    bool is;
    int colour;
    LookOwn look;
} g_lookKept[LOOKS_KEPT];

static void KeptLoad() {
    static bool done;
    if (done) return;
    done = true;
    char p[MAX_PATH], k[12], v[260], theme[60];
    OptFile(p);
    for (int n = 0; n < LOOKS_KEPT; n++) {
        sprintf_s(k, "own%d", n + 1);
        GetPrivateProfileStringA("options", k, "", v, sizeof v, p);
        char* bar = strchr(v, '|');
        if (!bar) continue;
        *bar = 0;
        strcpy_s(theme, v);
        g_lookKept[n].is = true;
        g_lookKept[n].look.theme = ThemeNamed(theme);
        char* at = bar + 1;
        g_lookKept[n].colour = max(0, min(SUIT_ALL - 1, (int)strtol(at, &at, 10)));
        for (int& q : g_lookKept[n].look.part) {
            q = (int)strtol(at, &at, 10);
            if (q < 0 || (q > SUIT_ALL && (u32)q >> 24 != 1)) q = 0;
        }
    }
}

static void KeptSave(int n) {
    char p[MAX_PATH], k[12], v[260];
    OptFile(p);
    const auto& q = g_lookKept[n];
    sprintf_s(k, "own%d", n + 1);
    int len = sprintf_s(v, "%s|%d", q.look.theme ? THEMES[q.look.theme].name : "", q.colour);
    for (int c : q.look.part) len += sprintf_s(v + len, sizeof v - len, " %d", c);
    WritePrivateProfileStringA("options", k, v, p);
}

// the last looks, for "Undo"
static struct {
    int who, colour;
    LookOwn look;
} g_suitPast[16];

static int g_suitPastN;

static void SuitRemember(int who, int colour, const LookOwn& look) {
    if (g_suitPastN == 16) memmove(g_suitPast, g_suitPast + 1, sizeof *g_suitPast * --g_suitPastN);
    g_suitPast[g_suitPastN++] = { who, colour, look };
}

static bool SuitCanUndo() {
    for (int k = 0; k < g_suitPastN; k++)
        if (g_suitPast[k].who == g_suitOf) return true;
    return false;
}

static void SuitSet(int colour, const LookOwn& look) {
    g_lookOwn[g_suitOf] = look;
    LookSave(g_suitOf);
    OptSet(O_SUIT + g_suitOf - 1, colour);
    Log("suits: player %d now: %s", g_suitOf, LookWord(g_suitOf));
}

// A look by lot (issue 79): one hue, a second one that goes with it, and light or dark cloth; skin, eyes and lips stay
static LookOwn SuitLot() {
    auto any = [] { return (float)(rand() % 1000) / 1000; };
    auto mix = [](float h, float s, float v) {
        const float q[3] = { fmodf(h + 1, 1), s, v };
        return (int)(HsvRgb(q) | LOOK_SET);
    };
    static const float AWAY[] = { .5f, .33f, -.33f, .08f, -.08f, .42f };
    LookOwn o = {};
    const float h = any(), h2 = h + AWAY[rand() % 6], s = .55f + any() * .45f;
    const bool dark = rand() % 3 == 0, same = rand() % 2 != 0;
    o.part[LK_JACKET] = mix(h, s, dark ? .18f + any() * .2f : .55f + any() * .4f);
    o.part[LK_LEGS] = same ? o.part[LK_JACKET] : mix(rand() % 2 ? h : h2, s * .8f, .2f + any() * .5f);
    o.part[LK_SHIRT] = rand() % 2 ? mix(h2, .12f, .95f) : mix(h2, .7f, .3f + any() * .6f);
    o.part[LK_TIE] = mix(h2, .9f, .5f + any() * .5f);
    o.part[LK_BELT] = o.part[LK_SHOES] = mix(h2, .6f, .2f + any() * .5f);
    o.part[LK_GLOVES] = rand() % 2 ? o.part[LK_TIE] : o.part[LK_SHOES];
    o.part[LK_HAT] = rand() % 2 ? o.part[LK_JACKET] : o.part[LK_TIE];
    o.part[LK_GLASSES] = o.part[LK_TIE];
    o.part[LK_METAL] = rand() % 2 ? mix(.13f, .75f, .9f) : 0;
    return o;
}

// The list of themes in three columns under headings; own looks are THEMES_N and up
static struct ThemeCell {
    int id, column, row;
} g_themeCell[80];

static int g_themeCells;

static const struct {
    const char* word;
    int from, to, column, row;
} THEMEGROUP[] = { { "Games", 0, 17, 0, 0 },
                   { "Films and comics", 17, 30, 1, 0 },
                   { "Own", THEMES_N, THEMES_N + LOOKS_KEPT, 1, 15 },
                   { "Colours", 30, THEMES_N, 2, 0 } };

static void ThemeCells() {
    g_themeCells = 0;
    for (auto& g : THEMEGROUP)
        for (int k = g.from; k < g.to; k++)
            if (k < THEMES_N || g_lookKept[k - THEMES_N].is)
                g_themeCell[g_themeCells++] = { k, g.column, g.row + 1 + k - g.from };
}

static int ThemeStep(int at, int dx, int dy) {
    int now = 0, best = -1, far_ = 1 << 30;
    for (int k = 0; k < g_themeCells; k++)
        if (g_themeCell[k].id == at) now = k;
    const ThemeCell& c = g_themeCell[now];
    for (int turn = 0; turn < 2 && best < 0; turn++)  // the second time from the other end
        for (int k = 0; k < g_themeCells; k++) {
            const ThemeCell& q = g_themeCell[k];
            const int x = dx ? (q.column - c.column + 3) % 3 : 0, want = dx > 0 ? 1 : 2;
            if (dx ? x != want : q.column != c.column) continue;
            const int d = dx ? abs(q.row - c.row) : (q.row - c.row) * dy + turn * 100;
            if ((dx || d > 0) && d < far_) far_ = d, best = k;
        }
    return best < 0 ? at : g_themeCell[best].id;
}

static void SuitStart(int i) {
    if (g_naming) return;
    g_suitOf = i;
    g_suitRowAt = 0;
    g_suitIn = false;
    g_naming = -4;
    g_suitDrag = 0;
    if (g_suitCopy == i - 1) g_suitCopy = i % 4;
    static bool sown;
    if (!sown) sown = true, srand(GetTickCount());
    KeptLoad();
    ThemeCells();
    g_nameEnds = false;
    g_nameKey = 1;
    Log("suits: colours of player %d are being chosen", i);
}

// what is shown under the cursor is tried on at once: choosing a theme or one colour for everything clears the single parts
static void SuitTry() {
    LookOwn& o = g_lookOwn[g_suitOf];
    o = g_suitWas;
    int colour = g_suitWasColour;
    const bool mixed = g_suitAt >= SPA_HUE;
    const int own = (int)(HsvRgb(g_suitHsv) | LOOK_SET);
    if (g_suitRowAt == SP_THEME) {
        memset(&o, 0, sizeof o);
        if (g_suitAt >= THEMES_N)
            o = g_lookKept[g_suitAt - THEMES_N].look, colour = g_lookKept[g_suitAt - THEMES_N].colour;
        else
            o.theme = g_suitAt;
    } else if (g_suitRowAt == SP_COLOUR) {
        memset(&o, 0, sizeof o);
        colour = mixed ? 0 : g_suitAt;
        if (mixed) o.part[LK_JACKET] = o.part[LK_LEGS] = o.part[LK_TIE] = own;
    } else
        o.part[g_suitRowAt - SP_PART] = mixed ? own : g_suitAt;  // 0 as the rest, 1 original, else colour + 1
    if (!mixed && g_suitRowAt != SP_THEME) {  // the sliders go on from what is chosen in the list
        const int c = g_suitRowAt == SP_COLOUR ? g_suitAt : g_suitAt - 1;
        if (c > 0) RgbHsv(SuitRgb(c), g_suitHsv);
    }
    g_opt[O_SUIT + g_suitOf - 1].on = colour;
    g_lookNo++;
}

// the rows below the parts, which do something at once
static void SuitDo(int row, int way) {
    if (way) {
        if (row == SP_COPY) do
                g_suitCopy = (g_suitCopy + way + 4) % 4;
            while (g_suitCopy == g_suitOf - 1);
        if (row == SP_KEEP) g_suitKeep = (g_suitKeep + way + LOOKS_KEPT) % LOOKS_KEPT;
        return;
    }
    const LookOwn was = g_lookOwn[g_suitOf];
    const int colour = SuitColour(g_suitOf);
    if (row == SP_KEEP) {
        g_lookKept[g_suitKeep] = { true, colour, was };
        KeptSave(g_suitKeep);
        ThemeCells();
        Log("suits: look of player %d kept as own %d", g_suitOf, g_suitKeep + 1);
        return;
    }
    if (row == SP_UNDO) {
        for (int k = g_suitPastN - 1; k >= 0; k--)
            if (g_suitPast[k].who == g_suitOf) {
                SuitSet(g_suitPast[k].colour, g_suitPast[k].look);
                memmove(g_suitPast + k, g_suitPast + k + 1, sizeof *g_suitPast * (--g_suitPastN - k));
                return;
            }
        return;
    }
    SuitRemember(g_suitOf, colour, was);
    if (row == SP_LOT) SuitSet(0, SuitLot());
    if (row == SP_COPY) SuitSet(SuitColour(g_suitCopy + 1), g_lookOwn[g_suitCopy + 1]);
}

static void SuitFrame() {
    enum { UP = 1001, DOWN, LEFT, RIGHT, KEEP, LEAVE, CLICK };

    int key = 0;
    DWORD now = GetTickCount();
    for (int i = 1; i <= MAXP && !key; i++) {
        Pad& q = PadOf(i);
        if (!q.on) continue;
        if (q.now & XINPUT_GAMEPAD_A)
            key = KEEP;
        else if (q.now & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START))
            key = LEAVE;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_UP) || q.ly > 0.6f)
            key = UP;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_DOWN) || q.ly < -0.6f)
            key = DOWN;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_RIGHT) || q.lx > 0.6f)
            key = RIGHT;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_LEFT) || q.lx < -0.6f)
            key = LEFT;
    }
    if (!key && KeysHere()) {
        auto down = [](int k) { return (GetAsyncKeyState(k) & 0x8000) != 0; };
        if (down(VK_RETURN) || down(VK_SPACE))
            key = KEEP;
        else if (down(VK_ESCAPE))
            key = LEAVE;
        else if (down(VK_UP))
            key = UP;
        else if (down(VK_DOWN))
            key = DOWN;
        else if (down(VK_LEFT))
            key = LEFT;
        else if (down(VK_RIGHT))
            key = RIGHT;
    }
    int under = -1;
    if (MouseHere() && !g_nameEnds) {
        float m[2];
        MouseAt(m);
        static u32 steps;
        const bool moved = MouseStep(steps);
        for (int k = 0; k < g_suitHits && under < 0; k++) {
            const auto& h = g_suitHit[k];
            if (m[0] >= h.x0 && m[0] < h.x1 && m[1] >= h.y0 && m[1] < h.y1) under = h.what;
            // a slider is held until the button is let go
            if (g_suitIn && g_windows[0x1DD] && h.what >= 100 + SPA_HUE && h.what <= 100 + SPA_BRIGHT &&
                (g_suitDrag == h.what || (under == h.what && !g_suitDrag && g_nameKey != CLICK))) {
                g_suitDrag = h.what;
                g_suitAt = h.what - 100;
                g_suitHsv[g_suitAt - SPA_HUE] = max(0.0f, min(1.0f, (m[0] - h.x0) / (h.x1 - h.x0)));
                SuitTry();
            }
        }
        if (!g_windows[0x1DD]) g_suitDrag = 0;
        if (g_suitDrag) {
            g_nameKey = CLICK;
            return;
        }
        if (moved && !key && under >= 0 && under < 100 && !g_suitIn) g_suitRowAt = under;
        if (moved && !key && under >= 100 && under < 1000 && g_suitIn && under - 100 != g_suitAt && under - 100 < SPA_HUE)
            g_suitAt = under - 100, SuitTry();
        if (!key && g_windows[0x1DD]) key = CLICK;
    }
    // 1: what opened the screen is still held down
    if (g_nameKey == 1) {
        if (OpenedBy(key, g_nameKey)) return;
    }
    if (g_nameEnds) {
        if (!key || OwnUp()) g_naming = 0, g_nameEnds = false;  // our page under it waits for the button itself
        return;
    }
    if (key == g_nameKey) {
        if (key < UP || key > RIGHT || (int)(now - g_nameNext) < 0) return;
        g_nameNext = now + 130;
    } else
        g_nameKey = key, g_nameNext = now + 400;
    if (!key) return;  // only let go
    if (key == CLICK) {  // on what is chosen, or on a sign
        if (under < 0 || (under < 1000 && (under >= 100) != g_suitIn)) return;
        if (under >= 3000) {  // an arrow beside a value
            g_suitRowAt = (under - 3000) / 2;
            return SuitDo(g_suitRowAt, under & 1 ? 1 : -1);
        }
        key = under >= 1000 ? under : KEEP;
    }
    if (!g_suitIn) {
        if (key == UP) g_suitRowAt = (g_suitRowAt + SP_ROWS - 1) % SP_ROWS;
        if (key == DOWN) g_suitRowAt = (g_suitRowAt + 1) % SP_ROWS;
        if (key == LEAVE) g_nameEnds = true;
        if (g_suitRowAt >= SP_LOT) {
            if (key == LEFT || key == RIGHT) SuitDo(g_suitRowAt, key == LEFT ? -1 : 1);
            if (key == KEEP) SuitDo(g_suitRowAt, 0);
            return;
        }
        if (key != KEEP) return;
        g_suitWas = g_lookOwn[g_suitOf];
        g_suitWasColour = SuitColour(g_suitOf);
        g_suitAt = g_suitRowAt == SP_THEME    ? g_suitWas.theme
                   : g_suitRowAt == SP_COLOUR ? g_suitWasColour
                                              : g_suitWas.part[g_suitRowAt - SP_PART];
        if (g_suitRowAt != SP_THEME) {  // the sliders begin at the colour he has now
            const int part = g_suitRowAt == SP_COLOUR ? LK_JACKET : g_suitRowAt - SP_PART;
            const int own = g_suitWas.part[part];
            RgbHsv(LookShown(g_suitOf, part), g_suitHsv);
            if (own & LOOK_SET) g_suitAt = SPA_HUE;
        }
        g_suitIn = true;
        return;
    }
    if (key == KEEP) {
        SuitTry();
        SuitRemember(g_suitOf, g_suitWasColour, g_suitWas);
        LookSave(g_suitOf);
        OptSet(O_SUIT + g_suitOf - 1, SuitColour(g_suitOf));
        g_suitIn = false;
        Log("suits: player %d now: %s", g_suitOf, LookWord(g_suitOf));
        return;
    }
    if (key == LEAVE) {
        g_lookOwn[g_suitOf] = g_suitWas;
        g_opt[O_SUIT + g_suitOf - 1].on = g_suitWasColour;
        g_lookNo++;
        g_suitIn = false;
        return;
    }
    // the parts have two fields before the colours: "as the theme" and "original"; there the first colour of the list is left out
    const bool theme = g_suitRowAt == SP_THEME, part = g_suitRowAt >= SP_PART;
    if (theme) {
        g_suitAt = ThemeStep(g_suitAt, key == LEFT ? -1 : key == RIGHT ? 1 : 0, key == UP ? -1 : key == DOWN ? 1 : 0);
    } else if (g_suitAt >= SPA_HUE) {
        const int all = part ? SUIT_ALL + 1 : SUIT_ALL;
        if (key == UP) g_suitAt = g_suitAt > SPA_HUE ? g_suitAt - 1 : all - 1;
        if (key == DOWN) g_suitAt = g_suitAt < SPA_BRIGHT ? g_suitAt + 1 : 0;
        if (key == LEFT || key == RIGHT) {
            float& v = g_suitHsv[g_suitAt - SPA_HUE];
            const float to = v + (key == LEFT ? -1 : 1) / (g_suitAt == SPA_HUE ? 48.0f : 20.0f);
            v = g_suitAt == SPA_HUE ? fmodf(to + 1, 1) : max(0.0f, min(1.0f, to));
            g_nameNext = min(g_nameNext, now + 250);
        }
    } else {
        const int all = part ? SUIT_ALL + 1 : SUIT_ALL;
        int at = g_suitAt;
        if (key == LEFT) at = (at + all - 1) % all;
        if (key == RIGHT) at = (at + 1) % all;
        if (key == UP) at = at < SUIT_WIDE ? SPA_BRIGHT : at - SUIT_WIDE;
        if (key == DOWN) at = at + SUIT_WIDE < all ? at + SUIT_WIDE : at / SUIT_WIDE < (all - 1) / SUIT_WIDE ? all - 1 : SPA_HUE;
        g_suitAt = at;
    }
    SuitTry();
}

static D3DCOLOR Darker(D3DCOLOR c, float k) {
    return 0xFF000000 | (u32)((c >> 16 & 255) * k) << 16 | (u32)((c >> 8 & 255) * k) << 8 | (u32)((c & 255) * k);
}

// 47 from the front, made of boxes: 100 wide, 250 high
static void SuitFigure(float x, float y, float s, int i) {
    D3DCOLOR c[LK_N];
    for (int k = 0; k < LK_N; k++) c[k] = LookShown(i, k);
    auto box = [&](float bx, float by, float w, float h, D3DCOLOR col) { OvBox(x + bx * s, y + by * s, w * s, h * s, col); };
    box(39, 0, 22, 30, c[LK_SKIN]);
    box(36, 11, 28, 8, Darker(c[LK_SKIN], 0.9f));
    const Look& l = LookOf(i);
    box(41, 9, 7, 1.5f, c[LK_BROWS]), box(52, 9, 7, 1.5f, c[LK_BROWS]);
    box(42, 12, 5, 2.5f, 0xFFE8E8E8), box(53, 12, 5, 2.5f, 0xFFE8E8E8);
    box(43.5f, 12, 2.5f, 2.5f, c[LK_EYES]), box(54.5f, 12, 2.5f, 2.5f, c[LK_EYES]);
    box(44, 23, 12, 2, c[LK_LIPS]);
    if (l.part[LK_GLASSES])
        box(40, 11, 9, 5, c[LK_GLASSES]), box(51, 11, 9, 5, c[LK_GLASSES]), box(49, 12, 2, 1.5f, c[LK_GLASSES]);
    if (l.part[LK_HAT]) box(37, -7, 26, 9, c[LK_HAT]), box(34, 1, 32, 3, Darker(c[LK_HAT], 0.8f));
    // the barcode is on the back of his head: shown beside it
    if (l.part[LK_BARCODE])
        for (int k = 0; k < 6; k++) box(70 + k * 2.5f, 8, k % 2 ? 1.0f : 1.6f, 8, c[LK_BARCODE]);
    box(43, 30, 14, 6, Darker(c[LK_SKIN], 0.85f));
    box(22, 36, 56, 84, c[LK_JACKET]);
    box(8, 38, 13, 72, Darker(c[LK_JACKET], 0.88f)), box(79, 38, 13, 72, Darker(c[LK_JACKET], 0.88f));
    box(8, 110, 13, 3, c[LK_SHIRT]), box(79, 110, 13, 3, c[LK_SHIRT]);
    box(8, 113, 13, 15, c[LK_GLOVES]), box(79, 113, 13, 15, c[LK_GLOVES]);
    for (int k = 0; k < 9; k++) box(37 + k * 1.1f, 36 + k * 6.0f, 26 - k * 2.2f, 6, c[LK_SHIRT]);
    box(46.5f, 36, 7, 7, Darker(c[LK_TIE], 0.85f)), box(47, 43, 6, 47, c[LK_TIE]);
    box(49, 92, 2, 28, Darker(c[LK_JACKET], 0.6f));
    box(26, 120, 48, 7, c[LK_BELT]), box(46, 120, 8, 7, c[LK_METAL]);
    box(26, 127, 22, 100, c[LK_LEGS]), box(52, 127, 22, 100, c[LK_LEGS]), box(48, 127, 4, 18, Darker(c[LK_LEGS], 0.8f));
    box(20, 227, 28, 10, c[LK_SHOES]), box(52, 227, 28, 10, c[LK_SHOES]);
}

static void SuitAsk(int W, int H) {
    if (g_nameEnds) return;
    g_suitHits = 0;
    auto hit = [](float x0_, float y0_, float x1_, float y1_, int what) {
        if (g_suitHits < (int)(sizeof g_suitHit / sizeof *g_suitHit)) g_suitHit[g_suitHits++] = { x0_, y0_, x1_, y1_, what };
    };
    const float s = OvScale(H), wide = 740 * s, tall = 450 * s, x0 = (W - wide) / 2, y0 = (H - tall) / 2, row = 18.5f * s,
                xr = x0 + 230 * s;
    const LookOwn& o = g_lookOwn[g_suitOf];
    const int team = TeamTheme(g_suitOf);
    const D3DCOLOR LIT = 0xFFFFD060, DIM = 0xFF8C9A9A;
    OvBox(0, 0, (float)W, (float)H, 0x70000000);
    OvFrame(x0 - 20 * s, y0 - 16 * s, wide + 40 * s, tall + 32 * s, s, 28, 28);
    char t[100];
    sprintf_s(t, "Colours of %s", Who(g_suitOf));
    OvLine(F_HEADER, x0 + 4 * s, y0 - 9.2f * s, s, _strupr(t), C_WHITE);
    for (int k = 0; k < SP_ROWS; k++) {
        float y = y0 + 34 * s + k * row + (k >= SP_LOT ? 6 * s : 0);
        bool on = k == g_suitRowAt;
        hit(x0 - 6 * s, y - 4 * s, x0 + 212 * s, y - 4 * s + row, k);
        if (on) OvBox(x0 - 6 * s, y - 3 * s, 218 * s, row - 2 * s, g_suitIn ? 0x40FFD060 : WIN_ROW);
        static const char* const DOES[] = { "Random", "Copy", "Keep as", "Undo" };
        const char* n = k == SP_THEME    ? "Theme"
                        : k == SP_COLOUR ? "One colour"
                        : k >= SP_LOT    ? DOES[k - SP_LOT]
                                         : LOOKPART[k - SP_PART];
        const bool off = k == SP_UNDO && !SuitCanUndo();
        OvLine(F_MENU, x0, y, s * 0.95f, n, off ? 0xFF566060 : on ? C_WHITE : DIM);
        if (k >= SP_LOT) {
            if (k != SP_COPY && k != SP_KEEP) continue;
            char w[40];
            if (k == SP_COPY)
                strcpy_s(w, Who(g_suitCopy + 1));
            else
                sprintf_s(w, "Own %d%s", g_suitKeep + 1, g_lookKept[g_suitKeep].is ? " (used)" : "");
            OvLine(F_MENU, x0 + 104 * s, y, s * 0.9f, "<", on ? LIT : DIM);
            OvLine(F_MENU, x0 + 116 * s, y, s * 0.85f, w, on ? C_WHITE : DIM);
            OvLine(F_MENU, x0 + 202 * s, y, s * 0.9f, ">", on ? LIT : DIM);
            // clicked before the row under them
            g_suitHits--;
            hit(x0 + 98 * s, y - 4 * s, x0 + 114 * s, y - 4 * s + row, 3000 + k * 2);
            hit(x0 + 196 * s, y - 4 * s, x0 + 212 * s, y - 4 * s + row, 3001 + k * 2);
            hit(x0 - 6 * s, y - 4 * s, x0 + 212 * s, y - 4 * s + row, k);
        } else if (k >= SP_PART) {
            OvBox(x0 + 116 * s, y, 26 * s, 14 * s, 0xFF606060);
            OvBox(x0 + 117 * s, y + s, 24 * s, 12 * s, LookShown(g_suitOf, k - SP_PART));
            if (o.part[k - SP_PART]) OvLine(F_MENU, x0 + 150 * s, y, s * 0.85f, "own", DIM);
        } else {
            char w[40] = "-";
            if (k == SP_THEME)
                strcpy_s(w, THEMES[o.theme].name);
            else if (!o.theme)
                OptWord(g_opt[O_SUIT], SuitColour(g_suitOf), w, 40);
            OvLine(F_MENU, x0 + 116 * s, y, s * 0.85f, w, on ? C_WHITE : DIM);
        }
    }
    if (!g_suitIn) {
        SuitFigure(xr + 150 * s, y0 + 44 * s, s * 1.15f, g_suitOf);
        if (team) {
            sprintf_s(t, "Team theme is on: %s", THEMES[team].name);
            OvLine(F_MENU, xr, y0 + 38 * s, s * 0.85f, t, LIT);
        }
    } else {
        SuitFigure(x0 + wide - 92 * s, y0 + 44 * s, s * 0.92f, g_suitOf);
        if (g_suitRowAt == SP_THEME) {
            const float line = 17 * s, column = 126 * s;
            for (auto& g : THEMEGROUP)
                if (g.from < THEMES_N || g_themeCells > THEMES_N)
                    OvLine(F_MENU, xr + g.column * column, y0 + 34 * s + g.row * line, s * 0.85f, g.word, LIT);
            for (int n = 0; n < g_themeCells; n++) {
                const ThemeCell& c = g_themeCell[n];
                const float x = xr + c.column * column, y = y0 + 34 * s + c.row * line;
                const bool on = c.id == g_suitAt, own = c.id >= THEMES_N;
                char w[40];
                if (own)
                    sprintf_s(w, "Own %d", c.id - THEMES_N + 1);
                else
                    strcpy_s(w, THEMES[c.id].name);
                hit(x - 3 * s, y - 2 * s, x + 120 * s, y - 2 * s + line, 100 + c.id);
                if (on) OvBox(x - 3 * s, y - 2 * s, 122 * s, line, WIN_ROW);
                // four small squares: jacket, trousers, shirt, tie
                static const int SHOWN[] = { LK_JACKET, LK_LEGS, LK_SHIRT, LK_TIE };
                for (int q = 0; q < 4 && c.id; q++) {
                    u32 col = own ? PartRgb(g_lookKept[c.id - THEMES_N].look.part[SHOWN[q]]) : THEMES[c.id].part[SHOWN[q]];
                    OvBox(x + q * 5 * s, y + s, 5 * s, 10 * s, 0xFF000000 | (col ? col : LOOK_OLD[SHOWN[q]]));
                }
                OvLine(F_MENU, x + 24 * s, y, s * 0.78f, w, on ? C_WHITE : DIM);
            }
        } else {
            const bool part = g_suitRowAt >= SP_PART;
            const float q = 32 * s, gap = 6 * s;
            for (int k = 0; k < SUIT_ALL + part; k++) {
                float x = xr + k % SUIT_WIDE * (q + gap), y = y0 + 40 * s + k / SUIT_WIDE * (q + gap);
                hit(x - 3 * s, y - 3 * s, x + q + 3 * s, y + q + 3 * s, 100 + k);
                if (k == g_suitAt) OvBox(x - 4 * s, y - 4 * s, q + 8 * s, q + 8 * s, LIT);
                OvBox(x - s, y - s, q + 2 * s, q + 2 * s, 0xFF606060);
                int c = part ? k - 1 : k;
                OvBox(x, y, q, q,
                      c > 0           ? 0xFF000000 | SuitRgb(c)
                      : part && k < 2 ? k ? 0xFF000000 | LOOK_OLD[g_suitRowAt - SP_PART] : 0xFF000000
                                      : D3DCOLOR_XRGB(20, 20, 22));
                if (part && !k) OvLine(F_MENU, x + 11 * s, y + 8 * s, s, "-", C_WHITE);
            }
            char w[40] = "";
            if (g_suitAt >= SPA_HUE) {
                const u32 c = HsvRgb(g_suitHsv);
                sprintf_s(w, "Own colour %lu %lu %lu", c >> 16, c >> 8 & 255, c & 255);
            } else if (part && g_suitAt < 2)
                strcpy_s(w, g_suitAt ? "Original" : "Same as theme or colour");
            else
                OptWord(g_opt[O_SUIT], part ? g_suitAt - 1 : g_suitAt, w, 40);
            const float under_ = y0 + 48 * s + ((SUIT_ALL + part + SUIT_WIDE - 1) / SUIT_WIDE) * (q + gap);
            OvLine(F_MENU, xr, under_, s, w, LIT);
            static const char* const BAR[] = { "Colour", "Strength", "Brightness" };
            for (int k = 0; k < 3; k++) {
                const bool on = g_suitAt == SPA_HUE + k;
                const float y = under_ + (30 + k * 27) * s, x = xr + 78 * s, w_ = 250 * s;
                OvLine(F_MENU, xr, y - s, s * 0.9f, BAR[k], on ? C_WHITE : DIM);
                OvBox(x - s, y - s, w_ + 2 * s, 15 * s, on ? LIT : 0xFF606060);
                for (int n = 0; n < 50; n++) {
                    float h[3] = { g_suitHsv[0], k ? g_suitHsv[1] : 1, k ? g_suitHsv[2] : 1 };
                    h[k] = (n + .5f) / 50;
                    OvBox(x + n * w_ / 50, y, w_ / 50 + 1, 13 * s, 0xFF000000 | HsvRgb(h));
                }
                const float at = x + g_suitHsv[k] * w_;
                OvBox(at - 3 * s, y - 4 * s, 6 * s, 21 * s, 0xFF101010), OvBox(at - 2 * s, y - 3 * s, 4 * s, 19 * s, C_WHITE);
                hit(x, y - 5 * s, x + w_, y + 18 * s, 100 + SPA_HUE + k);
            }
        }
    }
    const Pop p(x0, y0, s);
    const float mid = tall / s + 2;
    float at = 0;
    for (int k = 0; k < 2; k++) {
        const float from = at;
        at += FootSign(p, at, mid, k ? 5 : 4, k ? "ESC" : "ENTER");
        at += p.put(at, mid, k ? g_suitIn ? "Cancel" : "Done" : g_suitIn ? "Keep" : "Change", C_WHITE);
        hit(p.X(from - 4), p.Y(mid - 13), p.X(at + 4), p.Y(mid + 13), k ? 1006 : 1005);
        at += 22;
    }
    MouseDraw(H, HandOf(1) == 0);
}
