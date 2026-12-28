// The pause page (option "New display and menus"): one page for everybody, led by whoever paused, with a line for each player.
// Drafted with the owner, 28 December. The game's own window "IngameMenu" stays open underneath, only unseen; choosing an entry
// presses the game's entry (OnCommand 0x568570, what a click of the mouse does), so loading, saving, its limits, quitting and
// what comes after them stay the game's. "Mission failed" (window "MissionFailedMenu") is the same page with three entries and,
// for
// each player, how and where he died (fell.h).
static const int PAUSEPAGE = -7;  // g_naming: this page is open. The game gets no buttons meanwhile

enum { PE_RESUME, PE_OPTIONS, PE_PADS, PE_RESTART, PE_LOAD, PE_SAVE, PE_QUIT, PE_N };

static struct {
    bool bad;  // ours has failed or the menu is built differently: the game's own is seen
    // number of the game's entry "Restart", here and on "Mission failed"; the others follow in the order of the text
    int id, failId;
    LONG of;  // for this start of a level
    int row, key;  // chosen, held down
    DWORD next, since, chosen;
    float mouse[2];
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
    return (e == PE_LOAD || e == PE_SAVE) && (never || LevelNo() == 13 || strstr(g_scene, "HideOut"));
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

struct PausePlace {
    float u, x0, y0, x1, y1, step;

    float X(float x) const { return x0 + x * u; }

    float Y(float y) const { return y0 + y * u; }
};

static PausePlace PauseWhere(int W, int H) {  // 680 x 368 of 864 x 480; narrower screens: smaller
    PausePlace p;
    p.u = min(H / 480.0f, W / 710.0f);
    p.x0 = floorf(W / 2 - 340 * p.u), p.x1 = p.x0 + 680 * p.u;
    p.y0 = floorf(H / 2 - 184 * p.u), p.y1 = p.y0 + 368 * p.u;
    p.step = 27;
    return p;
}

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
    int over = -1;
    if (KeysHere() && lead < 2 && g_windows && g_pp.H) {
        const PausePlace p = PauseWhere(g_pp.W, g_pp.H);
        float at[2];
        ((void(__fastcall*)(void*, void*, float*))(*(void***)g_windows)[0x29C / 4])(g_windows, 0, at);
        if (at[0] > p.x0 && at[0] < p.X(214))
            for (int k = 0; k < n; k++)
                if (at[1] >= p.Y(32 + k * p.step) && at[1] < p.Y(32 + (k + 1) * p.step)) over = k;
        const bool moved = at[0] != g_pp.mouse[0] || at[1] != g_pp.mouse[1];
        if (!key && g_windows[0x1DD]) key = CLICK;
        if (moved && over >= 0 && over != g_pp.row && !key) g_pp.row = over, MenuSound(4);
        g_pp.mouse[0] = at[0], g_pp.mouse[1] = at[1];
    }
    if (g_pp.key < 0) {  // what opened the page is still held down
        if (!key) g_pp.key = 0;
        return;
    }
    if (key == g_pp.key) {
        if ((key != UP && key != DOWN) || (int)(now - g_pp.next) < 0) return;
        g_pp.next = now + 110;
    } else
        g_pp.key = key, g_pp.next = now + 400;
    if (!key) return;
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
    const PausePlace p = PauseWhere(W, H);
    const float u = p.u, one = max(1.0f, floorf(u * .7f));
    const DWORD now = GetTickCount();
    auto put = [&](float x, float cy, const char* w, float k, D3DCOLOR c, int right = 0, float room = 0) {
        char t[100];
        strcpy_s(t, w);
        _strupr_s(t);
        float s = k * u, wide = OvWidth(F_MENU, t, s);
        if (room && wide > room * u) s *= room * u / wide, wide = room * u;
        OvLine(F_MENU, right ? p.X(x) - wide : p.X(x), p.Y(cy) - 6 * s, s, t, c);
        return wide / u;
    };
    auto box = [&](float x0, float y0, float x1, float y1, D3DCOLOR c) {
        OvBox(p.X(x0), p.Y(y0), (x1 - x0) * u, (y1 - y0) * u, c);
    };
    const bool failed = PageKind() == 2;
    OvBox(0, 0, (float)W, (float)H, failed ? 0x38000000 : 0x90000000);  // the red of a failed mission stays
    box(0, 0, 680, 22, 0xFF4A4A4A);
    OvBox(p.x0, p.y0, 680 * u, one, 0xFF7A7979);
    box(0, 22, 680, 368, 0xE6070707);
    OvBox(p.x0, p.y0, one, 368 * u, 0xFF646464);
    box(6, 7.5f, 13, 14.5f, failed ? 0xFFE01212 : 0xFFA9A8A7);
    put(18, 11, failed ? "Mission failed" : "Game menu", 1.1f, C_WHITE);
    if (failed) put(668, 11, g_failSays, .95f, 0xFFE44646, 1, 470);
    const int by = !failed && g_pauseBy >= 1 && g_pauseBy <= g_n ? g_pauseBy : 0;
    const D3DCOLOR mine = failed ? 0xFFECECEC : ColourOf(max(1, by));
    if (by && g_n > 1) {
        char t[100];
        sprintf_s(t, "Paused by %s", Who(by));
        put(668, 11, t, .95f, mine, 1, 400);
    }
    int e[PE_N];
    const int n = PauseList(e);
    static const char* const WORD[PE_N] = { "Resume game", "Options", "Assign controllers", "Restart", "Load game",
                                            "Save game",   "Quit" };
    static const char* const PATH[PE_N] = { "Buttons/ResumeGame", "Options/Options",   0,         "Buttons/Restart",
                                            "SaveLoad/LoadGame",  "SaveLoad/SaveGame", "QuitGame" };
    for (int k = 0; k < n; k++) {
        const float y = 34 + k * p.step;
        const bool on = k == g_pp.row, off = PauseOff(e[k]);
        if (on) box(1, y, 214, y + 22, 0xFF4A4A4A), box(1, y, 3.6f, y + 22, mine);
        char t[100];
        if (!PATH[e[k]] || !LocText(PATH[e[k]], t, sizeof t)) strcpy_s(t, WORD[e[k]]);  // the game's own words, in its language
        put(18, y + 11, t, 1.05f, off ? 0xFF6E7174 : on ? 0xFFFFFFFF : 0xFFB4B6B6, 0, 192);
    }
    OvBox(p.X(226), p.Y(30), one, 302 * u, 0xFF505050);
    static const char* rank[MAXP + 1];
    static bool top[MAXP + 1];
    static DWORD at;
    const bool fresh = now - at > 500 || g_pp.since == now;
    if (fresh) at = now;
    const int all = max(1, g_n);
    for (int i = 1; i <= all; i++) {
        u8* g = g_n > 1 ? P[i].geom : (u8*)Current().ptr;
        if (!g) continue;
        if (fresh || !rank[i]) rank[i] = RankOf(all > 1 ? i : 0, &top[i]);
        const float y = 32 + (i - 1) * 72.0f, x = 240;
        const D3DCOLOR c = ColourOf(i);
        const bool dead = g_n > 1 ? Gone(i) : Health(g) <= 0 || (failed && g_failDead), down = g[0x13F4] && !dead;
        box(x, y, 668, y + 64, 0xF2222324);
        box(x, y, x + 3, y + 64, c);
        put(x + 14, y + 13, Who(i), 1.1f, c, 0, 330);
        if (failed) {
            const auto& f = g_fallen[i];
            const bool fell = g_n > 1 && g_fallenOf == g_changes && f.on;
            const bool out = dead || down || fell;
            const bool how = fell && *f.how && strcmp(f.how, "Died");  // what did it is known
            put(x + 14, y + 34, how ? "Died" : "Status", .68f, 0xFF969C9E);
            put(x + 62, y + 34,
                how            ? f.how
                : dead || fell ? "Dead"
                : down         ? "Down"
                               : "Alive",
                .78f, out ? 0xFFE1E2E2 : 0xFF6ECD6E, 0, 350);
            const char* const room = fell ? f.place : "";
            if (*room) put(x + 14, y + 51, "Where", .68f, 0xFF969C9E), put(x + 62, y + 51, room, .78f, 0xFFE1E2E2, 0, 230);
            put(660, y + 51, rank[i], .68f, 0xFFA6ACAE, 1, 150);
            continue;
        }
        const float h = dead ? 0 : max(0.0f, min(1.0f, Health(g) / 100));
        put(x + 14, y + 34, "Health", .68f, 0xFF969C9E);
        box(x + 62, y + 30.5f, x + 182, y + 37.5f, 0xFF3C3E40);
        box(x + 62, y + 30.5f, x + 62 + 120 * h, y + 37.5f, 0xFFD61616);
        put(x + 14, y + 51, dead || down ? "Status" : "Rank", .68f, 0xFF969C9E);
        put(x + 62, y + 51,
            dead   ? "Dead"
            : down ? "Down"
                   : rank[i],
            .78f,
            dead || down ? 0xFFE44646
            : top[i]     ? 0xFF6ECD6E
                         : 0xFFE1E2E2,
            0, 170);
        const int hand = HandOf(i);
        const bool none = i > 1 && g_dev[i] < 0 && Ini("make", -1) < 0;
        static const char* const KIND[] = { "Keyboard and mouse", "Xbox controller", "PlayStation controller",
                                            "Nintendo controller" };
        put(660, y + 51, none ? "No controller" : KIND[hand], .68f, none ? 0xFFE4B446 : 0xFFB4B8B8, 1, 180);
        if (hand && !none && ButtonsReady()) ButtonAt(hand, 4, p.X(649), p.Y(y + 23), 21 * u, 0xFFFFFFFF);
    }
    OvBox(p.X(1), p.Y(346), 679 * u, one, 0xFF505050);
    const int hand = HandOf(max(1, by));
    float x = 12;
    if (ButtonsReady())
        for (int k = 0; k < (failed ? 1 : 2); k++) {
            if (hand)
                ButtonAt(hand, k ? 5 : 4, p.X(x + 7), p.Y(357.5f), 14 * u, 0xFFFFFFFF), x += 14;
            else
                x += KeyAt(k ? "ESC" : "ENTER", p.X(x), p.Y(357.5f), 13 * u, 0xFFFFFFFF) / u;
            x += 6 + put(x + 6, 357.5f, k ? "Back" : "Select", .85f, 0xFFD2D4D4) + 20;
        }
    if (hand == 0 && KeysHere()) {  // the game's own pointer is a piece of its window and unseen with it
        if (IDirect3DTexture9* t = Sign(415)) {  // 22 of its 128 x 64 dots are the arrow, its tip is at 1, 2
            const float m = max(1.0f, H / 720.0f), a = floorf(g_pp.mouse[0] - m), b = floorf(g_pp.mouse[1] - 2 * m);
            OvTex(t);
            OvQuad(a, b, a + 22 * m, b + 22 * m, 0, 0, 22 / 128.0f, 22 / 64.0f, 0xFFFFFFFF);
        }
    }
    g_pp.shown = true;
}
