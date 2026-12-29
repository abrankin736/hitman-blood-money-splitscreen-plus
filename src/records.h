// Statistics that stay: what everybody has done in missions and in contracts, kept under his name in records.ini beside the DLL
// (a player without a name: "Player 2"). Shown as a table from Options > Split screen, in the menu's own letters.
// The figures of a mission are added when the level is left, whatever the reason; the mission itself counts when the results page
// comes.
enum { R_MISSIONS, R_KILLS, R_HEAD, R_FIRED, R_HIT, R_CLOSE, R_ACCIDENT, R_RACES, R_WON, R_POINTS, R_N };

static const char* const REC[R_N] = { "missions", "kills",     "headshots", "fired",    "hit",
                                      "close",    "accidents", "races",     "raceswon", "points" };
static int g_recBase[MAXP + 1][S_N];
static bool g_recOpen, g_recMission;

static struct {
    char name[24];
    int v[R_N];
} g_rec[8];

static int g_recs;

// a test run never touches the players' own
static void RecFile(char* p) { sprintf_s(p, MAX_PATH, "%s\\%s", g_dir, Ini("bot", 0) ? "records_test.ini" : "records.ini"); }

static void RecAdd(int i, int what, int n) {
    if (i < 1 || i > MAXP || n <= 0) return;
    char p[MAX_PATH], t[16];
    RecFile(p);
    const char* who = Who(i);
    sprintf_s(t, "%d", (int)GetPrivateProfileIntA(who, REC[what], 0, p) + n);
    WritePrivateProfileStringA(who, REC[what], t, p);
}

// alone nothing is shared out: the game's own figures are his
static int RecOf(int i, int kind) {
    if (g_statOf) return g_stat[i][kind];
    int n = 0;
    for (auto& c : COUNTER)
        if (i == 1 && c.kind == kind) n += *(int*)(0x9B2538 + c.at);
    return n;
}

static int RecPlayers() { return max(1, g_statOf); }

// a loaded game brings its old figures along: those are in the file already
static void RecStart() {
    for (int i = 0; i <= MAXP; i++)
        for (int k = 0; k < S_N; k++) g_recBase[i][k] = RecOf(i, k);
    g_recOpen = true;
    g_cheated = false;
    g_recMission = false;
}

static void RecKeep() {  // the level is left
    if (!g_recOpen) return;
    g_recOpen = false;

    static const struct {
        int from, to;
    } M[] = { { S_KILLS, R_KILLS }, { S_HEAD, R_HEAD },   { S_FIRED, R_FIRED },
              { S_HIT, R_HIT },     { S_CLOSE, R_CLOSE }, { S_ACCIDENT, R_ACCIDENT } };

    char b[300] = "";
    for (int i = 1; i <= RecPlayers(); i++) {
        for (auto& m : M) RecAdd(i, m.to, RecOf(i, m.from) - g_recBase[i][m.from]);
        sprintf_s(b + strlen(b), sizeof b - strlen(b), " | %s: %d kills, %d of %d shots", Who(i),
                  RecOf(i, S_KILLS) - g_recBase[i][S_KILLS], RecOf(i, S_HIT) - g_recBase[i][S_HIT],
                  RecOf(i, S_FIRED) - g_recBase[i][S_FIRED]);
    }
    Log("records: kept%s", b);
}

// the results page
static void RecMission() {
    if (g_recMission) return;
    g_recMission = true;
    for (int i = 1; i <= RecPlayers(); i++) RecAdd(i, R_MISSIONS, 1);
    Log("records: a mission for %d players", RecPlayers());
}

static void RecRace(int winner) {
    for (int i = 1; i <= g_n; i++) RecAdd(i, R_RACES, 1);
    RecAdd(winner, R_WON, 1);
    Log("records: a race, won by %s", Who(winner));
}

static void RecRead() {  // those who play now first, then the others in the file
    char p[MAX_PATH], all[2000];
    RecFile(p);
    memset(g_rec, 0, sizeof g_rec);
    g_recs = 0;
    auto take = [&](const char* who) {
        for (int k = 0; k < g_recs; k++)
            if (!_stricmp(g_rec[k].name, who)) return;
        if (g_recs >= 8) return;
        auto& r = g_rec[g_recs++];
        strcpy_s(r.name, who);
        for (int k = 0; k < R_N; k++) r.v[k] = GetPrivateProfileIntA(who, REC[k], 0, p);
    };
    for (int i = 1; i <= max(1, OptNum(O_PLAYERS)); i++) take(Who(i));
    GetPrivateProfileSectionNamesA(all, sizeof all, p);
    for (char* s = all; *s; s += strlen(s) + 1)
        if (strlen(s) < 24) take(s);
    Log("records: table of %d people", g_recs);
}

static void RecOpen() {
    if (g_naming) return;
    RecRead();
    g_naming = -1;
    g_nameEnds = false;
    g_nameKey = 1;
}

static void RecText(int W, int H) {
    float s = OvScale(H) * 1.1f, line = 21 * s, x0 = W * .12f, colW = (W * .76f - 190 * s) / max(4, g_recs),
          y = H * .5f - line * 6.5f;
    const float fx = x0 - 20 * s, fy = y - 11 * s, fw = W * .76f + 40 * s, fh = line * 14.2f;
    OvBox(0, 0, (float)W, (float)H, 0x70000000);
    OvFrame(fx, fy, fw, fh, s, 28, 28);
    OvLine(F_HEADER, x0 + 4 * s, fy + 6.8f * s, s, "STATISTICS", C_WHITE);
    y += line * 1.7f;
    for (int k = 0; k < g_recs; k++) {
        int me = 0;
        for (int i = 1; i <= OptNum(O_PLAYERS); i++)
            if (!strcmp(g_rec[k].name, Who(i))) me = i;
        char n[24];
        strcpy_s(n, g_rec[k].name);
        _strupr_s(n);
        OvLine(F_MENU, x0 + 190 * s + colW * k, y, s, n, me ? ColourOf(me) : C_BLUE);
    }
    y += line * 1.2f;

    static const struct {
        const char* text;
        int a, b;
    } ROW[] = { { "Missions", R_MISSIONS, -1 },        { "Kills", R_KILLS, -1 },           { "Headshots", R_HEAD, -1 },
                { "Close combat kills", R_CLOSE, -1 }, { "Accidents", R_ACCIDENT, -1 },    { "Accuracy", R_HIT, R_FIRED },
                { "Contracts won", R_WON, R_RACES },   { "Contract points", R_POINTS, -1 } };

    for (auto& r : ROW) {
        char t[40];
        strcpy_s(t, r.text);
        OvLine(F_MENU, x0, y, s, _strupr(t), C_BLUE);
        for (int k = 0; k < g_recs; k++) {
            int a = g_rec[k].v[r.a];
            if (r.b == R_FIRED) {
                int f = g_rec[k].v[r.b];
                if (f)
                    sprintf_s(t, "%d %%", min(100, (int)(100.0f * a / f + .5f)));
                else
                    strcpy_s(t, "-");
            } else if (r.b >= 0)
                sprintf_s(t, "%d of %d", a, g_rec[k].v[r.b]);
            else
                sprintf_s(t, "%d", a);
            OvLine(F_MENU, x0 + 190 * s + colW * k, y, s, t, C_WHITE);
        }
        y += line;
    }
    OvLine(F_MENU, x0, fy + fh - 19 * s, s, "BACK", C_WHITE);
}
