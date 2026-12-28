// "Mission failed" says who died, where and through whom (decision of the owner, 24 December), instead of "Agent 47 died.". What
// hurts a player is noted where it happens (felt.h: shots, explosions, blows, falls); when he goes down the last of it, if it is
// not older than a second and a half, is what did it.
// The page is the game's own (guide: ZHM3LevelControl::MissionFailed; PC 0x6ABF00: the words go through 0x679DA0 at 0x6ABF82,
// then the menu "MissionFailedMenu" opens). Its words are replaced there, the lines below are ours (overlay.h).
// the last: who dies in a scene (the woman with the knife in M11: the game only says "Mission failed", nobody has lost his life)
static struct {
    DWORD at;
    char how[100];
} g_lastHurt[MAXP + 1];

static struct {
    bool on;
    int order;
    char how[100], place[80];
} g_fallen[MAXP + 1];

static LONG g_fallenOf;
static LONG g_failOf = -1;  // the page "Mission failed" has been opened in this start of a level
static char g_failSays[200];  // what the page says
static bool PauseOurs();  // pause.h
static int g_fallenN, g_fallenFilm;

static void HurtNote(int i, const char* how, int by = 0) {
    if (i < 1 || i > MAXP) return;
    g_downBy[i] = by;
    g_downAt[i] = GetTickCount();
    g_lastHurt[i].at = GetTickCount();
    strcpy_s(g_lastHurt[i].how, how);
}

static void HurtBySomebody(int i, u8* who, bool blow) {  // who: the shooter or whoever struck him; 0: not known
    char t[100];
    const char* what = blow ? "Beaten" : "Shot";
    int k = who ? IndexOf(who) : 0;
    if (k) {
        if (k == i)
            sprintf_s(t, "%s", blow ? "Struck down" : "Own shot");
        else
            sprintf_s(t, "%s by %s", what, Who(k));
        HurtNote(i, t, k);
        return;
    }
    if (!who || !Readable(who, 0x908) || *(u32*)who != 0x795334) {
        HurtNote(i, what);
        return;
    }
    char a[80] = "", b[80] = "";
    u8* c = GeomOf(*(u32*)(who + 0x904));
    Outfit(c && Readable(c, 8) ? GeomName(c) : "", a, sizeof a);
    Person(WhoIs(who), b, sizeof b);
    sprintf_s(t, "%s by %.40s", what, *a ? a : b);
    HurtNote(i, t);
    static int said;
    if (said++ < 30) Log("fell: player %d %s (his group: '%s')", i, t, b);
}

// a blow does not say who dealt it (guide: ZHM3ActorPunch::SendDamageMessage, only how hard and where): it is the one who is
// after him and stands closest, within arm's reach
static void HurtByBlow(int i) {
    u8* best = 0;
    float least = 200, a[3], b[3];
    WorldPos(P[i].geom, a);
    for (auto& g : g_guard) {
        if (!g.geom || g.who != i || !Readable(g.geom, 8) || *(u32*)g.geom != 0x795334 || Dead_(g.geom)) continue;
        WorldPos(g.geom, b);
        float d = Gap(a, b);
        if (d < least) least = d, best = g.geom;
    }
    if (best)
        HurtBySomebody(i, best, true);
    else
        HurtNote(i, "Beaten");
}

static void HurtByBang(int i, u32 owner, u32 thing) {
    u8* b = owner ? GeomOf(owner) : 0;
    int by = ByRef(owner);
    if (!by && b) by = BombOf(b);
    if (!by && (b = thing ? GeomOf(thing) : 0) != 0) by = BombOf(b);
    char t[100];
    if (by == i)
        strcpy_s(t, "Own bomb");
    else if (by)
        sprintf_s(t, "Bomb of %s", Who(by));
    else
        strcpy_s(t, "Explosion");
    HurtNote(i, t, by);
}

static void FallenNew() {
    if (g_fallenOf != g_changes) {
        g_fallenOf = g_changes;
        memset(g_fallen, 0, sizeof g_fallen);
        g_fallenN = g_fallenFilm = 0;
        g_failPage = 0;
        g_failNext = false;
    }
}

static void Fell(int i) {  // his last stand begins, or he is dead at once
    FallenNew();
    auto& f = g_fallen[i];
    if (f.on) return;
    f.on = true;
    f.order = ++g_fallenN;
    bool known = g_lastHurt[i].at && GetTickCount() - g_lastHurt[i].at < 1500;
    strcpy_s(f.how, known ? g_lastHurt[i].how : "");
    if (!Place(P[i].geom, f.place, sizeof f.place)) f.place[0] = 0;
    Log("fell: player %d: %s | %s", i, *f.how ? f.how : "cause not known", *f.place ? f.place : "place without a name");
}

static void StandsAgain(int i) {
    FallenNew();
    g_fallen[i].on = false;
}

// g_failNext: it is about a dead 47 (failing.h, hFail)
typedef void(__fastcall* Words_t)(void*, void*, const char*);

static void __fastcall hFailWords(void* t, void* e, const char* text) {
    static char b[200];
    if (g_failNext) {
        FallenNew();
        int who[MAXP], n = 0;
        for (int i = 1; i <= g_n; i++)
            if (Gone(i)) who[n++] = i;
        if (int w = g_film.cam ? g_film.who : g_filmWho)
            if (!n && w <= g_n) {
                who[n++] = g_fallenFilm = w;
                Fell(w);
                strcpy_s(g_fallen[w].how, "Died");
            }
        if (n && n == g_n && n > 2)
            strcpy_s(b, "Everyone died.");
        else if (n) {
            *b = 0;
            for (int k = 0; k < n; k++)
                sprintf_s(b + strlen(b), sizeof b - strlen(b), "%s%s", !k ? "" : k == n - 1 ? " and " : ", ", Who(who[k]));
            strcat_s(b, " died.");
        }
        if (n) {
            Log("mission failed: '%s' instead of '%s'", b, text && Readable((void*)text, 1) ? text : "-");
            text = b;
        }
    }
    strncpy_s(g_failSays, text && Readable((void*)text, 1) ? text : "", _TRUNCATE);
    g_failOf = g_changes;
    ((Words_t)0x679DA0)(t, e, text);
}

static u8* MenuXml();  // pause.h

// the page or what it has opened, a question or the list of saves: they have to be enlarged as well (report 145)
static bool FailedUp() {
    if (g_failOf != g_changes) return false;
    u8* x = MenuXml();
    return x && ((u8 * (__fastcall*)(u8*, void*))0x565BB0)(x, 0);  // the topmost window (guide: GetTopWindow)
}

static bool FailShown() {
    return g_n > 1 && g_failDead && g_failPage && g_fallenOf == g_changes && PageUp(g_failPage) &&
           (g_pageLast == g_failPage || !PageUp(g_pageLast));
}

// Places in the page's own measure, from the middle of the screen (measured in run fell2): text from 295 left of it, "Quit" 106
// above it, the line at the foot 216 below.
static void FailText(int W, int H) {
    if (!FailShown() || PauseOurs()) return;
    float s = UiScale(), x = W / 2 - 295 * s, y = H / 2 - 62 * s;
    for (int o = 1; o <= g_fallenN; o++)
        for (int i = 1; i <= g_n; i++) {
            auto& f = g_fallen[i];
            if (!f.on || f.order != o || !(Gone(i) || Dying(i) || g_fallenFilm == i)) continue;
            char t[200];
            strcpy_s(t, Who(i));
            _strupr_s(t);
            OvLine(F_MENU, x, y, s, t, ColourOf(i));
            y += 17 * s;
            sprintf_s(t, "%s%s%s", *f.how ? f.how : Gone(i) ? "Died" : "Down", *f.place ? "   " : "", f.place);
            y = OvWords(F_MENU, x, y, 590 * s, s, 17 * s, t, C_WHITE) + 9 * s;
        }
}

static void FellHook() {
    if (!PatchCall(0x6ABF82, 0x679DA0, hFailWords)) Log("mission failed: the words are written in another way");
}

// the page that opens while the game says "Mission failed"
static void FailPage(u8* t) {
    if (g_failOpens && !g_failPage) g_failPage = t;
}
