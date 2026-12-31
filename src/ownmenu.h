// Our own option pages, drawn by us and made to look like the game's: the same letters, places, distances, sliders and boxes
// (measured on the game's pages: menu/frontend.xml, menu/ingame.xml and pictures of them). The game opens an empty page for each
// of ours (menu.h), so its moving background, its fades and its way back stay; what is on the page is ours. Numbers are in the
// dots of the game's 1024x768 page, from its middle.

static void ListenStart();  // listen.h
static bool g_ownUp;

static bool OwnUp() { return g_ownUp; }

static int g_ownPages[6], g_ownDeep, g_ownRow, g_ownTop, g_ownKey, g_ownClose, g_ownRows[6], g_ownWas[6][O_N];
static DWORD g_ownNext, g_ownAt;
static float g_ownMouse[2] = { -1, -1 };

enum { OW_OPT, OW_PAGE, OW_ACCEPT, OW_CANCEL };

struct OwnItem {
    int kind, k;
};

// the same order as on the game's page: the options, then the pages below, then "Accept" and "Cancel"
static int OwnItems(int page, OwnItem* it) {
    int n = 0;
    for (int k = 0; k < O_N; k++)
        if (g_opt[k].page == page) it[n++] = { OW_OPT, k };
    for (int g = 0; g < PG_N; g++)
        if (UNDER[g] == page) it[n++] = { OW_PAGE, g };
    it[n++] = { OW_ACCEPT, 0 };
    it[n++] = { OW_CANCEL, 0 };
    return n;
}

static void MenuSound(int k) {  // guide: ZOSDSoundDef::PlaySound; 4 the next row, 5 chosen, 13 back
    static int on = Ini("ownsound", 1);
    if (on && GameData()) ((void(__fastcall*)(void*, void*, int))0x4C3130)(*(u8**)(GameData() + 0xA34), 0, k);
}

static void OwnEnter(int page) {
    g_ownPages[g_ownDeep] = page;
    for (int k = 0; k < O_N; k++) g_ownWas[g_ownDeep][k] = g_opt[k].on;
    g_ownRows[g_ownDeep] = g_ownRow;
    g_ownRow = g_ownTop = 0;
    g_ownKey = 1;
    g_ownAt = GetTickCount();
}

static void OwnStart(int page) {
    if (g_naming || g_ownUp || g_ownClose) return;
    if (ExtraOff(X_PANEL)) {  // switched off after a fault: the empty page is left at once
        g_ownClose = 30;
        return;
    }
    g_ownUp = true;
    g_ownDeep = 0;
    g_naming = OWNMENU;
    g_nameEnds = false;
    OwnEnter(page);
    Log("own menu: %s", PAGE[page]);
}

static void OwnBack(bool keep) {
    MenuSound(13);
    if (!keep)
        for (int k = 0; k < O_N; k++) {
            const Option& o = g_opt[k];
            if (o.page == g_ownPages[g_ownDeep] && !Row(o) && !Picked(o) && o.on != g_ownWas[g_ownDeep][k])
                OptSet(k, g_ownWas[g_ownDeep][k]);
        }
    g_ownRow = g_ownRows[g_ownDeep];
    g_ownTop = 0;
    g_ownKey = 1;
    if (g_ownDeep) {
        g_ownDeep--;
        return;
    }
    g_ownUp = false;
    g_nameEnds = true;  // the game's own page is left when everything has been let go of
}

// what a slider shows and how far along it is
static void OwnStep(int k, int by) {
    const Option& o = g_opt[k];
    if (Row(o) || Picked(o)) return;
    if (!*o.steps) {
        if (o.on != (by > 0)) OptSet(k, by > 0), MenuSound(4);
        return;
    }
    int at = OptStep(o), to = max(0, min(OptSteps(o) - 1, at + by));
    if (to != at) OptSet(k, OptWord(o, to)), MenuSound(4);
}

// a screen of its own is opened; when it is done, this page is back
static void OwnOpen(int k) {
    g_naming = 0;
    g_ownKey = 1;
    if (Picked(g_opt[k]))
        SuitStart(k - O_SUIT + 1);
    else if (*g_opt[k].steps == '*')
        NameStart(k == O_RNUMBER ? MAXP + 1 : k - O_NAME + 1);
    else if (*g_opt[k].steps == '!')
        k == O_SWAP ? SwapStart() : k == O_LISTEN ? ListenStart() : k == O_RALLBOX ? RandAll() : RecOpen();
    else if (*g_opt[k].steps == '?')
        BtnStart(k - O_BTN);
    if (!g_naming) g_naming = OWNMENU;
}

static bool OwnHeld() {
    for (int i = 1; i <= max(g_want, 1); i++)
        if (PadOf(i).on && PadOf(i).now) return true;
    if (KeysHere())
        for (int k : { VK_RETURN, VK_SPACE, VK_ESCAPE, VK_LBUTTON })
            if (GetAsyncKeyState(k) & 0x8000) return true;
    return false;
}

// Once a frame while no screen is open: back to our page when one it had opened is done. And when our page itself is done, the
// empty page of the game under it is left by its own way, "back"
static bool OwnAgain() {
    static DWORD held;
    if (g_ownClose != 1)
        held = GetTickCount();
    else if (OwnHeld() && GetTickCount() - held < 3000)
        return false;  // the page has gone at the press, and the page under it is not to take the same press for itself
    if (g_ownClose) g_ownClose--;
    if (!g_ownUp) return false;
    g_naming = OWNMENU;
    g_nameEnds = false;
    g_ownKey = 1;
    return true;
}

static bool OwnCloses(const char* w, bool& down) {
    if (!g_ownClose) return false;
    if (!WindowName(w)) {  // Start or Esc, still held, is not to close the pause menu too
        down = false;
        return !strcmp(w, "IngameMenu") || !strcmp(w, "Menu");
    }
    Pad b = {};
    b.on = true;
    if (g_ownClose >= 2 && g_ownClose <= 4) b.now = b.tap = XINPUT_GAMEPAD_B;
    down = PadButton(b, w);
    return true;
}

struct OwnPlace {
    bool left;  // pause menu: words on the left
    float s, mx, my, x, head, top, step, slide, word, last, cancel;  // on the screen; last: the line of "Accept"
    float room;  // the widest a row may be
    int rows;  // so many fit
};

static OwnPlace OwnWhere(int W, int H) {
    OwnPlace p;
    p.left = !SceneIs("HitmanBloodMoney");
    p.s = UiScale();
    p.mx = W / 2.0f, p.my = H / 2.0f;
    // measured on the game's own pages at 1280x720, where one of its dots is one of the screen's
    if (p.left)
        p.x = p.mx - 295 * p.s, p.head = p.my - 236 * p.s, p.slide = p.mx + 35 * p.s, p.last = p.my + 222 * p.s;
    else
        p.x = p.mx - 138 * p.s, p.head = p.my - 247 * p.s, p.slide = p.mx - 110 * p.s, p.last = p.my + 234 * p.s;
    p.cancel = p.left ? p.mx + 293 * p.s : p.x + (HudNew() ? 36 : 16) * p.s;  // in the pause menu it ends there
    p.room = (p.left ? 318 : 420) * p.s;
    p.top = p.my - (p.left ? 199 : 170) * p.s;
    p.step = 29 * p.s;
    p.word = p.slide + 92 * p.s;
    // on a small screen with large menus the last line moves up
    p.last = min(p.last, 2 * p.my - 46 * p.s);
    p.rows = max(4, min(14, (int)((p.last - p.top - 8 * p.s) / p.step)));
    return p;
}

// an arrow on each side of the slider, to click (rule of the owner, 28 December): -1, 1, or 0 for none of them
static int OwnArrow(const OwnPlace& p, float x) {
    return x >= p.slide - 22 * p.s && x < p.slide - 2 * p.s ? -1 : x > p.slide + 74 * p.s && x <= p.slide + 91 * p.s ? 1 : 0;
}

static int g_ownW, g_ownH;
static float VersionWide(int H);

static int OwnUnder(const OwnPlace& p, const OwnItem* it, int n, float x, float y) {
    const int rows = n - 2;
    for (int r = g_ownTop; r < min(rows, g_ownTop + p.rows); r++) {
        float t = p.top + (r - g_ownTop) * p.step;
        if (y >= t - 6 * p.s && y < t + p.step - 6 * p.s && x > p.x - (p.left ? 10 : 330) * p.s && x < p.word + 260 * p.s)
            return r;
    }
    if (y >= p.last - 6 * p.s && y < p.last + p.step) {
        if (x > p.x - (p.left ? 10 : 100) * p.s && x < p.x + (p.left ? 130 : 6) * p.s) return n - 2;
        if (x > p.cancel - (p.left ? 120 : 28) * p.s && x < p.cancel + (p.left ? 10 : 100) * p.s) return n - 1;
    }
    return -1;
}

static void OwnFrame() {
    enum { UP = 1001, DOWN, LEFT, RIGHT, KEEP, LEAVE, CLICK, SAVE };

    int key = 0;
    const DWORD now = GetTickCount();
    for (int i = 1; i <= max(g_want, 1) && !key; i++) {
        Pad& q = PadOf(i);
        if (!q.on) continue;
        key = q.now & XINPUT_GAMEPAD_A                             ? KEEP
              : q.now & XINPUT_GAMEPAD_START                       ? SAVE
              : q.now & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_BACK)   ? LEAVE
              : (q.now & XINPUT_GAMEPAD_DPAD_UP) || q.ly > 0.6f    ? UP
              : (q.now & XINPUT_GAMEPAD_DPAD_DOWN) || q.ly < -0.6f ? DOWN
              : (q.now & XINPUT_GAMEPAD_DPAD_RIGHT) || q.lx > 0.6f ? RIGHT
              : (q.now & XINPUT_GAMEPAD_DPAD_LEFT) || q.lx < -0.6f ? LEFT
                                                                   : 0;
    }
    if (!key && KeysHere()) {
        static const int K[][2] = { { VK_RETURN, KEEP }, { VK_SPACE, SAVE }, { VK_ESCAPE, LEAVE }, { VK_UP, UP },
                                    { VK_DOWN, DOWN },   { VK_LEFT, LEFT },  { VK_RIGHT, RIGHT } };
        for (auto& k : K)
            if (!key && (GetAsyncKeyState(k[0]) & 0x8000)) key = k[1];
    }
    if (g_nameEnds) {
        // at the press, as the game's own pages do it, not when the button is let go of (report 167). A click ends first
        if (!(KeysHere() && (GetAsyncKeyState(VK_LBUTTON) & 0x8000))) g_naming = 0, g_nameEnds = false, g_ownClose = 5;
        return;
    }
    static int fault = Ini("ownbreak", 0);  // test: our page fails after three seconds
    if (fault && now - g_ownAt > 3000) fault = 0, g_break = X_PANEL;
    static const int tour = Ini("owntour", 0);  // test: one page after the other
    if (tour && now - g_ownAt > (DWORD)tour) {
        g_ownPages[g_ownDeep] = (g_ownPages[g_ownDeep] + 1) % PG_N;
        g_ownAt = now, g_ownRow = 1, g_ownTop = 0;
    }
    OwnItem it[O_N + PG_N];
    const int page = g_ownPages[g_ownDeep], n = OwnItems(page, it), rows = n - 2;
    const OwnPlace p = OwnWhere(g_ownW, g_ownH);
    // the mouse chooses the row it is moved onto (guide: ZWINDOWS::GetMousePos)
    static const int log = Ini("ownlog", 0);
    int over = -1;
    MouseAim(now - g_ownAt);
    if (MouseHere()) {
        float at[2];
        ((void(__fastcall*)(void*, void*, float*))(*(void***)g_windows)[0x29C / 4])(g_windows, 0, at);
        static u32 steps;
        const bool moved = MouseStep(steps);
        over = OwnUnder(p, it, n, at[0], at[1]);
        if (log && moved) Log("own menu: mouse %.1f %.1f, row %d", at[0], at[1], over);
        if (!key && g_windows[0x1DD]) key = CLICK;  // guide: m_bLeftMouseDown
        if (moved && over >= 0 && over != g_ownRow && !key) g_ownRow = over, MenuSound(4);
        g_ownMouse[0] = at[0], g_ownMouse[1] = at[1];
    }
    if (const int w = key || g_ownKey == 1 ? 0 : WheelTurn()) key = w > 0 ? UP : DOWN, g_ownKey = 0;
    if (g_ownKey == 1) {  // what opened the page is still held down
        if (OpenedBy(key, g_ownKey)) return;
    }
    // the button is held down on a slider: its marker goes along
    const bool drags = key == CLICK && g_ownKey == CLICK && over >= 0 && over == g_ownRow && it[over].kind == OW_OPT &&
                       OptSteps(g_opt[it[over].k]) > 1 && *g_opt[it[over].k].steps && !Row(g_opt[it[over].k]) &&
                       !Picked(g_opt[it[over].k]) && g_ownMouse[0] >= p.slide && g_ownMouse[0] <= p.slide + 74 * p.s;
    if (key == g_ownKey && !drags) {
        if (key < UP || key > RIGHT || (int)(now - g_ownNext) < 0) return;
        g_ownNext = now + 110;
    } else
        g_ownKey = key, g_ownNext = now + 400;
    if (!key) return;
    if (key == UP || key == DOWN) {
        // "Accept" and "Cancel" stand side by side: one step up and down, left and right between them
        int r = min(g_ownRow, n - 2);
        g_ownRow = (r + (key == UP ? n - 2 : 1)) % (n - 1);
        MenuSound(4);
    } else if (g_ownRow >= n - 2 && (key == LEFT || key == RIGHT)) {
        const int to = key == LEFT ? n - 2 : n - 1;
        if (to != g_ownRow) g_ownRow = to, MenuSound(4);
    } else if (key == LEAVE || key == SAVE)
        OwnBack(key == SAVE);
    else {
        if (key == CLICK && over < 0) return;
        if (key == CLICK) g_ownRow = over;
        const OwnItem& w = it[g_ownRow];
        if (w.kind == OW_OPT) {
            const Option& o = g_opt[w.k];
            if (key == LEFT || key == RIGHT)
                OwnStep(w.k, key == LEFT ? -1 : 1);
            else if (Row(o) || Picked(o))
                MenuSound(5), OwnOpen(w.k);
            else if (!*o.steps)
                OptSet(w.k, !o.on), MenuSound(5);
            else if (key == CLICK && OwnArrow(p, g_ownMouse[0]))
                OwnStep(w.k, OwnArrow(p, g_ownMouse[0]));
            else if (key == CLICK && OptSteps(o) > 1 && g_ownMouse[0] >= p.slide && g_ownMouse[0] <= p.slide + 74 * p.s) {
                const int s = (int)((g_ownMouse[0] - p.slide) / (70 * p.s) * (OptSteps(o) - 1) + 0.5f);
                OwnStep(w.k, min(s, OptSteps(o) - 1) - OptStep(o));
            } else {  // on to the next word, from the last one to the first
                const int s = (OptStep(o) + 1) % OptSteps(o);
                OwnStep(w.k, s - OptStep(o));
            }
        } else if (w.kind == OW_PAGE && (key == KEEP || key == CLICK)) {
            MenuSound(5);
            if (g_ownDeep < 5) g_ownDeep++, OwnEnter(w.k);
        } else if (key == KEEP || key == CLICK)
            OwnBack(w.kind == OW_ACCEPT);
    }
    // the chosen row stays in sight
    const int r = min(g_ownRow, rows - 1);
    if (g_ownRow < rows) g_ownTop = max(r - p.rows + 1, min(g_ownTop, r));
    if (g_ownRow >= rows) g_ownTop = max(0, rows - p.rows);
}

static void OwnText(int W, int H) {
    g_ownW = W, g_ownH = H;
    if (g_nameEnds) return;
    OwnItem it[O_N + PG_N];
    const int page = g_ownPages[g_ownDeep], n = OwnItems(page, it), rows = n - 2;
    const OwnPlace p = OwnWhere(W, H);
    const float s = p.s;
    const DWORD now = GetTickCount();
    static const u32 fade = Ini("ownfade", 0);  // there at once, like the game's own pages (report 188); before: 200 ms
    const u32 in = fade ? min(255u, (now - g_ownAt) * 255 / fade) : 255;
    auto see = [&](D3DCOLOR c, u32 a = 255) { return (c & 0xFFFFFF) | a * in / 255 << 24; };
    const u32 beat = MenuBeat();
    char t[100];
    auto word = [&](int font, float x, float y, const char* w, bool right, D3DCOLOR c, float room = 0) {
        int n = 0;  // the font of the headings has hardly any space between words: two of them
        for (const char* q = w; *q && n < 97; q++) {
            t[n++] = *q;
            if (*q == ' ' && font == F_HEADER) t[n++] = ' ';
        }
        t[n] = 0;
        _strupr(t);
        float z = s, wide = OvWidth(font, t, z);
        if (room && wide > room) y += (font == F_HEADER ? 7.25f : 5.25f) * s * (1 - room / wide), z *= room / wide, wide = room;
        const float at = right ? x - wide : x;
        // as in the original only the letters of the chosen row go out, their shadow stays
        if (const float d = OvShade(z)) OvLetters(font, at + d, y + d, z, t, see(0));
        OvLetters(font, at, y, z, t, c);
    };
    word(F_HEADER, p.x, p.head, PAGE[page], !p.left, see(p.left ? C_WHITE : C_ENTRY));
    for (int r = g_ownTop; r < min(rows, g_ownTop + p.rows); r++) {
        const float y = p.top + (r - g_ownTop) * p.step;
        const bool on = r == g_ownRow;
        const D3DCOLOR c = see(C_ENTRY, on ? beat : 255);
        if (it[r].kind == OW_PAGE) {
            word(F_MENU, p.x, y, PAGE[it[r].k], !p.left, c, p.room);
            continue;
        }
        const int k = it[r].k;
        const Option& o = g_opt[k];
        char w[100];
        if (Picked(o))
            sprintf_s(w, "%s: %s", o.text, LookWord(k - O_SUIT + 1));
        else if (*o.steps == '*') {
            const char* is = g_name[k == O_RNUMBER ? MAXP + 1 : k - O_NAME + 1];
            char run[40] = "...";
            if (k == O_RNUMBER) RandLast(run);
            sprintf_s(w, "%s: %s", o.text, *is ? is : run);
        } else if (*o.steps == '?' && k < O_BTNLAST)
            sprintf_s(w, "%s: %s", o.text, BtnText(k - O_BTN));
        else
            strcpy_s(w, o.text);
        word(F_MENU, p.x, y, w, !p.left, c, Row(o) || Picked(o) ? (p.left ? 588 : 420) * s : p.room);
        if (Row(o) || Picked(o)) continue;
        if (!*o.steps) {
            OwnBox(p.slide, y - s, 17 * s, s, o.on != 0, c);
            continue;
        }
        const int all = OptSteps(o), at = OptStep(o);
        const float kx = p.slide + (all > 1 ? (70 - 8) * s * at / (all - 1) : 0);
        const float d = OvShade(s);
        if (d) OvBox(p.slide + d, y + 4 * s + d, 70 * s, 8 * s, see(0));
        OvBox(p.slide, y + 4 * s, 70 * s, 8 * s, see(0xDC3232));
        OvBox(kx, y + 4 * s, 8 * s, 8 * s, see(0xFFFFFF));
        if (on && all > 1) {  // faint where it goes no further
            for (float e : { d, 0.0f }) {
                OvArrow(p.slide - 6 * s + e, y + 3 * s + e, -6 * s, 10 * s, see(e ? 0 : C_WHITE, at > 0 ? 255 : 80));
                OvArrow(p.slide + 76 * s + e, y + 3 * s + e, 6 * s, 10 * s, see(e ? 0 : C_WHITE, at < all - 1 ? 255 : 80));
            }
        }
        OptWord(o, at, w, 40);
        word(F_MENU, p.word, y, w, false, c, (p.left ? 166 : 318) * s);
    }
    // more rows above or below
    auto arrow = [&](float y0, float y1) {
        OvTex(0);
        const float x = p.slide - 14 * s;
        for (float d : { OvShade(s), 0.0f })
            for (auto& a : { std::pair<float, float>{ x - 5 * s, y0 }, { x + 5 * s, y0 }, { x, y1 } })
                g_vert.push_back({ a.first + d, a.second + d, 0, 1, see(d ? 0 : C_WHITE), 0, 0 });
    };
    if (g_ownTop) arrow(p.top - 5 * s, p.top - 12 * s);
    if (rows > g_ownTop + p.rows) arrow(p.last - 14 * s, p.last - 7 * s);
    const float yes = p.x + (p.left && HudNew() ? 31 * s : 0);  // room for its sign
    word(F_MENU, yes, p.last, "Accept", !p.left, see(C_ENTRY, g_ownRow == n - 2 ? beat : 255));
    word(F_MENU, p.cancel, p.last, "Cancel", p.left, see(C_ENTRY, g_ownRow == n - 1 ? beat : 255));
    if (HudNew() && ButtonsReady()) {  // what leaves the page
        const int make = HandOf(1);
        const float y = p.last + 5.25f * s;
        auto sign = [&](float x, int button, const char* k) {
            if (make)
                ButtonAt(make, button, x - 13 * s, y, 17 * s, see(0xFFFFFF));
            else
                KeyAt(k, x - 5 * s - KeyWidth(k, 15 * s), y, 15 * s, see(0xFFFFFF));
        };
        sign(p.left ? yes : p.x - OvWidth(F_MENU, "ACCEPT", s), 11, "SPACE");
        sign(p.left ? p.cancel - OvWidth(F_MENU, "CANCEL", s) : p.cancel, 5, "ESC");
    }
    if (it[g_ownRow].kind == OW_OPT)
        if (const char* h = HelpOf(it[g_ownRow].k)) {
            // in the main menu it keeps clear of the version in the corner
            const float z = s * 0.9f, w = OvWidth(F_MENU, h, z), y = min(p.my + (p.left ? 252 : 300) * s, H - 24 * s);
            OvLine(F_MENU, p.left ? p.x : max(14 * s, min(p.mx - w / 2, W - VersionWide(H) - w - 24 * s)), y, z, h,
                   see(C_BLUE, 220));
        }
    MouseDraw(H, HandOf(1) == 0);
}
