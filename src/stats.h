// Statistics per player. The game keeps one table for the mission (guide: ZHM3LevelControl::m_stats, sStatStruct; PC 0x9B2538)
// and every 47's shots, hits and kills go into it, so the total and the rating are the team's.
// Here is only noted whose doing each step up was: during a player's own turn it is his, a guard's death belongs to whoever hurt
// that guard last. The results page then shows every player and the total.
enum { S_KILLS, S_FIRED, S_HIT, S_HEAD, S_CLOSE, S_ACCIDENT, S_COVER, S_N, S_WOUND, S_MORE };

static const char* const STAT[S_N] = { "kills",     "shots fired", "shots hit", "head shots", "close combat kills",
                                       "accidents", "covers blown" };

// killed: enemies, policemen, innocents, targets. S_WOUND: wounded and failed searches, only kept in g_did, for the rating of one
// player (contracts.h). S_MORE: only for the results page (drugged or knocked out, fibre wire, bodies hidden)
static const struct {
    short at;
    char kind;
} COUNTER[] = { { 0x40, S_KILLS }, { 0x50, S_KILLS }, { 0x58, S_KILLS }, { 0x6C, S_KILLS },    { 0x1C, S_FIRED },
                { 0x20, S_HIT },   { 0x28, S_HEAD },  { 0x78, S_CLOSE }, { 0x34, S_ACCIDENT }, { 0xDC, S_COVER },
                { 0x48, S_WOUND }, { 0x54, S_WOUND }, { 0x5C, S_WOUND }, { 0xC8, S_WOUND },    { 0x44, S_MORE },
                { 0x74, S_MORE },  { 0x8C, S_MORE } };

static const int COUNTERS = sizeof COUNTER / sizeof *COUNTER;
// [0]: nobody's; how many players there were
static int g_stat[MAXP + 1][S_N], g_statTotal[S_N], g_statOf;
static int g_statWas[COUNTERS], g_did[MAXP + 1][COUNTERS];

static struct {
    void* guard;
    int by;
} g_hurt[256];  // who hurt him last

static int HurtBy(void* guard) {
    u32 h = ((u32)guard >> 4) * 2654435761u >> 24;
    for (int k = 0; k < 8; k++)
        if (g_hurt[(h + k) & 255].guard == guard) return g_hurt[(h + k) & 255].by;
    return 0;
}

static void Hurt(void* guard, int by) {
    u32 h = ((u32)guard >> 4) * 2654435761u >> 24;
    int k = 0;
    for (int q = 7; q >= 0; q--)
        if (g_hurt[(h + q) & 255].guard == guard || !g_hurt[(h + q) & 255].guard) k = q;
    g_hurt[(h + k) & 255] = { guard, by };
}

// For the results page (results.h): what each has killed with, and the clothes he has worn besides his own. Kept with a save
// (left.h).
struct UsedBy {
    struct {
        int type, kills;
    } arm[12];

    u32 suit[24];
    int suits;
};

static UsedBy g_usedBy[MAXP + 1];

static void KilledWith(int who, int type) {
    if (who < 0 || who > MAXP || !type) return;
    for (auto& a : g_usedBy[who].arm)
        if (!a.kills || a.type == type) {
            a.type = type;
            a.kills++;
            Log("results: player %d has killed %d with kind %d", who, a.kills, type);
            return;
        }
}

// The weapon of his last hit or grip. The game counts weapons too (WeaponUsed), but leaves some out: a guard shot with his own
// rifle, run res3. So the weapon is noted at the hit and counted with the kill.
static struct {
    int type;
    DWORD at;
} g_armNow[MAXP + 1];

static void HitWith(int who, int type) {
    if (who >= 0 && who <= MAXP && type) g_armNow[who] = { type, GetTickCount() };
}

// what has gone up since the last time belongs to these two (0: nobody)
static void DeedBy(int who, int kind, u8* thing);

static void CountFor(int kills, int rest) {
    if (!g_statOf) return;
    int* s = (int*)0x9B2538;
    for (int k = 0; k < COUNTERS; k++) {
        int v = s[COUNTER[k].at / 4], d = v - g_statWas[k];
        if (!d) continue;
        g_statWas[k] = v;
        int what = COUNTER[k].kind,
            who = what == S_KILLS || what == S_HEAD || (what == S_WOUND && COUNTER[k].at != 0xC8 && kills) ? kills : rest;
        // Whoever dies of it is no longer "wounded" (guide: levelcontrolbase.cpp, --lEnemiesWounded): off the one who killed him,
        // or else off the one with the most.
        for (; what == S_WOUND && d < 0 && d >= -100; d++) {
            int of = max(0, min(MAXP, who));
            if (g_did[of][k] <= 0)
                for (int i = 0; i <= MAXP; i++)
                    if (g_did[i][k] > g_did[of][k]) of = i;
            if (g_did[of][k] > 0) g_did[of][k]--;
        }
        if (d <= 0 || d > 100) continue;
        g_did[who][k] += d;
        if (what == S_KILLS && who >= 0 && who <= MAXP && GetTickCount() - g_armNow[who].at < 5000)
            for (int q = 0; q < d; q++) KilledWith(who, g_armNow[who].type);
        if (what >= S_N) continue;
        g_stat[who][what] += d;
        g_statTotal[what] += d;
        if (what == S_FIRED) DeedBy(who, 1, 0);
        static int said;
        if (said++ < 400) Log("stats: %s +%d for player %d", STAT[what], d, who);
    }
}

static void SuitWorn(int i, u32 now, u32 own) {
    UsedBy& u = g_usedBy[i];
    if (!now || now == own) return;
    for (int k = 0; k < u.suits; k++)
        if (u.suit[k] == now) return;
    if (u.suits < 24) u.suit[u.suits++] = now;
    Log("results: player %d has worn %d disguises", i, u.suits);
}

static u32 SuitRef(void* geom) { return geom ? ((u32(__fastcall*)(void*, void*))0x4E50F0)(geom, 0) : 0; }

static void WornFrame() {
    if (g_statOf > 1 && g_n > 1)
        for (int i = 1; i <= g_n; i++) SuitWorn(i, SuitRef(*(void**)(P[i].geom + 0xFD0)), SuitRef(*(void**)(P[i].geom + 0xFD4)));
}

// everybody's figures when the mission was completed (left.h): the game's table with his deeds only, his rank, his weapon
static struct {
    int st[0x120 / 4];
    char rank[24], arm[24];
    int suits;
} g_result[MAXP + 1];

static bool ResultsOn();  // results.h
// what happened before the others were there was player 1's
static void RecMission();

static void StatsStart(int players) {
    memset(g_stat, 0, sizeof g_stat);
    memset(g_did, 0, sizeof g_did);
    memset(g_statTotal, 0, sizeof g_statTotal);
    memset(g_hurt, 0, sizeof g_hurt);
    memset(g_usedBy, 0, sizeof g_usedBy);
    g_statOf = players > 1 ? players : 0;
    int* s = (int*)0x9B2538;
    for (int k = 0; k < COUNTERS; k++) {
        g_statWas[k] = s[COUNTER[k].at / 4];
        if (g_statOf && COUNTER[k].kind < S_N)
            g_stat[1][COUNTER[k].kind] += g_statWas[k], g_statTotal[COUNTER[k].kind] += g_statWas[k];
    }
}

static void ShortName(int i, char* n);  // names.h: 8 letters with the end
// The results page (guide: ZMissionBreakDown::SetText; the row's name at +0x84, its text object at +0x68)
typedef void(__fastcall* RowText_t)(u8*, void*);
static RowText_t oRow;

// One column for each player: the names once above them, in the players' colours, then only figures; the team's figure stays
// where the game has it. Drawn by ourselves on the finished picture: a page of the game holds 44 elements (0x56AD46), this one
// has 31, and what is beyond that is missing, the button that leads on as well (ends6).
// Places in the page's own measure of 640 by 480, in the middle of the screen: the first row at 160, 21 to the next, capitals
// begin 11 above (measured in the picture); right edge of the figures 522.
// line: bodies found (6) and what follows are the team's only
static const struct {
    const char* id;
    int what, line;
} STATROW[] = { { "txtTotalKills", S_KILLS, 0 },  { "txtShotsFired", S_FIRED, 1 },       { "txtShotsHit", S_HIT, 2 },
                { "txtCombatKills", S_CLOSE, 3 }, { "txtAccidentKills", S_ACCIDENT, 4 }, { "txtHeadShots", S_HEAD, 5 },
                { "txtCoversBlown", S_COVER, 7 } };

static D3DCOLOR ColourOf(int i);
static float UiScale();
static float OvLine(int font, float x, float top, float s, const char* t, D3DCOLOR c, const char* end),
    OvWidth(int font, const char* t, float s, const char* end);
// Is the page open, and nothing on top of it? (guide: IWindowInterface, table 0x780A84 and 0x7A79C4, slot 2 OpenWindow; +0x8C it
// is open)
typedef void(__fastcall* PageOpen_t)(u8*, void*, void*, u32, void*, u32);
static PageOpen_t oPageOpen;
static u8 *g_pageNow, *g_pageLast, *g_statPage, *g_perfPage, *g_moneyPage;  // the last three: the pages of results
static char g_money[6][32];  // the sums on the third (results.h)
static void FailPage(u8* t), LoadPageOpens(u8* t);

static void __fastcall hPageOpen(u8* t, void* e, void* a, u32 b, void* c, u32 d) {
    FailPage(t);
    u8* was = g_pageNow;
    g_pageNow = g_pageLast = t;
    oPageOpen(t, e, a, b, c, d);
    g_pageNow = was;
    LoadPageOpens(t);
}

static bool PageUp(u8* p) { return p && Readable(p, 0x90) && (*(u32*)p == 0x780A84 || *(u32*)p == 0x7A79C4) && p[0x8C]; }

static bool PageFront(u8* p) { return PageUp(p) && (g_pageLast == p || !PageUp(g_pageLast)); }

static bool StatsShown() { return g_statOf > 1 && PageFront(g_statPage); }

static void StatsText(int W, int H) {
    if (!StatsShown() || ResultsOn()) return;
    float s = UiScale();
    auto put = [&](float right, float y, const char* t, D3DCOLOR c) {
        OvLine(1, W / 2 + (right - 320) * s - OvWidth(1, t, s, 0), H / 2 + (y - 11 - 240) * s, s, t, c, 0);
    };
    put(522, 138, "TEAM", 0xFFECECEC);
    char b[40];
    for (int i = 1; i <= g_statOf; i++) {
        float x = 522.0f - 56 * (g_statOf + 1 - i);
        ShortName(i, b);
        put(x, 138, b, ColourOf(i));
        for (auto& r : STATROW) {
            sprintf_s(b, "%d", g_stat[i][r.what]);
            put(x, 160.0f + 21 * r.line, b, 0xFFECECEC);
        }
    }
}

// what a row of the game writes: read as it hands it over (its text object, slot 0x260)
typedef void(__fastcall* SetText_t)(void*, void*, const char*);
static SetText_t oSetText;
static char* g_rowText;

static void __fastcall hSetText(void* t, void* e, const char* text) {
    if (g_rowText && text) strncpy_s(g_rowText, 32, text, _TRUNCATE);
    oSetText(t, e, text);
}

static void __fastcall hRow(u8* t, void* e) {
    char text[32] = "";
    u8* o = *(u8**)(t + 0x68);
    if (o && !oSetText) oSetText = (SetText_t)PatchSlot(*(void***)o + 0x260 / 4, hSetText);
    if (o && *(void**)(*(u8**)o + 0x260) == (void*)hSetText) g_rowText = text;
    oRow(t, e);
    g_rowText = 0;
    auto is = [&](const char* id) { return ((bool(__fastcall*)(void*, void*, const char*))0x43B5F0)(t + 0x84, 0, id); };
    if (is("Time")) g_perfPage = g_pageNow;
    static const char* const SUM[6] = { "PrimaryTargets",         "RatingBonus", "DamageControl", "SuitRetrieval",
                                        "CustomWeaponsRetrieval", "TotalPayment" };
    for (int k = 0; k < 6; k++)
        if (is(SUM[k])) {
            strcpy_s(g_money[k], text);
            g_moneyPage = g_pageNow;
            Log("results: %s %s", SUM[k], text);
        }
    if (g_statOf < 2 && is("txtTotalKills")) g_statPage = g_pageNow;
    if (g_statOf < 2) return;
    char b[100] = "";
    for (auto& r : STATROW)
        if (is(r.id)) {
            for (int i = 1; i <= g_statOf; i++) sprintf_s(b + strlen(b), sizeof b - strlen(b), "P%d %d   ", i, g_stat[i][r.what]);
            Log("results: %s: %sall %d", r.id, b, g_statTotal[r.what]);
            if (!g_pageNow) Log("results: page unknown");
            g_statPage = g_pageNow;
            RecMission();
            return;
        }
}

static void StatsHooks() {
    void** s = (void**)0x7A4CC4;
    if ((u32)*s == 0x67AA30)
        oRow = (RowText_t)PatchSlot(s, hRow);
    else
        Log("results page differs");
    for (u32 v : { 0x780A8Cu, 0x7A79CCu })
        if (*(u32*)v == 0x56AC90)
            oPageOpen = (PageOpen_t)PatchSlot((void**)v, hPageOpen);
        else
            Log("menu pages differ (%lx)", v);
}
