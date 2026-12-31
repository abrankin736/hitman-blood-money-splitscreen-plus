// What everybody takes along, when each player chooses for himself (option "Own loadout for each player"; owner, 27 December).
// Money, bought weapons and bought parts are shared: they are in the game's profile. The choices stay beside the mod, one line
// per profile and player, in loadout.txt:
//     profile|player|kind:parts+steps -kind:parts 0:left      parts: EUpgradeType, one bit each, hexadecimal; steps: plus.h
// "-": stays at home, but its parts are remembered. 0: equipment that stays at home (IU_...). A player without a line takes what
// player 1 takes. The weapons of player 1 are also in the profile, as always; his line is there for the equipment and for the
// next time. The page is in loadout.h, the handing out is the game's own, see kit.h.
struct Pack {
    bool on;
    u32 away, tame[2];  // tame: wacky ones that stay at home (wacky.h)
    int n;

    struct {
        int type;
        bool in;
        u64 mask;
        u64 plus;  // steps of our own upgrades (plus.h)
    } it[40];
};

static Pack g_pack[MAXP + 1];

// Several players without "Own loadout for each player" share the game's one page (solo.h): what is chosen there is everybody's
static bool PackShared() { return g_want > 1 && !Opt(O_OWNLOAD); }

static Pack& PackOf(int i) { return g_pack[PackShared() ? 1 : i]; }

static u64 PartsOf(int i, int type);  // bought.h: what he may use of what is bought
static u32 GearNot(int i);
static void BoughtNone();

// What can be bought for things that are no weapons (guide: ZItemUpgrades; the bits are IU_...). In the original everything
// bought is worn; here it can be left at home. "better": if one of those comes along, this one does nothing.
enum {  // ours
    OG_PICK = 11,
    OG_QUIET,
    OG_PLATE,
    OG_PADDED,
    OG_STRONG,
    OG_SECOND,
    OG_LONG,
    OG_AID,
    OG_SYRINGE,
    OG_WIRE,
    OG_SOLES,
    OG_COIN,
    OG_HOLSTER,
    OG_TRIP,
    OG_TIMED,
    OG_NEAR,
    OG_STIM,
    OG_ARM
};

static const struct Gear {
    int bit, type, tier;
    u32 better;
    const char* name;
    int sign;
    const char *does, *also;  // only ours: what it does, and what must have been bought before
    u32 needs;
} GEAR[] = { { 0, 265, 0, 0, "Painkillers", 336 },
             { 1, 266, 0, 0, "ImprovedBinocularOptics", 335 },
             { 2, 1, 0, 1 << 8 | 1 << OG_PICK, "ImprovedLockPick", 337 },
             { 3, 174, 1, 1 << 7 | 1 << 10 | 1 << OG_PLATE, "KevlarVest", 335 },
             { 4, 9, 1, 0, "EnhancedBombRemote", 335 },
             { 5, 267, 2, 0, "Adrenaline", 336 },
             { 7, 174, 2, 1 << 10 | 1 << OG_PLATE, "FlakVest", 335 },
             { 6, 8, 2, 0, "ExtraBomb", 335 },
             { 8, 1, 3, 1 << OG_PICK, "CrattSchultzLockPick", 337 },
             { 9, 61, 3, 0, "FoilPaddedSafeSuitcase", 335 },
             { 10, 174, 4, 1 << OG_PLATE, "FlexibleFlakVest", 335 },
             // ours (gear.h); type 0: the profile knows nothing of them
             { OG_PICK, 0, 4, 0, "Electric lock pick", 337, "Locks take a quarter of the time" },
             { OG_QUIET, 0, 2, 0, "Quiet lock pick", 337, "Nobody notices for 3 seconds" },
             { OG_PLATE, 0, 4, 0, "Plate vest", 365, "50 % less damage" },
             { OG_PADDED, 0, 3, 0, "Padded vest", 365, "75 % less from explosions and falls" },
             { OG_STRONG, 0, 2, 0, "Strong painkillers", 336, "Give back full health", "Needs painkillers", 1 << 0 },
             { OG_SECOND, 0, 3, 0, "Second pack", 336, "Two painkillers, two adrenaline", "Needs one of them", 1 << 0 | 1 << 5 },
             { OG_LONG, 0, 3, 0, "Long adrenaline", 336, "Nothing hurts for 8 seconds", "Needs adrenaline", 1 << 5 },
             { OG_AID, 0, 1, 0, "First-aid kit", 336, "Partners are revived twice as fast" },
             { OG_SYRINGE, 0, 2, 0, "Second syringes", 367, "One more of each kind" },
             { OG_WIRE, 0, 1, 0, "Longer fiber wire", 335, "Reaches a step further" },
             { OG_SOLES, 0, 2, 0, "Soft soles", 368, "Walking is not heard" },
             { OG_COIN, 0, 1, 0, "Heavier coin", 366, "Heard from twice as far" },
             { OG_HOLSTER, 0, 4, 0, "Hidden holster", 369, "Searches miss pistols and submachine guns" },
             { OG_TRIP, 0, 1, 0, "Trip wire mine", 370, "On a wall: goes off when crossed" },
             { OG_TIMED, 0, 1, 0, "Timed mine", 370, "10, 30 or 60 seconds" },
             { OG_NEAR, 0, 3, 0, "Proximity mine", 370, "Goes off when somebody comes near" },
             { OG_STIM, 0, 3, 0, "Stimulant", 336, "Painkillers and adrenaline: faster for 60 s", "Needs one of them",
               1 << 0 | 1 << 5 },
             { OG_ARM, 0, 2, 0, "Throwing arm", 366, "Things fly up to twice as far" } };

static const int GEARS = sizeof GEAR / sizeof *GEAR;

static u32 GearOn(u32 have, u32 away) {  // what of it comes along and counts
    u32 on = have & ~away;
    for (auto& g : GEAR)
        if (on & g.better) on &= ~(1u << g.bit);
    return on;
}

static u8* PackHead() {  // the slot of the profile that is in use
    u8* gd = GameData();
    u32 at = gd ? *(u32*)(gd + 0xA58 + 0x5C0C) : 9;
    return at > 3 ? 0 : gd + 0xA58 + 0x48 + at * 0x16F0;
}

static const char* PackWho() {  // the profile's name, without the sign that separates
    static char n[65];
    memcpy(n, GameData() + 0xA58 + 8, 64);
    for (char* c = n; *c; c++)
        if (*c == '|' || *c == '\r' || *c == '\n') *c = '_';
    return n;
}

static void PackRead(Pack& p, const char* s) {
    p.on = true, p.n = 0, p.away = p.tame[0] = p.tame[1] = 0;
    while (p.n < 40) {
        int type = 0, used = 0;
        u64 mask = 0;
        if (sscanf_s(s, " %d:%llx%n", &type, &mask, &used) != 2) break;
        s += used;
        u64 plus = 0;
        if (sscanf_s(s, "+%llx%n", &plus, &used) == 1) s += used;
        if (!type) p.away = (u32)mask;
        if (type == 9999 || type == 9998) p.tame[9999 - type] = (u32)mask;
        if (KitGun(abs(type))) p.it[p.n++] = { abs(type), type > 0, mask, plus };
    }
}

// Randomiser, "Upgrades on them": the steps on the three guns each player has drawn (kit.h). The same run number, the same steps.
static struct {
    int type;
    u64 steps;
} g_kitPlus[MAXP + 1][3];

static u64 PlusDraw(int type) {  // up to four kinds that fit this gun
    Kinds can;
    for (int k = 0; k < PLUSES; k++)  // not: nobody dies, fits under the suit (all of them do), more magazines
        if (PlusFor(type, k) && k != PLUS_TRANQ && k != PLUS_FOLD && k != PLUS_SPARE) can.push_back(k);
    u64 steps = 0;
    for (int n = 1 + KitRand(4); n > 0 && !can.empty(); n--) {
        const int at = KitRand((u32)can.size()), k = can[at];
        can.erase(can.begin() + at);
        steps = PlusWith(steps, k, 1 + KitRand(PLUS[k].steps));
    }
    return steps;
}

// for guns that are found: always the same for this run, player and kind of gun
static u64 RandPlus(int i, int type) {
    if (!RandBox(O_RPLUSALL) || PlusGun(type) < 0) return 0;
    const u32 was = g_kitSeed;
    g_kitSeed = (RandRun() * 7919 + type * 104729 + i * 1299709) | 1;
    KitRand(2);
    const u64 steps = PlusDraw(type);
    g_kitSeed = was;
    return steps;
}

// Randomiser, "Upgrades on items" (report 210): three of our own upgrades for things, and one wacky one if those are allowed.
// The same run number and player, the same ones. Not the original's own: those hang on the profile.
static struct {
    u32 run, has[MAXP + 1];
    int odd[MAXP + 1], players;
} g_raGear;

static void RandGearDraw() {
    if (g_raGear.run == RandRun() && g_raGear.players == g_want) return;
    g_raGear.run = RandRun(), g_raGear.players = g_want;
    static const int ODD[] = {
        W_COINS,      W_SWAPCOIN, W_BLASTCOIN, W_GIANT,  W_RUBBER, W_SECOND,    W_ENERGY, W_MOON, W_TRUTH,
        W_ZOMBIEDART, W_KEY,      W_HOLE,      W_BOUNCY, W_FREEZE, W_PARTYMINE, W_GHOST,  W_HIDE, W_CLOTHES
    };
    const u32 was = g_kitSeed;
    for (int i = 1; i <= MAXP; i++) {
        g_kitSeed = (RandRun() * 7919 + i * 611953) | 1;
        KitRand(2);
        Kinds can;
        for (auto& g : GEAR)
            if (g.bit >= OG_PICK && (g.bit != OG_AID || g_want > 1)) can.push_back(g.bit);
        u32 has = 0;
        for (int n = 0; n < 3; n++) {
            const int at = KitRand((u32)can.size());
            has |= 1u << can[at];
            can.erase(can.begin() + at);
        }
        g_raGear.has[i] = has;
        g_raGear.odd[i] = ODD[KitRand(sizeof ODD / sizeof *ODD)];
    }
    g_kitSeed = was;
}

static bool RandGear(int i, int bit) {
    if (!RandBox(O_RGEAR) || i < 1 || i > MAXP) return false;
    RandGearDraw();
    return g_raGear.has[i] >> bit & 1;
}

static int RandOdd(int i) {  // the wacky one, -1: none
    if (!RandBox(O_RGEAR) || !RandBox(O_RWACKY) || i < 1 || i > MAXP) return -1;
    RandGearDraw();
    return g_raGear.odd[i];
}

static int RandLevel() {  // the wacky one for everybody in this level (report 221), -1: none
    static const int CAN[] = { W_HEADS, W_TINY, W_GRAVITY, W_ARMED, W_SLOWHEAD, W_SHARED };
    static const int test = Ini("levelodd", 0);  // counted from 1
    if (!RandBox(O_RLEVEL)) return -1;
    u32 s = RandRun() * 2246822519u ^ 0x5BD1E995;
    s ^= s >> 15, s *= 2654435761u, s ^= s >> 13;
    const int k = CAN[(test ? test - 1 : s) % (sizeof CAN / sizeof *CAN)];
    static u32 said;
    if (said != RandRun()) said = RandRun(), Log("randomiser: '%s' for the whole level", WACKY[k].name);
    return k;
}

static int RandWacky(int i) {  // the wacky one of the gun in his hand, -1: none
    static const int CAN[] = { W_LUCKY,  W_BLAST, W_CANNON, W_ZOMBIE,  W_SWAP, W_SLEEPY, W_MAGNET, W_RICOCHET, W_VAMPIRE,
                               W_SHARED, W_PARTY, W_GOLDEN, W_ENDLESS, W_HAIR, W_DECOY,  W_DRILL,  W_RAMPAGE,  W_TELE };
    if (!RandBox(O_RWACKY) || i < 1 || i > g_n || Gone(i)) return -1;
    u8* const w = (u8*)InHand(i);
    const int type = w ? TypeOf(w) : 0;
    if (PlusGun(type) < 0) return -1;
    bool drawn = RandBox(O_RPLUSALL);
    for (auto& g : g_kitPlus[i]) drawn |= g_kitOn && g.type == type && g.steps;
    u32 s = RandRun() * 2654435761u ^ type * 40503u ^ i * 69069u;
    s ^= s >> 15, s *= 2246822519u, s ^= s >> 13;
    return drawn && s & 1 ? CAN[(s >> 1) % (sizeof CAN / sizeof *CAN)] : -1;
}

static bool KitPlus() {
    memset(g_kitPlus, 0, sizeof g_kitPlus);
    static const bool test = Ini("kitplus", 0) != 0;  // a mission started directly becomes a run too late for this
    if (!test && (!RandBox(O_RKIT) || !Opt(O_RPLUS))) return RandBox(O_RPLUSALL);
    for (int i = 1; i <= MAXP; i++) {
        const int types[3] = { g_kit[i].gun, g_kit[i].small_, g_kit[i].side };
        for (int g = 0; g < 3; g++) {
            const u64 steps = PlusDraw(types[g]);
            g_kitPlus[i][g].type = types[g], g_kitPlus[i][g].steps = steps;
            Log("random loadout: player %d, %s with steps %llx", i, ItemName(types[g]), steps);
        }
    }
    return true;
}

static u64 PackPlus(int i, int type) {  // the steps he has fitted to it
    if (g_kitOn) {
        for (auto& g : g_kitPlus[max(0, min(i, MAXP))])
            if (g.type == type) return g.steps;
        return 0;
    }
    Pack& p = PackOf(i);
    for (int k = 0; k < p.n; k++)
        if (p.it[k].type == type) return p.it[k].plus;
    return 0;
}

static void PacksLoad() {
    PlusLoad();
    memset(g_pack, 0, sizeof g_pack);
    char f[MAX_PATH], l[1600];
    sprintf_s(f, "%s\\loadout.txt", g_dir);
    const char* who = PackWho();
    size_t n = strlen(who);
    FILE* o = _fsopen(f, "rb", _SH_DENYNO);
    while (o && fgets(l, sizeof l, o))
        if (!strncmp(l, who, n) && l[n] == '|' && l[n + 1] >= '1' && l[n + 1] <= '0' + MAXP && l[n + 2] == '|')
            PackRead(g_pack[l[n + 1] - '0'], l + n + 3);
    if (o) fclose(o);
    sprintf_s(f, "%s\\splitscreen.ini", g_dir);
    for (int i = 1; i <= MAXP; i++) {  // test: arms2=2:3805000200 4:0
        char k[8], v[900] = "";
        sprintf_s(k, "arms%d", i);
        GetPrivateProfileStringA("test", k, "", v, sizeof v, f);
        if (*v) PackRead(g_pack[i], v);
    }
}

static void PacksSave() {
    char f[MAX_PATH], l[1600];
    sprintf_s(f, "%s\\loadout.txt", g_dir);
    const char* who = PackWho();
    size_t n = strlen(who);
    std::string all;
    if (FILE* o = _fsopen(f, "rb", _SH_DENYNO)) {
        while (fgets(l, sizeof l, o))
            if (strncmp(l, who, n) || l[n] != '|') all += l;
        fclose(o);
    }
    for (int i = 1; i <= MAXP; i++) {
        Pack& p = g_pack[i];
        if (!p.on) continue;
        sprintf_s(l, "%s|%d|", who, i);
        all += l;
        for (int k = 0; k < p.n; k++) {
            const auto& e = p.it[k];
            sprintf_s(l, e.plus ? "%s%d:%llx+%llx " : "%s%d:%llx ", e.in ? "" : "-", e.type, e.mask, e.plus), all += l;
        }
        sprintf_s(l, p.tame[0] || p.tame[1] ? "0:%x 9999:%x 9998:%x" : "0:%x", p.away, p.tame[0], p.tame[1]);
        all += l;
        all += "\r\n";
    }
    if (FILE* o = _fsopen(f, "wb", _SH_DENYNO)) fwrite(all.data(), 1, all.size(), o), fclose(o);
}

// A profile is made: one of this name that was deleted must not leave it anything
static void PacksNew() {
    PlusForget();
    PlusLoad();
    memset(g_plusHas, 0, sizeof g_plusHas), g_gearOwn = 0;
    memset(g_purse, -1, sizeof g_purse);
    BoughtNone();
    g_purseRest = true;
    PlusSave();
    g_purseRest = false;
    PlusForget();
    memset(g_pack, 0, sizeof g_pack);
    PacksSave();
    Log("profile: a new one, nothing is bought");
}

struct CaseThing {  // guide: sSuitcaseItem
    int type, ammo;
    u64 fitted, bought;
    bool in;
    u8 rest[7];
};

static_assert(sizeof(CaseThing) == 0x20, "sSuitcaseItem");

static CaseThing* CaseList(u8* h) { return (CaseThing*)(h + 0xDE0); }

// The list as player i would have it. A pair of pistols (part 12) is an entry of its own, kind 3, as "Start mission" makes it
// (0x6782E0).
static void PackInto(u8* h, int i) {
    int &in = *(int*)(h + 0x2C), &n = *(int*)(h + 0x30);
    Pack& p = g_pack[i];
    CaseThing* e = CaseList(h);
    int real = n;
    u64 pistol = 0;
    for (int k = 0; k < n; k++) {
        if (e[k].type == 2 || e[k].type == 3) pistol |= e[k].fitted | e[k].bought;
        if (KitGun(e[k].type)) e[k].in = false;
    }
    for (int j = 0; j < p.n; j++) {
        if (!p.it[j].in) continue;
        int type = p.it[j].type, k = 0;
        bool own = false;
        for (int q = 0; q < real; q++) own |= e[q].type == type || (type == 2 && e[q].type == 3);
        if (!own) continue;  // sold or from another profile
        if (type == 2 && p.it[j].mask >> 12 & 1) type = 3;
        while (k < n && e[k].type != type) k++;
        if (k == n) {
            if (n >= 63) continue;
            memset(&e[n], 0, sizeof *e);
            e[n].type = type, e[n].ammo = type == 3 || type == 2 ? 36 : 1, e[n++].bought = pistol;
        }
        u64 may = type == 2 || type == 3 ? pistol : e[k].fitted | e[k].bought;
        // what was found in a mission has no parts to choose
        if (e[k].type <= 7) e[k].fitted = p.it[j].mask & may & PartsOf(i, type);
        e[k].in = true;
    }
    in = 0;
    for (int k = 0; k < n; k++) in += e[k].in;
}

// Spare magazines: the original's kind 46, "3 EXTRA CLIPS". Its text is there and the code that gives the magazines (0x5FEF76, on
// top of the two of kind 45), only nobody could buy it. The mark is in the list while it is gone through (kit.h, hEquip puts the
// list back) and never reaches the weapon (arms.h, hFit).
static const int UP_CLIPX4 = 46;

static void PackSpare(u8* h, int i) {
    for (int k = 0; k < *(int*)(h + 0x30); k++) {
        CaseThing& e = CaseList(h)[k];
        if (!e.in || LoadOwn(e.type) < 0 || !PlusStep(PlusMay(PackPlus(i, PlusAt(e.type)), e.type, i), PLUS_SPARE)) continue;
        e.fitted |= 1ull << UP_CLIPX4;
        Log("spare magazines: player %d, %s", i, ItemName(e.type));
    }
}

// On the game's own page (solo.h) the original's equipment always comes along
static u32 PackAway(int i) {
    const u32 away = PackOf(i).away;
    return g_want > 1 && !PackShared() ? away | GearNot(i) : away >> OG_PICK << OG_PICK;
}

// Equipment player i leaves at home. The list is the one InitializeLevelLinking goes through for him
static void PackGear(u8* h, int i) {
    for (int k = 0; k < *(int*)(h + 0x30); k++) {
        CaseThing& e = CaseList(h)[k];
        u32 all = 0;
        for (auto& g : GEAR)
            if (g.type == e.type) all |= 1u << g.bit;
        if (!all) continue;
        const u32 on = GearOn(((u32)e.fitted & all) | g_gearOwn, PackAway(i)) & all;
        e.fitted = (e.fitted & ~(u64)all) | on;
        if (e.in && !on && (e.type == 265 || e.type == 267 || e.type == 174)) e.in = false, --*(int*)(h + 0x2C);
    }
}

// The game asks the profile again while playing: how fast a lock is picked, how much a vest takes, how far the remote reaches,
// whether the case shows up in a search. Then it gets the answer for the player whose turn it is.
typedef bool(__fastcall* InCase_t)(u8*, void*, int, CaseThing*);
typedef int(__fastcall* Owned_t)(u8*, void*, int, CaseThing*);
static InCase_t oInCase;
static Owned_t oOwned;

static bool GearHide(CaseThing* e) {  // false: he has nothing of the kind with him
    if (!g_armsOn || g_kitOn || !g_mission || !g_n || g_new || g_kitHead || g_player < 1 || g_player > MAXP) return true;
    if (!PackAway(g_player) && !g_gearOwn) return true;
    u32 all = 0;
    for (auto& g : GEAR)
        if (g.type == e->type) all |= 1u << g.bit;
    if (!((u32)e->fitted & all)) return true;
    const u32 on = GearOn(((u32)e->fitted & all) | g_gearOwn, PackAway(g_player)) & all;
    e->fitted = (e->fitted & ~(u64)all) | on;
    return on || (e->type != 265 && e->type != 267 && e->type != 174);  // a hit only asks whether there is a vest at all
}

static bool __fastcall hInCase(u8* link, void* e, int type, CaseThing* out) {
    bool ok = oInCase(link, e, type, out);
    return ok && GearHide(out);
}

static int __fastcall hOwned(u8* link, void* e, int type, CaseThing* out) {
    int at = oOwned(link, e, type, out);
    if (at >= 0) GearHide(out);
    return at;
}

static void OwnGearSay(), GearHook(), SmithHook(), MineHook();  // gear.h, smith.h, minekinds.h

static void GearSay() {  // test step "arms": who has what equipment, and what the game is told about it in his turn
    for (int i = 1; i <= g_n; i++) {
        int was = SwitchTo(i);
        char t[300] = "";
        for (auto& g : GEAR) {
            if (g.does) continue;
            CaseThing e = {};
            bool in = ((bool(__fastcall*)(u8*, void*, int, CaseThing*))0x6AF8F0)(GameData() + 0xA58, 0, g.type, &e);
            int at = ((int(__fastcall*)(u8*, void*, int, CaseThing*))0x6AF9F0)(GameData() + 0xA58, 0, g.type, &e);
            if (at >= 0 && e.fitted >> g.bit & 1)
                sprintf_s(t + strlen(t), 50, " %s%s%s;", g.name, in ? "" : " (not in the case)",
                          Carried(i, g.type) ? " in his pocket" : "");
        }
        Log("play: p%d equipment:%s left at home %x", i, t, g_pack[i].away);
        SwitchTo(was);
    }
    OwnGearSay();
}

// own choice for each player, or with one player our upgrades on the game's pages
static bool LoadExtra() { return g_want > 1 && Opt(O_OWNLOAD) ? true : Opt(O_MOREUP) || RandBox(O_RPLUSALL); }

static bool PackWants(int i) { return g_armsOn && i >= 2 && !PackShared() && g_pack[i].on; }

static int g_packOne[8], g_packOnes;  // what player 1 has from the loadout: not shared with the others (saves.h, Share)

static void PackOnes(u8* h) {
    g_packOnes = 0;
    for (int k = 0; k < *(int*)(h + 0x30) && g_packOnes < 8; k++)
        if (CaseList(h)[k].in && KitGun(CaseList(h)[k].type)) g_packOne[g_packOnes++] = CaseList(h)[k].type;
}

static bool PackOwn(const char* name) {
    if (!g_armsOn || g_kitOn || !name || PackShared()) return false;
    if (strstr(name, "SuitcaseSniper") || !strncmp(name, "Ammo", 4)) return true;
    for (int t : { 265, 267, 174, 8 })  // everybody got his own from the list, or left them at home
        if (!strcmp(name, ItemName(t))) return true;
    for (int k = 0; k < g_packOnes; k++)
        if (!strcmp(name, ItemName(g_packOne[k]))) return true;
    return false;
}

// "Start mission" tells the level which models of weapons to bring (guide: GetSuitcaseWeaponPrims, slot 0x74): those of everybody
typedef void(__fastcall* Prims_t)(u8*, void*, int*, u32*);
static Prims_t oPrims;

static void SoloKeep(u8* h);  // solo.h

static void __fastcall hPrims(u8* gd, void* e, int* count, u32* prims) {
    u8* h = PackHead();
    if (!LoadExtra() || !h || *(int*)(h + 0x30) > 62) return oPrims(gd, e, count, prims);
    static CaseThing was[64], all[64];
    int in = *(int*)(h + 0x2C), n = *(int*)(h + 0x30), m = n;
    memcpy(was, CaseList(h), sizeof was);
    memcpy(all, was, sizeof all);
    PacksLoad();
    SoloKeep(h);
    for (int i = 2; i <= MAXP && g_want > 1 && !PackShared(); i++) {
        if (!g_pack[i].on) continue;
        PackInto(h, i);
        for (int k = 0; k < *(int*)(h + 0x30); k++) {
            CaseThing& x = CaseList(h)[k];
            int q = 0;
            while (q < m && all[q].type != x.type) q++;
            if (q == m && m < 63) all[m] = x, all[m++].in = false;
            if (q < m) all[q].in |= x.in;
        }
        memcpy(CaseList(h), was, sizeof was);
        *(int*)(h + 0x2C) = in, *(int*)(h + 0x30) = n;
    }
    memcpy(CaseList(h), all, sizeof all);
    int both = 0;
    for (int k = 0; k < m; k++) both += all[k].in;
    *(int*)(h + 0x2C) = both, *(int*)(h + 0x30) = m;
    oPrims(gd, e, count, prims);
    memcpy(CaseList(h), was, sizeof was);
    *(int*)(h + 0x2C) = in, *(int*)(h + 0x30) = n;
    Log("own loadout: %d things of player 1, %d of everybody; %d models to bring", in, both, *count);
}

static void PackPrims(u8* gd) {
    void** at = *(void***)gd + 0x74 / 4;
    if (*at != (void*)hPrims) oPrims = (Prims_t)PatchSlot(at, hPrims);
}

static void PacksHook() {
    GearHook();
    SmithHook();
    MineHook();
    static const u8 in[] = { 0x8D, 0x41, 0x08, 0x8B, 0x88, 0x04, 0x5C, 0, 0 }, own[] = { 0x8B, 0x91, 0x0C, 0x5C, 0, 0 };
    if (!Detour(0x6AF8F0, in, 9, (void*)hInCase, (void**)&oInCase) || !Detour(0x6AF9F0, own, 6, (void*)hOwned, (void**)&oOwned))
        Log("own loadout: code differs");
}
