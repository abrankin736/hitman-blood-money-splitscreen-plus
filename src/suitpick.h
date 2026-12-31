// The screen on which a player's look is put together (rows "Colours of player 1"): the theme, one colour for everything, or each
// of the eight parts by itself; beside it a little figure that shows it at once. Stick, D-pad or arrow keys move, A or Enter
// opens and keeps, B or Esc goes back; the mouse points and clicks. The game gets no buttons meanwhile (g_naming = -4).
static const int SUIT_ALL = sizeof SUITS / 3, SUIT_WIDE = 6, THEME_WIDE = 3,
                 THEME_TALL = (THEMES_N + THEME_WIDE - 1) / THEME_WIDE;
static_assert(SUIT_ALL == 36, "six rows of six");

enum { SP_THEME, SP_COLOUR, SP_PART, SP_ROWS = SP_PART + LK_N };

static int g_suitOf, g_suitRowAt, g_suitAt;
static bool g_suitIn;  // in the list of colours or themes
static LookOwn g_suitWas;

static struct {  // what the mouse can be on: rows (k), fields of the list (100 + k), the signs below (KEEP, LEAVE)
    float x0, y0, x1, y1;
    int what;
} g_suitHit[80];

static int g_suitHits;
static int g_suitWasColour;

static void SuitStart(int i) {
    if (g_naming) return;
    g_suitOf = i;
    g_suitRowAt = 0;
    g_suitIn = false;
    g_naming = -4;
    g_nameEnds = false;
    g_nameKey = 1;
    Log("suits: colours of player %d are being chosen", i);
}

// what is shown under the cursor is tried on at once: choosing a theme or one colour for everything clears the single parts
static void SuitTry() {
    LookOwn& o = g_lookOwn[g_suitOf];
    o = g_suitWas;
    int colour = g_suitWasColour;
    if (g_suitRowAt == SP_THEME) {
        memset(&o, 0, sizeof o);
        o.theme = g_suitAt;
    } else if (g_suitRowAt == SP_COLOUR) {
        memset(&o, 0, sizeof o);
        colour = g_suitAt;
    } else
        o.part[g_suitRowAt - SP_PART] = g_suitAt;  // 0 as the rest, 1 original, else colour + 1
    g_opt[O_SUIT + g_suitOf - 1].on = colour;
    g_lookNo++;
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
        }
        if (moved && !key && under >= 0 && under < 100 && !g_suitIn) g_suitRowAt = under;
        if (moved && !key && under >= 100 && under < 1000 && g_suitIn && under - 100 != g_suitAt)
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
    if (key == CLICK) {  // on what is chosen, or on a sign
        if (under < 0 || (under < 1000 && (under >= 100) != g_suitIn)) return;
        key = under >= 1000 ? under : KEEP;
    }
    if (!g_suitIn) {
        if (key == UP) g_suitRowAt = (g_suitRowAt + SP_ROWS - 1) % SP_ROWS;
        if (key == DOWN) g_suitRowAt = (g_suitRowAt + 1) % SP_ROWS;
        if (key == LEAVE) g_nameEnds = true;
        if (key != KEEP) return;
        g_suitWas = g_lookOwn[g_suitOf];
        g_suitWasColour = SuitColour(g_suitOf);
        g_suitAt = g_suitRowAt == SP_THEME    ? g_suitWas.theme
                   : g_suitRowAt == SP_COLOUR ? g_suitWasColour
                                              : g_suitWas.part[g_suitRowAt - SP_PART];
        g_suitIn = true;
        return;
    }
    if (key == KEEP) {
        SuitTry();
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
        int x = g_suitAt / THEME_TALL, y = g_suitAt % THEME_TALL;
        if (key == LEFT || key == RIGHT) x = (x + (key == LEFT ? THEME_WIDE - 1 : 1)) % THEME_WIDE;
        if (key == UP || key == DOWN) y = (y + (key == UP ? THEME_TALL - 1 : 1)) % THEME_TALL;
        g_suitAt = min(THEMES_N - 1, x * THEME_TALL + y);
    } else {
        int all = part ? SUIT_ALL + 1 : SUIT_ALL, at = g_suitAt;
        if (key == LEFT) at--;
        if (key == RIGHT) at++;
        if (key == UP) at -= SUIT_WIDE;
        if (key == DOWN) at += SUIT_WIDE;
        if (at < 0) at = key == LEFT ? all - 1 : (at + SUIT_WIDE) + (all - 1) / SUIT_WIDE * SUIT_WIDE;
        if (at >= all) at = key == RIGHT ? 0 : key == UP ? all - 1 : at % SUIT_WIDE;
        g_suitAt = at;
    }
    SuitTry();
}

// how the original looks, for the figure and the small squares
static const u32 LOOK_OLD[LK_N] = { 0x1B1B1E, 0x1B1B1E, 0xD8D8D4, 0x7A1210, 0x262628, 0x18181A, 0x18181A, 0xC48C74,
                                    0x202024, 0x141416, 0xC8C8C0, 0x4868B0, 0x2A1C18, 0xA05C50, 0x4A3A34 };

static D3DCOLOR LookShown(int i, int part) {
    u32 c = LookOf(i).part[part];
    return 0xFF000000 | ((c ? c : LOOK_OLD[part]) & 0xFFFFFF);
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
    box(42, 12, 5, 2, 0xFF101010), box(53, 12, 5, 2, 0xFF101010);
    box(44, 23, 12, 2, Darker(c[LK_SKIN], 0.6f));
    box(43, 30, 14, 6, Darker(c[LK_SKIN], 0.85f));
    box(22, 36, 56, 84, c[LK_JACKET]);
    box(8, 38, 13, 72, Darker(c[LK_JACKET], 0.88f)), box(79, 38, 13, 72, Darker(c[LK_JACKET], 0.88f));
    box(8, 110, 13, 3, c[LK_SHIRT]), box(79, 110, 13, 3, c[LK_SHIRT]);
    box(8, 113, 13, 15, c[LK_GLOVES]), box(79, 113, 13, 15, c[LK_GLOVES]);
    for (int k = 0; k < 9; k++) box(37 + k * 1.1f, 36 + k * 6.0f, 26 - k * 2.2f, 6, c[LK_SHIRT]);
    box(46.5f, 36, 7, 7, Darker(c[LK_TIE], 0.85f)), box(47, 43, 6, 47, c[LK_TIE]);
    box(49, 92, 2, 28, Darker(c[LK_JACKET], 0.6f));
    box(26, 120, 48, 7, c[LK_BELT]), box(46, 120, 8, 7, 0xFFC8C8C0);
    box(26, 127, 22, 100, c[LK_LEGS]), box(52, 127, 22, 100, c[LK_LEGS]), box(48, 127, 4, 18, Darker(c[LK_LEGS], 0.8f));
    box(20, 227, 28, 10, c[LK_SHOES]), box(52, 227, 28, 10, c[LK_SHOES]);
}

static void SuitAsk(int W, int H) {
    if (g_nameEnds) return;
    g_suitHits = 0;
    auto hit = [](float x0_, float y0_, float x1_, float y1_, int what) {
        if (g_suitHits < (int)(sizeof g_suitHit / sizeof *g_suitHit)) g_suitHit[g_suitHits++] = { x0_, y0_, x1_, y1_, what };
    };
    const float s = OvScale(H) * 1.1f, wide = 720 * s, tall = 392 * s, x0 = (W - wide) / 2, y0 = (H - tall) / 2, row = 25 * s,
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
        float y = y0 + 38 * s + k * row;
        bool on = k == g_suitRowAt;
        hit(x0 - 6 * s, y - 4 * s, x0 + 212 * s, y - 4 * s + row, k);
        if (on) OvBox(x0 - 6 * s, y - 3 * s, 218 * s, row - 2 * s, g_suitIn ? 0x40FFD060 : WIN_ROW);
        const char* n = k == SP_THEME ? "Theme" : k == SP_COLOUR ? "One colour" : LOOKPART[k - SP_PART];
        OvLine(F_MENU, x0, y, s * 0.95f, n, on ? C_WHITE : DIM);
        if (k >= SP_PART) {
            OvBox(x0 + 104 * s, y, 26 * s, 16 * s, 0xFF606060);
            OvBox(x0 + 105 * s, y + s, 24 * s, 14 * s, LookShown(g_suitOf, k - SP_PART));
            if (o.part[k - SP_PART]) OvLine(F_MENU, x0 + 138 * s, y, s * 0.85f, "own", DIM);
        } else {
            char w[40] = "-";
            if (k == SP_THEME)
                strcpy_s(w, THEMES[o.theme].name);
            else if (!o.theme)
                OptWord(g_opt[O_SUIT], SuitColour(g_suitOf), w, 40);
            OvLine(F_MENU, x0 + 104 * s, y, s * 0.85f, w, on ? C_WHITE : DIM);
        }
    }
    if (!g_suitIn) {
        SuitFigure(xr + 150 * s, y0 + 44 * s, s * 1.15f, g_suitOf);
        if (team) {
            sprintf_s(t, "Team theme is on: %s", THEMES[team].name);
            OvLine(F_MENU, x0, y0 + 38 * s + SP_ROWS * row + 6 * s, s * 0.85f, t, LIT);
        }
    } else {
        SuitFigure(x0 + wide - 92 * s, y0 + 44 * s, s * 0.92f, g_suitOf);
        if (g_suitRowAt == SP_THEME) {
            for (int k = 0; k < THEMES_N; k++) {
                float x = xr + k / THEME_TALL * 122 * s, y = y0 + 38 * s + k % THEME_TALL * 21 * s;
                bool on = k == g_suitAt;
                hit(x - 3 * s, y - 3 * s, x + 116 * s, y + 18 * s, 100 + k);
                if (on) OvBox(x - 3 * s, y - 3 * s, 119 * s, 19 * s, WIN_ROW);
                if (k) OvBox(x, y + s, 9 * s, 10 * s, 0xFF000000 | THEMES[k].main);
                OvLine(F_MENU, x + 13 * s, y, s * 0.8f, THEMES[k].name, on ? C_WHITE : DIM);
            }
        } else {
            const bool part = g_suitRowAt >= SP_PART;
            const float q = 36 * s, gap = 7 * s;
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
                if (part && !k) OvLine(F_MENU, x + 12 * s, y + 10 * s, s, "-", C_WHITE);
            }
            char w[40] = "";
            if (part && g_suitAt < 2)
                strcpy_s(w, g_suitAt ? "Original" : "Same as theme or colour");
            else
                OptWord(g_opt[O_SUIT], part ? g_suitAt - 1 : g_suitAt, w, 40);
            OvLine(F_MENU, xr, y0 + 44 * s + (SUIT_ALL / SUIT_WIDE + part) * (q + gap), s, w, LIT);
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
