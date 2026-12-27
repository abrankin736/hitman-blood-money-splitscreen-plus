// Pick-up, actions, weapons per player.

// ---- pick-up, actions, weapons ----
// ZGui (guide: gui.cpp, ClassFrameUpdate) holsters, picks up, opens doors and the small menus for "the current 47" only. It runs
// here once per player, each time with that player's own state in place:
// buttons and open menus of ZGui, the lists of the pick-up, action and container menu (guide: ZActionMenuBase, ZContainerMenu).
// Pause, briefing and map stay common: anybody opens them, through player 1.
static u8* Gui() { return *(u8**)(GameData() + 0xA50); }

// the main menu, or inventory, pause or briefing in a mission. Not the map (8): it fills the screen already, bigger it shows only
// a piece
static bool FailedUp();

static bool MenuUp() {
    static LONG at = -1;
    static bool up;
    if (at == g_frame) return up;
    at = g_frame;
    up = !g_mission;
    if (!up) {
        u8* g = GameData();
        g = g ? *(u8**)(g + 0xA50) : 0;
        up = g && Readable(g, 0x54) && (*(unsigned short*)(g + 0x50) & 0x37);
        up = up || FailedUp();
    }
    return up;
}

// Two windows hang on the screen's edge instead of its middle: the inventory 30 dots above the lower one (menu/inventor.xml), the
// words of the first mission 100 below the upper one (TrainingBriefing). Enlarged around the middle they left the picture (report
// 118). -1: at the upper edge, 1: at the lower one
static int MenuHangs() {
    static LONG at = -1;
    static int side;
    if (at == g_frame) return side;
    at = g_frame;
    side = 0;
    u8* g = GameData();
    if (!g_mission || !MenuUp() || !g || !(*(unsigned short*)(*(u8**)(g + 0xA50) + 0x50) & 0x21)) return 0;
    u8* m = *(u8**)(g + 0xA1C);
    u8* xml = m && Readable(m, 8) ? *(u8**)(m + 4) : 0;
    u8* top = xml ? ((u8 * (__fastcall*)(u8*, void*))0x565BB0)(xml, 0) : 0;  // GetTopWindow; its name is at +4
    if (!top || !Readable(top, 32)) return 0;
    if (!strcmp((char*)top + 4, "InventoryMenu")) side = 1;
    if (!strcmp((char*)top + 4, "TrainingBriefing")) side = -1;
    return side;
}

static constexpr struct {
    char obj;
    short at, n;
} UI[] = { { 0, 0x10, 0x24 },
           { 0, 0x50, 2 },
           { 0, 0x60, 0x1C },
           { 1, 0x17, 1 },
           { 1, 0x1D, 2 },
           { 2, 0x49, 1 },
           { 2, 0x58, 0x74C },
           { 2, 0x7D4, 0x30 },
           { 3, 0x49, 1 },
           { 3, 0x58, 0x74C },
           { 3, 0x7D4, 0x30 },
           { 3, 0x808, 8 },
           // of: ZGui, display, pick-up, action, container menu, the menus' common fading
           { 4, 0x30, 0x5EC },
           { 4, 0x620, 8 },
           { 4, 0x62C, 8 },
           { 5, 0, 8 } };

static constexpr int UiSize() {
    int n = 0;
    for (auto& p : UI) n += p.n;
    return n;
}

static u8 g_ui[MAXP + 1][UiSize()];

static bool UiObjs(u8** o) {
    o[0] = Gui();
    o[1] = Osd();
    if (!o[0] || !o[1]) return false;
    o[2] = *(u8**)(o[1] + 0x1C0);
    o[3] = *(u8**)(o[1] + 0x1E8);
    o[4] = *(u8**)(o[1] + 0x1FC);
    o[5] = (u8*)0x9B1AE0;
    return o[2] && o[3] && o[4] && *(int*)(o[2] + 0x60) >= 1 && *(int*)(o[3] + 0x60) >= 1 && *(int*)(o[4] + 0x30) >= 1;
}

static void UiCopy(u8* b, bool save) {
    u8* o[6];
    if (!UiObjs(o)) return;
    for (auto& p : UI) {
        u8* q = o[p.obj] + p.at;
        if (save)
            memcpy(b, q, p.n);
        else
            memcpy(q, b, p.n);
        b += p.n;
    }
}

static void UiSwap(int who) {
    if (who == g_uiOf || !g_uiMade[who]) return;
    UiCopy(g_ui[g_uiOf], true);
    UiCopy(g_ui[who], false);
    g_uiOf = who;
}

static bool UiMake(int who) {  // he starts with closed menus that hold only their last entry ("cancel")
    u8* o[6];
    if (g_uiMade[who]) return true;
    if (g_uiOf != 1 || !UiObjs(o)) return false;
    UiCopy(g_ui[1], true);
    Log("menus of player %d: %p %p %p, tables %lx %lx %lx, entries %d %d %d", who, o[2], o[3], o[4], *(u32*)o[2], *(u32*)o[3],
        *(u32*)o[4], *(int*)(o[2] + 0x60), *(int*)(o[3] + 0x60), *(int*)(o[4] + 0x30));
    *(unsigned short*)(o[0] + 0x50) = 0;
    *(float*)(o[0] + 0x60) = *(float*)(o[0] + 0x78) = 0;
    o[0][0x64] = o[0][0x6C] = 0;
    o[1][0x17] = o[1][0x1D] = o[1][0x1E] = 0;
    for (int k = 2; k < 4; k++) {
        u8* m = o[k];
        int n = *(int*)(m + 0x60) - 1;
        if (n > 0) {
            memcpy(m + 0x64, m + 0x64 + n * 40, 40);
            *(float*)(m + 0x6F4) = *(float*)(m + 0x6F4 + n * 4);
        }
        *(int*)(m + 0x60) = 1;
        m[0x49] = 0;
        *(float*)(m + 0x58) = 1;
        *(int*)(m + 0x7D4) = 0;
        memset(m + 0x7DC, 0, 40);
    }
    memset(o[3] + 0x808, 0, 8);
    {
        u8* m = o[4];
        int n = *(int*)(m + 0x30) - 1;
        if (n > 0) {
            memcpy(m + 0x34, m + 0x34 + n * 32, 32);
            *(float*)(m + 0x574) = *(float*)(m + 0x574 + n * 4);
        }
        *(int*)(m + 0x30) = 1;
        m[0x620] = 0;
    }
    UiCopy(g_ui[who], true);
    UiCopy(g_ui[1], false);
    return g_uiMade[who] = true;
}

typedef void(__fastcall* Frame_t)(void*, void*);
static Void1_t oGui;
static int g_uiOn = 1;

// GetRHandItem
static void* InHand(int i) {
    typedef void*(__fastcall * F)(void*, void*);
    return (*(F**)P[i].geom)[0x4C4 / 4](P[i].geom, 0);
}

// What a player can do now (guide: ZActionMenuBase::sActionEntry, 40 bytes: +0x18 action, +0x1C object, +0x20 kind; the last
// entry is "cancel")
static const char* DOES[] = { "none",
                              "cancel",
                              "open door",
                              "close door",
                              "lock door",
                              "unlock door",
                              "pick lock",
                              "strangle",
                              "hack",
                              "push person",
                              "reload",
                              "combine",
                              "drop",
                              "throw",
                              "holster",
                              "look through keyhole",
                              "pick up",
                              "change clothes",
                              "talk",
                              "human shield",
                              "release shield",
                              "drag body",
                              "put in suitcase",
                              "conceal weapon",
                              "hide weapon",
                              "hide in closet",
                              "drop body",
                              "open lid",
                              "close lid",
                              "use key card",
                              "grab",
                              "release",
                              "climb hatch",
                              "strangle in lift",
                              "put item in lift",
                              "place item",
                              "place bomb",
                              "retrieve item",
                              "jump balcony",
                              "action kill",
                              "lift button",
                              "place",
                              "retrieve",
                              "use switch",
                              "generic",
                              "body on table",
                              "place item there",
                              "weapon storage",
                              "break box",
                              "light switch",
                              "fire alarm",
                              "leave keyhole",
                              "leave closet",
                              "surrender weapon",
                              "steal tape",
                              "body to dumpster",
                              "body to crate",
                              "body to truck",
                              "over rail",
                              "down chute" };

static struct Offer {
    int kind;
    u8* on;
} g_offer[MAXP + 1];

static struct {
    int n, kind;
    u8* on;
} g_pick[MAXP + 1];

static const char* Does(int k) { return k >= 0 && k < (int)(sizeof DOES / sizeof *DOES) ? DOES[k] : "?"; }

static void Lists(int i) {
    static int was[MAXP + 1];
    u8* o[6];
    if (!UiObjs(o)) return;
    int a = *(int*)(o[2] + 0x60) - 1, b = *(int*)(o[3] + 0x60) - 1;
    char t[300] = "";
    int now = 1 + a * 100;
    g_offer[i] = { 0, 0 };
    {
        u8* q = o[2] + 0x64;
        g_pick[i].n = a;
        g_pick[i].kind = a > 0 ? *(int*)(q + 0x20) : 0;
        g_pick[i].on = a > 0 ? *(u8**)(q + 0x1C) : 0;
    }
    for (int k = 0; k < b && k < 8; k++) {
        u8* q = o[3] + 0x64 + k * 40;
        int kind = *(int*)(q + 0x20);
        u8* on = *(u8**)(q + 0x1C);
        if (!k) g_offer[i] = { kind, on };
        now = now * 61 + kind;
        sprintf_s(t + strlen(t), sizeof t - strlen(t), "%s%s", k ? ", " : ": ", Does(kind));
    }
    if (now != was[i]) {
        was[i] = now;
        Log("player %d can pick up %d, do %d%s", i, a, b, t);
    }
}

static bool Offered(int i, char* what) {
    auto& f = g_offer[i];
    if (f.kind < 2 || i > g_n) return false;
    sprintf_s(what, 120, "%s '%s'", Does(f.kind), f.on && Readable(f.on, 8) ? GeomName(f.on) : "-");
    return true;
}

static bool OffersHere(int i, char* w, bool& pick) {
    pick = false;
    if (Offered(i, w)) return true;
    auto& f = g_pick[i];
    if (f.n < 1) return false;
    pick = true;
    sprintf_s(w, 120, "pick-up: %s '%s'", Does(f.kind), f.on && Readable(f.on, 8) ? GeomName(f.on) : "-");
    return true;
}

// bot=10 with by=kind: one player after the other is put beside the nearest thing of that kind (four sides, two distances), uses
// what the game offers him there, uses it once more if that is a way out, and goes back.
// finish=text (test): a few seconds after the start everybody whose group's name contains the text dies (guide:
// ZActor::DieByForce, slot 0x5F4); then by=kind takes the players to the way out. Mission 1: finish=DonChilean by=106.
static int g_finish;

static void Finish() {
    static char who[40];
    static bool read;
    static DWORD at;
    if (!read) {
        read = true;
        char f[MAX_PATH];
        sprintf_s(f, "%s\\splitscreen.ini", g_dir);
        GetPrivateProfileStringA("test", "finish", "", who, sizeof who, f);
    }
    if (!who[0] || g_n < g_want || g_finish == 2) return;
    DWORD now = GetTickCount();
    if (!g_finish && now - g_botStart > 4000) {
        g_finish = 1;
        at = now;
        u8* mgr = *(u8**)0x8B90C0;
        u32 top = *(u32*)(*(u8**)(mgr + 0xC) + 8);
        static u8* o[20];
        int n = 0;
        for (u32 k = 0; k < top && n < 20; k++) {
            u8* b = ((u8 * (__fastcall*)(void*, void*, u32))0x462AD0)(mgr, 0, k + 1);
            if (!Readable(b, 0x64)) continue;
            u8* g = *(u8**)(b + 0x60);
            if (!g || ((u32)g & 3) || !Readable(g, 8) || *(u32*)g != 0x795334) continue;
            u8* up = *(u8**)(b + 0x50);
            u8* pg = up ? *(u8**)(up + 0x60) : 0;
            if (pg && strstr(GeomName(pg), who)) o[n++] = g;
        }
        for (int k = 0; k < n; k++) {
            float w[3], d[3] = { 0, 0, 1 };
            WorldPos(o[k], w);
            Log("test: '%s' dies at %.0f %.0f %.0f", GeomName(*(u8**)(*(u8**)(*(u8**)(o[k] + 4) + 0x50) + 0x60)), w[0], w[1],
                w[2]);
            (*(void(__fastcall***)(void*, void*, float*, float*, float, u32))o[k])[0x5F4 / 4](o[k], 0, w, d, 0.1f,
                                                                                              P[(k + 1) % g_n + 1].ref);
            CountFor((k + 1) % g_n + 1, 0);
        }
        if (!n) Log("test: nobody called '%s' here", who);
    }
    if (g_finish == 1 && now - at > 5000) g_finish = 2;
}

static struct {
    int who, step, side;
    DWORD at;
    float home[3];
    u32 btn;
    int kind;
    bool pick;
} g_errand;

static const char* Suit(int i) {
    u8* s = *(u8**)(P[i].geom + 0xFD0);
    return s && Readable(s, 8) ? GeomName(s) : "-";
}

static void MovePlayer(int i, const float* to) {
    typedef void*(__fastcall * Up_t)(void*, void*);
    typedef void(__fastcall * SetXf_t)(void*, void*, float*, float*);
    u8* pg = (u8*)((Up_t)0x4326B0)(*(void**)(P[i].geom + 4), 0);
    float m[9], gp[3], w[3];
    if (!pg) return;
    ((GetXf_t)0x4335B0)(*(void**)(pg + 4), 0, m, gp);
    WorldPos(P[i].geom, w);
    for (int k = 0; k < 3; k++) gp[k] += to[k] - w[k];
    (*(SetXf_t**)pg)[37](pg, 0, m, gp);
}

static void Everybody(const char* when) {
    char t[500] = "";
    for (int i = 1; i <= g_n; i++) {
        char w[120];
        bool pk;
        if (!OffersHere(i, w, pk)) strcpy_s(w, "nothing");
        sprintf_s(t + strlen(t), sizeof t - strlen(t), " | p%d wears '%s', state %d, camera mode %d, offered %s", i, Suit(i),
                  State(P[i].geom), i == g_camOf ? *(int*)(g_cam + 0xD0) : *(int*)(P[i].cam + 0xD0), w);
    }
    Log("errand %s%s", when, t);
}

static void Errand() {  // once a frame
    static int by = Ini("by", 0), bot = Ini("bot", 0);
    auto& q = g_errand;
    static int first = Ini("first", 1);
    if ((bot != 10 && !(bot == 11 && g_finish == 2)) || !by || g_n < g_want || g_n < 1) return;
    if (!g_cam && g_want == 1) g_cam = *(u8**)(P[1].geom + 0xB50);
    if (!g_cam) return;
    DWORD now = GetTickCount(), t = now - q.at;
    q.btn = 0;
    if (!q.who) {
        if (now - g_botStart < 3000) return;
        q.who = first;
        q.step = 0;
        Everybody("start");
    }
    if (q.who > g_n) {
        if (q.who < 99 && t > 4000) {
            q.who = 99;
            if (!g_finish) Log("DONE");
        }
        return;
    }
    int i = q.who;
    static u8* o[4000];
    static float goal[3];
    static u8* thing;
    if (q.step == 0) {
        WorldPos(P[i].geom, q.home);
        float at[3], w[3], off = 1e12f;
        WorldPos(P[1].geom, at);
        int n = Things(by, o, 4000);
        thing = 0;
        for (int j = 0; j < n; j++) {
            WorldPos(o[j], w);
            if ((!w[0] && !w[1] && !w[2]) || (by == 104 && strstr(GeomName(o[j]), "HitmanCloth"))) continue;
            float x = w[0] - at[0], y = w[1] - at[1], z = w[2] - at[2], d = x * x + y * y * 4 + z * z;
            if (d < off) {
                off = d;
                thing = o[j];
                memcpy(goal, w, 12);
            }
        }
        if (!thing) {
            Log("errand: nothing of kind %d", by);
            q.who = 99;
            return;
        }
        q.side = -1;
        q.step = by == 136 && !InHand(i) ? 5 : 1;
        q.at = q.step == 5 ? now : 0;
        t = q.step == 5 ? 0 : 99999;
    }
    // the weapon crate takes what he holds
    if (q.step == 5) {
        if (t < 120) q.btn = XINPUT_GAMEPAD_X;
        if (t > 2500) {
            void* h = InHand(i);
            Log("errand p%d: in his hand before: '%s'", i, h ? GeomName((u8*)h) : "nothing");
            q.step = 1;
            q.at = 0;
        }
        return;
    }
    if (q.step == 1 && t > 700) {
        char w[120];
        bool pk;
        if (q.side >= 0 && OffersHere(i, w, pk)) {
            q.pick = pk;
            q.kind = pk ? 0 : g_offer[i].kind;
            Log("errand p%d: offered %s", i, w);
            q.step = 2;
            q.at = now;
            return;
        }
        if (++q.side >= 12) {
            Log("errand p%d: nothing offered beside '%s'", i, GeomName(thing));
            q.step = 4;
            q.at = now;
            return;
        }
        static const int D[4][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
        float r = 50.0f + q.side / 4 * 35, to[3] = { goal[0] + D[q.side & 3][0] * r, q.home[1], goal[2] + D[q.side & 3][1] * r };
        if (fabsf(goal[1] - to[1]) > 120) to[1] = goal[1];
        MovePlayer(i, to);
        q.at = now;
        return;
    }
    if (q.step == 2) {
        if (t < 120) q.btn = q.pick ? XINPUT_GAMEPAD_B : XINPUT_GAMEPAD_A;
        if (t > 4000) {
            Everybody("after use");
            if (by == 136) {
                void* h = InHand(i);
                Log("errand p%d: in his hand after: '%s'", i, h ? GeomName((u8*)h) : "nothing");
            }
            q.step = 3;
            q.at = now;
        }
        return;
    }
    if (q.step == 3) {
        bool out = q.kind == 25 || q.kind == 15;
        if (out && t < 120) q.btn = XINPUT_GAMEPAD_A;
        if (t > (out ? 3500u : 100u)) {
            if (out) Everybody("after leaving");
            q.step = 4;
            q.at = now;
        }
        return;
    }
    if (q.step == 4) {
        MovePlayer(i, q.home);
        q.who++;
        q.step = 0;
        if (q.who > g_n) {
            Everybody("end");
            q.at = now;
        }
    }
}

static u32 ErrandPad(int player) { return player == g_errand.who ? g_errand.btn : 0; }

static bool IsItem(void* g) {
    if (!Readable(g, 8)) return false;
    __try {
        return *(u8**)((u8*)g + 4) && **(u32**)g > 0x400000;
    } __except (1) { return false; }
}

static void ItemPos(void* g, float* v) {
    typedef void(__fastcall * F)(void*, void*, float*);
    ((F)0x4E5340)(g, 0, v);
    ((F)0x4E5DC0)(g, 0, v);
}

static void DropLine(void** last) {  // test: once a second, where the item somebody had in his hand last is lying
    static int give = Ini("give", 0);
    if (!give) return;
    static DWORD gone[MAXP + 1];
    // a dropped gun can bounce metres away, in a plain game too: put it back at his feet
    for (int i = 1; i <= g_n; i++)
        if (InHand(i) || !last[i])
            gone[i] = GetTickCount();
        else if (gone[i] && GetTickCount() - gone[i] > 1200 && IsItem(last[i]) &&
                 !(*(u32*)(*(u8**)((u8*)last[i] + 4) + 0x3C) & 0x800)) {
            gone[i] = 0;
            float w[3], a[3], x[12];
            ItemPos(last[i], w);
            WorldPos(P[i].geom, a);
            GetXf((u8*)last[i], x);
            for (int k = 0; k < 3; k++) x[9 + k] += a[k] - w[k];
            x[10] += 8;
            SetXf((u8*)last[i], x);
            ItemPos(last[i], x);
            Log("test: gun of player %d was %.0f away, now %.0f", i,
                sqrtf((w[0] - a[0]) * (w[0] - a[0]) + (w[2] - a[2]) * (w[2] - a[2])),
                sqrtf((x[0] - a[0]) * (x[0] - a[0]) + (x[2] - a[2]) * (x[2] - a[2])));
        }
    static DWORD at;
    if (GetTickCount() - at < 5000) return;
    at = GetTickCount();
    for (int i = 1; i <= g_n; i++)
        if (last[i] && !InHand(i) && IsItem(last[i])) {
            float w[3], a[3];
            ItemPos(last[i], w);
            char b[200] = "";
            for (int k = 1; k <= g_n; k++) {
                ItemPos(P[k].geom, a);
                char c[60];
                sprintf_s(c, "  p%d %.0f/%.0f/%.0f", k, w[0] - a[0], w[1] - a[1], w[2] - a[2]);
                strcat_s(b, c);
            }
            Log("  item of player %d (flags %lx) lies from%s", i, *(u32*)(*(u8**)((u8*)last[i] + 4) + 0x3C), b);
        }
}

// ---- the map ----
