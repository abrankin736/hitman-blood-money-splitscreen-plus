// The results page for two to four players (wish of the owner, 27 December; draft in docs/DECISIONS.md): one table with a column
// for
// each player and one for the team, everything the game counts, in place of the ten rows of the original. The room behind it
// stays in sight all round: the table is as high as it has rows, and rows in which nobody has anything are left out.
// The game's page keeps its heading, its bars and its buttons; of its rows only one stays, far outside the picture: with it the
// page is known (stats.h, hRow). The team's figures are the game's own (guide: GetLastCompletedLevelStats, PC 0x6AFE20).
// newresults=0: the page as it was.
static bool g_resultsPage;  // the menu text of this level has our page

static float ResultsHalf(float s) {  // half of the table's width, in units of the page
    int w, h;
    BriefScreen(w, h);
    return min(310.0f, w / s / 2 - 14);
}

static float ResultsScale() {  // all pages after a mission: nine tenths of the screen's height
    int w, h;
    BriefScreen(w, h);
    return min(w / 640.0f, h / 480.0f * 0.9f);
}

static bool ResultsLarge() { return g_resultsPage && g_statOf > 1 && SizeOf(false) && strstr(g_scene, "postmission"); }

static bool ResultsOn() { return g_resultsPage; }

// true: s was changed
static bool ResultsMenu(std::string& s) {
    static const int on = Ini("newresults", 1);
    size_t at = s.find("<Window Name=\"LevelPerformance\"");
    if (at == s.npos) return false;
    size_t end = s.find("</Window>", at);
    g_resultsPage = false;
    if (!on || g_statOf < 2 || end == s.npos) return false;
    std::string page = s.substr(at, end - at), to;
    const int left = (int)(320 - ResultsHalf(SizeOf(false) ? ResultsScale() : 1));
    int gone = 0, moved = 0;
    for (size_t k = 0; k < page.size();) {
        size_t e = page.find("/>", k);
        if (e == page.npos) {
            to += page.substr(k);
            break;
        }
        std::string part = page.substr(k, e + 2 - k);
        k = e + 2;
        size_t el = part.rfind("<GuiElement");
        auto has = [&](const char* t) { return el != part.npos && part.find(t, el) != part.npos; };
        auto put = [&](int x) {
            part.insert(el + 11, " X=\"" + std::to_string(x) + "\"");
            moved++;
        };
        if (has("\"_THeader\""))
            put(left + 4);
        else if (has("\"_TSubHeader\""))
            put(left + 54);
        else if (has("\"_TDot\""))
            put(left + 39);
        else if (has("ID=\"txtTotalKills\""))
            put(-4000);
        else if (has("\"_TBackground") || has("\"_TMission") || has("AccountBalance")) {
            part.erase(el);
            gone++;
        }
        to += part;
    }
    if (moved != 4 || gone < 20) {
        Log("results: the page is not the expected one (%d, %d)", moved, gone);
        return false;
    }
    s.replace(at, end - at, to);
    g_resultsPage = true;
    Log("results: our page, %d elements of the game's taken out", gone);
    return true;
}

enum { RK_SUM, RK_PART, RK_ARM, RK_TAPE, RK_SUITS };

static const struct {
    int group;
    const char* text;
    int kind;
    bool always;
    short at[3];
} RESULT[] = { { 0, "Targets", RK_SUM, true, { 0x6C } },
               { 0, "Guards", RK_SUM, false, { 0x40 } },
               { 0, "Civilians", RK_SUM, false, { 0x58 } },
               { 0, "Police", RK_SUM, false, { 0x50 } },
               { 0, "Head shots", RK_SUM, false, { 0x28 } },
               { 0, "Close combat", RK_SUM, false, { 0x78 } },
               { 0, "Fibre wire", RK_SUM, false, { 0x74 } },
               { 0, "Accidents", RK_SUM, false, { 0x34 } },
               { 1, "Shots fired", RK_SUM, true, { 0x1C } },
               { 1, "Shots hit", RK_SUM, false, { 0x20 } },
               { 1, "Accuracy (%)", RK_PART, false, { 0x20, 0x1C } },
               { 1, "Favourite weapon", RK_ARM, false, {} },
               { 2, "Knocked out", RK_SUM, false, { 0x44 } },
               { 2, "Wounded", RK_SUM, false, { 0x48, 0x54, 0x5C } },
               { 2, "Disguises used", RK_SUITS, false, { 0x90 } },
               { 2, "Bodies hidden", RK_SUM, false, { 0x8C } },
               { 2, "Bodies found", RK_SUM, true, { 0xD0, 0xD4 } },
               { 2, "Witnesses", RK_SUM, true, { 0x3C } },
               { 2, "Covers blown", RK_SUM, true, { 0xDC } },
               { 2, "Failed searches", RK_SUM, false, { 0xC8 } },
               { 2, "Caught on camera", RK_TAPE, true, { 0xEC } } };

static const char* const RESULT_GROUP[3] = { "Kills", "Shots", "Stealth" };

// what stands in a row for him (0: the team); false: nothing worth mentioning
static bool ResultCell(int row, int i, const int* team, char* t, int size) {
    auto& r = RESULT[row];
    const int* st = i ? g_result[i].st : team;
    int n = 0;
    if (r.kind == RK_ARM) {
        strcpy_s(t, size, g_result[i].arm);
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
        n = i ? g_result[i].suits : max(g_result[0].suits, st[r.at[0] / 4]);
    else
        for (int a : r.at)
            if (a) n += st[a / 4];
    if (r.kind == RK_TAPE)
        strcpy_s(t, size, n ? "Yes" : "No");
    else
        sprintf_s(t, size, "%d", n);
    return n != 0;
}

static void ResultsText(int W, int H) {
    if (!ResultsOn() || !StatsShown()) return;
    int team[0x120 / 4] = {};
    ((void(__fastcall*)(void*, void*, int*))0x6AFE20)(GameData() + 0xA58, 0, team);
    const float s = UiScale(), half = ResultsHalf(s), lo = 320 - half, hi = 320 + half;
    auto X = [&](float x) { return W / 2 + (x - 320) * s; };
    auto Y = [&](float y) { return H / 2 + (y - 240) * s; };
    auto box = [&](float x0, float y0, float x1, float y1, D3DCOLOR c) {
        float a = floorf(X(x0) + .5f), b = floorf(Y(y0) + .5f);
        OvBox(a, b, max(1.0f, floorf(X(x1) + .5f) - a), max(1.0f, floorf(Y(y1) + .5f) - b), c);
    };
    // how: 0 from x to the right, 1 in the middle of x, 2 up to x; foot: where the capitals stand; never wider than most
    auto put = [&](float x, float foot, const char* text, float z, D3DCOLOR c, int how, float most = 1000) {
        char t[60];
        strncpy_s(t, text, _TRUNCATE);
        _strupr_s(t);
        float w = OvWidth(F_MENU, t, 1);
        if (w * z > most) z = most / w;
        x -= how * w * z / 2;
        float top = Y(foot - 11 * z), l = X(x);
        OvLine(F_MENU, l + z * s, top + z * s, z * s, t, (c >> 24) * 3 / 4 << 24);
        OvLine(F_MENU, l, top, z * s, t, c);
    };
    const int ROWS = sizeof RESULT / sizeof *RESULT;
    char cell[ROWS][MAXP + 1][28];
    bool some[ROWS][MAXP + 1], show[ROWS];
    int rows = 0;
    for (int r = 0; r < ROWS; r++) {
        show[r] = RESULT[r].always;
        for (int i = 0; i <= g_statOf; i++) show[r] |= some[r][i] = ResultCell(r, i, team, cell[r][i], sizeof cell[r][i]);
        rows += show[r];
    }
    const bool why = g_shareAll > 0 && *g_shareWhy, wide = half > 300;
    const float top = 89, h = min(14.5f, (312 - 81 - (why ? 10 : 0)) / (float)rows), z = min(0.88f, h * 0.064f),
                bottom = top + 81 + (why ? 10 : 0) + rows * h, label = lo + (wide ? 74 : 12), first = label + 122,
                col = (hi - 6 - first) / (g_statOf + 1);
    auto mid = [&](int i) { return first + col * ((i ? i : g_statOf + 1) - 0.5f); };
    const D3DCOLOR line = 0xC0969696, bar = 0xF0686868, soft = 0xFFAAB0B0;
    box(lo, top, hi, bottom, 0xCC06080A);
    box(lo, top, hi, top + 0.7f, line), box(lo, bottom - 0.7f, hi, bottom, line);
    box(lo, top, lo + 0.7f, bottom, line), box(hi - 0.7f, top, hi, bottom, line);
    // the mission: time, saves, things left behind, money
    box(lo + 3, top + 3, hi - 3, top + 17, bar);
    {
        char v[4][40];
        u32 sec = team[0x9C / 4] / 1000;
        if (sec >= 3600)
            sprintf_s(v[0], "%u:%02u:%02u", sec / 3600, sec / 60 % 60, sec % 60);
        else
            sprintf_s(v[0], "%02u:%02u", sec / 60, sec % 60);
        sprintf_s(v[1], "%d", team[0x88 / 4]);
        int guns = max(0, team[0xF4 / 4]), suit = team[0xA4 / 4];
        if (guns)
            sprintf_s(v[2], "%d weapon%s%s", guns, guns == 1 ? "" : "s", suit ? ", suit" : "");
        else
            strcpy_s(v[2], suit ? "Suit" : "Nothing");
        u8* link = GameData() + 0xA58;
        int money = *(int*)(link + 0x7C + *(u32*)(link + 0x5C0C) * 0x16F0), m = abs(money);
        if (m >= 1000000)
            sprintf_s(v[3], "%s$%d,%03d,%03d", money < 0 ? "-" : "", m / 1000000, m / 1000 % 1000, m % 1000);
        else if (m >= 1000)
            sprintf_s(v[3], "%s$%d,%03d", money < 0 ? "-" : "", m / 1000, m % 1000);
        else
            sprintf_s(v[3], "%s$%d", money < 0 ? "-" : "", m);
        static const char* const NAME[4] = { "Time", "Saves used", "Left behind", "Account balance" };
        const float q = 0.74f;
        float w[4], n[4], all = 0;
        for (int k = 0; k < 4; k++) {
            char a[60], b[60];
            strcpy_s(a, NAME[k]), strcpy_s(b, v[k]);
            _strupr_s(a), _strupr_s(b);
            n[k] = OvWidth(F_MENU, a, q) + 5;
            all += w[k] = n[k] + OvWidth(F_MENU, b, q);
        }
        float x = lo + 12, gap = max(6.0f, (hi - lo - 24 - all) / 3);
        for (int k = 0; k < 4; k++) {
            put(x, top + 14, NAME[k], q, 0xFFC8CECE, 0);
            put(x + n[k], top + 14, v[k], q, 0xFFFFFFFF, 0);
            x += w[k] + gap;
        }
    }
    // names and ranks
    box(hi - 3 - col, top + 18, hi - 3, bottom - 18, 0x0DFFFFFF);
    float y = top + 31;
    for (int i = 0; i <= g_statOf; i++) {
        char rank[40];
        strcpy_s(rank, g_result[i].rank);
        if (!i) {
            char p[80];
            if (team[3])
                sprintf_s(p, "NewsPaper/Statistics/Rating/SpecialRating%d", team[3]);
            else
                sprintf_s(p, "NewsPaper/Statistics/Rating/%dx%d", team[2], team[1]);
            if (!LocText(p, rank, sizeof rank)) strcpy_s(rank, RANK[max(0, min(6, team[2]))][max(0, min(6, team[1]))]);
        }
        put(mid(i), y, i ? Who(i) : "Team", 0.95f, i ? ColourOf(i) : 0xFFFFFFFF, 1, col - 6);
        put(mid(i), y + 11, rank, 0.6f, soft, 1, col - 6);
    }
    y += 15;
    int group = -1, stripe = 0;
    for (int r = 0; r < ROWS; r++) {
        if (!show[r]) continue;
        if (RESULT[r].group != group) {
            group = RESULT[r].group;
            y += 1.5f;
            box(lo + 3, y, hi - 3, y + 0.5f, 0x90828C8C);
            y += 1.5f;
            if (wide) put(lo + 10, y + h - h * 0.2f, RESULT_GROUP[group], z, C_BLUE, 0);
        }
        if (stripe++ & 1) box(label - 4, y, hi - 3, y + h, 0x08FFFFFF);
        const float foot = y + h - h * 0.2f;
        put(label, foot, RESULT[r].text, z * 0.94f, 0xFFE4E8E8, 0, first - label);
        for (int i = 0; i <= g_statOf; i++)
            put(mid(i), foot, cell[r][i], RESULT[r].kind == RK_ARM ? z * 0.75f : z, some[r][i] ? 0xFFF0F0F0 : 0x50F0F0F0, 1,
                col - 6);
        y += h;
    }
    if (why) put(label, y + 9, g_shareWhy, 0.62f, soft, 0);
    box(lo + 3, bottom - 17, hi - 3, bottom - 3, bar);
    if (g_shareAll < 0) return;
    put(label, bottom - 6, "Rating lost (%)", 0.82f, 0xFFFFFFFF, 0);
    for (int i = 0; i <= g_statOf; i++) {
        char t[12];
        sprintf_s(t, "%d", i ? g_share[i] : g_shareAll);
        put(mid(i), bottom - 6, t, 0.9f, 0xFFFFFFFF, 1);
    }
}
