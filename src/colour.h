// The colour correction of areas (report 39). Every area with colours of its own has an event (guide: ZPostFilterBoxEvent; PC
// table 0x778764), and all of them share one list of the areas of the level (Mardi Gras: 72 events, 72 areas). Every step the
// first event with a free place measures where the camera stands in the areas not yet taken, lets the colours come and go (at
// most +0.11 and -0.1 a step) and sends up to four values to the one colour filter of the game. All of that existed once: the
// area player 1 was in coloured every view, the areas of the others did nothing.
// Now each player has his own values: worked out in his turn with his camera (0x538A60), handed to the filter before his view is
// drawn. The first event called in a step works for the whole group; the others then have nothing left to do. An event without
// areas is left out while one before it has a free place: it would find nothing.
// Only the areas are treated like this; scenes and the last stand have events of their own. colour=0: the old fault back.
// colourlog=1: areas, and who is in which.
// PC: event +0x30 list (0x48 each: +0 filter, +4 measured object, +8 box, +0xC size, +0x39 last one, +0x3A in use, +0x3B being
// left, +0x3C where he was last), +0x34 the four in use, +0x44 their values (0x2C each: +0 strength, +0x28 colours). The filter
// keeps the addresses of the values that are not 0.
static const int AREAS = 256, COLOUREVENTS = 256;

struct ColourEvent {
    u32 used[4];
    u8 val[4][0x2C];
};

static struct Colours {
    ColourEvent ev[COLOUREVENTS];

    struct {
        u8 on, out;
        u32 at[3];
    } area[AREAS];
} g_colours[MAXP + 1];

static u8 *g_colourEv[COLOUREVENTS], *g_colourList;
static bool g_colourAlive[COLOUREVENTS], g_colourRan[COLOUREVENTS], g_colourIn[COLOUREVENTS][4];
static int g_colourNow, g_areas, g_colourEvs;

static bool ColourOn(const u8* v) { return *(const float*)v != 0 && *(const u32*)(v + 0x28); }

static bool ColourOk(int e) {
    return g_colourAlive[e] && Readable(g_colourEv[e], 0xF4) && WordAt(g_colourEv[e]) == 0x778764 &&
           *(u8**)(g_colourEv[e] + 0x30) == g_colourList;
}

static void ColourCopyEvent(int i, int e, bool save) {
    u8* ev = g_colourEv[e];
    ColourEvent& c = g_colours[i].ev[e];
    if (save) {
        memcpy(c.used, ev + 0x34, 0x10);
        memcpy(c.val, ev + 0x44, 0xB0);
    } else {
        memcpy(ev + 0x34, c.used, 0x10);
        memcpy(ev + 0x44, c.val, 0xB0);
    }
}

static void ColourCopy(int i, bool save) {
    for (int e = 0; e < g_colourEvs; e++)
        if (g_colourAlive[e]) ColourCopyEvent(i, e, save);
    u8* a = g_colourList;
    if (!save) g_colourNow = i;
    for (int k = 0; k < g_areas; k++, a += 0x48) {
        auto& c = g_colours[i].area[k];
        if (save) {
            c.on = a[0x3A];
            c.out = a[0x3B];
            memcpy(c.at, a + 0x3C, 12);
        } else {
            a[0x3A] = c.on;
            a[0x3B] = c.out;
            memcpy(a + 0x3C, c.at, 12);
        }
    }
}

static void ColourForget() {
    g_colourList = 0;
    g_colourNow = 0;
    g_areas = 0;
    g_colourEvs = 0;
    memset(g_colourAlive, 0, sizeof g_colourAlive);
    memset(g_colourRan, 0, sizeof g_colourRan);
    memset(g_colourIn, 0, sizeof g_colourIn);
}

static int ColourLog() {
    static int log = Ini("colourlog", 0);
    return log;
}

static void ColourNew(u8* list) {  // a level has come: its areas
    ColourForget();
    g_colourList = list;
    u8* a = list;
    while (a && g_areas <= AREAS && Readable(a, 0x48)) {
        if (ColourLog()) {
            u8 *box = GeomOf(*(u32*)(a + 8)), *of = GeomOf(*(u32*)(a + 4));
            float p[3] = {};
            if (box) WorldPos(box, p);
            Log("colour area %d: '%s' at %.0f %.0f %.0f, size %.0f %.0f %.0f, measured from '%s'%s", g_areas,
                box ? GeomName(box) : "-", p[0], p[1], p[2], *(float*)(a + 0xC), *(float*)(a + 0x10), *(float*)(a + 0x14),
                of ? GeomName(of) : "-", of && of == CamGeom() ? " (the camera)" : "");
        }
        g_areas++;
        if (a[0x39]) break;
        a += 0x48;
    }
    if (g_areas > AREAS) {
        Log("colour areas: more than %d, left as they are", AREAS);
        g_areas = 0;
    } else
        Log("colour areas: %d", g_areas);
}

static bool ColourSame(int a, int b) {
    for (int e = 0; e < g_colourEvs; e++)
        for (int k = 0; k < 4; k++) {
            u8 *x = g_colours[a].ev[e].val[k], *y = g_colours[b].ev[e].val[k];
            bool p = ColourOn(x), q = ColourOn(y);
            if (p != q || (p && (fabsf(*(float*)x - *(float*)y) > 0.004f || *(u32*)(x + 0x28) != *(u32*)(y + 0x28))))
                return false;
        }
    return true;
}

static u8* ColourFilter() {
    u32 r = g_colourList ? *(u32*)g_colourList : 0;
    return GeomOf(r);
}

// the values in the game now, to the filter; it keeps those that are not 0 and drops the others (guide:
// ZPostFilterEvent::Command)
static bool ColourSend() {
    u8* geom = ColourFilter();
    u32 set = *(unsigned short*)0x99ED70;
    if (!geom || !set) return false;
    for (int e = 0; e < g_colourEvs; e++)
        if (ColourOk(e))
            for (int k = 0; k < 4; k++) {
                u8* v = g_colourEv[e] + 0x44 + k * 0x2C;
                bool on = ColourOn(v), was = g_colourIn[e][k];
                for (int i = 1; i <= g_n && !was; i++) was = ColourOn(g_colours[i].ev[e].val[k]);
                if (!on && !was) continue;
                g_colourIn[e][k] = on;
                if (!on) *(float*)v = 0;
                ((int(__fastcall*)(void*, void*, u32, void*, void*))(*(u32**)geom)[0x120 / 4])(geom, 0, set, v, 0);
            }
    return true;
}

static Void1_t oColour;

static void ColourGroup(int first) {  // one step for everybody
    for (int e = 0; e < g_colourEvs; e++) {
        if (e != first && !ColourOk(e)) g_colourAlive[e] = false;
    }
    for (int i = 1; i <= g_n; i++) {
        ColourCopy(i, false);
        AsPlayer(i, [&] {
            bool room = false;
            for (int e = 0; e < g_colourEvs; e++) {
                if (!g_colourAlive[e]) continue;
                u32* used = (u32*)(g_colourEv[e] + 0x34);
                if (room && !used[0] && !used[1] && !used[2] && !used[3]) continue;
                oColour(g_colourEv[e], 0);
                if (!used[0] || !used[1] || !used[2] || !used[3]) room = true;
            }
        });
        ColourCopy(i, true);
        if (ColourLog()) {
            static u32 in[MAXP + 1][4];
            u32 now[4] = {};
            int n = 0;
            for (int e = 0; e < g_colourEvs; e++)
                for (int k = 0; k < 4; k++)
                    if (g_colours[i].ev[e].used[k] && n < 4)
                        now[n++] = (g_colours[i].ev[e].used[k] - (u32)g_colourList) / 0x48 + 1;
            if (memcmp(now, in[i], sizeof now)) {
                memcpy(in[i], now, sizeof now);
                Log("colour: player %d is in the areas %d %d %d %d", i, (int)now[0] - 1, (int)now[1] - 1, (int)now[2] - 1,
                    (int)now[3] - 1);
            }
        }
    }
    for (int e = 0; e < g_colourEvs; e++)
        if (g_colourAlive[e] && e != first) g_colourRan[e] = true;
    int b = g_base >= 1 && g_base <= g_n ? g_base : 1;
    ColourCopy(b, false);
    ColourSend();
}

// effectlog=1 (effects.h): the strongest value of every effect in all areas of the level, and how important the areas are
// (guide: ZPostFilterBoxEntry, +0x34 data, +0x38 importance, +0x39 the last one)
static void AreasSay(const u8* list) {
    static const u8* of;
    static int on = Ini("effectlog", 0);
    if (!on || !list || of == list) return;
    of = list;
    float top[6] = {};
    int kind[4] = {}, n = 0;
    for (const u8* a = list; n < AREAS; a += 0x48) {
        n++;
        kind[a[0x38] & 3]++;
        const float* d = *(const float**)(a + 0x34);
        if (d) {
            static const int AT[] = { 3, 0, 8, 11, 19, 23 };
            for (int i = 0; i < 6; i++) top[i] = max(top[i], d[AT[i]]);
            for (int i = 11; i < 17; i++) top[3] = max(top[3], (float)fabs(d[i]));
        }
        if (a[0x39]) break;
    }
    Log("effects in %d areas, importance 0-3: %d %d %d %d, strongest: far %.3f last %.3f soft %.3f edge %.4f grain %.3f glow %.3f",
        n, kind[0], kind[1], kind[2], kind[3], top[0], top[1], top[2], top[3], top[4], top[5]);
}

static void __fastcall hColour(u8* ev, void* e) {
    AreasSay(*(u8**)(ev + 0x30));
    static int on = Ini("colour", 1);
    if (!on || g_n < 2 || !g_cam) {
        oColour(ev, e);
        return;
    }
    u8* list = *(u8**)(ev + 0x30);
    if (list != g_colourList) ColourNew(list);
    if (!g_areas) {
        oColour(ev, e);
        return;
    }
    int k = 0;
    while (k < g_colourEvs && g_colourEv[k] != ev) k++;
    if (k == COLOUREVENTS) {
        oColour(ev, e);
        return;
    }
    // new: everybody starts with what is there; it works from the next step on
    if (k == g_colourEvs || !g_colourAlive[k]) {
        if (k == g_colourEvs) g_colourEvs++;
        g_colourEv[k] = ev;
        g_colourAlive[k] = true;
        g_colourRan[k] = false;
        for (int i = 1; i <= MAXP; i++) ColourCopyEvent(i, k, true);
        if (k == 0)
            for (int i = 1; i <= MAXP; i++) ColourCopy(i, true);
        return;
    }
    if (g_colourRan[k]) {
        g_colourRan[k] = false;
        return;
    }
    ColourGroup(k);
}

static void ColourView(int side) {  // before a view is drawn: his values; side 0: after the views, back to those of the first
    if (!g_colourEvs || !g_areas || g_n < 2) return;
    int i = side ? side : g_base, was = g_colourNow;
    if (i < 1 || i > g_n || i == was || was < 1) return;
    for (int e = 0; e < g_colourEvs; e++)
        if (g_colourAlive[e] && !ColourOk(e)) g_colourAlive[e] = false;
    bool same = ColourSame(i, was);
    ColourCopy(i, false);
    if (same || !ColourSend()) return;
    u8* geom = ColourFilter();
    u32 now = *(unsigned short*)0x99EDAC;
    if (now && geom) ((int(__fastcall*)(void*, void*, u32, void*, void*))(*(u32**)geom)[0x120 / 4])(geom, 0, now, 0, 0);
    if (g_shot && ColourLog()) {
        char t[200] = "";
        for (int e = 0; e < g_colourEvs; e++)
            for (int k = 0; k < 4; k++)
                if (ColourOn(g_colours[i].ev[e].val[k]) && strlen(t) < 160)
                    sprintf_s(t + strlen(t), sizeof t - strlen(t), " %d.%d=%.2f", e, k, *(float*)g_colours[i].ev[e].val[k]);
        Log("  colours of p%d:%s", i, t);
    }
}

static void ColourHook() {
    void** v = (void**)(0x778764 + 0x6C);
    if ((u32)*v == 0x538A60)
        oColour = (Void1_t)PatchSlot(v, hColour);
    else
        Log("colour areas: the program looks different");
}
