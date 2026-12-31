// The pause page (option "New display and menus"): one page for everybody, led by whoever paused, with a line for each player.
// Drafted with the owner, 28 December. The game's own window "IngameMenu" stays open underneath, only unseen; choosing an entry
// presses the game's entry (OnCommand 0x568570, what a click of the mouse does), so loading, saving, its limits, quitting and
// what comes after them stay the game's. "Mission failed" (window "MissionFailedMenu") is the same page with three entries and,
// for each player, how and where he died (fell.h).
// The window is the game's (menu/ingame.xml, "Window"; owner: "more like it"): 640x480 dots in the middle, entries in "Menu" from
// 25 to the right, the middle of the first 46.5 down and 29 to the next, "Back" at 467.75. The chosen one only fades in and out.

enum { PE_RESUME, PE_OPTIONS, PE_PADS, PE_RESTART, PE_LOAD, PE_SAVE, PE_QUIT, PE_N };

static struct {
    bool bad;  // ours has failed or the menu is built differently: the game's own is seen
    // number of the game's entry "Restart", here and on "Mission failed"; the others follow in the order of the text
    int id, failId;
    LONG of;  // for this start of a level
    int row, key;  // chosen, held down
    DWORD next, since, chosen;
    float mouse[2];
    float foot[2];  // "Back" below, from and to
    int W, H;
    bool shown;
} g_pp;

static u8* MenuXml() {  // guide: ZXMLGUISystem
    u8* g = GameData();
    u8* m = g ? *(u8**)(g + 0xA1C) : 0;
    u8* x = m && Readable(m, 8) ? *(u8**)(m + 4) : 0;
    return x && Readable(x, 0x580) ? x : 0;
}

static int PageKind() {  // which of the game's windows is the topmost: 1 the pause menu, 2 "Mission failed"
    static LONG at = -1;
    static int is;
    if (at == g_frame) return is;
    at = g_frame;
    is = 0;
    const bool failed = g_failOf == g_changes;
    if (!g_mission || (!(UiState() & 4) && !failed)) return 0;
    u8* x = MenuXml();
    u8* top = x ? ((u8 * (__fastcall*)(u8*, void*))0x565BB0)(x, 0) : 0;
    if (!top || !Readable(top, 32)) return 0;
    if (!strcmp((char*)top + 4, "IngameMenu"))
        is = 1;
    else if (failed && !strcmp((char*)top + 4, "MissionFailedMenu"))
        is = 2;
    return is;
}

// the entry of the menu that opens this window; the text is one of its fields (guide: ZOpenWindow::m_sWindow)
static bool PauseOpens(u8* el, const char* window) {
    if (!el || !Readable(el, 0xC8)) return false;
    for (int o = 0x4C; o < 0xC8; o += 4) {
        const char* t = *(const char**)(el + o);
        if ((u32)t > 0x10000 && Readable((void*)t, 32) && !strncmp(t, window, 31)) return true;
    }
    return false;
}

static bool PauseFind() {
    const bool failed = PageKind() == 2;
    if (g_pp.of == g_changes) return (failed ? g_pp.failId : g_pp.id) >= 0;
    g_pp.of = g_changes;
    g_pp.id = g_pp.failId = -1;
    u8* x = MenuXml();
    u8* all = x ? *(u8**)(x + 0x428) : 0;
    if (!all || !Readable(all, 0x200C)) return false;
    const int n = min(1024, *(int*)(all + 0x2008));
    // guide: ZMenuElements::GetGUIElement (0x563950, which stops at an empty place)
    auto el = [&](int k) { return *(u32*)(all + k * 8 + 0xC) ? (u8*)0 : *(u8**)(all + k * 8 + 8); };
    for (int k = 2; k + 3 < n && g_pp.id < 0; k++)
        if (PauseOpens(el(k), "RestartConfirmationDialog") && PauseOpens(el(k - 1), "OptionMenu") && el(k - 2) &&
            PauseOpens(el(k + 1), "LoadGameCheckMenu") && PauseOpens(el(k + 2), "SaveGameCheckMenu") &&
            PauseOpens(el(k + 3), "QuitGameConfirmationDialog"))
            g_pp.id = k;
    for (int k = 1; k + 2 < n && g_pp.failId < 0; k++)
        if (PauseOpens(el(k), "RestartDialog") && PauseOpens(el(k + 1), "LoadGameCheckMenu") &&
            PauseOpens(el(k + 2), "QuitGameDialog"))
            g_pp.failId = k;
    Log("pause page: %d entries in the game's menus, \"Restart\" is number %d, and %d when the mission has failed", n, g_pp.id,
        g_pp.failId);
    return (failed ? g_pp.failId : g_pp.id) >= 0;
}

static bool PauseOurs() { return HudNew() && !g_pp.bad && PageKind() && PauseFind(); }

// guide: ZSaveLoadDisable::Setup
static bool PauseOff(int e) {
    static int never = Ini("nosave", 0);  // test: started without a profile, where the original hangs in both
    return (e == PE_LOAD || e == PE_SAVE) && (never || LevelNo() == 13 || SceneIs("HideOut"));
}

static int PauseList(int* e) {
    int n = 0;
    if (PageKind() == 2) {
        for (int k : { PE_RESTART, PE_LOAD, PE_QUIT }) e[n++] = k;
        return n;
    }
    for (int k = 0; k < PE_N; k++)
        if (k != PE_PADS || g_want > 1) e[n++] = k;
    return n;
}

static const float PP_STEP = 29, PP_RULE = 304;  // from entry to entry; the line in front of the players

static Pop PauseWhere(int W, int H) {
    const float s = min(UiScale(), min(W / 660.0f, H / 500.0f));
    return Pop(floorf((W - 640 * s) / 2), floorf((H - 480 * s) / 2), s);
}

// the middle of the first entry; "Mission failed" says above it why
static float PauseFirst() { return PageKind() == 2 && *g_failSays ? 46.5f + PP_STEP : 46.5f; }

static int PauseLeads() {  // whose buttons count; 0: everybody's
    const int i = PageKind() == 2 ? 0 : g_pauseBy;
    return g_n > 1 && i >= 1 && i <= g_n && ((i == 1 && g_dev[1] < 0) || (g_dev[i] >= 0 && RawOf(g_dev[i]).ok)) ? i : 0;
}

static void PausePress(int e) {
    u8* x = MenuXml();
    if (!x || PauseOff(e)) return;
    MenuSound(e == PE_RESUME ? 13 : 5);
    if (e == PE_PADS) {
        g_naming = 0;
        SwapStart();
        return;
    }
    static const int FROM[PE_N] = { -2, -1, 0, 0, 1, 2, 3 }, FAILED[PE_N] = { 0, 0, 0, 0, 1, 0, 2 };
    const bool failed = PageKind() == 2;
    Log("%s page: entry %d chosen", failed ? "failed" : "pause", e);
    g_nameEnds = true;  // the game gets buttons again when everything has been let go of
    g_pp.chosen = GetTickCount();
    ((bool(__fastcall*)(u8*, void*, u32))0x568570)(x, 0, failed ? g_pp.failId + FAILED[e] : g_pp.id + FROM[e]);
}

static void PauseFrame() {
    enum { UP = 1, DOWN, KEEP, LEAVE, CLICK };

    const DWORD now = GetTickCount();
    const int lead = PauseLeads();
    int key = 0;
    for (int i = 1; i <= max(g_want, 1) && !key; i++) {
        Pad& q = PadOf(i);
        if (!q.on || (lead && i != lead)) continue;
        key = q.now & XINPUT_GAMEPAD_A                             ? KEEP
              : q.now & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)  ? LEAVE
              : (q.now & XINPUT_GAMEPAD_DPAD_UP) || q.ly > 0.6f    ? UP
              : (q.now & XINPUT_GAMEPAD_DPAD_DOWN) || q.ly < -0.6f ? DOWN
                                                                   : 0;
    }
    if (!key && KeysHere() && lead < 2)
        for (auto& k : { std::pair<int, int>{ VK_RETURN, KEEP },
                         { VK_SPACE, KEEP },
                         { VK_ESCAPE, LEAVE },
                         { VK_UP, UP },
                         { VK_DOWN, DOWN } })
            if (!key && (GetAsyncKeyState(k.first) & 0x8000)) key = k.second;
    if (g_nameEnds) {
        if (!key) g_naming = 0, g_nameEnds = false;
        return;
    }
    if (!PageKind()) {  // closed by something else
        g_naming = 0;
        return;
    }
    static int fault = Ini("pausebreak", 0);  // test: the page fails after two seconds
    if (fault && now - g_pp.since > 2000) fault = 0, g_break = X_PAUSE;
    int e[PE_N];
    const int n = PauseList(e);
    g_pp.row = max(0, min(n - 1, g_pp.row));
    int over = -1, under = -1;
    if (MouseHere() && lead < 2 && g_pp.H) {
        const Pop p = PauseWhere(g_pp.W, g_pp.H);
        const float first = PauseFirst() - PP_STEP / 2;
        float at[2];
        ((void(__fastcall*)(void*, void*, float*))(*(void***)g_windows)[0x29C / 4])(g_windows, 0, at);
        if (at[0] >= p.x && at[0] < p.X(PP_RULE))
            for (int k = 0; k < n; k++)
                if (at[1] >= p.Y(first + k * PP_STEP) && at[1] < p.Y(first + (k + 1) * PP_STEP)) over = k;
        if (at[1] >= p.Y(456) && at[1] < p.Y(480) && at[0] >= g_pp.foot[0] && at[0] < g_pp.foot[1]) under = 1;
        static u32 steps;
        const bool moved = MouseStep(steps);
        if (!key && g_windows[0x1DD]) key = CLICK;
        if (moved && over >= 0 && over != g_pp.row && !key) g_pp.row = over, MenuSound(4);
        g_pp.mouse[0] = at[0], g_pp.mouse[1] = at[1];
    }
    if (const int w = key || g_pp.key < 0 || lead > 1 ? 0 : WheelTurn()) key = w > 0 ? UP : DOWN, g_pp.key = 0;
    if (g_pp.key < 0) {  // what opened the page is still held down
        if (OpenedBy(key, g_pp.key)) return;
    }
    if (key == g_pp.key) {
        if ((key != UP && key != DOWN) || (int)(now - g_pp.next) < 0) return;
        g_pp.next = now + 110;
    } else
        g_pp.key = key, g_pp.next = now + 400;
    if (!key) return;
    if (key == CLICK && under >= 0) key = LEAVE;
    if (key == UP || key == DOWN) {
        g_pp.row = (g_pp.row + (key == UP ? n - 1 : 1)) % n;
        MenuSound(4);
    } else if (key == LEAVE) {
        if (PageKind() == 1) PausePress(PE_RESUME);
    } else if (key == KEEP || over >= 0)
        PausePress(e[key == CLICK ? over : g_pp.row]);
}

// Once a frame: our page opens as soon as the game's menu is up, also after "Options" or a question has been closed again
static bool PauseAgain() {
    static LONG was = -1;
    if (!(UiState() & 4)) g_pp.row = 0;
    if (g_naming || !PauseOurs()) return false;
    // chosen, and the game has not got round to it yet
    if (g_pp.chosen && GetTickCount() - g_pp.chosen < 600) return false;
    g_pp.chosen = 0;
    if (PageKind() == 1) PauseShown();  // who has paused
    g_naming = PAUSEPAGE;
    g_nameEnds = false;
    g_pp.key = -1;
    g_pp.since = GetTickCount();
    if (was != g_changes) was = g_changes, Log("pause page: open, led by player %d", PauseLeads());
    return true;
}

static void PausePanel(int W, int H) {
    g_pp.W = W, g_pp.H = H;
    const Pop p = PauseWhere(W, H);
    const DWORD now = GetTickCount();
    const D3DCOLOR label = 0xFF9A9999, good = 0xFF6ECD6E, bad = 0xFFE44646;
    auto box = [&](float x0, float y0, float x1, float y1, D3DCOLOR c) {
        OvBox(p.X(x0), p.Y(y0), (x1 - x0) * p.s, max(1.0f, (y1 - y0) * p.s), c);
    };
    const bool failed = PageKind() == 2;
    OvFrame(p.x, p.y, 640 * p.s, 480 * p.s, p.s, 23, 23);
    p.put(25, 10.75f, failed ? "Mission failed" : "Game menu", C_WHITE, 0, F_HEADER);
    const int by = !failed && g_pauseBy >= 1 && g_pauseBy <= g_n ? g_pauseBy : 0;
    if (by && g_n > 1) {
        char t[100];
        sprintf_s(t, "Paused by %s", Who(by));
        p.put(615, 10.75f, t, ColourOf(by), 2, F_MENU, 380);
    }
    int e[PE_N];
    const int n = PauseList(e);
    static const char* const WORD[PE_N] = { "Resume game", "Options", "Assign controllers", "Restart", "Load game",
                                            "Save game",   "Quit" };
    static const char* const PATH[PE_N] = { "Buttons/ResumeGame", "Options/Options",   0,         "Buttons/Restart",
                                            "SaveLoad/LoadGame",  "SaveLoad/SaveGame", "QuitGame" };
    const float first = PauseFirst();
    if (first > 47) p.put(25, 46.5f, g_failSays, C_WHITE, 0, F_MENU, PP_RULE - 35);
    const D3DCOLOR breath = MenuBeat() << 24 | 0xFFFFFF;
    for (int k = 0; k < n; k++) {
        char t[100];
        if (!PATH[e[k]] || !LocText(PATH[e[k]], t, sizeof t)) strcpy_s(t, WORD[e[k]]);  // the game's own words, in its language
        if (k == g_pp.row) p.put(26, first + k * PP_STEP + 1, t, 0xFF000000, 0, F_MENU, PP_RULE - 35);  // its shadow stays
        p.put(25, first + k * PP_STEP, t,
              PauseOff(e[k])  ? 0xFF6E7174
              : k == g_pp.row ? breath
                              : C_ENTRY,
              0, F_MENU, PP_RULE - 35);
    }
    const bool alone = g_n < 2;  // one player: the original's layout, nothing beside the entries (owner, 29 December)
    if (!alone) box(PP_RULE, 36, PP_RULE + 1, 444, WIN_RULE), box(PP_RULE + 1, 36, PP_RULE + 2, 444, 0xFF4A4949);
    static const char* rank[MAXP + 1];
    static bool top[MAXP + 1];
    static DWORD at;
    const bool fresh = now - at > 500 || g_pp.since == now;
    if (fresh) at = now;
    const float x = 325, v = 405, right = 615;  // names and words in front, what they say, the right edge
    for (int i = 1; i <= g_n && !alone; i++) {
        u8* g = P[i].geom;
        if (!g) continue;
        if (fresh || !rank[i]) rank[i] = RankOf(i, &top[i]);
        const float y = 46.5f + (i - 1) * 102, one = y + 24, two = y + 45;
        const bool dead = Gone(i), down = g[0x13F4] && !dead;
        p.put(x, y, Who(i), ColourOf(i), 0, F_MENU, 150);
        if (failed) {
            const auto& f = g_fallen[i];
            const bool fell = g_fallenOf == g_changes && f.on;
            const bool how = fell && *f.how && strcmp(f.how, "Died");  // what did it is known
            p.put(right, y, rank[i], label, 2, F_MENU, 135);
            p.put(x, one, how ? "Died" : "Status", label);
            p.put(v, one,
                  how            ? f.how
                  : dead || fell ? "Dead"
                  : down         ? "Down"
                                 : "Alive",
                  how || dead || fell || down ? C_WHITE : good, 0, F_MENU, right - v);
            if (fell && *f.place) p.put(x, two, "Where", label), p.put(v, two, f.place, C_WHITE, 0, F_MENU, right - v);
            continue;
        }
        const float h = dead ? 0 : max(0.0f, min(1.0f, Health(g) / 100));
        p.put(x, one, "Health", label);
        box(v + 1, one - 2, v + 121, one + 4, 0xFF000000), box(v, one - 3, v + 120, one + 3, 0xFF545353);
        if (h > 0) box(v, one - 3, v + 120 * h, one + 3, 0xFFD61616);
        const int hand = HandOf(i);
        const bool none = i > 1 && g_dev[i] < 0 && Ini("make", -1) < 0;
        static const char* const KIND[] = { "Keyboard", "Xbox", "PlayStation", "Nintendo", "Steam Deck" };
        const float wide = p.put(right, two, none ? "No controller" : KIND[hand], none ? 0xFFE4B446 : label, 2);
        p.put(x, two, dead || down ? "Status" : "Rank", label);
        p.put(v, two,
              dead   ? "Dead"
              : down ? "Down"
                     : rank[i],
              dead || down ? bad
              : top[i]     ? good
                           : C_ENTRY,
              0, F_MENU, right - v - wide - 8);
        if (none || !ButtonsReady()) continue;  // his button for "yes"
        if (hand)
            ButtonAt(hand, 4, p.X(right - 7.5f), p.Y(y), 15 * p.s, 0xFFFFFFFF);
        else
            KeyAt("ENTER", p.X(right) - KeyWidth("ENTER", 14 * p.s), p.Y(y), 14 * p.s, 0xFFFFFFFF);
    }
    const int hand = HandOf(max(1, by));
    g_pp.foot[0] = g_pp.foot[1] = 0;
    if (!failed) {
        float at_ = 25;
        const float mid = 467.75f;
        if (ButtonsReady()) {
            if (hand)
                ButtonAt(hand, 5, p.X(at_ + 7.5f), p.Y(mid), 15 * p.s, 0xFFFFFFFF), at_ += 19;
            else
                at_ += KeyAt("ESC", p.X(at_), p.Y(mid), 14 * p.s, 0xFFFFFFFF) / p.s + 5;
        }
        at_ += p.put(at_, mid, Word("Buttons/Back", "Back"), C_ENTRY);
        g_pp.foot[0] = p.X(15), g_pp.foot[1] = p.X(at_ + 10);
    }
    if (PauseLeads() < 2) MouseDraw(H, hand == 0);
    g_pp.shown = true;
}
