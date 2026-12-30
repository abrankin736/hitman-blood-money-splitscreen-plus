#pragma once

// With one player the game's own pages for weapons stay (owner, 29 December: "In single player the weapon selection screen
// just needs to look like an improvement on the default"), and our upgrades stand in the same row of signs, after the game's.
// The page asks a small list for everything (guide: IUpgradeInterface in weaponupgradeselector.h, fifteen functions; one list
// for weapons, one for equipment), so ours answers for the places behind the original's. Each step is a place of its own and
// there from the start, as the original's two silencers are (report 183): a bought one can be fitted and taken off, another one
// costs its own price and that of the steps before it that are not bought yet.
struct SoloRow {
    int k;  // PLUS, GEAR or WACKY + LOAD_WACKY
    int step;  // of PLUS, from 1
    bool next;  // not bought yet
};

static const u32 SOLO_LIST[2] = { 0x7A2ABC, 0x7A2A7C };  // weapons, equipment
static void* g_soloWas[2][15];

static struct {
    u8 *sel, *page;  // guide: ZUpgradeSelector; its window
    u8 *list, *lists;  // guide: ZWeaponSelector; its window
    u8* custom;  // the window "Custom weapons"
    LONG customOf;
    LONG listOf;
    float step;  // from one weapon to the next
    int looked;  // the last weapon without the agency's sign that was chosen in the list
    LONG of;
    Pack pack;  // for "Discard"
    u64 has[37];
    u32 gear;
    bool part;  // the chosen one is shown as a model
} g_solo_;

static bool SoloFound(int type) { return LoadOwn(type) < 0 && PlusGun(type) >= 0; }  // a weapon from a mission

static bool SoloLooks() { return (g_want == 1 || PackShared()) && HudNew() && !g_mission; }

static bool SoloOn() { return (g_want == 1 || PackShared()) && Opt(O_MOREUP) && !g_mission; }

static int SoloType(u8* t) { return *(int*)(t + 0x4C); }

static void SoloTake();

static u64& SoloPlus(int type) {  // what player 1 has fitted
    Pack& p = g_pack[1];
    if (!p.on) SoloTake();
    if (u64* f = LoadPlus(p, type)) return *f;
    if (p.n >= 40) p.n = 39;
    p.on = true;
    CaseThing* e = LoadHas(type);
    p.it[p.n] = { type, e && e->in, e ? e->fitted : 0, 0 };
    return p.it[p.n++].plus;
}

static void SoloRows(u8* t, int list, std::vector<SoloRow>& rows) {
    rows.clear();
    if (!SoloOn()) return;
    if (list) {
        for (int k = 0; k < GEARS; k++)
            if (GEAR[k].does) rows.push_back({ k, 0, !(g_gearOwn >> GEAR[k].bit & 1) });
        for (int k = 0; k < W_N; k++)
            if (WackyBox(k) && !Opt(O_WSURPRISE)) rows.push_back({ LOAD_WACKY + k, 0, false });
        return;
    }
    const int type = SoloType(t);
    for (int k = 0; k < PLUSES; k++) {
        if (!PlusFor(type, k)) continue;
        const int has = PlusStep(g_plusHas[PlusAt(type)], k);
        for (int step = 1; step <= PLUS[k].steps; step++) rows.push_back({ k, step, step > has });
    }
}

static int SoloOwn(u8* t, int list) { return ((int(__fastcall*)(u8*, void*))g_soloWas[list][3])(t, 0); }

// i as the page counts, up to one round too far on both sides: true for one of ours, else i is one of the original's
static bool SoloAt(u8* t, int list, int& i, SoloRow& r) {
    std::vector<SoloRow> rows;
    SoloRows(t, list, rows);
    const int own = SoloOwn(t, list), all = own + (int)rows.size();
    if (all < 1) return false;
    i = (i % all + all) % all;
    if (i < own) return false;
    r = rows[i - own];
    return true;
}

struct SoloIs {
    int state, tier, cost, own, sign;  // state: guide, EState: 0 to buy, 2 fitted, 3 not fitted, 4 not yet
    bool pay;
};

static SoloIs SoloLook(u8* t, int list, const SoloRow& r) {
    SoloIs s = {};
    if (!list) {
        const PlusKind& q = PLUS[r.k];
        s.sign = q.sign, s.tier = q.steps == 1 ? 3 : r.step, s.cost = s.own = LoadPrice(s.tier);
        for (int step = PlusStep(g_plusHas[PlusAt(SoloType(t))], r.k) + 1; step < r.step; step++) s.cost += LoadPrice(step);
        s.state = !r.next ? PlusStep(SoloPlus(SoloType(t)), r.k) == r.step ? 2 : 3 : LoadOpen(r.step) ? 0 : 4;
        s.pay = s.cost <= Account();
    } else if (r.k >= LOAD_WACKY) {
        s.sign = WACKY[r.k - LOAD_WACKY].sign, s.state = WackyTame(1, r.k - LOAD_WACKY) ? 3 : 2;
    } else {
        const Gear& g = GEAR[r.k];
        s.sign = g.sign, s.tier = g.tier, s.cost = LoadPrice(g.tier);
        s.state = !r.next ? g_pack[1].away >> g.bit & 1 ? 3 : 2 : LoadOpen(g.tier) ? 0 : 4;
        s.pay = s.cost <= Account() && (!g.needs || LoadGear() & g.needs);
    }
    return s;
}

static const char* SoloSign(int list, int sign) {  // the original's kinds of signs
    if (list) return sign == 337 ? "Key" : sign == 336 || sign == 367 ? "Medicine" : "Equipment";
    return sign == 341                                                ? "Sound"
           : sign == 340 || sign == 358 || sign == 357 || sign == 361 ? "Precision"
           : sign == 362 || sign == 363 || sign == 364 || sign == 369 ? "Capacity"
                                                                      : "Damage";
}

static void* SoloWord(void* out, const char* text) {
    return ((void*(__fastcall*)(void*, void*, const char*))0x5A42D0)(out, 0, text);
}

template<int L> struct SoloFn {
    typedef int(__fastcall* Int_t)(u8*, void*, int);
    typedef bool(__fastcall* Bool_t)(u8*, void*, int);
    typedef void*(__fastcall* Text_t)(u8*, void*, void*, int);

    static int __fastcall State(u8* t, void* e, int i) {
        SoloRow r;
        return SoloAt(t, L, i, r) ? SoloLook(t, L, r).state : ((Int_t)g_soloWas[L][0])(t, e, i);
    }

    static int __fastcall Tier(u8* t, void* e, int i) {
        SoloRow r;
        return SoloAt(t, L, i, r) ? SoloLook(t, L, r).tier : ((Int_t)g_soloWas[L][1])(t, e, i);
    }

    static void* __fastcall Icon(u8* t, void* e, void* out, int i) {
        SoloRow r;
        if (!SoloAt(t, L, i, r)) return ((Text_t)g_soloWas[L][2])(t, e, out, i);
        const SoloIs s = SoloLook(t, L, r);
        char n[40];
        sprintf_s(n, "%s%s", SoloSign(L, s.sign), s.state == 4 ? "Unattainable*" : s.state == 2 ? "Enabled*" : "Disabled*");
        return SoloWord(out, n);
    }

    static int __fastcall Size(u8* t, void* e) {
        std::vector<SoloRow> rows;
        SoloRows(t, L, rows);
        return SoloOwn(t, L) + (int)rows.size();
    }

    static void __fastcall Select(u8* t, void* e, int i) {
        SoloRow r;
        if (!SoloAt(t, L, i, r)) return ((void(__fastcall*)(u8*, void*, int))g_soloWas[L][5])(t, e, i);
        if (!g_pack[1].on) SoloTake();
        const SoloIs s = SoloLook(t, L, r);
        if (s.state == 4 || (!s.state && !s.pay)) return;
        if (!L) {
            const int type = SoloType(t);
            u64 &has = g_plusHas[PlusAt(type)], &fit = SoloPlus(type);
            if (!s.state) has = PlusWith(has, r.k, r.step);
            fit = PlusWith(fit, r.k, s.state == 2 ? 0 : r.step);
        } else if (r.k >= LOAD_WACKY)
            g_pack[1].tame[(r.k - LOAD_WACKY) / 32] ^= 1u << (r.k - LOAD_WACKY) % 32;
        else {
            const u32 bit = 1u << GEAR[r.k].bit;
            if (!s.state) g_gearOwn |= bit;
            g_pack[1].away = s.state == 2 ? g_pack[1].away | bit : g_pack[1].away & ~bit;
        }
        g_pack[1].on = true;
        if (!s.state) LoadPay(s.cost);
        PacksSave();
        Log("upgrades: '%s' step %d, was %d, %d left",
            L ? r.k >= LOAD_WACKY ? WACKY[r.k - LOAD_WACKY].name : GEAR[r.k].name : PLUS[r.k].name, r.step, s.state, Account());
    }

    static bool __fastcall Pay(u8* t, void* e, int i) {
        SoloRow r;
        return SoloAt(t, L, i, r) ? SoloLook(t, L, r).pay : ((Bool_t)g_soloWas[L][6])(t, e, i);
    }

    static void* __fastcall Small(u8* t, void* e, void* out, int i) {
        SoloRow r;
        if (!SoloAt(t, L, i, r)) return ((Text_t)g_soloWas[L][7])(t, e, out, i);
        char n[40];
        sprintf_s(n, "%sSmall", SoloSign(L, SoloLook(t, L, r).sign));
        return SoloWord(out, n);
    }

    static void* __fastcall Name(u8* t, void* e, void* out, int i) {  // the texts are asked for with it (SoloText), and the model
        SoloRow r;
        if (!SoloAt(t, L, i, r)) return ((Text_t)g_soloWas[L][8])(t, e, out, i);
        char n[40];
        sprintf_s(n, "SplitScreenUp%d_%d_%d", L, r.k, r.step);
        return SoloWord(out, n);
    }

    static void* __fastcall Group(u8* t, void* e, void* out) {  // the models; a weapon from a mission has none for upgrades
        int& type = *(int*)(t + 0x4C);
        const int was = type;
        if (!L && LoadOwn(type) < 0) type = 2;
        void* r = ((void*(__fastcall*)(u8*, void*, void*))g_soloWas[L][9])(t, e, out);
        if (!L) type = was;
        return r;
    }

    static void __fastcall Price(u8* t, void* e, void* out, int i) {
        SoloRow r;
        char b[24], c[24], all[60];
        int cost, own;
        if (SoloAt(t, L, i, r)) {
            const SoloIs s = SoloLook(t, L, r);
            const bool more = !L && r.next && s.cost != s.own;  // written like the original's, see below
            if (!HudNew() && more)
                return (void)((void(__cdecl*)(void*, const char*, int, int))0x5A4400)(out, "%d (%d)", s.cost, s.own);
            if (!HudNew()) return (void)((void(__cdecl*)(void*, const char*, int))0x5A4400)(out, "%d", s.cost);
            MoneyText(s.cost, b, sizeof b);
            strcpy_s(all, b);
            if (more) MoneyText(s.own, c, sizeof c), sprintf_s(all, "%s (%s)", b, c);
        } else {
            // the original's: "350000 (200000)" if something that is not bought yet comes with it (guide: CreateCostString)
            ((void(__fastcall*)(u8*, void*, void*, int))g_soloWas[L][10])(t, e, out, i);
            const char* w = *(const char**)out;
            const int n = HudNew() && w ? sscanf_s(w, "%d (%d)", &cost, &own) : 0;
            if (n < 1) return;
            MoneyText(cost, b, sizeof b);
            strcpy_s(all, b);
            if (n == 2) MoneyText(own, c, sizeof c), sprintf_s(all, "%s (%s)", b, c);
        }
        ((void(__cdecl*)(void*, const char*, const char*))0x5A4400)(out, "%s", all);
    }

    static void* __fastcall Button(u8* t, void* e, void* out, int i) {
        SoloRow r;
        return ((Text_t)(SoloAt(t, L, i, r) ? (void*)0x67F020 : g_soloWas[L][12]))(t, e, out, i);
    }

    static void __fastcall Detail(u8* t, void* e, int i) {  // the page with the weapon to turn: ours have no part to show
        SoloRow r;
        const bool ours = SoloAt(t, L, i, r);
        if (SoloOwn(t, L)) ((void(__fastcall*)(u8*, void*, int))g_soloWas[L][13])(t, e, ours ? 0 : i);
        if (ours && !L) *(int*)(*(u8**)(GameData() + 0xA1C) + 0x202C + 4) = 0;  // everything that is fitted
    }
};

// Ours borrow the original's models (wish of the owner): the page looks for the part by the upgrade's name in the group of the
// weapon (guide: ZUpgradeInfo::SetupTextGraphic, FindGeom; PC 0x67D99D). gun 0: of this weapon, -1: of the equipment, else that
// one's. In this order.
struct SoloPart {
    int k, step, gun;  // step 0: all
    const char* name;
};

static const SoloPart SOLO_PART[] = { { PLUS_AIM, 0, 0, "LongSlide" },
                                      { PLUS_AIM, 0, 4, "CarbonBarrel" },
                                      { PLUS_FAR, 0, 4, "CarbonBarrel" },
                                      { PLUS_HARD, 0, 0, "AmmoMagnum" },
                                      { PLUS_HARD, 0, 0, "AmmoGaugesSlugs" },
                                      { PLUS_HARD, 0, 5, "AmmoMagnum" },
                                      { PLUS_PIERCE, 0, 0, "AmmoArmorPiercing" },
                                      { PLUS_PIERCE, 0, 6, "AmmoArmorPiercing" },
                                      { PLUS_QUIET, 0, 0, "AmmoLowVelocity" },
                                      { PLUS_QUIET, 0, 6, "AmmoLowVelocity" },
                                      { PLUS_MAGAZINE, 0, 0, "DoubleCapMag" },
                                      { PLUS_MAGAZINE, 0, 0, "Magazine" },
                                      { PLUS_MAGAZINE, 0, 0, "BeltFeeding" },
                                      { PLUS_MAGAZINE, 0, 0, "ClipX3" },
                                      { PLUS_MAGAZINE, 0, 0, "ClipX2" },
                                      { PLUS_FAST, 0, 0, "FullAuto" },
                                      { PLUS_FAST, 0, 0, "RapidFire" },
                                      { PLUS_FAST, 0, 2, "FullAuto" },
                                      { PLUS_HANDS, 0, 0, "ReloadBoost" },
                                      { PLUS_HANDS, 0, 6, "ReloadBoost" },
                                      { PLUS_CHOKE, 0, 0, "ShortBarrel" },
                                      { PLUS_FOLD, 0, 0, "Buttstock" },
                                      { PLUS_FOLD, 0, 5, "Buttstock" },
                                      { PLUS_NIGHT, 0, 0, "NightVision" },
                                      { PLUS_NIGHT, 0, 4, "ScopeType2" },
                                      { PLUS_MUTE, 1, 0, "Silencer1" },
                                      { PLUS_MUTE, 0, 0, "Silencer2" },
                                      { PLUS_MUTE, 0, 0, "Silencer1" },
                                      { PLUS_MUTE, 1, 4, "Silencer1" },
                                      { PLUS_MUTE, 0, 4, "Silencer2" },
                                      { PLUS_SCOPE, 1, 0, "ScopeType1" },
                                      { PLUS_SCOPE, 1, 6, "ScopeType1" },
                                      { PLUS_SCOPE, 2, 4, "ScopeType1" },
                                      { PLUS_SCOPE, 0, 4, "ScopeType2" },
                                      { PLUS_SPARE, 0, 0, "ClipX2" },
                                      { PLUS_SPARE, 0, 0, "ClipX3" },
                                      { PLUS_BIPOD, 0, 0, "BiPod" },
                                      { PLUS_ONEHAND, 0, 0, "PistolGrip" },
                                      { PLUS_ONEHAND, 0, 6, "PistolGrip" },
                                      { PLUS_TRANQ, 0, -1, "Adrenaline" } };

static const struct {
    int bit;
    const char* name;
} SOLO_THING[] = { { OG_PICK, "CrattSchultzLockPick" }, { OG_QUIET, "ImprovedLockPick" }, { OG_PLATE, "FlexibleFlakVest" },
                   { OG_PADDED, "FlakVest" },           { OG_STRONG, "Painkillers" },     { OG_SECOND, "Painkillers" },
                   { OG_LONG, "Adrenaline" },           { OG_SYRINGE, "Adrenaline" },     { OG_TRIP, "ExtraBomb" },
                   { OG_TIMED, "ExtraBomb" },           { OG_NEAR, "ExtraBomb" },         { OG_STIM, "Adrenaline" } };

static struct {  // a part of another weapon hangs in this weapon's group after it was shown: it goes back before anything else
    u8 *part, *home;
    LONG of;
} g_lentPart;

typedef u8*(__fastcall* FindGeom_t)(u8*, void*, const char*, int);

static u8* PartIn(u8* group, const char* name) {
    return group ? ((FindGeom_t)(*(void***)group)[0x1EC / 4])(group, 0, name, 0) : 0;
}

static u8* PartsOf(int gun) {  // the group with the parts of a weapon of 47's
    void* scene = ((void*(__fastcall*)(void*, void*))0x45AE10)(Engine(), 0);
    u32 ref = 0;
    if (scene)
        (*(void(__fastcall***)(void*, void*, const char*, u32*))scene)[0x7C / 4](scene, 0,
                                                                                 gun < 0 ? "Item_Upgrades" : ItemName(gun), &ref);
    return GeomOf(ref);
}

static void PartBack() {
    auto& l = g_lentPart;
    if (l.part && l.of == g_changes) {
        float m[9];
        ((void(__fastcall*)(u8*, void*, float*))0x4E5360)(l.part, 0, m);
        (*(void(__fastcall***)(u8*, void*, u8*, int))l.home)[0x218 / 4](l.home, 0, l.part, 1);
        (*(void(__fastcall***)(u8*, void*, float*))l.part)[0x8C / 4](l.part, 0, m);
    }
    l.part = 0;
}

static u8* __fastcall hPart(u8* group, void* e, const char* name, int x) {
    PartBack();
    g_solo_.part = false;
    static const bool tell = Ini("partlog", 0) != 0;
    int list, k, step;
    if (!name || sscanf_s(name, "SplitScreenUp%d_%d_%d", &list, &k, &step) != 3) {
        u8* const g = PartIn(group, name);
        if (tell) Log("upgrades: the original's '%s' %s", name ? name : "", g ? "has its model" : "has no model");
        return g;
    }
    u8* is = 0;
    if (list) {
        for (auto& t : SOLO_THING)
            if (k < GEARS && GEAR[k].bit == t.bit) is = PartIn(group, t.name);
    } else
        for (auto& p : SOLO_PART) {
            if (is || p.k != k || (p.step && p.step != step)) continue;
            u8* const from = p.gun ? PartsOf(p.gun) : group;
            is = PartIn(from, p.name);
            if (is && from != group) g_lentPart.part = is, g_lentPart.home = from, g_lentPart.of = g_changes;
        }
    if (tell) Log("upgrades: '%s' is shown as '%s'%s", name, is ? GeomName(is) : "a sign", g_lentPart.part ? ", lent" : "");
    g_solo_.part = is != 0;
    return is;
}

static void PartsHook() {
    u8* const at = (u8*)0x67D99D;
    static const u8 WAS[6] = { 0xFF, 0x92, 0xEC, 1, 0, 0 };
    if (memcmp(at, WAS, 6)) return (void)Log("upgrades: the parts are found in another way");
    u8 to[6] = { 0xE8, 0, 0, 0, 0, 0x90 };
    *(int*)(to + 1) = (int)((u8*)hPart - (at + 5));
    DWORD o;
    VirtualProtect(at, 6, PAGE_EXECUTE_READWRITE, &o);
    memcpy(at, to, 6);
    VirtualProtect(at, 6, o, &o);
    FlushInstructionCache(GetCurrentProcess(), at, 6);
}

static const int SOLO_LINE = 31;  // letters of the original's font between the middle of the window and its frame

static void SoloWrap(char* t, int size, int line) {  // leaves line 1, 2, ... of it
    while (true) {
        size_t n = strlen(t);
        if ((int)n > SOLO_LINE)
            for (n = SOLO_LINE; n && t[n] != ' ';) n--;
        if (!n) n = strlen(t);
        if (line-- <= 1) return (void)(t[n] = 0);
        const char* rest = t + n;
        while (*rest == ' ') rest++;
        memmove(t, rest, strlen(rest) + 1);
    }
}

static bool g_soloShut;  // the one shown is not open yet (hSoloInfo)

static const char* SoloText(const char* where, const char* n) {  // menu.h, hText
    const char* at = where ? strstr(where, "SplitScreenUp") : 0;
    if (!at || !n) return 0;
    static char b[8][180];
    static int turn;
    char* o = b[turn++ & 7];
    *o = 0;
    int list, k, step;
    if (sscanf_s(at, "SplitScreenUp%d_%d_%d", &list, &k, &step) != 3) return o;
    const int line = strncmp(n, "Info", 4) ? 0 : n[4] - '0';
    const bool name = !strcmp(n, "Name");
    char what[90] = "", also[90] = "";
    if (!list && k >= 0 && k < PLUSES) {
        const PlusKind& q = PLUS[k];
        if (name) sprintf_s(o, 180, q.steps > 1 ? "%s %d" : "%s", q.name, step);
        PlusSays(what, sizeof what, q, max(1, min(q.steps, step)) - 1);
        if (step > 1) sprintf_s(also, "Replaces %s %d", q.name, step - 1);
    } else if (list && k >= LOAD_WACKY && k < LOAD_WACKY + W_N) {
        if (name) strcpy_s(o, 180, WACKY[k - LOAD_WACKY].name);
        strcpy_s(what, WACKY[k - LOAD_WACKY].does);
    } else if (list && k >= 0 && k < GEARS && GEAR[k].does) {
        if (name) strcpy_s(o, 180, GEAR[k].name);
        strcpy_s(what, GEAR[k].does);
        if (GEAR[k].also) strcpy_s(also, GEAR[k].also);
    }
    if (g_soloShut && line) strcpy_s(also, "Opens as you earn more");
    if (line) {
        int lines = 1;  // of the first text
        for (char t[90]; lines < 5; lines++) {
            strcpy_s(t, what);
            SoloWrap(t, sizeof t, lines);
            if (!*t) break;
        }
        const bool second = line >= lines;
        strcpy_s(o, 180, second ? also : what);
        SoloWrap(o, 180, second ? line - lines + 1 : line);
        _strupr(o);
        if (*o) memmove(o + 16, o, strlen(o) + 1), memcpy(o, "{bullet_square} ", 16);  // as all the original's begin
        return o;
    }
    return _strupr(o);
}

// Guide: ZUpgradeInfo::SetupTextGraphic. What is not open yet has neither name nor price there, only "Not available"; nobody
// could find ours that way (report 155). So the page writes ours as if they could be bought; the button keeps "Not available".
// The state +0x94, the place in the row +0x90, the page with the list (+0x68) +0xC4.
static void __fastcall hSoloInfo(u8* t, void* e) {
    int& state = *(int*)(t + 0x94);
    u8* const list = *(u8**)(*(u8**)(t + 0xC4) + 0x68);
    SoloRow r;
    int i = *(int*)(t + 0x90);
    g_soloShut = state == 4 && list && SoloAt(list, *(u32*)list == SOLO_LIST[1], i, r);
    if (g_soloShut) state = 0;
    ((Void1_t)0x67D4D0)(t, e);
    if (g_soloShut) state = 4;
}

static void SoloMiddle(bool on);

static void __fastcall hSoloKeep(u8* sel, void* e) {  // the page opens; guide: ZUpgradeSelector::Backup
    SoloMiddle(HudNew());
    ((void(__fastcall*)(u8*, void*))0x67E450)(sel, e);
    auto& g = g_solo_;
    g.sel = sel, g.of = g_changes, g.page = g_pageNow;
    if (!SoloOn()) return;
    PacksLoad();
    g.pack = g_pack[1], g.gear = g_gearOwn;
    memcpy(g.has, g_plusHas, sizeof g.has);
}

static void(__fastcall* oSoloCancel)(u8*, void*);

static void __fastcall hSoloCancel(u8* sel, void* e) {  // the money comes back with the original's
    oSoloCancel(sel, e);
    auto& g = g_solo_;
    if (!SoloOn() || g.sel != sel || g.of != g_changes) return;
    g_pack[1] = g.pack, g_gearOwn = g.gear;
    memcpy(g_plusHas, g.has, sizeof g.has);
    PacksSave();
    Log("upgrades: discarded");
}

// Player 1's choice as it stands on the game's page. The two Silverballers (type 3) take the place of the one on the way into the
// mission (guide: ZStartMission::Click)
static void SoloTake() {
    u8* h = PackHead();
    Pack& p = g_pack[1];
    p.on = true;
    const CaseThing* pair = LoadHas(3);
    for (int k = 0; h && k < *(int*)(h + 0x30) && k < 64; k++) {
        const CaseThing& e = CaseList(h)[k];
        if (!KitGun(e.type) || (e.type == 3 && !e.in) || (e.type == 2 && pair && pair->in)) continue;
        const int type = e.type == 3 ? 2 : e.type;
        int j = 0;
        while (j < p.n && p.it[j].type != type) j++;
        if (j == p.n && (!e.in || p.n >= 40)) continue;
        if (j == p.n) p.it[p.n++] = { type, true, e.fitted, 0 };
        p.it[j].in = e.in, p.it[j].mask = e.fitted;
    }
}

// "Start mission": it is remembered as in splitscreen, so both begin with the same weapons
static void SoloKeep(u8* h) {
    if (!SoloOn()) return;
    SoloTake();
    PacksSave();
}

static bool SoloOurs(u8* t, int list) {  // is the chosen one of ours?
    int i = *(int*)(g_solo_.sel + 0x2C8);
    SoloRow r;
    return SoloAt(t, list, i, r);
}

static bool SoloShown() {
    auto& g = g_solo_;
    return g.sel && (SoloOn() || SoloLooks()) && g.of == g_changes && g.page && PageFront(g.page);
}

static void SoloDraw(int W, int H) {  // the sign of the upgrade, where the original shows the part
    auto& g = g_solo_;
    if (!SoloShown()) return;
    if (HudNew() && ButtonsReady()) {
        const WinPlace p(W, H, 640, 480);
        p.sign(100, 430.75f, 5, "ESC");
        if (u8* t = *(u8**)(g.sel + 0x68)) {
            static const char* const WORD[5][2] = { { "Buttons/UpgradeBuy", "Buy" },
                                                    { 0, 0 },
                                                    { "Buttons/UpgradeUnequip", "Unequip" },
                                                    { "Buttons/UpgradeEquip", "Equip" },
                                                    { 0, 0 } };
            const int state = (*(int(__fastcall***)(u8*, void*, int))t)[0](t, 0, *(int*)(g.sel + 0x2C8));
            // the original's bigger magazines cannot be taken off, and have no word there (guide: GetButtonText)
            const int at = *(int*)(g.sel + 0x2C8), many = *(int*)(t + 4);
            const bool clip =
                *(u32*)t == SOLO_LIST[0] && state == 2 && at >= 0 && at < min(many, 16) && *(u32*)(t + 8 + at * 4) - 0x2C < 3;
            if (state >= 0 && state < 5 && WORD[state][0] && !clip &&
                !(state == 2 && *(u32*)t == SOLO_LIST[1] && !SoloOurs(t, 1)))
                p.sign(320 - WinWide(F_MENU, WORD[state][0], WORD[state][1]) / 2, 129 + 98 - 5.25f, 4, "ENTER");
        }
    }
    if (!SoloOn()) return;
    u8* t = *(u8**)(g.sel + 0x68);
    if (!t) return;
    const int list = *(u32*)t == SOLO_LIST[1];
    int i = *(int*)(g.sel + 0x2C8);
    SoloRow r;
    if (!SoloAt(t, list, i, r)) return;
    const SoloIs s = SoloLook(t, list, r);
    if (s.state == 4 || g.part) return;
    const Pane a(W, H, UiScale(), true);  // counts from 640, 360 in the middle
    LoadSmall(a, s.sign, 640 + 191 - 320, 360 + 337 - 240, 72, 0xFFFFFFFF);
}

// "Weapons select": the game's list, its eye, its choice and its places stay. The rows are higher as long as all fit, and
// drawn on top: whether it comes along, signs and names of what is fitted, the money.
static const float SOLO_PITCH = 30;  // the font's 25 and LineSpace 5

static bool SoloListShown() {
    auto& g = g_solo_;
    return g.list && SoloLooks() && g.listOf == g_changes && g.lists && PageFront(g.lists);
}

struct SoloLineUp {  // guide: ZWeaponSelector::SetupGraphics
    int kind[10], item[10], n;
    float y[10];
};

static SoloLineUp SoloLines(u8* t, float step) {
    SoloLineUp l = {};
    const int all = *(int*)(t + 0x6C), top = *(int*)(t + 0x4D8);
    float y = 0;
    for (int k = top; k < all && k < 128 && l.n < 10; k++) {
        l.kind[l.n] = *(int*)(t + 0x70 + k * 8), l.item[l.n] = *(int*)(t + 0x74 + k * 8);
        l.y[l.n++] = y;
        y += l.kind[l.n - 1] == 2 ? step : 35;
    }
    return l;
}

static void SoloMove(u8* w, float y, float right = 0) {
    if (!w) return;
    float at[3];
    ((void(__fastcall*)(u8*, void*, float*))0x4E5350)(w, 0, at);
    at[0] += right, at[1] = y;
    (*(void(__fastcall***)(u8*, void*, float*))w)[0x90 / 4](w, 0, at);
}

static void SoloLift(u8* button, float by) {  // the weapon in it; guide: ZWeaponSelector::ChangePrim
    int most = 0;
    for (u8* n = button ? *(u8**)(button + 0x3C) : 0; n && most++ < 40; n = ((u8 * (__fastcall*)(u8*, void*))0x431830)(n, 0)) {
        u8* g = *(u8**)(n + 0x60);
        const char* name = g && *(u8**)(g + 4) ? *(const char**)(*(u8**)(g + 4) + 0x6C) : 0;
        if (!name || strncmp(name, "WeaponIcon", 10)) continue;
        float at[3];
        ((void(__fastcall*)(u8*, void*, float*))0x4E5350)(g, 0, at);
        SoloMove(g, at[1] + by);
    }
}

static void(__fastcall* oSoloRows)(u8*, void*);

static void __fastcall hSoloRows(u8* t, void* e) {
    auto& g = g_solo_;
    const int all = *(int*)(t + 0x6C);
    int heads = 0;
    for (int k = 0; k < all && k < 128; k++) heads += *(int*)(t + 0x70 + k * 8) != 2;
    g.list = t, g.listOf = g_changes, g.step = 35;
    if (SoloLooks() && all <= 10 && all > heads) g.step = floorf(min(50.0f, (325.0f - 35 * heads) / (all - heads)));
    if (g.step < 42) g.step = 35;
    const float size = g.step > 35 ? 0.92f : 0.8f;
    for (u32 at : { 0x682F1A, 0x682F22 }) {  // ZWeaponSelector::ChangePrim: how large the weapon is drawn
        DWORD o;
        VirtualProtect((void*)at, 4, PAGE_EXECUTE_READWRITE, &o);
        *(float*)at = size;
        VirtualProtect((void*)at, 4, o, &o);
    }
    FlushInstructionCache(GetCurrentProcess(), (void*)0x682F1A, 12);
    oSoloRows(t, e);
    const SoloLineUp l = SoloLines(t, g.step);
    // room between the tick and the eye (the game makes the rows anew each time, so this never adds up)
    for (int k = 0, b = 0; k < l.n && SoloLooks(); k++) {
        if (l.kind[k] != 2) continue;
        u8* eye = ((u8**)(t + 0x498))[b++];
        if (!eye) continue;
        float at[3];
        ((void(__fastcall*)(u8*, void*, float*))0x4E5350)(eye, 0, at);
        SoloMove(eye, at[1], 15);
    }
    if (g.step == 35) return;
    const float y = *(float*)(t + 0x4E4);
    for (int k = 0, b = 0; k < l.n; k++) {
        if (l.kind[k] == 2) {
            SoloLift(((u8**)(t + 0x470))[b], -5);
            SoloMove(((u8**)(t + 0x470))[b], y - 1 + l.y[k]), SoloMove(((u8**)(t + 0x498))[b], y - 1 + l.y[k]);
            b++;
        } else if (l.kind[k] >= 0 && l.kind[k] < 2) {
            SoloMove(((u8**)(t + 0x4C0))[l.kind[k]], y + l.y[k] - 5);
            SoloMove(((u8**)(t + 0x4C8))[l.kind[k]], y + l.y[k] + 8);
        }
    }
}

// "Custom weapons" lists 47's own five. Weapons from missions have rows below them, up to three; the text
// of the page has three more buttons, and the ones without a weapon are empty and passed over.
// Guide: ZOpenUpgradeScreen; the item at +0xB8, the button at +0x68, its picture at +0x60, whether it is linked at +0x8D
static struct {
    int n, all, type[3];
    u8* row[3];
    float y[3], first, size, gap;
} g_found_;

static bool g_foundRows;  // the page has them

static void*(__fastcall* oSoloRow)(u8*, void*, float*, float*, void*, void*);

static void* __fastcall hSoloRow(u8* t, void* e, float* out, float* at, void* res, void* parent) {
    auto& f = g_found_;
    int& type = *(int*)(t + 0xB8);
    if (type == 2) {
        f = {};
        u8* h = SoloOn() && g_foundRows ? PackHead() : 0;
        // first the one he stood on in the list, then those that come along, then others: nothing has to be ticked before
        for (int turn = 0; turn < 3; turn++)
            for (int k = 0; h && k < *(int*)(h + 0x30) && k < 64 && f.all < 3; k++) {
                const CaseThing& c = CaseList(h)[k];
                if (!SoloFound(c.type) || (turn == 0 && c.type != g_solo_.looked) || (turn == 1 && !c.in)) continue;
                if (std::find(f.type, f.type + f.all, c.type) == f.type + f.all) f.type[f.all++] = c.type;
            }
        f.first = at[1];
    }
    const bool own = LoadOwn(type) >= 0;
    if (own) {
        if (type != 2 && !f.gap) f.gap = at[1] - f.first - f.size;  // between two rows
        void* r = oSoloRow(t, e, out, at, res, parent);
        if (f.all) out[1] -= max(0.0f, 51 - 262.0f / (5 + f.all));
        if (type == 2) f.size = out[1];
        return r;
    }
    const int k = f.n++;
    if (k < f.all) {
        type = f.type[k], f.row[k] = t, f.y[k] = at[1];
        void* r = oSoloRow(t, e, out, at, res, parent);
        out[1] -= max(0.0f, 51 - 262.0f / (5 + f.all));
        return r;
    }
    type = 0;
    void*& picture = *(void**)(t + 0x60);
    void* was = picture;
    const u8 link = t[0x8D];
    picture = 0, t[0x8D] = 0;
    void* r = oSoloRow(t, e, out, at, res, parent);
    picture = was, t[0x8D] = link;
    if (u8* b = *(u8**)(t + 0x68)) (*(void(__fastcall***)(u8*, void*, const char*))b)[0x260 / 4](b, 0, "");
    out[1] = -f.gap;
    return r;
}

static void(__fastcall* oSoloClick)(u8*, void*, int, int, void*);

static void __fastcall hSoloClick(u8* t, void* e, int event, int sub, void* gui) {
    const int type = *(int*)(t + 0xB8);
    if (event == *(int*)(t + 0x6C) && SoloFound(type)) *(int*)(*(u8**)(GameData() + 0x69C8) + 0x18) = type;  // the chosen one
    oSoloClick(t, e, event, sub, gui);
}

static bool SoloCustomShown() {
    auto& g = g_solo_;
    return g.custom && (SoloLooks() || SoloOn()) && g.customOf == g_changes && PageFront(g.custom);
}

static void SoloCustomDraw(int W, int H) {
    if (!SoloCustomShown()) return;
    if (HudNew() && ButtonsReady()) WinPlace(W, H, 640, 480).sign(100, 430.75f, 5, "ESC");
    const Pane a(W, H, UiScale(), true);
    auto& f = g_found_;
    for (int k = 0; k < f.all; k++) {
        u8* b = f.row[k] ? *(u8**)(f.row[k] + 0x68) : 0;
        if (!b) continue;
        typedef u8*(__fastcall * Get_t)(u8*, void*);
        u8* sys = (*(Get_t**)b)[0x24C / 4](b, 0);
        const bool at = sys && (*(Get_t**)sys)[0x284 / 4](sys, 0) == b;
        LoadPicture(a, LoadGun(f.type[k]), 320 + 248, 120 + f.y[k] + 33, 88, 30, at ? C_WHITE : 0xFF9A9A9A);
    }
}

// "Back" on the briefing's pages in a mission had no sign, as it has on every other page (report 199). Its place is measured
static bool BriefBackShown() { return HudNew() && BriefOn() && !PreMission(); }

static void BriefBackDraw(int W, int H) {
    if (!BriefBackShown() || !ButtonsReady()) return;
    const u8* top = WinTop();
    if (!top || !Readable((void*)(top + 4), 32)) return;
    static char said[32];
    if (strncmp(said, (const char*)top + 4, 31)) strncpy_s(said, (const char*)top + 4, 31), Log("briefing: page '%s'", said);
    if (!strstr((const char*)top + 4, "Briefing")) return;
    WinPlace(W, H, 640, 480).sign(155, 421, 5, "ESC");
}

static const char* SoloTitle(const char* where, const char* n) {  // "DESERT EAGLE UPGRADES"
    if (!where || !n || strcmp(n, "UpgradeName") || strncmp(where, "AllLevels/Items/", 16)) return 0;
    for (int k = 10; k < 37; k++)
        if (SoloFound(k) && !strcmp(where + 16, ItemName(k))) {
            static char b[60];
            strncpy_s(b, LoadName(k), _TRUNCATE);
            return _strupr(b);
        }
    return 0;
}

static void SoloOpens(u8* win) {  // stats.h, hPageOpen
    if (!SoloLooks() && !SoloOn()) return;
    if (!strncmp((const char*)win + 4, "CustomWeaponMenu", 17)) g_solo_.custom = win, g_solo_.customOf = g_changes;
    if (!SoloLooks() || strncmp((const char*)win + 4, "WeaponSelectMenu", 17)) return;
    g_solo_.lists = win;
    PacksLoad();
    for (int k = 0; k < 5; k++) LoadParts(k);
}

static void SoloFitted(int type, std::vector<const char*>& names, std::vector<int>& signs) {
    const int own = LoadOwn(type);
    const CaseThing* e = LoadHas(type);
    if (own >= 0 && e)
        for (auto& q : g_kitPage.part[own])
            if (q.up < 64 && e->fitted >> q.up & 1 && (q.up < 24 || q.up > 27) && (q.up < 32 || q.up > 36))
                names.push_back(q.name), signs.push_back(LoadSign(q.up));
    const u64* plus = LoadExtra() && PlusGun(type) >= 0 ? LoadPlus(g_pack[1], type) : 0;
    for (int k = 0; plus && k < PLUSES; k++)
        if (PlusStep(*plus, k)) names.push_back(PLUS[k].name), signs.push_back(PLUS[k].sign);
}

static void SoloListDraw(int W, int H) {
    auto& g = g_solo_;
    if (!SoloListShown()) return;
    const Pane a(W, H, LoadoutScale(), true);
    auto X = [](float x) { return x + 320; };  // the game's 640 x 480
    auto Y = [](float y) { return y + 120; };
    char t[90], sum[24];
    MoneyText(Account(), sum, sizeof sum);
    sprintf_s(t, "Available funds: %s", sum);
    a.at(X(g_loadoutX[1]), Y(66), t, 0.86f, LC_WORD, 2);
    if (ButtonsReady()) WinPlace(W, H, 640, 480).sign(g_loadoutX[1] - WinWide(F_MENU, "Buttons/Back", "Back"), 394.75f, 5, "ESC");
    const float x = *(float*)(g.list + 0x4E0), y = *(float*)(g.list + 0x4E4);
    const SoloLineUp l = SoloLines(g.list, g.step);
    u8 *first = *(u8**)(g.list + 0x470), *now = 0;
    if (first) {
        typedef u8*(__fastcall * Get_t)(u8*, void*);
        u8* sys = (*(Get_t**)first)[0x24C / 4](first, 0);
        now = sys ? (*(Get_t**)sys)[0x284 / 4](sys, 0) : 0;
    }
    for (int k = 0, b = 0; k < l.n; k++) {
        if (l.kind[k] != 2) continue;
        const float mid = Y(y + l.y[k] + 5);
        const bool at = now && (now == ((u8**)(g.list + 0x470))[b] || now == ((u8**)(g.list + 0x498))[b]);
        b++;
        const CaseThing* e = LoadHas(l.item[k]);
        const D3DCOLOR c = at ? C_WHITE : LC_WORD;
        if (at && SoloFound(l.item[k])) g.looked = l.item[k];
        OvTex(0);
        OwnBox(a.X(X(x + 308)), a.Y(mid - 7), 14 * a.s, a.s, e && e->in, e && e->in ? C_WHITE : c);
        if (g.step == 35) continue;
        std::vector<const char*> names;
        std::vector<int> signs;
        SoloFitted(l.item[k], names, signs);
        static const int more = Ini("moresigns", 0);  // test: as if so many were fitted
        while (signs.size() < (size_t)more) signs.push_back(LoadSign(1 + (int)signs.size() % 20));
        // up to six in one line; more of them in two lines of smaller ones: squeezed into one they lay on top of each other
        const int all = (int)signs.size(), line = all > 6 ? max(7, (all + 1) / 2) : 6;
        const float each = all > 6 ? min(12.5f, 130.0f / line) : 15;
        for (int s = 0; s < all; s++)
            LoadSmall(a, signs[s], X(x + 201 + s % line * each), mid + (all > 6 ? 14 + s / line * 12 : 17),
                      min(16.0f, each * 1.05f), 0xFFFFFFFF);
    }
    // under each name on the right: what is fitted (guide: ZSelectedWeapons::SetText, the same order)
    u8* h = PackHead();
    float line = Y(121.75f);
    for (int k = 0; h && k < *(int*)(h + 0x30) && k < 64; k++) {
        const CaseThing& e = CaseList(h)[k];
        if (!e.in || !KitGun(e.type)) continue;
        line += SOLO_PITCH;
        std::vector<const char*> names;
        std::vector<int> signs;
        SoloFitted(e.type, names, signs);
        if (LoadSize(e.type) == 2 && e.type != 4) names.insert(names.begin(), "In the ICA crate");
        std::string note;
        for (size_t n = 0; n < names.size(); n++) {
            const std::string next = note + (n ? ", " : "") + names[n];
            char more[24];
            sprintf_s(more, " and %d more", (int)(names.size() - n));
            if (n && OvWidth(F_MENU, Pane::Upper((next + more).c_str()), 0.72f) > 225) {
                note += more;
                break;
            }
            note = next;
        }
        if (!note.empty()) a.at(X(g_loadoutX[0]), line + 12.5f, note.c_str(), 0.72f, LC_WORD, 0, 225);
    }
}

static bool SoloMenu(std::string& s) {  // the text of the pages, while it is read (menu.h)
    if (s.find("<Window Name=\"WeaponSelectMenu\"") == s.npos) return false;
    g_foundRows = false;
    if (!SoloLooks() && !SoloOn()) return false;
    int places = 0;
    auto put = [&](const char* near_, const char* from, const char* to) {
        for (size_t at = 0; (at = s.find(near_, at)) != s.npos; at++) {
            const size_t end = s.find("/>", at), x = s.find(from, at);
            if (x < end) s.replace(x, strlen(from), to), places++;
        }
    };
    if (SoloLooks()) {
        put("Type=\"SelectedWeapons\"", "LineSpace=\"-4\"", "LineSpace=\"5\"");
        put("Cancel=\"True\" Type=\"CloseWindow\" X=\"250\"", "X=\"250\"", "X=\"227\"");  // as far from each other
        put("Window=\"WeaponDetailsMenu\" X=\"390\"", "X=\"390\"", "X=\"346\"");
    }
    const size_t misc = s.find("<GuiElement Type=\"OpenWindow\" Text=\"MiscEquipment\""),
                 page = s.find("<Window Name=\"CustomWeaponMenu\"");
    if (page != s.npos && misc != s.npos && page < misc && oSoloRow) {
        const char* row = "<GuiElement Template=\"OpenUpgradeScreen\" UpgradeType=\"SplitScreenFound\" Text=\"HandGun\" "
                          "ButtonGraphic=\"SplitScreenFound\" />\r\n";
        for (int k = 0; k < 3; k++) s.insert(misc, row);
        s.insert(page, "<ButtonGraphicDefinition Name=\"SplitScreenFound\" Template=\"CustomWeapons\">"
                       "<GraphicElement Name=\"CustomItemSelected\" AnimateAlpha=\"True\" Priority=\"14\" X=\"30\" Y=\"9\">"
                       "<Type Value=\"Focus\" /></GraphicElement></ButtonGraphicDefinition>\r\n");
        g_foundRows = true;
        places++;
    }
    Log("weapons: %d places for one player", places);
    return places != 0;
}

static void __cdecl hSoloSum(void* out, const char* format, int sum) {  // "AVAILABLE FUNDS: $277,000"
    char b[24], t[120];
    MoneyText(sum, b, sizeof b);
    const char* at = strchr(format, '%');
    if (!at || !HudNew()) return (void)((void(__cdecl*)(void*, const char*, int))0x5A4400)(out, format, sum);
    sprintf_s(t, "%.*s%s", (int)(at - format), format, b);
    ((void(__cdecl*)(void*, const char*, const char*))0x5A4400)(out, "%s", t);
}

// The word under the chosen sign stood at its left edge: into the middle. Guide: ZUpgradeSelector::Setup, the button at 235,
// ELEFT
static void SoloMiddle(bool on) {
    u8 *how = (u8*)0x67F845, *x = (u8*)0x67F86D;
    static const u8 X[] = { 0xC7, 0x44, 0x24, 0x48, 0, 0, 0x6B, 0x43 };
    static int is = -1;
    if (is < 0 && (how[0] != 0x6A || how[1] != 1 || memcmp(x, X, sizeof X)))
        return (void)Log("upgrades: the button is made in another way");
    if (is == (int)on) return;
    is = on;
    DWORD o;
    VirtualProtect(how, 64, PAGE_EXECUTE_READWRITE, &o);
    how[1] = on ? 2 : 1, *(float*)(x + 4) = on ? 277.0f : 235.0f;
    VirtualProtect(how, 64, o, &o);
    FlushInstructionCache(GetCurrentProcess(), how, 64);
}

template<int L> static void SoloList() {
    void** v = (void**)SOLO_LIST[L];
    memcpy(g_soloWas[L], v, sizeof g_soloWas[L]);
    typedef SoloFn<L> S;
    void* to[15] = { S::State, S::Tier, S::Icon,  S::Size,  0, S::Select, S::Pay,
                     S::Small, S::Name, S::Group, S::Price, 0, S::Button, S::Detail };
    for (int k = 0; k < 15; k++)
        if (to[k]) PatchSlot(v + k, to[k]);
}

static void SoloHook() {
    if (*(u32*)SOLO_LIST[0] != 0x67EA70 || *(u32*)SOLO_LIST[1] != 0x67E6A0)
        return (void)Log("upgrades: the lists look different");
    static const u8 cancel[] = { 0x83, 0xEC, 0x08, 0xA1, 0x3C, 0xF8, 0x81, 0 };
    if (!PatchCall(0x67F780, 0x67E450, (void*)hSoloKeep) ||
        !Detour(0x67E540, cancel, 8, (void*)hSoloCancel, (void**)&oSoloCancel))
        return (void)Log("upgrades: the page opens in another way");
    static const u8 rows[] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
    if (!Detour(0x683470, rows, 6, (void*)hSoloRows, (void**)&oSoloRows)) Log("weapons: the rows are made in another way");
    PartsHook();
    if (!PatchCall(0x67DBD8, 0x67D4D0, (void*)hSoloInfo) || !PatchCall(0x67DF50, 0x67D4D0, (void*)hSoloInfo))
        Log("upgrades: the box with the text is written in another way");
    if (!PatchCall(0x67B682, 0x5A4400, (void*)hSoloSum)) Log("weapons: the sum is written in another way");
    void** row = (void**)0x7A57DC;  // guide: ZOpenUpgradeScreen
    if ((u32)row[3] == 0x6774C0 && (u32)row[8] == 0x55F6C0) {
        oSoloClick = (decltype(oSoloClick))row[3], oSoloRow = (decltype(oSoloRow))row[8];
        PatchSlot(row + 3, (void*)hSoloClick), PatchSlot(row + 8, (void*)hSoloRow);
    } else
        Log("weapons: the rows for upgrades look different");
    SoloList<0>();
    SoloList<1>();
}
