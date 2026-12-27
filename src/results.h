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

static bool ResultsLarge() { return g_resultsPage && SizeOf(false) && strstr(g_scene, "postmission"); }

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
        else if (stays)
            buttons++;
        else if (el != part.npos)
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

static void ResultsHeading(std::string& s);

// true: s was changed
static bool ResultsMenu(std::string& s) {
    if (s.find("<Window Name=\"LevelPerformance\"") == s.npos) return false;
    g_resultsPage = false;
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
    if (g_resultsPage) ResultsHeading(t), s = t, Log("results: our pages, for %d", ResultsOf());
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

static const char* const RESULT_GROUP[3] = { "Kills", "Shots", "Stealth" };

// the game's word for it without its colon, or else ours
static const char* Word(const char* path, const char* ours) {
    static char b[8][60];
    static int k;
    char* t = b[k++ & 7];
    if (!path || !LocText((std::string("AllLevels/Interface/") + path).c_str(), t, 60)) strcpy_s(t, 60, ours);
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

// drawing in units of the page
struct Pane {
    int W, H;
    float s, lo, hi, top, bottom;

    Pane(int w, int h, float high) : W(w), H(h), s(UiScale()), top(89), bottom(89 + high) {
        const float half = ResultsHalf(s);
        lo = 320 - half, hi = 320 + half;
        const D3DCOLOR line = 0xC0969696;
        box(lo, top, hi, bottom, 0xCC06080A);
        box(lo, top, hi, top + 0.7f, line), box(lo, bottom - 0.7f, hi, bottom, line);
        box(lo, top, lo + 0.7f, bottom, line), box(hi - 0.7f, top, hi, bottom, line);
        box(lo + 3, top + 3, hi - 3, top + 17, 0xF0686868);
        box(lo + 3, bottom - 17, hi - 3, bottom - 3, 0xF0686868);
    }

    float X(float x) const { return floorf(W / 2 + (x - 320) * s + .5f); }

    float Y(float y) const { return floorf(H / 2 + (y - 240) * s + .5f); }

    void box(float x0, float y0, float x1, float y1, D3DCOLOR c) const {
        OvBox(X(x0), Y(y0), max(1.0f, X(x1) - X(x0)), max(1.0f, Y(y1) - Y(y0)), c);
    }

    // how: 0 from x to the right, 1 in the middle of x, 2 up to x; foot: where the capitals stand; never wider than most
    void put(float x, float foot, const char* text, float z, D3DCOLOR c, int how, float most = 1000) const {
        char t[60];
        strncpy_s(t, text, _TRUNCATE);
        _strupr_s(t);
        float w = OvWidth(F_MENU, t, 1);
        if (w * z > most) z = most / w;
        x -= how * w * z / 2;
        float y = H / 2 + (foot - 11 * z - 240) * s, l = W / 2 + (x - 320) * s;
        OvLine(F_MENU, l + z * s, y + z * s, z * s, t, (c >> 24) * 3 / 4 << 24);
        OvLine(F_MENU, l, y, z * s, t, c);
    }

    // the bar at the top: what it is and how much
    void strip(int n, const char* const* name, const char* const* value) const {
        float w[4], g[4], all = 0, q = 0.74f;
        for (int k = 0; k < n; k++) {
            char a[60], b[60];
            strcpy_s(a, name[k]), strcpy_s(b, value[k]);
            _strupr_s(a), _strupr_s(b);
            g[k] = OvWidth(F_MENU, a, 1) + 7;
            all += w[k] = g[k] + OvWidth(F_MENU, b, 1);
        }
        q = min(q, (hi - lo - 24 - 8 * (n - 1)) / all);
        float x = lo + 12, gap = (hi - lo - 24 - all * q) / max(1, n - 1);
        for (int k = 0; k < n; k++) {
            put(x, top + 14, name[k], q, 0xFFC8CECE, 0);
            put(x + g[k] * q, top + 14, value[k], q, 0xFFFFFFFF, 0);
            x += w[k] * q + gap;
        }
    }

    void rule(float y) const { box(lo + 3, y, hi - 3, y + 0.5f, 0x90828C8C); }

    // ten boxes, n of them filled (guide: ZLevelPerformanceNoise, a tenth of the figure each)
    void ten(float x, float y, float size, float step, int n, IDirect3DTexture9* skull) const {
        for (int k = 0; k < 10; k++, x += step) {
            const float d = size * 0.075f;
            const D3DCOLOR c = k < n ? 0xFFDCDCDC : 0xFF7E8484;
            box(x, y, x + size, y + size, c);
            box(x + d, y + d, x + size - d, y + size - d, 0xFF0A0C0E);
            if (k >= n) continue;
            if (!skull) {
                box(x + size * 0.26f, y + size * 0.26f, x + size * 0.74f, y + size * 0.74f, 0xFFECECEC);
                continue;
            }
            OvTex(skull);
            OvQuad(X(x + d), Y(y + d), X(x + size - d), Y(y + size - d), 0, 0, 1, 1, 0xFFFFFFFF);
        }
    }
};

static const D3DCOLOR R_SOFT = 0xFFAAB0B0, R_TEXT = 0xFFE4E8E8, R_FIGURE = 0xFFF0F0F0;

static IDirect3DTexture9* Skull() {
    static IDirect3DTexture9* t;
    static IDirect3DDevice9* of;
    typedef HRESULT(WINAPI * Make)(IDirect3DDevice9*, const void*, UINT, IDirect3DTexture9**);
    static Make make = (Make)GetProcAddress(GetModuleHandleA("d3dx9_27.dll"), "D3DXCreateTextureFromFileInMemory");
    if (of == g_ovDev) return t;
    of = g_ovDev;
    t = 0;
    HRSRC r = FindResourceA(g_self, MAKEINTRESOURCEA(356), (LPCSTR)RT_RCDATA);
    HGLOBAL g = r ? LoadResource(g_self, r) : 0;
    if (!make || !g || FAILED(make(g_ovDev, LockResource(g), SizeofResource(g_self, r), &t))) t = 0, Log("results: no skull");
    return t;
}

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
    const float h = min(14.5f, (312 - 81 - (why ? 10 : 0)) / (float)rows), z = min(0.88f, h * 0.064f);
    const Pane a(W, H, 81 + (why ? 10 : 0) + rows * h);
    const bool wide = n == 1 || a.hi - a.lo > 600;
    const float label = a.lo + (wide ? 74 : 12), first = label + (n > 1 ? 122 : 140), col = (a.hi - 6 - first) / cols;
    auto mid = [&](int i) { return first + col * ((i ? i : cols) - 0.5f); };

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

    if (n > 1) a.box(a.hi - 3 - col, a.top + 18, a.hi - 3, a.bottom - 18, 0x0DFFFFFF);
    float y = a.top + 31;
    for (int i = 0; i < cols; i++) {
        char rank[40];
        strcpy_s(rank, g_result[i].rank);
        if (!i) TeamRank(team, rank, sizeof rank);
        if (n == 1) {
            a.put(label, y + 4, Word("LevelRating", "Mission rating"), 0.95f, R_TEXT, 0, first - label);
            a.put(mid(0), y + 4, rank, 0.95f, 0xFFFFFFFF, 1, col - 6);
            break;
        }
        a.put(mid(i), y, i ? Who(i) : "Team", 0.95f, i ? ColourOf(i) : 0xFFFFFFFF, 1, col - 6);
        a.put(mid(i), y + 11, rank, 0.6f, R_SOFT, 1, col - 6);
    }
    y += 15;
    int group = -1, stripe = 0;
    for (int r = 0; r < ROWS; r++) {
        if (!show[r]) continue;
        if (RESULT[r].group != group) {
            group = RESULT[r].group;
            a.rule(y + 1.5f);
            y += 3;
            if (wide) a.put(a.lo + 10, y + h * 0.8f, RESULT_GROUP[group], z, C_BLUE, 0);
        }
        if (stripe++ & 1) a.box(label - 4, y, a.hi - 3, y + h, 0x08FFFFFF);
        const float foot = y + h * 0.8f;
        a.put(label, foot, Word(RESULT[r].word, RESULT[r].text), z * 0.94f, R_TEXT, 0, first - label);
        for (int i = 0; i < cols; i++)
            a.put(mid(i), foot, cell[r][i], RESULT[r].kind == RK_ARM ? z * 0.75f : z, some[r][i] ? R_FIGURE : 0x50F0F0F0, 1,
                  col - 6);
        y += h;
    }
    if (why) a.put(label, y + 9, g_shareWhy, 0.62f, R_SOFT, 0);
    static LONG of = -1;
    static int lost;
    if (n == 1 && of != g_changes) {
        of = g_changes;
        int own[0x120 / 4];
        memcpy(own, team, sizeof own);
        lost = (int)(Lost(own) + 0.5f);
    }
    if (n > 1 && g_shareAll < 0) return;
    a.put(label, a.bottom - 6, "Rating lost (%)", 0.82f, 0xFFFFFFFF, 0);
    for (int i = 0; i < cols; i++) {
        char t[12];
        sprintf_s(t, "%d", n == 1 ? lost : i ? g_share[i] : g_shareAll);
        a.put(mid(i), a.bottom - 6, t, 0.9f, 0xFFFFFFFF, 1);
    }
}

static void ResultsSecond(int W, int H, int* team) {  // noise, violence and rating
    const int n = ResultsOf(), rows = n > 1 ? n + 1 : 1;
    const Pane a(W, H, n > 1 ? 62.0f + 26 * rows : 160.0f);
    char v[3][40], rank[40];
    TimeText(team[0x9C / 4], v[0], sizeof v[0]);
    MoneyText(Account(), v[1], sizeof v[1]);
    const char *names[2] = { Word("Time", "Time"), Word("AccountBalance", "Account balance") }, *values[2] = { v[0], v[1] };
    a.strip(2, names, values);
    const char *noise = Word("Noise", "Noise"), *violence = Word("Violence", "Violence"),
               *rating = Word("LevelRating", "Mission rating");
    IDirect3DTexture9* skull = Skull();
    if (skull) OvFlush(), g_ovDev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    float y = a.top + 30;
    if (n > 1) {
        const float at = a.lo + 104, two = at + 172, last = (two + 158 + a.hi) / 2;
        a.put(at, y, noise, 0.8f, C_BLUE, 0);
        a.put(two, y, violence, 0.8f, C_BLUE, 0);
        a.put(last, y, rating, 0.8f, C_BLUE, 1);
        y += 5;
        for (int k = 1; k <= rows; k++, y += 26) {
            const int i = k <= n ? k : 0, *st = i ? g_result[i].st : team;
            a.rule(y);
            if (!i) a.box(a.lo + 3, y + 0.5f, a.hi - 3, y + 26, 0x0DFFFFFF);
            strcpy_s(rank, g_result[i].rank);
            if (!i) TeamRank(team, rank, sizeof rank);
            a.put(a.lo + 12, y + 17.5f, i ? Who(i) : "Team", 0.95f, i ? ColourOf(i) : 0xFFFFFFFF, 0, 86);
            a.ten(at, y + 6, 14, 15.6f, st[4] / 10, 0);
            a.ten(two, y + 6, 14, 15.6f, st[5] / 10, skull);
            a.put(last, y + 17.5f, rank, 0.82f, R_FIGURE, 1, a.hi - two - 166);
        }
    } else {
        y -= 7;
        for (int k = 0; k < 2; k++, y += 40) {
            a.put(a.lo + 14, y + 24, k ? violence : noise, 0.95f, R_TEXT, 0, 90);
            a.ten(a.lo + 112, y + 7, 26, 29.6f, team[4 + k] / 10, k ? skull : 0);
            a.rule(y + 39.5f);
        }
        TeamRank(team, rank, sizeof rank);
        a.put(a.lo + 14, y + 20, rating, 0.95f, R_TEXT, 0);
        a.put(a.hi - 14, y + 20, rank, 0.95f, 0xFFFFFFFF, 2);
    }
    if (skull) OvFlush(), g_ovDev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    u8* g = GameData();
    const int fame = max(0, min(100, *(int*)(g + 0xAD8 + *(u32*)(g + 0x6664) * 0x16F0)));
    const char* notor = Word("YourNotoriety", "Your notoriety");
    if (n > 1 && !_strnicmp(notor, "your ", 5)) notor += 5;  // it is everybody's
    a.put(a.lo + 12, a.bottom - 6, notor, 0.82f, 0xFFFFFFFF, 0);
    sprintf_s(v[2], "%d/100", fame);
    a.put(a.hi - 124, a.bottom - 6, v[2], 0.82f, 0xFFFFFFFF, 2);
    a.box(a.hi - 114, a.bottom - 14, a.hi - 10, a.bottom - 6, 0xFFDCDCDC);
    a.box(a.hi - 113, a.bottom - 13, a.hi - 11, a.bottom - 7, 0xFF0A0C0E);
    if (fame) a.box(a.hi - 112, a.bottom - 12, a.hi - 112 + fame, a.bottom - 8, 0xFFECECEC);
}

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

    const float h = 17;
    const Pane a(W, H, 52 + 7 * h);
    char v[2][40], rank[40];
    TimeText(team[0x9C / 4], v[0], sizeof v[0]);
    MoneyText(Account(), v[1], sizeof v[1]);
    const char *names[1] = { Word("Time", "Time") }, *values[1] = { v[0] };
    a.strip(1, names, values);
    TeamRank(team, rank, sizeof rank);
    const float l = max(a.lo + 14, 320 - 200.0f), r = min(a.hi - 14, 320 + 200.0f);
    float y = a.top + 22;
    for (int k = 0; k < 7; k++, y += h) {
        const char* t = ROW[k].sum < 0 ? rank : g_money[ROW[k].sum];
        if (k == 1 || k == 6) a.rule(y + 1.5f), y += 3;
        if (k > 1 && k < 6 && !(k & 1)) a.box(a.lo + 3, y, a.hi - 3, y + h, 0x08FFFFFF);
        const bool nil = !strpbrk(t, "123456789") && ROW[k].sum >= 0;
        a.put(l, y + 13, Word(ROW[k].word, ROW[k].ours), 0.9f, R_TEXT, 0);
        a.put(r, y + 13, t, 0.9f, nil ? 0x50F0F0F0 : 0xFFFFFFFF, 2);
    }
    a.put(l, a.bottom - 6, Word("TotalAccountBalance", "Total account balance"), 0.85f, 0xFFFFFFFF, 0);
    a.put(r, a.bottom - 6, v[1], 0.9f, 0xFFFFFFFF, 2);
}

static bool ResultsShown() { return ResultsOn() && (PageFront(g_moneyPage) || PageFront(g_perfPage) || PageFront(g_statPage)); }

static void ResultsText(int W, int H) {
    if (!ResultsOn()) return;
    void (*page)(int, int, int*) = PageFront(g_moneyPage)  ? ResultsThird
                                   : PageFront(g_perfPage) ? ResultsSecond
                                   : PageFront(g_statPage) ? ResultsFirst
                                                           : 0;
    if (!page) return;
    int team[0x120 / 4] = {};
    ((void(__fastcall*)(void*, void*, int*))0x6AFE20)(GameData() + 0xA58, 0, team);
    page(W, H, team);
}
