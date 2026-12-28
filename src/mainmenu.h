// The main menu, the difficulty and the list of missions (option "New display and menus"; wish of the owner, 28 December: close
// to
// the original, only cleaner). They stay the game's own pages: only their text (menu/frontend.xml) is changed while it is read.
//  - the words keep the game's own font, size and places (owner, 28 December). "Eidos Online" is gone, there is nothing behind it
//    any more, and so is the line about uploading statistics; nine missions are seen at once instead of six
//  - the name of the game drawn new (art/gamelogo.py). On screens wider than 16:9 its top was cut off: it stands lower there
//  - the sign for "Back" in front of the word: the button of the controller player 1 holds, or Esc
static char g_backWord[32] = "Back";

// The page with the copyright stays for five seconds (guide: ZOpenWindowTimer, its own setting is "Time"). Option "Skip start-up
// videos": gone at once, like the films before it (movie.h)
static void MainStart(std::string& s) {
    if (!OptNum(O_STARTUP)) return;
    const size_t page = s.find("<Window Name=\"LegalScreenMenu\"");
    if (page == s.npos) return;  // another file of the menu
    const size_t end = s.find("</Window>", page);
    static const char TIMER[] = "Type=\"OpenWindowTimer\" Window=\"ProfileMenu\"";
    const size_t at = end == s.npos ? end : s.find(TIMER, page);
    const bool found = at != s.npos && at < end;
    if (found) s.insert(at + sizeof TIMER - 1, " Time=\"0.0\"");
    Log("main menu: the page with the copyright is %s", found ? "skipped" : "not found, it stays");
}

static bool MainMenu(std::string& s) {
    static const char MAIN[] = "<Window Name=\"MainMenu\" Template=\"Window\"",
                      HARD[] = "<Window Name=\"DifficultySelectMenu\" Template=\"DifficultySelectWindow\"",
                      LIST[] = "<Window Name=\"SelectMissionMenu\" Template=\"Window\"";
    if (!HudNew() || s.find(MAIN) == s.npos || s.find(HARD) == s.npos || s.find(LIST) == s.npos) return false;
    auto change = [&s](const std::string& what, const std::string& to) {
        const size_t at = s.find(what);
        if (at != s.npos) s.replace(at, what.size(), to);
        return at != s.npos;
    };
    const bool eidos =
        change("<GuiElement Type=\"OpenWindow\" Text=\"EidosOnline\" Window=\"EidosOnlineMenu\" Template=\"LeftPosX\" />", "");
    const bool list = change("NumVisibleButtons=\"6\" erLinkOut=\"True\"", "NumVisibleButtons=\"9\" erLinkOut=\"True\"");
    Log("main menu: Eidos Online taken out %d, nine missions %d", eidos, list);
    return true;
}

// what stands beside the difficulty: its last line is about uploading. 0: not one of these texts
static const char* MainWords(const char* n, const char* text) {
    if (!strcmp(n, "Buttons/Back") && text && strlen(text) < sizeof g_backWord) strcpy_s(g_backWord, text), NoSigns(g_backWord);
    static const char* const KIND[] = { "Rookie_PC", "Normal_PC", "Expert_PC", "Professional_PC" };
    static char to[4][400];
    for (int k = 0; k < 4 && text; k++) {
        if (!strstr(n, KIND[k]) || strlen(text) >= sizeof to[k] || !HudNew()) continue;
        strcpy_s(to[k], text);
        for (size_t end = strlen(to[k]); end && (to[k][end - 1] == '\n' || to[k][end - 1] == '\r'); end--) to[k][end - 1] = 0;
        char* last = strrchr(to[k], '\n');
        if (!last) return 0;
        *last = 0;
        return to[k];
    }
    return 0;
}

// the window that is open; "" if there is none
static const char* TopWindow() {
    u8* g = GameData();
    u8* m = g && Readable(g, 0xA20) ? *(u8**)(g + 0xA1C) : 0;
    u8* xml = m && Readable(m, 8) ? *(u8**)(m + 4) : 0;
    u8* top = xml ? ((u8 * (__fastcall*)(u8*, void*))0x565BB0)(xml, 0) : 0;
    return top && Readable(top, 40) ? (const char*)top + 4 : "";
}

static bool MainBack() {
    if (!InMainMenu() || !HudNew() || g_naming) return false;
    const char* w = TopWindow();
    return (!strcmp(w, "DifficultySelectMenu") || !strcmp(w, "SelectMissionMenu"));
}

static void MainBackText(int W, int H) {
    if (!MainBack() || !ButtonsReady()) return;
    const float s = UiScale(), end = W / 2.0f - 138 * s;
    const float x = end - OvWidth(F_MENU, g_backWord, s), y = H / 2.0f + 239.75f * s;
    if (HandOf(1))
        ButtonAt(HandOf(1), 5, x - 14 * s, y, 20 * s, 0xFFFFFFFF);
    else
        KeyAt("ESC", x - 6 * s - KeyWidth("ESC", 16 * s), y, 16 * s, 0xFFFFFFFF);
}

// The name of the game stands in a little scene of its own, seen by a camera that always shows the same width: the wider the
// screen, the less of the height. Its middle is 4.3 of 7.03 units above the middle at 16:9; that proportion is kept.
static void MainFrame() {
    static LONG level = -1;
    static int tries;
    if (level != g_changes) level = g_changes, tries = 0;
    if (tries > 40 || !InMainMenu() || !HudNew() || g_frame % 8) return;
    tries++;
    const float W = (float)*(int*)(*(u8**)0x81F820 + 0x84), H = (float)*(int*)(*(u8**)0x81F820 + 0x88);
    const float down = W > 0 ? 7.03f * (1 - 16 / 9.0f * H / W) * .778f : 0;
    if (down < .02f) {
        tries = 99;
        return;
    }
    u8 *name = Named("HMBMLogo$", false, 0), *glow = Named("LogoGlow_01$", false, 0), *eye = Named("LogoCamera$", false, 0);
    if (!name || !eye) return;
    tries = 99;
    float x[12], c[12];
    GetXf(eye, c), GetXf(name, x);
    // the camera's axis along which the name is 4.3 away from the middle is the upright one (the others: 7.0 and 30)
    for (int k = 0; k < 9; k += 3) {
        const float far4 = (x[9] - c[9]) * c[k] + (x[10] - c[10]) * c[k + 1] + (x[11] - c[11]) * c[k + 2];
        if (fabsf(fabsf(far4) - 4.3f) > .3f) continue;
        Log("main menu: the name of the game %.2f lower, axis %d", down, k / 3);
        for (u8* g : { name, glow }) {
            if (!g) continue;
            GetXf(g, x);
            for (int j = 0; j < 3; j++) x[9 + j] -= c[k + j] * (far4 > 0 ? down : -down);
            SetXf(g, x);
        }
        return;
    }
    Log("main menu: the name of the game stands elsewhere (%.1f %.1f %.1f, seen from %.1f %.1f %.1f), it stays", x[9], x[10],
        x[11], c[9], c[10], c[11]);
}
