// The results pages for one to four players (wishes of the owner, 27 December; draft in docs/DECISIONS.md), one table on each:
// "Mission accomplished": a column for each player and one for the team, everything the game counts, in place of the ten rows of
// the original; rows in which nobody has anything are left out. "Mission performance": noise, violence and rating of everybody.
// "Mission breakdown": the money. The room behind them stays in sight all round.
// The game's pages keep their headings, bars and buttons, only "Upload scores" goes: there is nothing left to send them to.
// Some of their rows stay, far outside the picture: by them a page is known (stats.h, hRow), and the sums of money are read from
// them, as the game writes them in every language. The team's figures are the game's own (guide: GetLastCompletedLevelStats, PC
// 0x6AFE20). Option "New results pages", from the next page of results on.
static bool g_resultsPage;  // the menu text of this level has our page

static int ResultsOf() { return g_statOf > 1 ? g_statOf : 1; }

static float ResultsHalf(float s) {  // half of the table's width, in units of the page; alone as wide as the original
    int w, h;
    BriefScreen(w, h);
    return min(ResultsOf() > 1 ? 310.0f : 212.0f, w / s / 2 - 14);
}

static float ResultsScale() {  // all pages after a mission: nine tenths of the screen's height
    int w, h;
    BriefScreen(w, h);
    return min(w / 640.0f, h / 480.0f * 0.9f);
}

static bool ResultsLarge() { return g_resultsPage && SizeOf(false) && SceneIs("postmission"); }

static bool ResultsOn() { return g_resultsPage; }

// One page without its table. keep: the rows that stay, outside the picture. false: not the page we know
static bool ResultsWindow(std::string& s, const char* name, std::initializer_list<const char*> keep, int left) {
    size_t at = s.find(std::string("<Window Name=\"") + name + "\""), end = at == s.npos ? at : s.find("</Window>", at);
    if (end == s.npos) return false;
    std::string page = s.substr(at, end - at), to;
    int moved = 0, rows = 0, buttons = 0;
    for (size_t k = 0; k < page.size();) {
        size_t e = page.find("/>", k);
        if (e == page.npos) {
            to += page.substr(k);
            break;
        }
        std::string part = page.substr(k, e + 2 - k);
        k = e + 2;
        size_t el = part.rfind("<GuiElement");
        auto has = [&](const std::string& t) { return el != part.npos && part.find(t, el) != part.npos; };
        auto put = [&](int x) {
            size_t was = part.find(" X=\"", el);
            if (was != part.npos) part.erase(was, part.find('"', was + 4) + 1 - was);
            part.insert(el + 11, " X=\"" + std::to_string(x) + "\"");
        };
        bool stays = has("\"_TBar") || has("LS_BACK") || has("LS_CONTINUE") || has("RestartMission"), row = false;
        for (const char* id : keep) row |= has(std::string(" ID=\"") + id + "\"");
        if (has("\"_THeader\""))
            put(left + 4), moved++;
        else if (has("\"_TSubHeader\""))
            put(left + 54), moved++;
        else if (has("\"_TDot\""))
            put(left + 39), moved++;
        else if (row)
            put(-4000), rows++;
        else if (stays) {
            buttons++;  // as far in as in the game, seen from the table's edges
            if (has("LS_CONTINUE"))
                put(600 - left);
            else if (!has("\"_TBar"))
                put(left + 40);
        } else if (el != part.npos)
            part.erase(el);
        to += part;
    }
    if (moved != 3 || rows != (int)keep.size() || buttons < 4) {
        Log("results: '%s' is not the expected page (%d, %d, %d)", name, moved, rows, buttons);
        return false;
    }
    s.replace(at, end - at, to);
    return true;
}

static float BribesHalf(float s) {
    int w, h;
    BriefScreen(w, h);
    return min(310.0f, w / s / 2 - 14);
}

// The page of bribes: everything between the bars goes out of the picture. It has to stay on the page: the boxes are what the
// game lets one move between and tick, and it writes into the rest by name.
static bool BribesWindow(std::string& s, int left) {
    size_t at = s.find("<Window Name=\"Bribes\""), end = at == s.npos ? at : s.find("</Window>", at);
    if (end == s.npos) return false;
    std::string page = s.substr(at, end - at), to;
    int heads = 0, moved = 0, boxes = 0;
    for (size_t k = 0;;) {
        const size_t el = page.find("<GuiElement", k), e = el == page.npos ? el : page.find('>', el);
        if (e == page.npos) {
            to += page.substr(k);
            break;
        }
        to += page.substr(k, el - k);
        std::string part = page.substr(el, e + 1 - el);
        k = e + 1;
        auto has = [&](const char* t) { return part.find(t) != part.npos; };
        auto put = [&](int x) {
            const size_t was = part.find(" X=\"");
            if (was != part.npos) part.erase(was, part.find('"', was + 4) + 1 - was);
            part.insert(11, " X=\"" + std::to_string(x) + "\"");
        };
        if (has("\"_THeaderShadow\"") || has("\"_TBackground\"") || has("\"_TBackgroundOverlay\"")) continue;
        if (has("\"_THeader\""))
            put(left + 4), heads++;
        else if (has("\"_TSubHeader\""))
            put(left + 54), heads++;
        else if (has("\"_TDot\""))
            put(left + 39), heads++;
        else if (has("LS_CONTINUE"))
            put(600 - left);
        else if (has("LS_BACK"))
            put(left + 40);
        else if (has(" X=\""))
            put(-4000), moved++, boxes += has("ZGuiToggleBribes");
        to += part;
    }
    if (heads != 3 || boxes != 3 || moved < 14) {
        Log("results: 'Bribes' is not the expected page (%d, %d, %d)", heads, boxes, moved);
        return false;
    }
    s.replace(at, end - at, to);
    return true;
}

static bool g_bribesPage;
static void ResultsHeading(std::string& s);

// true: s was changed
static bool ResultsMenu(std::string& s) {
    if (s.find("<Window Name=\"LevelPerformance\"") == s.npos) return false;
    g_resultsPage = g_bribesPage = false;
    g_perfPage = g_moneyPage = 0;
    if (!Opt(O_RESULTS)) return false;
    g_resultsPage = true;  // for the width: it decides how large the page is drawn
    const int left = (int)(320 - ResultsHalf(SizeOf(false) ? ResultsScale() : 1));
    std::string t = s;
    g_resultsPage = ResultsWindow(t, "LevelPerformance", { "txtTotalKills" }, left) &&
                    ResultsWindow(t, "LevelPerformance2", { "Time" }, left) &&
                    ResultsWindow(t, "MissionBreakdown",
                                  { "PrimaryTargets", "RatingBonus", "DamageControl", "SuitRetrieval", "CustomWeaponsRetrieval",
                                    "TotalPayment" },
                                  left);
    if (g_resultsPage) {
        ResultsHeading(t), s = t;
        g_bribesPage = Opt(O_NEWHUD) && BribesWindow(s, (int)(320 - BribesHalf(SizeOf(false) ? ResultsScale() : 1)));
        Log("results: our pages, for %d%s", ResultsOf(), g_bribesPage ? ", and the bribes" : "");
    }
    return g_resultsPage;
}

enum { RK_SUM, RK_PART, RK_ARM, RK_TAPE, RK_SUITS };

static const struct {
    int group;
    const char* text;
    int kind;
    bool always;
    short at[3];
    const char* word;  // the game's own, in its language
} RESULT[] = { { 0, "Targets", RK_SUM, true, { 0x6C } },
               { 0, "Enemies", RK_SUM, false, { 0x40 } },
               { 0, "Civilians", RK_SUM, false, { 0x58 } },
               { 0, "Police", RK_SUM, false, { 0x50 } },
               { 0, "Head shots", RK_SUM, false, { 0x28 }, "Mission/txtHeadShots" },
               { 0, "Close combat", RK_SUM, false, { 0x78 } },
               { 0, "Fiber wire", RK_SUM, false, { 0x74 } },
               { 0, "Accidents", RK_SUM, false, { 0x34 }, "Mission/txtAccidentKills" },
               { 1, "Shots fired", RK_SUM, true, { 0x1C }, "Mission/txtShotsFired" },
               { 1, "Shots hit", RK_SUM, false, { 0x20 }, "Mission/txtShotsHit" },
               { 1, "Accuracy (%)", RK_PART, false, { 0x20, 0x1C } },
               { 1, "Preferred weapon", RK_ARM, false, {} },
               { 2, "Knocked out", RK_SUM, false, { 0x44 } },
               { 2, "Wounded", RK_SUM, false, { 0x48, 0x54, 0x5C } },
               { 2, "Disguises used", RK_SUITS, false, { 0x90 }, "LevelStats/LS_NumberOutfitChanges" },
               { 2, "Bodies hidden", RK_SUM, false, { 0x8C } },
               { 2, "Bodies found", RK_SUM, true, { 0xD0, 0xD4 }, "Mission/txtBodiesFound" },
               { 2, "Witnesses", RK_SUM, true, { 0x3C }, "Mission/txtWitnesses" },
               { 2, "Covers blown", RK_SUM, true, { 0xDC }, "Mission/txtCoversBlown" },
               { 2, "Failed searches", RK_SUM, false, { 0xC8 } },
               { 2, "Caught on camera", RK_TAPE, true, { 0xEC }, "Mission/txtCameraCaught" } };

// the game's word for it without its colon, or else ours
static void NoSigns(char* t) {  // "BACK {ZW_CANCEL}": what stands in brackets is a sign of the consoles
    for (char* a; (a = strchr(t, '{')) != 0;) {
        char* b = strchr(a, '}');
        if (!b) break;
        memmove(a, b + 1, strlen(b + 1) + 1);
    }
    while (*t == ' ') memmove(t, t + 1, strlen(t));
    for (size_t n = strlen(t); n && t[n - 1] == ' '; n--) t[n - 1] = 0;
}

static const char* Word(const char* path, const char* ours) {
    static char b[8][60];
    static int k;
    char* t = b[k++ & 7];
    if (!path || !LocText((std::string("AllLevels/Interface/") + path).c_str(), t, 60)) strcpy_s(t, 60, ours);
    NoSigns(t);
    for (size_t n = strlen(t); n && (t[n - 1] == ':' || t[n - 1] == ' '); n--) t[n - 1] = 0;
    return t;
}

// The same thing has the same words on all three pages, and they are the game's where it has some ("Fiber", "Enemies"). Only its
// last heading is out of line with "Mission accomplished" and "Mission performance".
static void ResultsHeading(std::string& s) {
    char t[60];
    const char was[] = "Text=\"MissionBreakdownDetails\"";
    size_t at = s.find(was);
    if (at != s.npos && LocText("AllLevels/Interface/MissionBreakdownDetails", t, sizeof t) &&
        !strcmp(t, "MISSION BREAKDOWN DETAILS"))
        s.replace(at, sizeof was - 1, "Text=\"MISSION BREAKDOWN\"");
}

// what stands in a row for him (0: the team); false: nothing worth mentioning
static bool ResultCell(int row, int i, const int* team, char* t, int size) {
    auto& r = RESULT[row];
    const int* st = i ? g_result[i].st : team;
    int n = 0;
    if (r.kind == RK_ARM) {
        strcpy_s(t, size, g_result[i].arm);
        if (g_statOf < 2) ArmName(team[0x80 / 4] > 0 ? team[0x7C / 4] : 0, t, size);
        return strcmp(t, "-") != 0;
    }
    if (r.kind == RK_PART) {
        int all = st[r.at[1] / 4];
        if (all)
            sprintf_s(t, size, "%d", (st[r.at[0] / 4] * 100 + all / 2) / all);
        else
            strcpy_s(t, size, "-");
        return all != 0;
    }
    if (r.kind == RK_SUITS)
        n = i ? g_result[i].suits : max(g_statOf > 1 ? g_result[0].suits : 0, st[r.at[0] / 4]);
    else
        for (int a : r.at)
            if (a) n += st[a / 4];
    if (r.kind == RK_TAPE)
        strcpy_s(t, size, n ? Word("Yes2", "Yes") : Word("No2", "No"));
    else
        sprintf_s(t, size, "%d", n);
    return n != 0;
}

static int HandOf(int i);
static bool ButtonsReady();
static float ButtonAt(int make, int at, float cx, float cy, float u, D3DCOLOR c), KeyWidth(const char* name, float u),
    KeyAt(const char* name, float x, float cy, float u, D3DCOLOR c);

// Drawing in units of the page. The look is the game's own (measured on "genericBackgroundCenter", draft of 28 December): one
// grey, 103, for the frame, the bars and the empty boxes; the frame one dot wide with a soft shadow around it, sums in a black
// field let into the bar, dotted lines between the rows, all words white
static const D3DCOLOR R_GREY = 0xFF676767, R_FIELD = 0xFF060709;

struct Pane {
    int W, H;
    float s, lo, hi, top, bottom, mx = 320, my = 240;  // mx, my: what lies in the middle of the screen

    Pane(int w, int h, float high, float wide = 0) : W(w), H(h), s(UiScale()), top(91), bottom(91 + high) {
        const float half = wide > 0 ? wide : ResultsHalf(s), line = 1.2f;
        lo = 320 - half, hi = 320 + half;
        glow(12, 0x90000000);
        box(lo, top, hi, bottom, 0xDB050608);
        box(lo, top, hi, top + line, R_GREY), box(lo, bottom - line, hi, bottom, R_GREY);
        box(lo, top, lo + line, bottom, R_GREY), box(hi - line, top, hi, bottom, R_GREY);
        box(lo + 4, top + 4, hi - 4, top + 22, R_GREY);
        box(lo + 4, bottom - 22, hi - 4, bottom - 4, R_GREY);
    }

    // only the measures, for a page that draws its own frame and counts in dots of 1280 x 720 (loadout.h)
    Pane(int w, int h, float scale, bool) : W(w), H(h), s(scale), lo(0), hi(1280), top(0), bottom(720), mx(640), my(360) {}

    float X(float x) const { return floorf(W / 2 + (x - mx) * s + .5f); }

    float Y(float y) const { return floorf(H / 2 + (y - my) * s + .5f); }

    void box(float x0, float y0, float x1, float y1, D3DCOLOR c) const {
        OvBox(X(x0), Y(y0), max(1.0f, X(x1) - X(x0)), max(1.0f, Y(y1) - Y(y0)), c);
    }

    void glow(float d, D3DCOLOR c) const {  // around the frame, gone after d units
        const float x[4] = { X(lo - d), X(lo), X(hi), X(hi + d) }, y[4] = { Y(top - d), Y(top), Y(bottom), Y(bottom + d) };
        OvTex(0);
        for (int j = 0; j < 3; j++)
            for (int i = 0; i < 3; i++) {
                if (i == 1 && j == 1) continue;
                auto at = [&](int a, int b) {
                    const bool in = a > 0 && a < 3 && b > 0 && b < 3;
                    return Vert{ x[a] - .5f, y[b] - .5f, 0, 1, in ? c : 0, 0, 0 };
                };
                const Vert q[4] = { at(i, j), at(i + 1, j), at(i, j + 1), at(i + 1, j + 1) };
                // cut from the corner that is dark, so it fades evenly to both sides
                static const int ONE[6] = { 0, 1, 2, 2, 1, 3 }, OTHER[6] = { 0, 1, 3, 0, 3, 2 };
                for (int k : (i == j ? OTHER : ONE)) g_vert.push_back(q[k]);
            }
    }

    // how: 0 from x to the right, 1 in the middle of x, 2 up to x; foot: where the capitals stand; never wider than most
    void put(float x, float foot, const char* text, float z, D3DCOLOR c, int how, float most = 1000) const {
        char t[60];
        strncpy_s(t, text, _TRUNCATE);
        _strupr_s(t);
        float w = OvWidth(F_MENU, t, 1);
        if (w * z > most) z = most / w;
        x -= how * w * z / 2;
        float y = H / 2 + (foot - 11 * z - my) * s, l = W / 2 + (x - mx) * s;
        OvLine(F_MENU, l + z * s, y + z * s, z * s, t, (c >> 24) * 3 / 4 << 24);
        OvLine(F_MENU, l, y, z * s, t, c);
    }

    // the same around the height mid
    void at(float x, float mid, const char* text, float z = 1, D3DCOLOR c = 0xFFFFFFFF, int how = 0, float most = 1000) const {
        const float w = OvWidth(F_MENU, Upper(text), 1);
        if (w * z > most) z = most / w;
        put(x, mid + 5.75f * z, text, z, c, how);
    }

    static const char* Upper(const char* t) {
        static char b[60];
        strncpy_s(b, t, _TRUNCATE);
        return _strupr_s(b), b;
    }

    // a black field at the right end of a bar (y: its upper edge)
    void field(float wide, float y) const { box(hi - 6 - wide, y + 1.6f, hi - 6, y + 16.4f, R_FIELD); }

    // the bar at the top: what it is and how much; the last one is the money and has the field
    void strip(int n, const char* const* name, const char* const* value) const {
        const float mid = top + 13, gap = 7, room = 100;
        char sum[60];
        sprintf_s(sum, "%s:", name[n - 1]);
        field(room, top + 4);
        at(hi - 12, mid, value[n - 1], 1, 0xFFFFFFFF, 2, room - 10);
        const float end = hi - 6 - room - 8, last = OvWidth(F_MENU, Upper(sum), 1);
        float w[4], v[4], all = last;
        for (int k = 0; k < n - 1; k++) {
            v[k] = OvWidth(F_MENU, Upper(name[k]), 1) + gap;
            all += w[k] = v[k] + OvWidth(F_MENU, Upper(value[k]), 1);
        }
        float x = lo + 10;
        const float q = min(1.0f, (end - x - 10 * (n - 1)) / all), space = (end - x - all * q) / max(1, n - 1);
        for (int k = 0; k < n - 1; k++) {
            at(x, mid, name[k], q), at(x + v[k] * q, mid, value[k], q);
            x += w[k] * q + space;
        }
        at(end, mid, sum, q, 0xFFFFFFFF, 2);
    }

    void rule(float y) const {  // the game's "genericHorizontalDots"
        for (float x = lo + 8; x < hi - 8; x += 3) box(x, y, x + 1, y + 1, 0xFF6E7474);
    }

    // ten boxes, n of them filled (guide: ZLevelPerformanceNoise, a tenth of the figure each)
    void ten(float x, float y, float size, float step, int n, IDirect3DTexture9* skull) const {
        for (int k = 0; k < 10; k++, x += step) {
            const float d = max(1.0f, size * 0.07f), in = size * 0.286f;
            box(x, y, x + size, y + size, k < n ? 0xFFC8CCCC : R_GREY);
            box(x + d, y + d, x + size - d, y + size - d, R_FIELD);
            if (k >= n) continue;
            if (!skull) {
                box(x + in, y + in, x + size - in, y + size - in, 0xFFECECEC);
                continue;
            }
            OvTex(skull);
            OvQuad(X(x + d), Y(y + d), X(x + size - d), Y(y + size - d), 0, 0, 1, 1, 0xFFFFFFFF);
        }
    }

    // the signs in front of the game's words in the lower bar
    void signs(int left) const {  // left: 5 back; 0 none, "Restart" has no button of its own: left, then A
        if (!HudNew() || !ButtonsReady()) return;
        const float cy = Y(414.75f), x = lo + 40;
        const char* go = Word("LevelStats/LS_CONTINUE", "Continue");
        const float w = X(hi - 40) - OvWidth(F_MENU, Upper(go), 1) * s;
        if (const int make = HandOf(1)) {
            if (left) ButtonAt(make, left, X(x) - 12 * s, cy, 15 * s, 0xFFFFFFFF);
            ButtonAt(make, 4, w - 12 * s, cy, 15 * s, 0xFFFFFFFF);
            return;
        }
        if (left == 5) KeyAt("ESC", X(x) - 5 * s - KeyWidth("ESC", 14 * s), cy, 14 * s, 0xFFFFFFFF);
        KeyAt("ENTER", w - 5 * s - KeyWidth("ENTER", 14 * s), cy, 14 * s, 0xFFFFFFFF);
    }
};

static const D3DCOLOR R_SOFT = 0xFFAFB6B6;

static IDirect3DTexture9* Sign(int id);  // loadout.h

static IDirect3DTexture9* Skull() { return Sign(356); }

static void MoneyText(int m, char* t, int size) {
    const char* sign = m < 0 ? "-" : "";
    m = abs(m);
    if (m >= 1000000)
        sprintf_s(t, size, "%s$%d,%03d,%03d", sign, m / 1000000, m / 1000 % 1000, m % 1000);
    else if (m >= 1000)
        sprintf_s(t, size, "%s$%d,%03d", sign, m / 1000, m % 1000);
    else
        sprintf_s(t, size, "%s$%d", sign, m);
}

static int Account() {
    u8* link = GameData() + 0xA58;
    return *(int*)(link + 0x7C + *(u32*)(link + 0x5C0C) * 0x16F0);
}

static void TimeText(u32 ms, char* t, int size) {
    u32 sec = ms / 1000;
    if (sec >= 3600)
        sprintf_s(t, size, "%u:%02u:%02u", sec / 3600, sec / 60 % 60, sec % 60);
    else
        sprintf_s(t, size, "%02u:%02u", sec / 60, sec % 60);
}

static void TeamRank(const int* team, char* t, int size) {
    char p[80];
    if (team[3])
        sprintf_s(p, "NewsPaper/Statistics/Rating/SpecialRating%d", team[3]);
    else
        sprintf_s(p, "NewsPaper/Statistics/Rating/%dx%d", team[2], team[1]);
    if (!LocText(p, t, size)) strcpy_s(t, size, RANK[max(0, min(6, team[2]))][max(0, min(6, team[1]))]);
}

static void ResultsFirst(int W, int H, int* team) {  // what everybody did
    const int ROWS = sizeof RESULT / sizeof *RESULT, n = ResultsOf(), cols = n > 1 ? n + 1 : 1;
    char cell[ROWS][MAXP + 1][28];
    bool some[ROWS][MAXP + 1], show[ROWS];
    int rows = 0;
    for (int r = 0; r < ROWS; r++) {
        show[r] = RESULT[r].always;
        for (int i = 0; i < cols; i++) show[r] |= some[r][i] = ResultCell(r, i, team, cell[r][i], sizeof cell[r][i]);
        rows += show[r];
    }
    const bool why = n > 1 && g_shareAll > 0 && *g_shareWhy;
    int parts = 0;
    for (int r = 0, was = -1; r < ROWS; r++)
        if (show[r] && RESULT[r].group != was) was = RESULT[r].group, parts++;
    const float head = n > 1 ? 56.0f : 48.0f, foot = why ? 40.0f : 28.0f, gaps = 4.0f * (parts - 1);
    const float h = min(16.0f, (305 - head - foot - gaps) / rows), z = min(1.0f, h / 15);
    const Pane a(W, H, head + foot + gaps + rows * h);
    const float label = a.lo + 12, first = a.lo + 155, col = (a.hi - 8 - first) / cols, right = a.hi - 14;
    auto mid = [&](int i) { return first + col * ((i ? i : cols) - 0.5f); };
    // alone the figures stand at the right edge, as in the original
    auto cellAt = [&](int i, float y, const char* t, float q) {
        a.at(n > 1 ? mid(i) : right, y, t, q, 0xFFFFFFFF, n > 1 ? 1 : 2, n > 1 ? col - 6 : 230);
    };

    char v[4][40];
    TimeText(team[0x9C / 4], v[0], sizeof v[0]);
    sprintf_s(v[1], "%d", team[0x88 / 4]);
    int guns = max(0, team[0xF4 / 4]), suit = team[0xA4 / 4];
    if (guns)
        sprintf_s(v[2], "%d weapon%s%s", guns, guns == 1 ? "" : "s", suit ? ", suit" : "");
    else
        strcpy_s(v[2], suit ? "Suit" : "Nothing");
    MoneyText(Account(), v[3], sizeof v[3]);
    const char *names[4] = { Word("Time", "Time"), Word("LevelStats/LS_NumberOfSaves", "Saves"), "Left behind",
                             Word("AccountBalance", "Account balance") },
               *values[4] = { v[0], v[1], v[2], v[3] };
    a.strip(4, names, values);

    float y = a.top + 34;
    for (int i = 0; i < cols; i++) {
        char rank[40];
        strcpy_s(rank, g_result[i].rank);
        if (!i) TeamRank(team, rank, sizeof rank);
        if (n == 1) {
            a.at(label, y, Word("LevelRating", "Mission rating"));
            cellAt(0, y, rank, 1);
            break;
        }
        a.at(mid(i), y, i ? Who(i) : "Team", 1, i ? ColourOf(i) : 0xFFFFFFFF, 1, col - 6);
        a.at(mid(i), y + 13, rank, 0.72f, R_SOFT, 1, col - 6);
    }
    y = a.top + head;
    int group = -1;
    for (int r = 0; r < ROWS; r++) {
        if (!show[r]) continue;
        if (RESULT[r].group != group) {
            if (group >= 0) a.rule(y + 1.5f), y += 4;
            group = RESULT[r].group;
        }
        a.at(label, y + h / 2, Word(RESULT[r].word, RESULT[r].text), z, 0xFFFFFFFF, 0, first - label);
        for (int i = 0; i < cols; i++) cellAt(i, y + h / 2, cell[r][i], n > 1 && RESULT[r].kind == RK_ARM ? z * 0.78f : z);
        y += h;
    }
    if (why) a.at(label, y + 7, g_shareWhy, 0.72f, R_SOFT, 0, a.hi - a.lo - 24);
    a.signs(0);
    static LONG of = -1;
    static int lost;
    if (n == 1 && of != g_changes) {
        of = g_changes;
        int own[0x120 / 4];
        memcpy(own, team, sizeof own);
        lost = (int)(Lost(own) + 0.5f);
    }
    if (n > 1 && g_shareAll < 0) return;
    a.at(label, a.bottom - 13, "Rating lost (%)");
    for (int i = 0; i < cols; i++) {
        char t[12];
        sprintf_s(t, "%d", n == 1 ? lost : i ? g_share[i] : g_shareAll);
        cellAt(i, a.bottom - 13, t, 1);
    }
}

static void ResultsSecond(int W, int H, int* team) {  // noise, violence and rating
    const int n = ResultsOf(), rows = n > 1 ? n + 1 : 1;
    const Pane a(W, H, n > 1 ? 79.0f + 26 * rows : 160.0f);
    char v[3][40], rank[40];
    TimeText(team[0x9C / 4], v[0], sizeof v[0]);
    MoneyText(Account(), v[1], sizeof v[1]);
    const char *names[2] = { Word("Time", "Time"), Word("AccountBalance", "Account balance") }, *values[2] = { v[0], v[1] };
    a.strip(2, names, values);
    const char *noise = Word("Noise", "Noise"), *violence = Word("Violence", "Violence"),
               *rating = Word("LevelRating", "Mission rating");
    IDirect3DTexture9* skull = Skull();
    if (skull) OvFlush(), g_ovDev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    if (n > 1) {
        const float at = a.lo + 110, two = at + 176, last = (two + 158 + a.hi) / 2;
        float y = a.top + 34;
        a.at(at, y, noise);
        a.at(two, y, violence);
        a.at(last, y, rating, 1, 0xFFFFFFFF, 1, a.hi - two - 166);
        y += 13;
        for (int k = 1; k <= rows; k++, y += 26) {
            const int i = k <= n ? k : 0, *st = i ? g_result[i].st : team;
            a.rule(y - .5f);
            strcpy_s(rank, g_result[i].rank);
            if (!i) TeamRank(team, rank, sizeof rank);
            a.at(a.lo + 12, y + 13, i ? Who(i) : "Team", 1, i ? ColourOf(i) : 0xFFFFFFFF, 0, 92);
            a.ten(at, y + 6, 14, 15.6f, st[4] / 10, 0);
            a.ten(two, y + 6, 14, 15.6f, st[5] / 10, skull);
            a.at(last, y + 13, rank, 1, 0xFFFFFFFF, 1, a.hi - two - 166);
        }
    } else {
        float y = a.top + 23;
        for (int k = 0; k < 2; k++, y += 40) {
            a.at(a.lo + 12, y + 20, k ? violence : noise, 1, 0xFFFFFFFF, 0, 94);
            a.ten(a.lo + 112, y + 7, 26, 30, team[4 + k] / 10, k ? skull : 0);
            a.rule(y + 39.5f);
        }
        TeamRank(team, rank, sizeof rank);
        a.at(a.lo + 12, y + 16, rating);
        a.at(a.hi - 14, y + 16, rank, 1, 0xFFFFFFFF, 2);
    }
    if (skull) OvFlush(), g_ovDev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    u8* g = GameData();
    const int fame = max(0, min(100, *(int*)(g + 0xAD8 + *(u32*)(g + 0x6664) * 0x16F0)));
    const char* notor = Word("YourNotoriety", "Your notoriety");
    if (n > 1 && !_strnicmp(notor, "your ", 5)) notor += 5;  // it is everybody's
    a.at(a.lo + 12, a.bottom - 13, notor);
    sprintf_s(v[2], "%d/100", fame);
    a.at(a.hi - 122, a.bottom - 13, v[2], 1, 0xFFFFFFFF, 2);
    a.field(108, a.bottom - 22);
    if (fame) a.box(a.hi - 112, a.bottom - 17.5f, a.hi - 112 + fame * 1.04f, a.bottom - 8.5f, 0xFFECECEC);
    a.signs(5);
}

static int Purse(int i);  // purse.h

static void ResultsThird(int W, int H, int* team) {  // the money

    static const struct {
        const char *word, *ours;
        int sum;
    } ROW[] = { { "LevelRating", "Mission rating", -1 },
                { "mbd/missionObjectives", "Objectives", 0 },
                { "RatingBonus", "Rating bonus", 1 },
                { "mbd/missionDamageControl", "Damage control", 2 },
                { "mbd/missionSuitRetrival", "Suit retrieval", 3 },
                { "mbd/missionCustomWeapons", "Custom weapons retrieval", 4 },
                { "TotalMissionEarnigs", "Total mission earnings", 5 } };

    const int own = g_pay.shown ? g_pay.players : 0;  // own money: what each has got of it
    // the game's own distance; closer if "Back" would be covered
    const float h = min(21.0f, (own ? 237.0f : 999.0f) / (8 + own));
    const Pane a(W, H, 62 + 7 * h + (own ? 4 + (own + 1) * h : 0));
    char v[2][40], rank[40];
    TimeText(team[0x9C / 4], v[0], sizeof v[0]);
    MoneyText(Account(), v[1], sizeof v[1]);
    TeamRank(team, rank, sizeof rank);
    const float l = max(a.lo + 12, 320 - 200.0f), r = min(a.hi - 14, 320 + 200.0f), foot = a.bottom - 13;
    a.at(l, a.top + 13, Word("Time", "Time")), a.at(r, a.top + 13, v[0], 1, 0xFFFFFFFF, 2);
    float y = a.top + 26;
    for (int k = 0; k < 7; k++, y += h) {
        if (k == 1 || k == 6) a.rule(y + 1.5f), y += 4;
        a.at(l, y + h / 2, Word(ROW[k].word, ROW[k].ours), 1, 0xFFFFFFFF, 0, 250);
        a.at(r, y + h / 2, ROW[k].sum < 0 ? rank : g_money[ROW[k].sum], 1, 0xFFFFFFFF, 2, r - l - 160);
    }
    if (own) {
        a.rule(y + 1.5f), y += 4;
        a.at(l, y + h / 2, "Own pay and account", 1, C_BLUE, 0, r - l - 230);
        a.at(r - 115, y + h / 2, "Earned", 1, C_BLUE, 2), a.at(r, y + h / 2, "Account", 1, C_BLUE, 2);
        y += h;
    }
    for (int i = 1; i <= own; i++, y += h) {
        MoneyText(g_pay.got[i], v[0], sizeof v[0]);
        a.at(l, y + h / 2, Who(i), 1, ColourOf(i), 0, r - l - 230);
        a.at(r - 115, y + h / 2, v[0], 1, 0xFFFFFFFF, 2, 100);
        MoneyText(Purse(i), v[0], sizeof v[0]);
        a.at(r, y + h / 2, v[0], 1, 0xFFFFFFFF, 2, 100);
    }
    if (own) {
        a.at(l, foot, OptNum(O_OWNPAY) ? "Everybody is paid the same" : "Everybody is paid by own rating", 1, 0xFFFFFFFF, 0,
             r - l);
        a.signs(5);
        return;
    }
    a.at(l, foot, Word("TotalAccountBalance", "Total account balance"), 1, 0xFFFFFFFF, 0, r - l - 110);
    a.box(r - 100, a.bottom - 20.4f, r + 6, a.bottom - 5.6f, R_FIELD);
    a.at(r, foot, v[1], 1, 0xFFFFFFFF, 2, 94);
    a.signs(5);
}

static bool ResultsShown() { return ResultsOn() && (PageFront(g_moneyPage) || PageFront(g_perfPage) || PageFront(g_statPage)); }

static void BribesText(int W, int H);

static void ResultsText(int W, int H) {
    if (!ResultsOn()) return;
    BribesText(W, H);
    void (*page)(int, int, int*) = PageFront(g_moneyPage)  ? ResultsThird
                                   : PageFront(g_perfPage) ? ResultsSecond
                                   : PageFront(g_statPage) ? ResultsFirst
                                                           : 0;
    if (!page) return;
    int team[0x120 / 4] = {};
    ((void(__fastcall*)(void*, void*, int*))0x6AFE20)(GameData() + 0xA58, 0, team);
    page(W, H, team);
}

// ---- Bribes (draft of 28 December), in the manner of the pages before it. What can be bought, what it costs and what it does to
// the notoriety are the game's (money.xml, notoriety.xml; guide: ZGuiNoterietyIndicator::CalcNoterietyIndicator).
static const struct {
    const char *box, *word, *ours, *title, *text;
    int price, effect;  // in the game's tables
} BRIBE[3] = { { "BribesCivi", "BribeCivi", "Bribe civilians", "Another/txtBribeCiviTitle", "Another/txtBribeCiviText", 0x198,
                 0x28 },
               { "BribesPolice", "BribeChiefOfPolice", "Bribe chief of police", "Another/txtBribePoliceTitle",
                 "Another/txtBribePoliceText", 0x19C, 0x2C },
               { "BribesIdentity", "AcquireNewIdentity", "Acquire new identity", "Another/txtBribeIdentityTitle",
                 "Another/txtBribeIdentityText", 0x1A0, 0x30 } };

static struct {
    int W, H, at;  // the one that was chosen last
    float x0, x1, y0, step;  // the rows on the screen
    bool down;
    u32 steps;
} g_bribe;

static u8 *MenuXml(), *WinFocus();  // pause.h, windows.h
static const char* TopWindow();  // mainmenu.h
static bool MouseHere(), MouseStep(u32& known);
static void MouseAt(float* at);

static bool BribesShown() { return g_bribesPage && ResultsOn() && !g_naming && !strcmp(TopWindow(), "Bribes"); }

static u8* BribeBox(int k) {
    u8* m = *(u8**)(GameData() + 0xA1C);
    u8* el = m ? ((u8 * (__fastcall*)(u8*, void*, const char*))0x563CE0)(m, 0, BRIBE[k].box) : 0;
    return el && Readable(el, 0xA4) ? el : 0;
}

static bool BribeTicked(u8* el) { return el && (((int(__fastcall*)(u8*, void*))(*(void***)el)[14])(el, 0) & 255) != 0; }

static void BribesFrame(int, int) {  // the mouse: the boxes themselves are out of the picture
    if (!BribesShown() || !g_bribe.H || !MouseHere()) return;
    float m[2];
    MouseAt(m);
    const bool moved = MouseStep(g_bribe.steps), down = g_windows[0x1DD] != 0, click = down && !g_bribe.down;
    g_bribe.down = down;
    const int k = (int)floorf((m[1] - g_bribe.y0) / g_bribe.step);
    if (m[0] < g_bribe.x0 || m[0] >= g_bribe.x1 || k < 0 || k > 2) return;
    u8* el = BribeBox(k);
    if (!el || (!moved && !click)) return;
    if (WinFocus() != el) ((bool(__fastcall*)(u8*, void*, int))(*(void***)el)[10])(el, 0, 1);  // SetFocus
    if (click && el[0xA0]) ((void(__fastcall*)(u8*, void*, u32, int, u8*))(*(void***)el)[3])(el, 0, 0x7F, 0, MenuXml());
}

static void BribesText(int W, int H) {
    if (!BribesShown()) return;
    const Pane a(W, H, 258, BribesHalf(UiScale()));
    const float wide = a.hi - a.lo, split = a.lo + wide * .39f, step = 53;
    char v[60];
    MoneyText(Account(), v, sizeof v);
    const char *names[1] = { Word("AccountBalance", "Account balance") }, *values[1] = { v };
    a.strip(1, names, values);
    u8 *g = GameData(), *price = *(u8**)(g + 0x6984), *effect = *(u8**)(g + 0x6988), *on = WinFocus();
    int fame = max(0, min(100, *(int*)(g + 0xAD8 + *(u32*)(g + 0x6664) * 0x16F0))), then = fame;
    g_bribe.W = W, g_bribe.H = H, g_bribe.step = step * a.s;
    g_bribe.x0 = a.X(a.lo + 3), g_bribe.x1 = a.X(split - 4), g_bribe.y0 = a.Y(a.top + 26);
    for (int k = 0; k < 3; k++) {
        u8* el = BribeBox(k);
        if (!el) continue;
        const bool his = el == on, may = el[0xA0] != 0, tick = BribeTicked(el);
        if (his) g_bribe.at = k;
        if (tick) then = max(0, min(100, then + *(int*)(effect + BRIBE[k].effect)));
        const float y = a.top + 26 + k * step;
        if (his)
            a.box(a.lo + 3, y, split - 4, y + step - 4, 0xFF4A4A4A), a.box(a.lo + 3, y, a.lo + 5.5f, y + step - 4, 0xFFECECEC);
        const D3DCOLOR c = may || tick ? 0xFFFFFFFF : 0xFF6E7174;
        a.put(a.lo + 14, y + 21, Word(BRIBE[k].word, BRIBE[k].ours), .92f, c, 0, split - a.lo - 48);
        MoneyText(*(int*)(price + BRIBE[k].price), v, sizeof v);
        a.put(a.lo + 14, y + 39, v, .85f, may || tick ? C_BLUE : 0xFF6E7174, 0);
        const float x = split - 26;
        a.box(x, y + 17, x + 14, y + 31, c), a.box(x + 1, y + 18, x + 13, y + 30, 0xFF0A0C0E);
        if (tick) a.box(x + 3.5f, y + 20.5f, x + 10.5f, y + 27.5f, 0xFFECECEC);
    }
    a.box(split, a.top + 26, split + 1, a.bottom - 26, R_GREY);
    // what the chosen one is about, in the game's words
    auto& b = BRIBE[g_bribe.at];
    const float x = split + 14, room = a.hi - 14 - x, z = .78f;
    float y = a.top + 47;
    a.put(x, y, Word(b.title, b.ours), .92f, 0xFFFFFFFF, 0, room);
    char text[600] = "", line[60] = "", word[60];
    if (!LocText((std::string("AllLevels/Interface/") + b.text).c_str(), text, sizeof text)) LocText(b.text, text, sizeof text);
    y += 21;
    for (const char* t = text; y < a.bottom - 26;) {
        int n = 0;
        while (*t == ' ' || *t == '\r') t++;
        while (*t && !strchr(" \r\n", *t) && n < 58) word[n++] = *t++;
        word[n] = 0;
        char both[122];
        sprintf_s(both, "%s%s%s", line, *line ? " " : "", word);
        _strupr_s(both);
        const bool ends = !n || strlen(both) > 58 || OvWidth(F_MENU, both, z) > room;
        if (!ends) {
            strcpy_s(line, both);
            continue;
        }
        a.put(x, y, line, z, 0xFFE4E8E8, 0, room);
        y += 16.5f;
        strcpy_s(line, word);
        if (!*t && !n) break;
        if (*t == '\n' && !n) t++;
    }
    // before and after, as the original shows it while something is ticked
    a.at(a.lo + 12, a.bottom - 13, Word("YourNotoriety", "Your notoriety"));
    if (then != fame)
        sprintf_s(v, "%d > %d/100", fame, then);
    else
        sprintf_s(v, "%d/100", fame);
    a.at(a.hi - 122, a.bottom - 13, v, 1, 0xFFFFFFFF, 2);
    a.field(108, a.bottom - 22);
    const float bar = a.hi - 112;
    if (fame > then) a.box(bar, a.bottom - 17.5f, bar + fame * 1.04f, a.bottom - 8.5f, 0xFF6A6C6C);
    if (then) a.box(bar, a.bottom - 17.5f, bar + then * 1.04f, a.bottom - 8.5f, 0xFFECECEC);
    a.signs(5);
}
