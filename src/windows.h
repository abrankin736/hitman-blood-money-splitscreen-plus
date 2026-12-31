// The game's own windows (option "New display and menus"; drafts of 28 December): options and their pages, saving and loading,
// the questions, the profiles. They stay the game's, with its font, size and places (owner); only room is made for signs. - the
// places: in the text of the menus (menu/ingame.xml, menu/frontend.xml), while it is read
//  - signs (button of the controller, or Esc and Enter), the letters for the name of a profile: drawn on top by us
// From the game (guide: IWindowInterface::SetupGUIElements, IGUIElement): entries are in "Menu" unless they name a font, the next
// line is the height of the letters + LineSpace further down, side by side there are 5 dots between them. The middle of a word
// is 5.25 dots above its Y.
enum { WK_NONE, WK_MISSION, WK_MAIN, WK_PROFILE };

static const struct {
    const char* word;
    float x;
} WIN_ANSWER[] = { { "Yes", 26 },    { "No", 80 },       { "Ok", 26 },    { "Retry", 26 },
                   { "Delete", 26 }, { "Continue", 26 }, { "Cancel", 26 } };

static int WinKind(const char* n) {
    static const char* const BOTH[] = { "OptionMenu",       "SoundMenu",    "GraphicMenu",
                                        "RenderOptionMenu", "ControlsMenu", "ButtonConfiguration" };
    static const char* const MISSION[] = { "IngameMenu",
                                           "MissionFailedMenu",
                                           "SelectSaveGameMenu",
                                           "SelectLoadGameMenu",
                                           "RestartConfirmationDialog",
                                           "QuitGameConfirmationDialog",
                                           "QuitGameDialog",
                                           "RestartDialog" };
    static const char* const PROFILE[] = { "ProfileMenu", "EnterProfileNameMenu", "LoadSelectProfileMenu",
                                           "DeleteSelectProfileMenu" };
    if (!HudNew()) return WK_NONE;
    const bool first = InMainMenu();
    if (!first && !g_mission) return WK_NONE;
    for (const char* w : BOTH)
        if (!strcmp(n, w)) return first ? WK_MAIN : WK_MISSION;
    if (!strncmp(n, "SplitScreenMenu", 15)) return first ? WK_MAIN : WK_MISSION;
    if (first) {
        for (const char* w : PROFILE)
            if (!strcmp(n, w)) return WK_PROFILE;
    } else
        for (const char* w : MISSION)
            if (!strcmp(n, w)) return WK_MISSION;
    return WK_NONE;
}

// The answers of a question or a message, side by side: room for the sign in front of each
static int WindowsAsk(std::string& s, bool mission) {
    int ask = 0;
    if (!HudNew()) return 0;
    const std::string teach = "Text=\"Buttons/Back\" Font=\"Menu\" X=\"30\" Y=\"233\"";  // the words in Death of a Showman
    for (size_t at = 0; (at = s.find(teach, at)) != s.npos; ask++) s.replace(at + teach.find("30"), 2, "47"), at += teach.size();
    for (size_t at = 0; (at = s.find("<Window Name=\"", at)) != s.npos;) {
        size_t end = s.find("</Window>", at);
        const std::string head = s.substr(at, s.find('>', at) - at);
        const bool small_ = head.find("Template=\"SaveLoadDialog\"") != head.npos;
        if (end == s.npos) break;
        std::string page = s.substr(at, end - at);
        const size_t was = page.size();
        auto put = [&](const char* text, const char* x) {
            for (const char* path : { "", "Buttons/" }) {
                const std::string t = std::string(" Text=\"") + path + text + "\"", place = std::string(" X=\"") + x + "\"";
                for (size_t k = 0; (k = page.find(t, k)) != page.npos; k += place.size() + t.size()) page.insert(k, place), ask++;
            }
        };
        if (small_) {
            const bool two = page.find(" Text=\"Retry\"") != page.npos || page.find(" Text=\"Delete\"") != page.npos;
            for (auto& a : WIN_ANSWER) put(a.word, strcmp(a.word, "No") ? strcmp(a.word, "Cancel") || !two ? "26" : "100" : "80");
        } else if (mission)
            put("No", "79");
        if (page.size() != was) s.replace(at, end - at, page), end += page.size() - was;
        at = end;
    }
    return ask;
}

// The boxes of the game's own pages (Graphics and its page behind): half a dot beside the others and so grey and soft, where ours
// are clear (issue 37). Theirs are left out of the menu, ours are drawn at the same place; the rest of a row stays the game's
static const struct {
    const char *page, *option;
    int row[2];  // in the main menu, in the pause menu
} WIN_BOX[] = { { "GraphicMenu", "ShowBlood", { 0, 0 } },
                { "GraphicMenu", "Subtitles", { 1, 1 } },
                { "GraphicMenu", "PipCam", { 2, 2 } },
                { "RenderOptionMenu", "SelfShadows", { 2, 2 } },
                { "RenderOptionMenu", "EnableVSync", { 9, 8 } } };

static bool g_winBoxes;

static int WindowsBoxes(std::string& s) {
    const size_t of = s.find("<Template Name=\"CheckBoxTemplate\""), end = of == s.npos ? of : s.find("/>", of);
    int n = 0;
    g_winBoxes = false;
    if (end == s.npos || !Ini("ownboxes", 1)) return 0;
    s.insert(end + 2,
             "\n<ButtonGraphicDefinition Name=\"SplitBoxEmpty\" H=\"14\" GraphicsOnly=\"True\"></ButtonGraphicDefinition>\n"
             "<Template Name=\"SplitBoxRow\" Type=\"CheckBox\" BGChecked=\"SplitBoxEmpty\" BGUnchecked=\"SplitBoxEmpty\" "
             "Template=\"LeftPosX\" />");
    for (auto& b : WIN_BOX) {
        const std::string was = std::string("Template=\"CheckBoxTemplate\" Option=\"") + b.option + "\"",
                          now = std::string("Name=\"SplitBox") + b.option + "\" Template=\"SplitBoxRow\" Option=\"" + b.option +
                                "\"";
        for (size_t at = 0; (at = s.find(was, at)) != s.npos; at += now.size(), n++) s.replace(at, was.size(), now);
    }
    g_winBoxes = n > 0;
    return n;
}

// The places. After our own pages are in, they know the menu of a mission by the place of its boxes
static void WindowsMenu(std::string& s) {
    if (!HudNew()) return;
    const bool mission = s.find("Name=\"CheckBoxOffset\" X=\"200\"") != s.npos;
    auto change = [&s](const std::string& what, const std::string& to) {
        int n = 0;
        for (size_t at = 0; (at = s.find(what, at)) != s.npos; at += to.size(), n++) s.replace(at, what.size(), to);
        return n;
    };
    int back = 0, ask = 0;
    const int boxes = WindowsBoxes(s);
    if (mission) {
        for (const char* more : { "", " SaveToMainIni=\"True\"" })
            change(std::string("SaveOptions=\"True\"") + more + " Text=\"Buttons/Accept\"",
                   std::string("X=\"56\" SaveOptions=\"True\"") + more + " Text=\"Buttons/Accept\"");
        back = change("Text=\"Buttons/Back\" Font=\"Menu\" Template=\"BottomLeftPos\"",
                      "X=\"47\" Text=\"Buttons/Back\" Font=\"Menu\" Template=\"BottomLeftPos\"");
    } else {
        back = change("X=\"240\" Y=\"623\"", "X=\"262\" Y=\"623\"");
        back += change("Cancel=\"True\" Text=\"Buttons/Cancel2\"", "X=\"410\" Cancel=\"True\" Text=\"Buttons/Cancel2\"");
    }
    ask = WindowsAsk(s, mission);
    Log("windows: %s, %d times back or cancel, %d answers, %d boxes", mission ? "mission" : "main menu", back, ask, boxes);
}

// ---- signs on top

struct WinPlace {  // places in a window, in its own dots
    float s, x0, y0;

    WinPlace(int W, int H, float w, float h) : s(UiScale()), x0(W / 2 - w * s / 2), y0(H / 2 - h * s / 2) {}

    // in front of a word that begins at x, around the height mid
    void sign(float x, float mid, int button, const char* key) const {
        const int make = HandOf(1);
        const float cy = y0 + mid * s;
        if (make)
            ButtonAt(make, button, x0 + (x - 13) * s, cy, 17 * s, 0xFFFFFFFF);
        else if (key)
            KeyAt(key, x0 + (x - 5) * s - KeyWidth(key, 15 * s), cy, 15 * s, 0xFFFFFFFF);
    }
};

static float WinWide(int font, const char* path, const char* ours) {
    char t[60];
    strcpy_s(t, Word(path, ours));
    _strupr_s(t);
    return OvWidth(font, t, 1);
}

static u8* WinTop() {  // guide: the topmost window
    u8* x = MenuXml();
    u8* top = x ? ((u8 * (__fastcall*)(u8*, void*))0x565BB0)(x, 0) : 0;
    return top && Readable(top, 0xA0) ? top : 0;
}

static u8* WinFocus() {  // guide: ZXMLGUISystem::GetElementInFocus
    u8* x = MenuXml();
    return x ? ((u8 * (__fastcall*)(u8*, void*))0x566390)(x, 0) : 0;
}

// which entry this is: its text is one of its fields
static bool WinSays(u8* el, const char* word) {
    char path[40];
    sprintf_s(path, "Buttons/%s", word);
    return PauseOpens(el, word) || PauseOpens(el, path);
}

static float WinHigh(u8* el) {  // where the entry stands in the game's plane, from above or below; 0: not known
    if (!el || !Readable(el, 0x6C)) return 0;
    const u32 v = *(u32*)(el + 0x68);
    u8* g = v > 0x10000 && Readable((void*)v, 0x20) ? (u8*)v : GeomOf(v);
    if (!g || !Readable(g, 0x20)) return 0;
    float x[12] = {};
    GetXf(g, x);
    return x[10];
}

static u8* WinEntry(u8* win, const char* word) {
    const int n = min(44, *(int*)(win + 0x9C));
    if (n <= 0 || !Readable(win + 0xA0, 4 * n)) return 0;
    for (int k = 0; k < n; k++) {
        u8* el = *(u8**)(win + 0xA0 + 4 * k);
        if (el && WinSays(el, word)) return el;
    }
    return 0;
}

static bool WinAsks() {  // a window that can be answered with "No" is open
    u8* win = HudNew() ? WinTop() : 0;
    return win && WinEntry(win, "No");
}

static const float WIN_FOOT = 467.75f;  // the middle of the lowest line, 640 x 480

// The answers: the button that chooses, in front of the one that is chosen
static void WinAnswer(int W, int H, u8* win, bool small_) {
    if (!HandOf(1)) return;
    u8* on = WinFocus();
    if (on && small_)
        for (auto& a : WIN_ANSWER)
            if (WinSays(on, a.word)) {
                const bool second = !strcmp(a.word, "Cancel") && (WinEntry(win, "Retry") || WinEntry(win, "Delete"));
                WinPlace(W, H, 350, 200).sign(second ? 100 : a.x, 186.75f, 4, 0);
                return;
            }
    const bool yes = on && WinSays(on, "Yes"), no = on && !yes && WinSays(on, "No");
    if (small_ || (!yes && !no)) return;
    // how far down they are depends on how long the question is: counted from "Back", whose place is known
    const float a = WinHigh(on), b = WinHigh(WinEntry(win, "Back")), up = fabsf(a - b);
    if (a && b && up > 40 && up < 440) WinPlace(W, H, 640, 480).sign(yes ? 25.0f : 79.0f, WIN_FOOT - up, 4, 0);
}

// ---- the letters for a profile's name

static u8* NameField() {
    u8* m = GameData() ? *(u8**)(GameData() + 0xA1C) : 0;
    u8* el = m ? ((u8 * (__fastcall*)(u8*, void*, const char*))0x563CE0)(m, 0, "EnterProfileName") : 0;
    return el && Readable(el, 0x260) && WordAt(el) == 0x7A37BC ? el : 0;
}

static void NameSend(u32 what) {  // a letter, or 0xC: the last one goes (guide: ZGUIEdit::Click)
    u8* el = NameField();
    if (el) ((void(__fastcall*)(u8*, void*, u32, int, u8*))(*(void***)el)[3])(el, 0, what, 0, MenuXml());
}

template<class F> static bool WinPress(F which) {  // the first entry of the game's windows for which that is so is pressed
    u8* x = MenuXml();
    u8* all = x ? *(u8**)(x + 0x428) : 0;
    if (!all || !Readable(all, 0x200C)) return false;
    for (int k = 0, n = min(1024, *(int*)(all + 0x2008)); k < n; k++) {
        u8* el = *(u32*)(all + k * 8 + 0xC) ? 0 : *(u8**)(all + k * 8 + 8);
        if (!el || !Readable(el, 4) || !Readable(*(void**)el, 16) || !which(el)) continue;
        ((bool(__fastcall*)(u8*, void*, u32))0x568570)(x, 0, k);
        return true;
    }
    return false;
}

static void NameMake() {  // "Create profile" is pressed
    WinPress([](u8* el) { return (*(u32**)el)[3] == 0x6878A0; });
}

// The game's pages with "Accept" and "Cancel": Start or Space accepts, whichever entry is chosen (wish of the owner, 29 December)
static bool WinAccepts() {
    if (!HudNew() || g_naming) return false;
    const char* n = TopWindow();
    if (!WinKind(n)) return false;
    for (const char* w : { "SoundMenu", "GraphicMenu", "RenderOptionMenu", "ControlsMenu", "ButtonConfiguration" })
        if (!strcmp(n, w)) return true;
    return false;
}

static void AcceptFrame() {
    static bool was = true;  // still held since before the page came: not meant for it
    bool is = KeysHere() && (GetAsyncKeyState(VK_SPACE) & 0x8000);
    for (int i = 1; i <= max(g_want, 1); i++) is = is || (PadOf(i).on && PadMay(i) && PadOf(i).now & XINPUT_GAMEPAD_START);
    const bool press = is && !was;
    was = is;
    if (!press || !WinAccepts()) return;
    u8* top = WinTop();
    u8* accept = top ? WinEntry(top, "Accept") : 0;
    const bool done = accept && WinPress([accept](u8* el) { return el == accept; });
    Log("windows: accept, %s", done ? "pressed" : "not found");
}

static void WindowsFrame(int, int) {
    AcceptFrame();

    enum { NONE, UP, DOWN, LEFT, RIGHT, LESS, PICK, MAKE };

    static int held;
    static DWORD next;
    const bool on = InMainMenu() && HudNew() && !g_naming && !strcmp(TopWindow(), "EnterProfileNameMenu") && NameField();
    if (on && !g_gridPads) held = -1, g_grid.at = 0, g_grid.drawn = 0, Log("windows: the letters for a profile's name");
    g_gridPads = on;
    if (!on) return;
    const DWORD now = GetTickCount();
    int key = NONE;
    for (int i = 1; i <= max(g_want, 1) && !key; i++) {
        Pad& q = PadOf(i);
        if (!q.on) continue;
        key = q.now & XINPUT_GAMEPAD_A                             ? PICK
              : q.now & (XINPUT_GAMEPAD_Y | XINPUT_GAMEPAD_START)  ? MAKE
              : q.now & XINPUT_GAMEPAD_X                           ? LESS
              : (q.now & XINPUT_GAMEPAD_DPAD_UP) || q.ly > 0.6f    ? UP
              : (q.now & XINPUT_GAMEPAD_DPAD_DOWN) || q.ly < -0.6f ? DOWN
              : (q.now & XINPUT_GAMEPAD_DPAD_RIGHT) || q.lx > 0.6f ? RIGHT
              : (q.now & XINPUT_GAMEPAD_DPAD_LEFT) || q.lx < -0.6f ? LEFT
                                                                   : NONE;
    }
    bool click;
    const int under = GridMouse(click);
    if (click && under >= 0 && under < GRID_N) NameSend(GRID[under]);
    if (click && under == GRID_LESS) NameSend(0xC);
    if (held < 0) {  // what opened the page is still held down
        if (!key) held = NONE;
        return;
    }
    if (key == held) {
        if (!key || key > LESS || (int)(now - next) < 0) return;
        next = now + 110;
    } else
        held = key, next = now + 400;
    if (key >= UP && key <= RIGHT)
        GridMove(key == RIGHT ? 1 : key == LEFT ? -1 : 0, key == DOWN ? 1 : key == UP ? -1 : 0), MenuSound(4);
    else if (key == PICK)
        NameSend(GRID[g_grid.at]);
    else if (key == LESS)
        NameSend(0xC);
    else if (key == MAKE)
        NameMake();
}

static void NameLetters(int W, int H) {
    const WinPlace p(W, H, 1024, 768);
    const float s = p.s, mx = W / 2.0f, my = H / 2.0f;
    GridText(mx - 238 * s, my - 99 * s, 52.8f * s, 51 * s, s);
    p.sign(262, 617.75f, 5, "ESC");
    p.sign(782 - WinWide(F_MENU, "CreateProfile", "Create profile"), 617.75f, 7, "ENTER");
    p.sign(420, 617.75f, 6, 0);
    const float x = p.x0 + 420 * s, y = p.y0 + 612.5f * s, w = OvWidth(F_MENU, "DELETE", s);
    OvLine(F_MENU, x, y, s, "DELETE", C_ENTRY);
    GridFoot(0, 0, 0, 0, 0);  // "Back" and "Create profile" are the game's, and it takes their clicks
    GridFoot(1, x - 22 * s, y - 6 * s, x + w + 6 * s, y + 20 * s);
    GridFoot(2, 0, 0, 0, 0);
}

static bool WinAfter() {  // the pages after a mission
    char s[80];
    strcpy_s(s, g_scene);
    _strlwr_s(s);
    return strstr(s, "saveandcontinue") || strstr(s, "postmission");
}

static bool WinsShown() {  // one of the game's windows that gets signs
    if (g_naming || !HudNew()) return false;
    const char* n = TopWindow();
    if (!*n) return false;
    for (const char* w : { "TrainingBriefing", "CreditsMenu", "CreditsEndMenu" })
        if (!strcmp(n, w)) return true;
    if (g_gridPads || WinKind(n)) return true;
    u8* top = g_mission || InMainMenu() || WinAfter() ? WinTop() : 0;
    return top && *(float*)(top + 0x74) == 350;
}

// The row of a page of the game: in the main menu and in a mission as on our pages, only one has its lines closer together
static float WinRow(const OwnPlace& p, const char* page, int row) {
    const bool close = p.left && !strcmp(page, "RenderOptionMenu");
    return p.my + (close ? -202 + row * 26 : (p.left ? -199 : -170) + row * 29) * p.s;
}

// The original's sliders are the one thing on its pages without a shadow. Where they are: in the text of its menus (rows, how far
// from the words, how long); the rows are those of our pages (OwnWhere)
static void SliderShades(int W, int H, const char* n) {
    static const struct {
        const char* page;
        u32 rows[2];  // which have a slider: in the main menu, in the pause menu
        float from[2], wide[2];
    } PAGE_[] = { { "SoundMenu", { 0x1F, 0x1F }, { 12, 160 }, { 120, 100 } },
                  { "ControlsMenu", { 4, 4 }, { 12, 150 }, { 100, 100 } },
                  { "RenderOptionMenu", { 0xDF3, 0x2F3 }, { 11, 203 }, { 50, 50 } } };

    const OwnPlace p = OwnWhere(W, H);
    const float s = p.s, d = OvShade(s);
    for (auto& a : PAGE_) {
        if (strcmp(n, a.page) || !d) continue;
        const float x = (p.left ? p.x : p.slide - 12 * s) + a.from[p.left] * s, w = a.wide[p.left] * s, h = 8 * s;
        for (int r = 0; r < 14; r++) {
            if (!(a.rows[p.left] >> r & 1)) continue;
            const float y = WinRow(p, n, r) + 4 * s;
            OvBox(x + d, y + h, w, d, 0xFF000000), OvBox(x + w, y + d, d, h - d, 0xFF000000);
        }
    }
}

static void WinBoxes(int W, int H, const char* n) {
    u8* m = g_winBoxes ? *(u8**)(GameData() + 0xA1C) : 0;
    if (!m) return;
    const OwnPlace p = OwnWhere(W, H);
    const float s = p.s;
    for (auto& b : WIN_BOX) {
        if (strcmp(n, b.page)) continue;
        char name[40];
        sprintf_s(name, "SplitBox%s", b.option);
        u8* el = ((u8 * (__fastcall*)(u8*, void*, const char*))0x563CE0)(m, 0, name);
        if (!el || !Readable(el, 0xA4)) continue;
        OwnBox(p.left ? p.x + 203 * s : p.slide, WinRow(p, n, b.row[p.left]) - s, 17 * s, s, BribeTicked(el),
               (C_ENTRY & 0xFFFFFF) | (WinFocus() == el ? MenuBeat() : 255) << 24);
    }
}

static void WinText(int W, int H) {
    if (g_naming) return;
    const char* n = TopWindow();
    if (!*n) return;
    WinBoxes(W, H, n);  // also when the new display is switched off now: the menu was read before that
    if (!HudNew() || !ButtonsReady()) return;
    SliderShades(W, H, n);
    if (g_gridPads) {
        NameLetters(W, H);
        return;
    }
    auto is = [n](std::initializer_list<const char*> l) {
        for (const char* w : l)
            if (!strcmp(n, w)) return true;
        return false;
    };
    const int kind = WinKind(n);
    const bool leave = WinAccepts();
    if (kind == WK_MISSION) {
        const WinPlace p(W, H, 640, 480);
        const bool ask = is({ "RestartConfirmationDialog", "QuitGameConfirmationDialog", "QuitGameDialog", "RestartDialog" });
        if (leave)
            p.sign(56, WIN_FOOT, 11, "SPACE"), p.sign(615 - WinWide(F_MENU, "Buttons/Cancel2", "Cancel"), WIN_FOOT, 5, "ESC");
        else if (ask || is({ "OptionMenu", "SelectSaveGameMenu", "SelectLoadGameMenu" }))
            p.sign(47, WIN_FOOT, 5, "ESC");
        if (ask)
            if (u8* top = WinTop()) WinAnswer(W, H, top, false);
    } else if (kind == WK_MAIN) {
        const WinPlace p(W, H, 1024, 768);
        if (leave)
            p.sign(376 - WinWide(F_MENU, "Buttons/Accept", "Accept"), 623.75f, 11, "SPACE"), p.sign(410, 623.75f, 5, "ESC");
        else if (is({ "OptionMenu" }))
            p.sign(376 - WinWide(F_MENU, "Buttons/Back", "Back"), 623.75f, 5, "ESC");
    } else if (kind == WK_PROFILE) {
        if (is({ "LoadSelectProfileMenu", "DeleteSelectProfileMenu" })) WinPlace(W, H, 1024, 768).sign(262, 617.75f, 5, "ESC");
    } else if (is({ "TrainingBriefing" })) {  // it hangs 100 dots below the upper edge (MenuHangs)
        WinPlace p(W, H, 640, 240);
        p.y0 = 100 * p.s;
        p.sign(47, 227.75f, 5, "ESC");
    } else if (is({ "CreditsMenu" })) {
        WinPlace(W, H, 1024, 768).sign(512 - WinWide(F_MENU, "Buttons/Back", "Back") / 2, 603.75f, 5, "ESC");
    } else if (is({ "CreditsEndMenu" })) {  // "Continue" comes late: only once it is the chosen one
        u8* on = WinFocus();
        if (on && WinSays(on, "Continue"))
            WinPlace(W, H, 1024, 768).sign(512 - WinWide(F_MENU, "Buttons/Continue", "Continue") / 2, 603.75f, 4, "ENTER");
    } else if (g_mission || InMainMenu() || WinAfter()) {
        u8* top = WinTop();
        if (top && *(float*)(top + 0x74) == 350) WinAnswer(W, H, top, true);
    }
}

// "Paused by" at the right in the bar of the game's window; false: this one has something else there, or is none of them
static bool WinPausedBy(int W, int H, const char* t, D3DCOLOR c) {
    const char* n = TopWindow();
    if (WinKind(n) != WK_MISSION) return false;
    if (!strcmp(n, "SelectSaveGameMenu")) return true;
    const WinPlace p(W, H, 640, 480);
    char up[100];
    strcpy_s(up, t);
    _strupr_s(up);
    const float s = p.s, x = p.x0 + 615 * s - OvWidth(F_MENU, up, s), y = p.y0 + 6.25f * s;
    OvLine(F_MENU, x, y, s, up, c);
    return true;
}
