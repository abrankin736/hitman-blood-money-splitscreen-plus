// Own upgrades for each player (option on the page of the rules, off at first; owner, 29 December): what somebody buys is his
// alone. The profile and upgrades.txt go on holding everything anybody has bought, so nothing is lost and with the option off
// everything is for everybody again. This only says on top of it who has bought what, in a file of its own (bought.txt).
//  - what was bought before, or while the option was off, belongs to everybody
//  - whoever has no list yet begins with player 1's
struct Bought {
    bool any, at[4];  // his list has been begun; the same for each difficulty
    u64 plus[37];  // our steps, as in g_plusHas
    u32 ours;  // equipment of ours, as in g_gearOwn
    u64 part[4][5];  // the original's parts of the five own weapons, per difficulty like the profile's list
    u32 gear[4];  // the original's equipment
};

static Bought g_bought[MAXP + 1];

static bool BoughtOn() { return g_want > 1 && Opt(O_OWNLOAD) && Opt(O_OWNUP); }

static int BoughtAt() { return (int)min(3u, *(u32*)(GameData() + 0xA58 + 0x5C0C)); }

static u64 BoughtParts(int k) {  // everybody's, of own weapon k; the pair of pistols is an entry of its own
    u8* h = PackHead();
    u64 all = 0;
    for (int q = 0; h && q < *(int*)(h + 0x30) && q < 64; q++)
        if (LoadOwn(CaseList(h)[q].type) == k) all |= CaseList(h)[q].fitted | CaseList(h)[q].bought;
    return all;
}

static u32 BoughtGear() {
    u8* h = PackHead();
    u32 all = 0;
    for (int q = 0; h && q < *(int*)(h + 0x30) && q < 64; q++)
        for (auto& g : GEAR)
            if (g.type && g.type == CaseList(h)[q].type)
                all |= (u32)(CaseList(h)[q].fitted | CaseList(h)[q].bought) & 1u << g.bit;
    return all;
}

static u64 PlusMost(u64 a, u64 b) {
    for (int k = 0; k < PLUSES; k++)
        if (PlusStep(b, k) > PlusStep(a, k)) a = PlusWith(a, k, PlusStep(b, k));
    return a;
}

// What nobody on the lists has bought goes to all of them. all: everything there is, one kind; of: whose list, 0: he has none
static void BoughtShare(u64 all, u64* const* of, int n, bool steps) {
    u64 known = 0;
    for (int i = 0; i < n; i++)
        if (of[i]) known = steps ? PlusMost(known, *of[i]) : known | *of[i];
    u64 more = 0;
    if (!steps)
        more = all & ~known;
    else
        for (int k = 0; k < PLUSES; k++)
            if (PlusStep(all, k) > PlusStep(known, k)) more = PlusWith(more, k, PlusStep(all, k));
    for (int i = 0; i < n; i++)
        if (of[i]) *of[i] = steps ? PlusMost(*of[i], more) : *of[i] | more;
}

static void BoughtLook() {  // on the loadout page and when the profile is written; not in a mission, where the list is lent out
    if (!GameData() || !PackHead() || g_mission || g_purseRest) return;
    const int d = BoughtAt(), n = max(1, min(MAXP, g_want));
    if (!BoughtOn() && !g_bought[1].any) return;
    auto each = [&](u64 all, bool steps, auto get, bool ofDifficulty) {
        u64* of[MAXP] = {};
        for (int i = 1; i <= MAXP; i++)
            if (ofDifficulty ? g_bought[i].at[d] : g_bought[i].any) of[i - 1] = get(g_bought[i]);
        BoughtShare(all, of, MAXP, steps);
    };
    if (BoughtOn()) {
        if (!g_bought[1].any) memset(&g_bought[1], 0, sizeof *g_bought), g_bought[1].any = true;
        g_bought[1].at[d] = true;
    }
    for (int k = 1; k < 37; k++)
        each(
            g_plusHas[k], true, [k](Bought& b) { return &b.plus[k]; }, false);
    for (int k = 0; k < 5; k++)
        each(
            BoughtParts(k), false, [k, d](Bought& b) { return &b.part[d][k]; }, true);
    u32 ours = 0, gear = 0;  // the same for the two short ones
    for (int i = 1; i <= MAXP; i++)
        ours |= g_bought[i].any ? g_bought[i].ours : 0, gear |= g_bought[i].at[d] ? g_bought[i].gear[d] : 0;
    for (int i = 1; i <= MAXP; i++) {
        if (g_bought[i].any) g_bought[i].ours |= g_gearOwn & ~ours;
        if (g_bought[i].at[d]) g_bought[i].gear[d] |= BoughtGear() & ~gear;
    }
    if (!BoughtOn()) return;
    for (int i = 2; i <= n; i++) {
        auto &b = g_bought[i], &one = g_bought[1];
        if (!b.any) memcpy(b.plus, one.plus, sizeof b.plus), b.ours = one.ours, b.any = true;
        if (!b.at[d]) memcpy(b.part[d], one.part[d], sizeof b.part[d]), b.gear[d] = one.gear[d], b.at[d] = true;
    }
}

static bool BoughtHas(int i, bool ofDifficulty) {  // does a list decide for him?
    if (!BoughtOn() || i < 1 || i > MAXP || !GameData()) return false;
    return ofDifficulty ? g_bought[i].at[BoughtAt()] : g_bought[i].any;
}

static u64 PartsOf(int i, int type) {  // bits of the parts he may fit; all ones: no list decides
    const int k = LoadOwn(type);
    return k >= 0 && BoughtHas(i, true) ? g_bought[i].part[BoughtAt()][k] : ~0ull;
}

static u64 StepsOf(int i, int type) {
    const int k = PlusAt(type);
    return BoughtHas(i, false) ? g_bought[i].plus[k] : g_plusHas[k];
}

// What a gun in a mission really has: drawn ones (kit.h) need not be bought. Not for the pages before a mission: there the last
// mission's draw may still stand, and everything would look bought.
static u64 PlusFits(u64 want, int type, int who) { return g_kitOn ? want : PlusMay(want, type, who); }

static u32 GearNot(int i) {  // equipment that somebody has bought, but not he
    u32 has = ~0u;
    const u32 old = (1u << OG_PICK) - 1;  // the original's
    if (BoughtHas(i, false)) has &= g_bought[i].ours | old;
    if (BoughtHas(i, true)) has &= g_bought[i].gear[BoughtAt()] | ~old;
    return ~has;
}

// He has bought it: kind 0 a part (bits), 1 a step of ours (all his steps), 2 equipment (bits)
static void BoughtAdd(int i, int kind, int type, u64 what) {
    if (kind == 0 && BoughtHas(i, true) && LoadOwn(type) >= 0) g_bought[i].part[BoughtAt()][LoadOwn(type)] |= what;
    if (kind == 1 && BoughtHas(i, false)) g_bought[i].plus[PlusAt(type)] = what;
    if (kind == 2 && BoughtHas(i, false)) g_bought[i].ours |= (u32)what & ~((1u << OG_PICK) - 1);
    if (kind == 2 && BoughtHas(i, true)) g_bought[i].gear[BoughtAt()] |= (u32)what & ((1u << OG_PICK) - 1);
}

// bought.txt: profile|player|kind:bits ... 1 to 36 our steps by kind of weapon, 0 our equipment; 100 + 10 * difficulty the
// original's parts of the five weapons, + 9 its equipment
static void BoughtNone() { memset(g_bought, 0, sizeof g_bought); }

static void BoughtLoad() {
    BoughtNone();
    char f[MAX_PATH], l[1600];
    sprintf_s(f, "%s\\bought.txt", g_dir);
    const char* who = PackWho();
    const size_t n = strlen(who);
    FILE* o = _fsopen(f, "rb", _SH_DENYNO);
    while (o && fgets(l, sizeof l, o)) {
        if (strncmp(l, who, n) || l[n] != '|' || l[n + 1] < '1' || l[n + 1] > '0' + MAXP || l[n + 2] != '|') continue;
        Bought& b = g_bought[l[n + 1] - '0'];
        b.any = true;
        const char* s = l + n + 3;
        int k, used;
        u64 v;
        for (; sscanf_s(s, " %d:%llx%n", &k, &v, &used) == 2; s += used) {
            const int d = (k - 100) / 10, w = (k - 100) % 10;
            if (!k) b.ours = (u32)v;
            if (k > 0 && k < 37) b.plus[k] = v;
            if (k < 100 || d > 3) continue;
            if (w < 5) b.part[d][w] = v;
            if (w == 9) b.gear[d] = (u32)v, b.at[d] = true;
        }
    }
    if (o) fclose(o);
}

static void BoughtSave() {
    char f[MAX_PATH], l[1600];
    sprintf_s(f, "%s\\bought.txt", g_dir);
    const char* who = PackWho();
    const size_t n = strlen(who);
    std::string all, was;
    if (FILE* o = _fsopen(f, "rb", _SH_DENYNO)) {
        while (fgets(l, sizeof l, o)) {
            was += l;
            if (strncmp(l, who, n) || l[n] != '|') all += l;
        }
        fclose(o);
    }
    for (int i = 1; i <= MAXP; i++) {
        const Bought& b = g_bought[i];
        if (!b.any) continue;
        sprintf_s(l, "%s|%d|0:%x ", who, i, b.ours), all += l;
        for (int k = 1; k < 37; k++)
            if (b.plus[k]) sprintf_s(l, "%d:%llx ", k, b.plus[k]), all += l;
        for (int d = 0; d < 4; d++) {
            if (!b.at[d]) continue;
            for (int k = 0; k < 5; k++)
                if (b.part[d][k]) sprintf_s(l, "%d:%llx ", 100 + 10 * d + k, b.part[d][k]), all += l;
            sprintf_s(l, "%d:%x ", 109 + 10 * d, b.gear[d]), all += l;
        }
        all += "\r\n";
    }
    if (all == was) return;
    if (FILE* o = _fsopen(f, "wb", _SH_DENYNO)) fwrite(all.data(), 1, all.size(), o), fclose(o);
}
