// The page on which everybody chooses weapons and fitted upgrades, all at once, each in a column of his own (option "Own loadout
// for each player"; the look was approved by the owner on 27 December). It takes the place of the game's page for weapons: that
// one still opens and closes under it, because its list empties the case when it is set up, but everything on it is moved out of
// the picture. The rules are the original's:
//   one weapon of each size (guide: GetItemCategory 0x648F00: pistol, submachine gun, large)
//   what is fitted takes off what does not go with it and brings what it needs; taking off is the other way round
//   (guide: ZWeaponUpgradeUtils); buying a part buys the missing ones it needs. A step opens with the missions done
//   "Start mission" is the game's own (0x6782E0), without its question about weapons that cannot be hidden: the column says it
// Money and what is bought are shared. The choices are in packs.h.
static const int LOADOUT = -6;  // g_naming: the page is open. The game gets no buttons meanwhile

struct LoadPart {
    int up, tier;
    u64 needs, out;
    char name[40], info[4][60];  // the game's own lines about it
};

struct LoadCol {
    int field, row, top;
    bool list, ready, ask;
};

struct LoadHand {  // a controller, or the keyboard for player 1
    int key;
    DWORD next, since;
};

struct LoadHit {
    float x0, y0, x1, y1;
    int player, what, at;
};

static struct {
    bool page;  // the text of the game's page was changed
    u8 *win, *start;
    LONG startOf, of;
    int mine;  // the column player 1 is in
    std::vector<int> can[3];
    std::vector<LoadPart> part[5], found[5], gear;  // found: weapons from missions, only our own upgrades
    std::vector<LoadHit> hit;
    LoadCol col[MAXP + 1];
    LoadHand hand[MAXP + 1];
    DWORD at, go, moved;
    float mouse[2];
    char title[60], funds[60];
} g_kitPage;

enum { LH_FIELD, LH_LEFT, LH_RIGHT, LH_ROW, LH_BACK, LH_OPEN, LH_READY, LH_START, LH_COLUMN };

enum { LK_UP = 1001, LK_DOWN, LK_LEFT, LK_RIGHT, LK_OPEN, LK_BACK, LK_READY, LK_NEXT, LK_CLICK };

static const int LOAD_PLUS = 100;  // LoadPart::up of our own upgrades: this and the place in PLUS
static const int LOAD_WACKY = 200;  // the same for WACKY (wacky.h), in the list of equipment

static int LoadSize(int type) { return ((int(__cdecl*)(int))0x648F00)(type); }

static CaseThing* LoadHas(int type) {
    u8* h = PackHead();
    for (int k = 0; h && k < *(int*)(h + 0x30) && k < 64; k++)
        if (CaseList(h)[k].type == type) return &CaseList(h)[k];
    return 0;
}

static u64 LoadBought(int type) {
    CaseThing* e = LoadHas(type);
    return e ? e->bought | e->fitted : 0;
}

static u32 LoadGear() {
    u32 all = 0;
    for (auto& g : GEAR)
        if (g.type) all |= (u32)LoadBought(g.type) & 1u << g.bit;
    return all | g_gearOwn;
}

static int LoadPrice(int tier) { return ((int(__fastcall*)(u8*, void*, int))0x6CF0D0)(*(u8**)(GameData() + 0x6984), 0, tier); }

static bool LoadOpen(int tier) {
    return Opt(O_CUPGRADES) || tier <= ((int(__fastcall*)(u8*, void*))0x6CF090)(*(u8**)(GameData() + 0x6984), 0);
}

static const char* LoadName(int type) {
    static std::map<int, std::string> had;
    auto& n = had[type];
    if (n.empty()) {
        char t[60], p[120];
        sprintf_s(p, "AllLevels/Items/%s/Shortname", ItemName(type));
        n = LocText(p, t, sizeof t) ? t : ItemName(type);
    }
    return n.c_str();
}

static void LoadWords(LoadPart& p, const char* of, const char* name) {
    char at[160], t[120];
    sprintf_s(at, "AllLevels/Upgrades/%s/%s/Name", of, name);
    if (!LocText(at, p.name, sizeof p.name)) strncpy_s(p.name, name, _TRUNCATE);
    for (int k = 0, n = 0; k < 4; k++) {
        sprintf_s(at, "AllLevels/Upgrades/%s/%s/Info%d", of, name, k + 1);
        if (!LocText(at, t, sizeof t)) continue;
        // "Lost at new outfit" is not true then (felt.h, VestRule)
        if (k == 1 && Opt(O_VEST) && (!strcmp(name, "KevlarVest") || !strcmp(name, "FlakVest"))) continue;
        const char* s = strchr(t, '}');  // it begins with a small square
        for (s = s ? s + 1 : t; *s == ' '; s++) {}
        if (*s) strncpy_s(p.info[n++], s, _TRUNCATE);
    }
}

static u64 LoadRefs(u8* table) {  // the parts a part needs or does not go with, one bit each
    u64 all = 0;
    if (!table) return 0;
    void** f = *(void***)table;
    int n = ((int(__fastcall*)(void*, void*))f[0x14 / 4])(table, 0);
    for (int k = 0; k < n && k < 47; k++) {
        u32 ref = ((u32(__fastcall*)(void*, void*, int))f[0x34 / 4])(table, 0, k);
        u8* o = ref ? ((u8 * (__cdecl*)(u32))0x4E5110)(ref) : 0;
        if (o) all |= 1ull << (*(int*)(o + 0x14) & 63);
    }
    return all;
}

static void LoadPlusRows(std::vector<LoadPart>& list, int type) {
    for (int q = 0; q < PLUSES; q++) {
        if (!PlusFor(type, q)) continue;
        LoadPart p = { LOAD_PLUS + q, 1 };
        strcpy_s(p.name, PLUS[q].name);
        list.push_back(p);
    }
}

static void LoadParts(int k) {  // guide: ZWeaponUpgrade::Setup
    static const int LIKE[5] = { 11, 29, 32, 23, 26 };
    auto& list = g_kitPage.part[k];
    list.clear(), g_kitPage.found[k].clear();
    LoadPlusRows(g_kitPage.found[k], LIKE[k]);
    u8* u = *(u8**)(GameData() + 0x69C8);
    const int type = LOAD_OWN[k];
    if (!u || !LoadHas(type)) return;
    ((void(__fastcall*)(void*, void*, int))0x6B1B10)(u, 0, type);
    int n = ((int(__fastcall*)(void*, void*))0x6B1840)(u, 0);
    for (int tier = 0; tier < 5; tier++)
        for (int q = 0; q < n && q < 64; q++) {
            u8* o = ((u8 * (__fastcall*)(void*, void*, int, int))0x6B1DC0)(u, 0, type, q);
            if (!o || *(int*)(o + 0x28) != tier) continue;
            LoadPart p = { *(int*)(o + 0x14), tier };
            if (p.up <= 0 || p.up >= 47 || p.up == 26) continue;
            p.needs = LoadRefs(*(u8**)(o + 0x18)), p.out = LoadRefs(*(u8**)(o + 0x1C));
            LoadWords(p, ItemName(type), ((const char*(__fastcall*)(void*, void*, int))0x6B18F0)(u, 0, p.up));
            list.push_back(p);
        }
    LoadPlusRows(list, type);
}

static const LoadPart* LoadPartOf(int k, int up) {
    for (auto& p : g_kitPage.part[k])
        if (p.up == up) return &p;
    return 0;
}

static void LoadTakeOff(int k, u64& m, int up) {
    if (!(m >> up & 1)) return;
    m &= ~(1ull << up);
    for (auto& p : g_kitPage.part[k])
        if (p.needs >> up & 1) LoadTakeOff(k, m, p.up);
}

static void LoadPutOn(int k, u64& m, int up) {
    const LoadPart* p = LoadPartOf(k, up);
    if (!p || m >> up & 1) return;
    for (int b = 0; b < 47; b++)
        if (p->out >> b & 1) LoadTakeOff(k, m, b);
    m |= 1ull << up;
    for (int b = 0; b < 47; b++)
        if (p->needs >> b & 1) LoadPutOn(k, m, b);
}

static int LoadCost(int k, int up, u64 has, u64& seen) {  // with everything it needs
    const LoadPart* p = LoadPartOf(k, up);
    if (!p || seen >> up & 1) return 0;
    seen |= 1ull << up;
    int sum = LoadPrice(p->tier);
    for (int b = 0; b < 47; b++)
        if ((p->needs & ~has) >> b & 1) sum += LoadCost(k, b, has, seen);
    return sum;
}

static void LoadPay(int sum) { ((void(__fastcall*)(void*, void*, int))0x6AFCA0)(GameData() + 0xA58, 0, -sum); }

static int LoadTaken(const Pack& p, int size) {
    for (int k = 0; k < p.n; k++)
        if (p.it[k].in && LoadSize(p.it[k].type) == size) return p.it[k].type;
    return 0;
}

static u64* LoadMask(Pack& p, int type) {
    for (int k = 0; k < p.n; k++)
        if (p.it[k].type == type) return &p.it[k].mask;
    return 0;
}

static u64* LoadPlus(Pack& p, int type) {
    for (int k = 0; k < p.n; k++)
        if (p.it[k].type == type) return &p.it[k].plus;
    return 0;
}

static void LoadTake(Pack& p, int size, int type) {
    int n = 0;
    for (int k = 0; k < p.n; k++) {
        auto one = p.it[k];
        if (LoadSize(one.type) == size) one.in = one.type == type;
        if (one.in || one.plus || LoadOwn(one.type) >= 0) p.it[n++] = one;
    }
    p.n = n;
    if (type && LoadTaken(p, size) != type && p.n < 40) p.it[p.n++] = { type, true, 0 };
}

// What somebody remembered may be sold, or be from before a new weapon was bought
static void LoadCheck(int i) {
    Pack& p = g_pack[i];
    const bool fresh = !p.on;
    p.on = true;
    int n = 0;
    bool full[3] = {};
    for (int k = 0; k < p.n; k++) {
        auto one = p.it[k];
        CaseThing* e = LoadHas(one.type);
        if (!e || one.type == 3) continue;
        const int size = LoadSize(one.type);
        if (size < 0 || size > 2 || (one.in && full[size])) one.in = false;
        if (one.in) full[size] = true;
        if (LoadOwn(one.type) >= 0) one.mask &= e->fitted | e->bought;
        one.plus = PlusMay(one.plus, one.type);
        if (LoadOwn(one.type) < 0 && !one.in && !one.plus) continue;
        p.it[n++] = one;
    }
    p.n = n;
    for (int t : LOAD_OWN)
        if (CaseThing* e = LoadHas(t))
            if (!LoadMask(p, t) && p.n < 40) p.it[p.n++] = { t, fresh && t == 2, e->fitted };
}

// what player 1 takes is in the profile as well, as if he had chosen it on the game's page
static void LoadFirst() {
    u8* h = PackHead();
    if (!h) return;
    Pack& p = g_pack[1];
    int in = 0;
    for (int k = 0; k < *(int*)(h + 0x30) && k < 64; k++) {
        CaseThing& e = CaseList(h)[k];
        if (KitGun(e.type)) {
            e.in = false;
            for (int j = 0; j < p.n; j++) {
                if (p.it[j].type != e.type) continue;
                e.in = p.it[j].in;
                if (LoadOwn(e.type) >= 0) e.fitted = p.it[j].mask & (e.fitted | e.bought);
            }
        }
        in += e.in;
    }
    *(int*)(h + 0x2C) = in;
}

typedef void(__fastcall* Params_t)(u8*, void*, const char**, void*);
static Params_t oStartParams;

static void __fastcall hStartParams(u8* t, void* e, const char** atts, void* menu) {
    oStartParams(t, e, atts, menu);
    if (*(char**)(t + 0x98)) g_kitPage.start = t, g_kitPage.startOf = g_changes;
}

static void LoadLeave(bool start) {
    auto& g = g_kitPage;
    LoadFirst();
    PacksSave();
    if (!start) {
        g_nameEnds = true;  // the game's page is left when everything has been let go of
        MenuSound(13);
        return;
    }
    for (int i = 1; i <= g_want; i++) {
        char t[300] = "";
        for (int k = 0; k < g_pack[i].n; k++)
            if (g_pack[i].it[k].in)
                sprintf_s(t + strlen(t), 90, " %s (%llx, steps %llx)", ItemName(g_pack[i].it[k].type), g_pack[i].it[k].mask,
                          g_pack[i].it[k].plus);
        Log("loadout: player %d takes%s; equipment left at home %x", i, *t ? t : " no weapon", g_pack[i].away);
    }
    g.win = 0;
    g_naming = 0, g_nameEnds = false;
    if (!g.start || g.startOf != g_changes) {
        Log("loadout: the game's 'Start mission' was not found");
        g_ownClose = 6;
        return;
    }
    MenuSound(5);
    ((void(__fastcall*)(u8*, void*, int, int, void*))0x6782E0)(g.start, 0, *(int*)(g.start + 0x6C), 0, 0);
}

static void LoadBegin(u8* win) {
    auto& g = g_kitPage;
    if (g_naming || !PackHead()) return;
    g.win = win, g.of = g_changes;
    PacksLoad();
    for (auto& c : g.can) c.assign(1, 0);
    u8* h = PackHead();
    for (int k = 0; k < *(int*)(h + 0x30) && k < 64; k++) {
        const int type = CaseList(h)[k].type, size = KitGun(type) && type != 3 ? LoadSize(type) : -1;
        if (size >= 0 && size < 3) g.can[size].push_back(type);
    }
    for (int k = 0; k < 5; k++) LoadParts(k);
    g.gear.clear();
    for (auto& e : GEAR) {
        LoadPart p = { e.bit, e.tier };
        if (e.does) {
            strcpy_s(p.name, e.name), strcpy_s(p.info[0], e.does);
            if (e.also) strcpy_s(p.info[1], e.also);
        } else
            LoadWords(p, "ItemUpgrades", e.name);
        p.needs = e.needs;
        g.gear.push_back(p);
    }
    for (int k = 0; k < W_N; k++) {
        if (!WackyBox(k) || Opt(O_WSURPRISE)) continue;
        LoadPart p = { LOAD_WACKY + k, 0 };
        strcpy_s(p.name, WACKY[k].name), strcpy_s(p.info[0], WACKY[k].does);
        g.gear.push_back(p);
    }
    for (int i = 1; i <= g_want; i++) LoadCheck(i);
    LoadFirst();
    if (g_extra[X_PANEL].faults) return LoadLeave(true);  // the page cannot be shown: with what was chosen last
    memset(g.col, 0, sizeof g.col);
    memset(g.hand, 0, sizeof g.hand);
    for (auto& q : g.hand) q.key = 1;
    g.mine = 1, g.go = 0, g.at = GetTickCount();
    g.hit.clear();
    char lev[4] = "", at[80];
    for (const char* c = g_scene; *c && !*lev; c++)
        if ((*c == 'M' || *c == 'm') && isdigit((u8)c[1]) && isdigit((u8)c[2])) sprintf_s(lev, "M%c%c", c[1], c[2]);
    sprintf_s(at, "AllLevels/Interface/LevelNames/%s", lev);
    if (!LocText(at, g.title, sizeof g.title)) *g.title = 0;
    if (!LocText("AllLevels/Interface/AvailableFunds", g.funds, sizeof g.funds)) strcpy_s(g.funds, "Available funds: %i");
    g_naming = LOADOUT;
    g_nameEnds = false;
    Log("loadout: page for %d players; %d pistols, %d submachine guns, %d large weapons, money %d", g_want,
        (int)g.can[0].size() - 1, (int)g.can[1].size() - 1, (int)g.can[2].size() - 1, Account());
}

static bool LoadHasPad(int i) {
    static int without = Ini("nopad", 0);  // test: this player has no controller
    return i == 1 || (i != without && PadOf(i).on);
}

// what the open list shows
static int LoadRows(int i, const std::vector<LoadPart>*& list, int& type) {
    auto& c = g_kitPage.col[i];
    type = c.field < 3 ? LoadTaken(g_pack[i], c.field) : 0;
    const int own = LoadOwn(type);
    const int like = PlusGun(type);
    list = c.field == 3 ? &g_kitPage.gear : own >= 0 ? &g_kitPage.part[own] : like >= 0 ? &g_kitPage.found[like] : 0;
    return list ? (int)list->size() : 0;
}

static int LoadFit(bool gear) { return gear ? 8 : 6; }  // so many rows are in sight

struct LoadState {
    bool on, bought, open, worse;
    int cost, has, fit;  // our own: steps bought and fitted
};

static LoadState LoadLook(int i, int type, const LoadPart& p) {
    LoadState s = {};
    s.open = LoadOpen(p.tier);
    if (!type && p.up >= LOAD_WACKY) {
        s.open = s.bought = true;
        s.on = !WackyTame(i, p.up - LOAD_WACKY);
        return s;
    }
    if (!type) {
        const u32 have = LoadGear(), on = GearOn(have, g_pack[i].away);
        s.bought = have >> p.up & 1, s.on = on >> p.up & 1;
        s.worse = s.bought && !s.on && !(g_pack[i].away >> p.up & 1);
        s.cost = LoadPrice(p.tier);
        if (p.needs && !(have & (u32)p.needs)) s.open = false;
        return s;
    }
    if (p.up >= LOAD_PLUS) {
        const int k = p.up - LOAD_PLUS;
        u64* f = LoadPlus(g_pack[i], type);
        s.has = PlusStep(g_plusHas[PlusAt(type)], k), s.fit = f ? PlusStep(*f, k) : 0;
        s.bought = s.has > 0, s.on = s.fit > 0;
        s.open = LoadOpen(s.has + 1), s.cost = s.has < PLUS[k].steps ? LoadPrice(PLUS[k].steps == 1 ? 3 : s.has + 1) : 0;
        return s;
    }
    const u64 has = LoadBought(type);
    u64* m = LoadMask(g_pack[i], type);
    u64 seen = 0;
    s.bought = has >> p.up & 1, s.on = m && *m >> p.up & 1;
    if (!s.bought) s.cost = LoadCost(LoadOwn(type), p.up, has, seen);
    return s;
}

// One of our own: up a step, down a step, or (0) the button: what is bought is fitted, then the next step is bought, and when
// there
// is none left it comes off
static void LoadPlusDo(int i, int type, const LoadPart& p, int by) {
    auto& c = g_kitPage.col[i];
    const LoadState s = LoadLook(i, type, p);
    const int k = p.up - LOAD_PLUS;
    u64* f = LoadPlus(g_pack[i], type);
    if (!f) return;
    int to = s.fit + by;
    if (!by) to = s.fit < s.has ? s.has : s.has < PLUS[k].steps ? s.has + 1 : 0;
    if (to < 0) return;
    if (to > s.has) {
        if (s.has >= PLUS[k].steps) return;
        if (!s.open || s.cost > Account()) return MenuSound(13);
        if (!c.ask || by) {
            c.ask = true;
            return MenuSound(4);
        }
        u64& has = g_plusHas[PlusAt(type)];
        has = PlusWith(has, k, to);
        LoadPay(s.cost);
        Log("loadout: player %d buys step %d of '%s' for %d, %d left", i, to, p.name, s.cost, Account());
    }
    c.ask = false;
    *f = PlusWith(*f, k, to);
    MenuSound(by ? 4 : 5);
}

static void LoadChoose(int i) {  // the row he is on: on, off, or bought when he says it twice
    auto& c = g_kitPage.col[i];
    const std::vector<LoadPart>* list;
    int type, n = LoadRows(i, list, type);
    if (c.row >= n) return;
    const LoadPart& p = (*list)[c.row];
    if (type && p.up >= LOAD_PLUS) return LoadPlusDo(i, type, p, 0);
    const LoadState s = LoadLook(i, type, p);
    if (!s.bought) {
        if (!s.open || s.cost > Account()) return MenuSound(13);
        if (!c.ask) {
            c.ask = true;
            return MenuSound(4);
        }
        if (!type) {
            for (auto& g : GEAR)
                if (g.bit == p.up && g.does)
                    g_gearOwn |= 1u << g.bit;
                else if (g.bit == p.up) {
                    if (!LoadHas(g.type)) {
                        CaseThing none = {};
                        none.type = g.type;
                        ((bool(__fastcall*)(void*, void*, CaseThing, bool))0x6B07D0)(GameData() + 0xA58, 0, none, true);
                    }
                    CaseThing* e = LoadHas(g.type);
                    if (!e) return;
                    e->bought |= 1ull << g.bit, e->fitted |= 1ull << g.bit;
                }
        } else {
            u64 seen = 0;
            LoadCost(LoadOwn(type), p.up, LoadBought(type), seen);
            LoadHas(type)->bought |= seen;
        }
        LoadPay(s.cost);
        Log("loadout: player %d buys '%s' and what it needs for %d, %d left", i, p.name, s.cost, Account());
    }
    c.ask = false;
    if (!type && p.up >= LOAD_WACKY) {
        g_pack[i].tame[(p.up - LOAD_WACKY) / 32] ^= 1u << (p.up - LOAD_WACKY) % 32;
    } else if (!type) {
        u32& away = g_pack[i].away;
        if (s.on)
            away |= 1u << p.up;
        else {
            away &= ~(1u << p.up);
            for (auto& g : GEAR)
                if (g.bit == p.up) away |= g.better & LoadGear();
        }
    } else if (u64* m = LoadMask(g_pack[i], type)) {
        if (s.on)
            LoadTakeOff(LoadOwn(type), *m, p.up);
        else
            LoadPutOn(LoadOwn(type), *m, p.up);
    }
    MenuSound(5);
}

static void LoadGive(int i, int by) {  // the next weapon of this size
    auto& c = g_kitPage.col[i];
    if (c.field > 2) return;
    auto& can = g_kitPage.can[c.field];
    int n = (int)can.size(), at = 0;
    while (at < n - 1 && can[at] != LoadTaken(g_pack[i], c.field)) at++;
    if (n > 1) LoadTake(g_pack[i], c.field, can[(at + by + n) % n]), MenuSound(4);
}

static void LoadDo(int hand, int i, int key) {
    auto& g = g_kitPage;
    auto& c = g.col[i];
    if (key == LK_NEXT) {  // player 1 goes to those who have no controller
        int k = g.mine;
        do k = k % g_want + 1;
        while (k != 1 && LoadHasPad(k));
        if (k != g.mine) g.col[g.mine].list = false, g.mine = k, MenuSound(4);
        return;
    }
    const std::vector<LoadPart>* list;
    int type, n = LoadRows(i, list, type);
    if (key == LK_READY) {
        c.list = c.ask = false;
        c.ready = !c.ready;
        return MenuSound(5);
    }
    if (key == LK_BACK) {
        if (c.list)
            c.list = c.ask = false, MenuSound(13);
        else if (c.ready)
            c.ready = false, MenuSound(13);
        else if (hand == 1 && g.mine != 1)
            g.mine = 1, MenuSound(13);
        else if (hand == 1)
            LoadLeave(false);
        return;
    }
    c.ready = false;
    if (!c.list) {
        if (key == LK_UP || key == LK_DOWN) c.field = (c.field + (key == LK_UP ? 3 : 1)) % 4, MenuSound(4);
        if (key == LK_LEFT || key == LK_RIGHT) LoadGive(i, key == LK_LEFT ? -1 : 1);
        if (key == LK_OPEN && n) c.list = true, c.row = c.top = 0, MenuSound(5);
        return;
    }
    if (key == LK_OPEN) return LoadChoose(i);
    if ((key == LK_LEFT || key == LK_RIGHT) && c.row < n && (*list)[c.row].up >= LOAD_PLUS)
        return LoadPlusDo(i, type, (*list)[c.row], key == LK_LEFT ? -1 : 1);
    if (key != LK_UP && key != LK_DOWN) return;
    c.ask = false;
    c.row = (c.row + (key == LK_UP ? n - 1 : 1)) % n;
    MenuSound(4);
}

static void LoadClick() {
    auto& g = g_kitPage;
    for (auto h = g.hit.rbegin(); h != g.hit.rend(); ++h) {
        if (g.mouse[0] < h->x0 || g.mouse[0] > h->x1 || g.mouse[1] < h->y0 || g.mouse[1] > h->y1) continue;
        if (h->player && h->player != 1 && LoadHasPad(h->player)) return;  // that column has a hand of its own
        if (h->player && h->player != g.mine) g.col[g.mine].list = false, g.mine = h->player;
        auto& c = g.col[g.mine];
        const int what = h->what, at = h->at;
        if (what == LH_FIELD) {
            if (c.field == at) return LoadDo(1, g.mine, LK_OPEN);
            c.field = at, c.ready = false, MenuSound(4);
        }
        if (what == LH_LEFT || what == LH_RIGHT) c.field = at, LoadDo(1, g.mine, what == LH_LEFT ? LK_LEFT : LK_RIGHT);
        if (what == LH_ROW) {
            if (c.row != at) c.row = at, c.ask = false;
            LoadDo(1, g.mine, LK_OPEN);
        }
        if (what == LH_BACK) LoadDo(1, g.mine, LK_BACK);
        if (what == LH_OPEN) LoadDo(1, g.mine, LK_OPEN);
        if (what == LH_READY) LoadDo(1, g.mine, LK_READY);
        if (what == LH_START) LoadLeave(true);
        return;
    }
}

static int LoadKey(int i) {
    Pad& q = PadOf(i);
    int key = 0;
    if (q.on)
        key = q.now & XINPUT_GAMEPAD_A                                                 ? LK_OPEN
              : q.now & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_BACK)                       ? LK_BACK
              : q.now & (XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_Y)                      ? LK_READY
              : q.now & (XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_RIGHT_SHOULDER) ? (i == 1 ? LK_NEXT : 0)
              : (q.now & XINPUT_GAMEPAD_DPAD_UP) || q.ly > 0.6f                        ? LK_UP
              : (q.now & XINPUT_GAMEPAD_DPAD_DOWN) || q.ly < -0.6f                     ? LK_DOWN
              : (q.now & XINPUT_GAMEPAD_DPAD_RIGHT) || q.lx > 0.6f                     ? LK_RIGHT
              : (q.now & XINPUT_GAMEPAD_DPAD_LEFT) || q.lx < -0.6f                     ? LK_LEFT
                                                                                       : 0;
    if (key || i != 1 || !KeysHere()) return key;
    static const int K[][2] = { { VK_RETURN, LK_OPEN }, { VK_ESCAPE, LK_BACK }, { VK_SPACE, LK_READY }, { VK_TAB, LK_NEXT },
                                { VK_UP, LK_UP },       { VK_DOWN, LK_DOWN },   { VK_LEFT, LK_LEFT },   { VK_RIGHT, LK_RIGHT } };
    for (auto& k : K)
        if (GetAsyncKeyState(k[0]) & 0x8000) return k[1];
    return 0;
}

static void LoadFrame() {
    auto& g = g_kitPage;
    const DWORD now = GetTickCount();
    if (g_changes != g.of || !PageUp(g.win)) {  // the game has closed it by itself
        Log("loadout: the page is gone");
        g_naming = 0, g_nameEnds = false;
        return;
    }
    int key[MAXP + 1] = {}, any = 0;
    for (int i = 1; i <= g_want; i++) any |= key[i] = LoadKey(i);
    if (g_nameEnds) {
        if (!key[1]) g_naming = 0, g_nameEnds = false, g_ownClose = 6;
        return;
    }
    static const int tx = Ini("ownmousex", 0), ty = Ini("ownmousey", 0);
    if ((KeysHere() || tx) && g_windows) {  // as on our option pages (ownmenu.h)
        void*** win = (void***)g_windows;
        float at[2];
        if (tx && now - g.at > 1500 && now - g.at < 4300) {
            float to[2] = { (float)tx, (float)ty };
            ((u32(__fastcall*)(void*, void*, float*))(*win)[0x298 / 4])(win, 0, to);
            if (now - g.at > 4000) key[1] = LK_CLICK;
        }
        ((void(__fastcall*)(void*, void*, float*))(*win)[0x29C / 4])(win, 0, at);
        if (at[0] != g.mouse[0] || at[1] != g.mouse[1]) g.moved = now;
        g.mouse[0] = at[0], g.mouse[1] = at[1];
        if (!key[1] && g_windows[0x1DD]) key[1] = LK_CLICK, g.moved = now;
    }
    for (int i = 1; i <= g_want; i++) {
        auto& q = g.hand[i];
        const int k = key[i];
        if (q.key == 1) {  // what opened the page is still held down
            if (!k) q.key = 0;
            continue;
        }
        if (k == q.key) {
            if (i == 1 && k == LK_READY && now - q.since > 1500) return LoadLeave(true);
            if (k < LK_UP || k > LK_RIGHT || (int)(now - q.next) < 0) continue;
            q.next = now + 130;
        } else
            q.key = k, q.next = now + 400, q.since = now;
        if (!k) continue;
        if (k == LK_CLICK)
            LoadClick();
        else
            LoadDo(i, i == 1 ? g.mine : i, k);
        if (g_naming != LOADOUT || g_nameEnds) return;
    }
    bool all = true;
    for (int i = 1; i <= g_want; i++) {
        auto& c = g.col[i];
        if (i != 1 && LoadHasPad(i) && g.mine == i) g.mine = 1;  // he has a controller now
        all &= c.ready || (!LoadHasPad(i) && g.mine != i);
        const int fit = LoadFit(c.field == 3);
        c.top = max(c.row - fit + 1, min(c.top, c.row));
    }
    if (g.mine != 1) all = false;
    if (!all) g.go = 0;
    if (all && !g.go) g.go = now + 700;
    if (g.go && (int)(now - g.go) >= 0) LoadLeave(true);
}

static IDirect3DTexture9* Sign(int id) {  // a picture of pics.rc
    static std::map<int, IDirect3DTexture9*> had;
    static IDirect3DDevice9* of;
    if (of != g_ovDev) of = g_ovDev, had.clear();
    auto at = had.find(id);
    if (at != had.end()) return at->second;
    const std::vector<Pixels>* d = SignDots(id);
    IDirect3DTexture9* t = d ? DotsTex(g_ovDev, *d) : 0;
    if (!t) Log("no picture %d", id);
    if (id >= SIGN_1 && id < SIGN_1 + SIGN_N) g_signDots[id - SIGN_1].made = t != 0;
    return had[id] = t;
}

struct LoadPic {
    int id;
    float w, h, x0, y0, x1, y1;  // the size of the picture, and where in it something is
};

// 47's own weapons and what comes nearest to one that was found
static const LoadPic& LoadGun(int type) {
    static const LoadPic PIC[] = { { 353, 512, 256, 48, 28, 244, 161 },
                                   { 352, 512, 256, 28, 24, 353, 156 },
                                   { 351, 512, 256, 20, 28, 369, 156 },
                                   { 355, 512, 256, 20, 56, 361, 149 },
                                   { 354, 512, 256, 20, 28, 409, 136 } };
    if (type == 7 || type == 26) return PIC[3];
    if (type == 4 || (type >= 28 && type <= 31)) return PIC[4];
    const int size = LoadSize(type);
    return PIC[size < 0 || size > 2 ? 0 : size];
}

static int LoadSign(int up) {  // guide: GetUpgradeCatagory, the small pictures: sound, precision, capacity, damage
    static const u64 SOUND = 1ull << 7 | 1ull << 9 | 1ull << 10 | 1ull << 31,
                     HOLDS = 1ull << 8 | 1ull << 14 | 1ull << 16 | 1ull << 17 | 7ull << 44,
                     HARD = 0x7Eull | 1ull << 12 | 1ull << 13 | 1ull << 15 | 1ull << 24 | 3ull << 39 | 3ull << 42;
    const u64 b = 1ull << up;
    return b & SOUND ? 341 : b & HOLDS ? 339 : b & HARD ? 338 : 340;
}

static void LoadPicture(const Pane& a, const LoadPic& p, float cx, float cy, float w, float h, D3DCOLOR c) {
    IDirect3DTexture9* t = Sign(p.id);
    if (!t) return;
    const float k = min(w / (p.x1 - p.x0), h / (p.y1 - p.y0)), x = a.W / 2 + (cx - 320) * a.s, y = a.H / 2 + (cy - 240) * a.s,
                x2 = (p.x1 - p.x0) * k * a.s / 2, y2 = (p.y1 - p.y0) * k * a.s / 2;
    OvTex(t);
    OvQuad(x - x2, y - y2, x + x2, y + y2, p.x0 / p.w, p.y0 / p.h, p.x1 / p.w, p.y1 / p.h, c);
}

static void LoadSmall(const Pane& a, int id, float cx, float cy, float w, D3DCOLOR c) {
    LoadPicture(a, { id, 256, 256, 40, 43, 219, 222 }, cx, cy, w, w, c);
}

static bool GunSign(int type, float cx, float cy, float w, float h, D3DCOLOR c) {  // inv.h: the outline of a weapon anywhere
    const LoadPic& p = LoadGun(type);
    IDirect3DTexture9* t = Sign(p.id);
    if (!t) return false;
    const float k = min(w / (p.x1 - p.x0), h / (p.y1 - p.y0)) / 2, x = (p.x1 - p.x0) * k, y = (p.y1 - p.y0) * k;
    OvTex(t);
    OvQuad(cx - x, cy - y, cx + x, cy + y, p.x0 / p.w, p.y0 / p.h, p.x1 / p.w, p.y1 / p.h, c);
    return true;
}

static const D3DCOLOR LC_LABEL = 0xFF969CA0, LC_DIM = 0xFF6E7174;

static void LoadHitAdd(const Pane& a, float x0, float y0, float x1, float y1, int player, int what, int at) {
    g_kitPage.hit.push_back({ a.X(x0), a.Y(y0), a.X(x1), a.Y(y1), player, what, at });
}

static void LoadBorder(const Pane& a, float x0, float y0, float x1, float y1, D3DCOLOR c, float t) {
    a.box(x0, y0, x1, y0 + t, c), a.box(x0, y1 - t, x1, y1, c);
    a.box(x0, y0 + t, x0 + t, y1 - t, c), a.box(x1 - t, y0 + t, x1, y1 - t, c);
}

static void LoadField(const Pane& a, int i, int f, float x0, float x1, bool chosen) {
    static const char* const WHAT[4] = { "Pistol", "Submachine gun", "Large weapon", "Equipment" };
    auto& g = g_kitPage;
    const float y = 126 + 70.0f * f, h = f == 3 ? 50.0f : 66.0f, m = (x0 + x1) / 2, wide = x1 - x0;
    Pack& p = g_pack[i];
    a.box(x0, y, x1, y + h, chosen ? 0xFF000000 : 0xD2000000);
    LoadBorder(a, x0, y, x1, y + h, chosen ? 0xFFECECEC : 0xB45C5E61, chosen ? 1.1f : 0.7f);
    LoadHitAdd(a, x0, y, x1, y + h, i, LH_FIELD, f);
    a.put(x0 + 6, y + 10.5f, WHAT[f], 0.6f, LC_LABEL, 0);
    std::vector<int> signs;
    int type = 0;
    if (f == 3) {
        const u32 on = GearOn(LoadGear(), p.away);
        for (auto& e : GEAR)
            if (on >> e.bit & 1) signs.push_back(e.sign);
    } else if ((type = LoadTaken(p, f)) != 0) {
        const int own = LoadOwn(type);
        const u64* fit = LoadMask(p, type);
        if (own >= 0 && fit)
            for (auto& q : g.part[own])
                if (q.up < 64 && *fit >> q.up & 1 && (q.up < 24 || q.up > 27) && (q.up < 32 || q.up > 36))
                    signs.push_back(LoadSign(q.up));
        if (const u64* own_ = PlusGun(type) >= 0 ? LoadPlus(p, type) : 0)
            for (int k = 0; k < PLUSES; k++)
                if (PlusStep(*own_, k)) signs.push_back(PLUS[k].sign);
        LoadPicture(a, LoadGun(type), m, y + 26, wide * 0.42f, 23, 0xFFFFFFFF);
        a.put(m, y + 48.5f, LoadName(type), 0.8f, C_WHITE, 1, wide - 12);
        if (f == 2 && type != 4) a.put(x1 - 6, y + 10.5f, "In the ICA crate", 0.5f, LC_LABEL, 2, wide * 0.45f);
    } else
        a.put(m, y + 39, "Nothing", 0.75f, LC_DIM, 1);
    const int n = (int)signs.size(), rows = f == 3 && n > 8 ? 2 : 1, each = (n + rows - 1) / rows;
    const float step = min(15.5f, (wide - 16) / max(1, each)), at = f == 3 ? y + (rows > 1 ? 24.5f : 30) : y + 57.5f,
                size = f == 3 && rows == 1 ? 17.0f : 13.0f;
    for (int k = 0; k < n; k++) {
        const int row = k / max(1, each), in = min(each, n - row * each);
        LoadSmall(a, signs[k], m + (k - row * each - (in - 1) / 2.0f) * step, at + row * 14.5f, size, 0xFFFFFFFF);
    }
    if (!n && f == 3) a.put(m, y + 33, "Nothing", 0.75f, LC_DIM, 1);
    if (!n && type && PlusGun(type) >= 0) a.put(m, y + 60, "No upgrades fitted", 0.5f, LC_DIM, 1);
    if (!chosen || f == 3) return;
    LoadPicture(a, { 302, 128, 128, 35, 35, 97, 101 }, x0 + 10, y + 33, 5, 6, 0xFFFFFFFF);
    LoadPicture(a, { 301, 128, 128, 40, 35, 96, 100 }, x1 - 10, y + 33, 5, 6, 0xFFFFFFFF);
    LoadHitAdd(a, x0, y + 14, x0 + 22, y + h, i, LH_LEFT, f);
    LoadHitAdd(a, x1 - 22, y + 14, x1, y + h, i, LH_RIGHT, f);
}

static void LoadList(const Pane& a, int i, float x0, float x1, const char*& say, char* buf, int size) {
    auto& c = g_kitPage.col[i];
    const std::vector<LoadPart>* list;
    int type, n = LoadRows(i, list, type);
    const float m = (x0 + x1) / 2, wide = x1 - x0;
    a.box(x0, 126, x1, 386, 0xFF000000);
    LoadBorder(a, x0, 126, x1, 386, 0xFFECECEC, 1.1f);
    a.put(x0 + 6, 136.5f, type ? "Upgrades" : "Equipment", 0.6f, LC_LABEL, 0);
    if (type) {
        LoadPicture(a, LoadGun(type), m, 155, wide * 0.42f, 27, 0xFFFFFFFF);
        a.put(m, 180, LoadName(type), 0.8f, C_WHITE, 1, wide - 12);
    }
    const int fit = LoadFit(!type);
    const float y0 = type ? 188.0f : 143.0f, step = 21.5f, foot = 319;
    for (int r = c.top; r < min(n, c.top + fit); r++) {
        const LoadPart& p = (*list)[r];
        const LoadState s = LoadLook(i, type, p);
        const float y = y0 + (r - c.top) * step;
        const bool at = r == c.row, dim = !s.bought;
        if (at) a.box(x0 + 3, y, x1 - 3, y + step - 1, 0xE6464A4E);
        const bool plus = type && p.up >= LOAD_PLUS, wacky = !type && p.up >= LOAD_WACKY;
        int sign = plus ? PLUS[p.up - LOAD_PLUS].sign : type ? LoadSign(p.up) : 335;
        for (auto& e : GEAR)
            if (!type && e.bit == p.up) sign = e.sign;
        if (wacky) sign = WACKY[p.up - LOAD_WACKY].sign;
        LoadSmall(a, sign, x0 + 14, y + 10.3f, 13, dim || s.worse ? 0x50FFFFFF : wacky ? 0xFFC792FF : 0xFFFFFFFF);
        const D3DCOLOR col = wacky ? 0xFFC792FF : dim || s.worse ? (at ? 0xFFA0A4A8 : LC_DIM) : C_WHITE;
        char price[32] = "";
        if (dim) s.open ? MoneyText(s.cost, price, sizeof price) : (void)strcpy_s(price, "Later");
        const bool narrow = wide < 160;  // four on a 4:3 screen: the price stands under the list only
        const float right = plus ? 34 : !dim ? 26 : narrow ? 6 : 12 + OvWidth(F_MENU, price, 0.6f);
        a.put(x0 + 25, y + 14, p.name, 0.66f, col, 0, wide - 25 - right);
        if (plus)  // three squares: fitted, bought, still to be bought
            for (int k = 0, many = PLUS[p.up - LOAD_PLUS].steps; k < many; k++) {
                const float x = x1 - 31 + (3 - many + k) * 8.5f;
                const D3DCOLOR q = k < s.fit ? 0xFFF0C846 : k < s.has ? C_WHITE : 0xFF55595D;
                LoadBorder(a, x, y + 7, x + 6.5f, y + 13.5f, q, 0.8f);
                if (k < s.fit) a.box(x + 1.6f, y + 8.6f, x + 4.9f, y + 11.9f, q);
            }
        else if (dim && !narrow)
            a.put(x1 - 7, y + 13.7f, price, 0.6f, col, 2);
        if (!dim && !plus) {
            LoadBorder(a, x1 - 17, y + 5.8f, x1 - 8, y + 14.8f, col, 0.8f);
            if (s.on) a.box(x1 - 15, y + 7.8f, x1 - 10, y + 12.8f, 0xFFF0C846);
        }
        LoadHitAdd(a, x0 + 3, y, x1 - 3, y + step, i, LH_ROW, r);
        if (!at) continue;
        MoneyText(s.cost, price, sizeof price);
        if (c.ask)
            sprintf_s(buf, size, "Again: buy for %s", price), say = buf;
        else if (plus)
            say = s.has >= PLUS[p.up - LOAD_PLUS].steps ? 0
                  : !s.open                             ? "Next step comes later"
                  : s.cost > Account()                  ? "Not enough money"
                                                        : 0;
        else if (dim)
            say = !type && p.needs && !(LoadGear() & (u32)p.needs) ? p.info[1]
                  : !s.open                                        ? "Comes with later missions"
                  : s.cost > Account()                             ? "Not enough money"
                                                                   : 0;
        else if (s.worse)
            say = "The better one counts";
        // what it does, in the game's words, and what has to be bought with it
        a.box(x0 + 6, foot, x1 - 6, foot + 0.7f, 0xB45C5E61);
        float line = foot + 14;
        auto tell = [&](const char* w, D3DCOLOR k) {
            a.box(x0 + 9, line - 5, x0 + 12, line - 2, k);
            a.put(x0 + 17, line, w, 0.62f, k, 0, wide - 24);
            line += 12.5f;
        };
        for (auto& w : p.info)
            if (*w) tell(w, 0xFFD2D6DA);
        if (plus) {
            const PlusKind& q = PLUS[p.up - LOAD_PLUS];
            char now[60], next[100];
            PlusSays(now, sizeof now, q, max(0, s.fit - 1));
            if (s.fit) tell(now, 0xFFD2D6DA);
            for (int k = s.fit; k < q.steps; k++) {
                PlusSays(now, sizeof now, q, k);
                if (q.steps == 1)
                    sprintf_s(next, k == s.has ? "%s, %s" : "%s", now, s.open ? price : "later");
                else
                    sprintf_s(next, k == s.has ? "Step %d: %s, %s" : "Step %d: %s", k + 1, now, s.open ? price : "later");
                tell(next, k < s.has ? 0xFFD2D6DA : k == s.has ? 0xFFF0C846 : LC_DIM);
            }
            continue;
        }
        const int own = LoadOwn(type);
        if (dim) tell(s.open ? price : "Later", 0xFFF0C846);
        if (own < 0) continue;
        std::string with;
        u64 seen = 0;
        if (!s.bought) LoadCost(own, p.up, LoadBought(type), seen);
        for (auto& q : *list)
            if (q.up != p.up && q.up < 64 && seen >> q.up & 1)
                with += (with.empty() ? "Comes with " : ", ") + std::string(q.name);
        if (!with.empty()) tell(with.c_str(), 0xFFF0C846);
    }
    if (c.top) LoadPicture(a, { 304, 128, 128, 44, 41, 84, 86 }, m, y0 - 4, 5, 5, 0xFFFFFFFF);
    if (c.top + fit < n) LoadPicture(a, { 303, 128, 128, 44, 40, 84, 88 }, m, foot - 2.5f, 5, 4, 0xFFFFFFFF);
}

static void LoadText(int W, int H) {
    if (g_nameEnds) return;
    auto& g = g_kitPage;
    const Pane a(W, H, LoadoutScale(), true);
    const float side = g_brief.on ? max(0.0f, (W / a.s - 640) / 2) : 0, room = 595 + 2 * side - 8,
                each = min(250.0f, room / g_want), from = 319.5f - each * g_want / 2;
    g.hit.clear();
    OvFlush();
    g_ovDev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    a.put(320, 57, "Loadout", 1.8f, C_WHITE, 1);
    const float edge = 319.5f - room / 2;
    a.put(107, 88.4f, g.title, 0.95f, C_WHITE, 0, 205);  // in the frame's black bar, behind its small square
    char t[100], sum[32];
    MoneyText(Account(), sum, sizeof sum);
    std::string funds = g.funds;
    size_t cut = funds.find("%i");
    if (cut != funds.npos) funds.replace(cut, 2, sum);
    a.put(552, 88.4f, funds.c_str(), 0.95f, C_WHITE, 2, 225);
    for (int i = 1; i <= g_want; i++) {
        auto& c = g.col[i];
        const float x0 = from + (i - 1) * each + 4, x1 = x0 + each - 8, m = (x0 + x1) / 2;
        const D3DCOLOR own = ColourOf(i);
        const u32 dark = 0xF0000000 | ((own >> 16 & 255) * 2 / 5) << 16 | ((own >> 8 & 255) * 2 / 5) << 8 | (own & 255) * 2 / 5;
        const bool has = LoadHasPad(i) || g.mine == i, busy = has && (i != 1 || g.mine == 1);
        a.box(x0, 102, x1, 405, 0xEB1E1F21);
        LoadHitAdd(a, x0, 102, x1, 405, i, LH_COLUMN, 0);
        a.box(x0, 102, x1, 120, dark), a.box(x0, 120, x1, 121.2f, own);
        a.put(m, 116, Who(i), 1, C_WHITE, 1, each - 24);
        const char* say = 0;
        if (c.list)
            LoadList(a, i, x0 + 5, x1 - 5, say, t, sizeof t);
        else
            for (int f = 0; f < 4; f++) LoadField(a, i, f, x0 + 5, x1 - 5, busy && !c.ready && c.field == f);
        if (say && *say)
            a.put(m, 399, say, 0.62f, 0xFFC8CCD0, 1, each - 20);
        else if (c.ready)
            a.put(m, 399, "Ready", 0.72f, 0xFF6ED26E, 1);
        else
            a.put(m, 399, has ? "Choosing" : "As last time", 0.72f, 0xFF969696, 1);
    }
    // the foot, for player 1
    const bool pad = PadOf(1).on;
    const char* const* btn = BTN_NAME[g_dev[1] >= 0 ? min(2, (int)g_make[g_dev[1]]) : 0];
    auto& c = g.col[g.mine];
    const std::vector<LoadPart>* list;
    int type, n = LoadRows(g.mine, list, type);
    const char* open = 0;
    if (c.list && c.row < n) {
        const LoadState s = LoadLook(g.mine, type, (*list)[c.row]);
        open = !s.bought ? "Buy" : s.on ? "Take off" : "Fit";
        if (!type && s.bought) open = s.on ? "Leave at home" : "Take along";
        if ((*list)[c.row].up >= LOAD_PLUS)
            open = s.fit < s.has ? "Fit" : s.has < PLUS[(*list)[c.row].up - LOAD_PLUS].steps ? "Buy" : "Take off";
    } else if (n)
        open = type ? "Upgrades" : "Equipment";

    const struct {
        const char *with, *what;
        int does;
    } FOOT[4] = { { pad ? btn[5] : "Esc", "Back", LH_BACK },
                  { pad ? btn[4] : "Enter", open, LH_OPEN },
                  { pad ? "Start" : "Space", c.ready ? "Not ready" : "Ready", LH_READY },
                  { pad ? "Hold start" : "Hold space", "Start mission", LH_START } };

    char word[4][60];
    float w[4] = {}, sum_ = 0;
    int shown = 0;
    for (int k = 0; k < 4; k++) {
        if (!FOOT[k].what) continue;
        sprintf_s(word[k], "%s: %s", FOOT[k].with, FOOT[k].what);
        _strupr_s(word[k]);
        sum_ += w[k] = OvWidth(F_MENU, word[k], 1), shown++;
    }
    // evenly over the bar, smaller where it is short
    const float lo = max(edge + 6, 50 - side), hi = min(633 - edge, 589 + side), z = min(0.85f, (hi - lo - 14 * shown) / sum_),
                gap = (hi - lo - sum_ * z) / max(1, shown - 1);
    float x = lo;
    for (int k = 0; k < 4; k++) {
        if (!w[k]) continue;
        a.put(x, 434.5f, word[k], z, C_WHITE, 0);
        LoadHitAdd(a, x - 4, 420, x + w[k] * z + 4, 442, 0, FOOT[k].does, 0);
        x += w[k] * z + gap;
    }
    bool alone = false;
    for (int i = 2; i <= g_want; i++) alone |= !LoadHasPad(i);
    if (alone) {
        sprintf_s(t, "%s: columns without a controller", pad ? btn[3] : "Tab");
        a.put(320, 470, t, 0.7f, C_BLUE, 1);
    }
    if (g.moved && GetTickCount() - g.moved < 3000) {  // the game's own pointer is under our page
        const float px = g.mouse[0], y = g.mouse[1], q1 = a.s;
        OvTex(0);
        for (int k = 0; k < 2; k++) {
            const float q = k ? 0 : 1.2f * q1;
            const D3DCOLOR col = k ? 0xFFECECEC : 0xFF000000;
            g_vert.push_back({ px - q, y - 2 * q, 0, 1, col, 0, 0 });
            g_vert.push_back({ px - q, y + 11 * q1 + q, 0, 1, col, 0, 0 });
            g_vert.push_back({ px + 8 * q1 + 2 * q, y + 8 * q1 + q, 0, 1, col, 0, 0 });
        }
    }
}

// The game's page: its picture is the frame, its words and its list go out of sight (menu.h, hParse)
static bool LoadPageMenu(std::string& s) {
    auto& g = g_kitPage;
    size_t at = s.find("<Window Name=\"WeaponSelectMenu\"");
    if (at == s.npos) return false;
    g.page = false;
    if (!Opt(O_OWNLOAD)) return false;
    std::string t = s;
    int moved = 0;
    for (at = 0; (at = t.find("<Window Name=\"WeaponSelectMenu\"", at)) != t.npos; at++) {
        size_t end = t.find("</Window>", at), pic = t.find("\"WSBackground\"", at);
        if (end == t.npos || pic == t.npos || pic > end) return false;
        t.replace(pic, 14, "\"CWBackground\"");
        for (size_t x = at; (x = t.find(" X=\"", x)) != t.npos && x < t.find("</Window>", at); x += 4) {
            size_t e = t.find('"', x + 4);
            t.replace(x + 4, e - x - 4, "-4000"), moved++;
        }
    }
    for (at = 0; (at = t.find("Name=\"WSL\" X=\"553\"", at)) != t.npos; at++) t.replace(at + 14, 3, "-4000"), moved++;
    s = t;
    g.page = true;
    Log("loadout: our page takes the place of the game's (%d places)", moved);
    return true;
}

static void LoadPageOpens(u8* win) {  // stats.h, hPageOpen
    if (g_kitPage.page && Opt(O_OWNLOAD) && !g_mission && !strncmp((const char*)win + 4, "WeaponSelectMenu", 17)) LoadBegin(win);
}

static void LoadPageHook() {
    void** v = (void**)0x7A5B3C;
    if ((u32)*v == 0x676880)
        oStartParams = (Params_t)PatchSlot(v, hStartParams);
    else
        Log("loadout: 'Start mission' differs");
}
