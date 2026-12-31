// Upgrades of our own for 47's five weapons, in three steps each (wishes of the owner, 27 December). The first eight are
// numbers only: the original's parts change the same values (guide: ZHM3WeaponUpgradeProperty), and every player's weapon has a
// set of its own (arms.h). Step k of a kind opens and costs like a part of the original's step k + 1.
// What is bought is shared like the original's parts, but the profile has no room for it: it stands in upgrades.txt, one line per
// profile, written when the game writes the profile, so that money and purchase are kept or lost together:
//     profile|kind:steps 0:equipment     steps: two bits for each of PLUS, hexadecimal; equipment: one bit each (packs.h)
// Which steps are fitted is each player's own choice (Pack, packs.h).
static const struct PlusKind {
    const char *name, *does;
    int sign, pct[3], steps = 3, guns = 31;
    const char* says[3] = {};  // instead of "does" for this step
    // guns: guns: pistol 1, sniper rifle 2, submachine gun 4, assault rifle 8, shotgun 16; 32: not for weapons found in missions
} PLUS[] = { { "Recoil spring", "%d %% less recoil", 357, { 20, 40, 60 } },
             { "Match barrel", "%d %% more precise", 358, { 40, 70, 90 } },
             { "Stronger rounds", "%d %% more damage", 359, { 10, 20, 35 } },
             { "Heavy rounds", "%d %% more impact", 360, { 25, 50, 100 } },
             { "Long barrel",
               "%d %% more range",
               361,
               { 100, 200, 400 },
               3,
               31,
               { "Twice the range", "Three times the range", "Five times the range" } },
             { "Bigger magazine", "%d %% more rounds", 362, { 25, 50, 100 } },
             { "Faster trigger", "%d %% faster fire", 363, { 10, 20, 35 } },
             { "Quick hands", "%d %% faster reload", 364, { 50, 100, 200 } },
             { "Piercing rounds", "Go through %d more people or doors", 359, { 1, 2, 4 } },
             { "Hollow points", "Arms and legs count %d %% of a body hit", 359, { 60, 80, 100 } },
             { "Tight choke", "%d %% tighter spread", 358, { 20, 40, 60 }, 3, 16 },
             { "Subsonic rounds", "Heard %d %% less far", 359, { 20, 35, 50 } },
             { "Marking rounds", "Shows who was hit for %d seconds", 359, { 30, 60, 120 } },
             { "Tranquilliser rounds", "Put people to sleep, nobody dies", 367, { 1 }, 1 },
             { "Folding stock", "Fits under the suit like a pistol", 369, { 1 }, 1, 8 | 16 },
             { "Night-vision scope", "See in the dark through a scope", 340, { 1 }, 1 },
             { "Silencer", "Shots are heard from %d m", 341, { 7, 3, 0 }, 3, 31, { 0, 0, "Nobody hears the shots" } },
             { "Scope", "Zooms in %d %% further", 340, { 0, 50, 100 }, 3, 31, { "A scope with four zoom levels" } },
             { "Spare magazines", "%d more magazines at the start", 362, { 3 }, 1, 31 | 32 },
             { "Bipod", "The scope sways %d %% less", 358, { 40 }, 1, 30 },
             { "One-handed grip", "Leaves the other hand free", 364, { 1 }, 1, 2 | 4 | 8 | 16 },
             { "Knockback rounds", "Throw people back %d m", 360, { 2, 4, 6 }, 3, 1 | 2 | 8 | 16 } };

static const int PLUSES = sizeof PLUS / sizeof *PLUS;

enum {
    PLUS_RECOIL, PLUS_AIM, PLUS_HARD, PLUS_HEAVY, PLUS_FAR, PLUS_MAGAZINE, PLUS_FAST, PLUS_HANDS, PLUS_PIERCE, PLUS_HOLLOW,
    PLUS_CHOKE, PLUS_QUIET, PLUS_MARK, PLUS_TRANQ, PLUS_FOLD, PLUS_NIGHT, PLUS_MUTE, PLUS_SCOPE, PLUS_SPARE, PLUS_BIPOD,
    PLUS_ONEHAND, PLUS_KNOCK
};

static const int LOAD_OWN[5] = { 2, 4, 5, 6, 7 };  // 47's own weapons

static int LoadOwn(int type) {
    if (type == 3) type = 2;  // the pair
    for (int k = 0; k < 5; k++)
        if (LOAD_OWN[k] == type) return k;
    return -1;
}

// Weapons found in missions (the TMP and so on) can have the same steps. Like which of the five is this one? -1: no upgrades
static int PlusGun(int type) {
    static const signed char LIKE[37] = { -1, -1, 0,  0,  1, 2, 3, 4, -1, -1, 0, 0, 0, 0, 0, -1, 0, 0, 0,
                                          0,  0,  -1, -1, 3, 3, 3, 4, 3,  -1, 1, 1, 1, 2, 2, 2,  2, 2 };
    return type >= 0 && type < 37 ? LIKE[type] : -1;
}

static int PlusAt(int type) { return type == 3 ? 2 : type; }  // the pair

static bool PlusFor(int type, int k) {
    const int gun = PlusGun(type);
    if (k == PLUS_ONEHAND && type >= 34 && type <= 36) return false;  // MP7, Ruger MP9 and TMP need one hand anyway
    return gun >= 0 && PLUS[k].guns >> gun & 1 && (LoadOwn(type) >= 0 || !(PLUS[k].guns & 32));
}

static u64 g_plusHas[37];
static u32 g_gearOwn;  // g_gearOwn: equipment of ours, bits OG_... (packs.h)
static char g_plusOf[65];
static int g_purse[4][MAXP + 1];  // each player's bank, per difficulty (purse.h); -1: never had one
static bool g_purseRest;  // a new profile is made: the account in memory is still the old one's
static void PurseLook();

static struct {  // a mission's pay, from the rating (left.h) to the moment the money is in the account
    bool wait, shown;
    int players, before, came;
    u32 done;  // the missions done, with this one
    int bonus[MAXP + 1], cost[MAXP + 1];  // what the game would have given and taken for each alone
    int got[MAXP + 1];  // for the results page
} g_pay;

static int PlusStep(u64 steps, int k) { return steps >> 2 * k & 3; }

static u64 PlusWith(u64 steps, int k, int step) { return (steps & ~(3ull << 2 * k)) | (u64)step << 2 * k; }

static u64 StepsOf(int i, int type);  // bought.h: all that is bought, or what he has
static void BoughtLoad(), BoughtLook(), BoughtSave();

static u64 PlusFits(u64 want, int type, int who);  // bought.h

static u64 PlusMay(u64 want, int type, int who = 0) {  // no more than is bought
    u64 may = 0;
    for (int k = 0; k < PLUSES; k++)
        if (PlusFor(type, k)) may = PlusWith(may, k, min(PlusStep(want, k), PlusStep(StepsOf(who, type), k)));
    return may;
}

static void PlusSays(char* b, int size, const PlusKind& q, int step) {  // 0 is the first
    if (q.says[step])
        strcpy_s(b, size, q.says[step]);
    else
        sprintf_s(b, size, q.does, q.pct[step]);
}

static const char* PackWho();  // packs.h

static bool PlusTest() {
    static const int is = Ini("plusall", 0);
    return is != 0;
}

static void PlusLoad() {  // once for each profile: what was bought since is not in the file yet
    const char* who = PackWho();
    if (!PlusTest() && !strcmp(who, g_plusOf)) return;
    strcpy_s(g_plusOf, who);
    memset(g_plusHas, 0, sizeof g_plusHas);
    memset(g_purse, -1, sizeof g_purse);
    g_gearOwn = 0;
    BoughtLoad();
    if (PlusTest()) {  // test: everything is bought
        for (u64& has : g_plusHas)
            for (int k = 0; k < PLUSES; k++) has = PlusWith(has, k, PLUS[k].steps);
        return;
    }
    char f[MAX_PATH], l[900];
    sprintf_s(f, "%s\\upgrades.txt", g_dir);
    size_t n = strlen(who);
    FILE* o = _fsopen(f, "rb", _SH_DENYNO);
    while (o && fgets(l, sizeof l, o)) {
        if (strncmp(l, who, n) || l[n] != '|') continue;
        const char* s = l + n + 1;
        int type, used;
        u64 has;
        while (sscanf_s(s, " %d:%llx%n", &type, &has, &used) == 2) {
            if (!type) g_gearOwn = (u32)has;
            const int k = -type - 50;  // -50 - 10 * difficulty - player
            if (k >= 0 && k < 40 && k % 10 && k % 10 <= MAXP) g_purse[k / 10][k % 10] = (int)has;
            if (type > 0 && PlusGun(type) >= 0) g_plusHas[PlusAt(type)] = has;
            s += used;
        }
    }
    if (o) fclose(o);
}

static void PlusForget() { *g_plusOf = 0; }  // the file counts again: a profile was loaded, its money is the file's too

static void PlusSave() {  // the game writes the profile (autosave.h)
    if (PlusTest() || !*g_plusOf || strcmp(PackWho(), g_plusOf)) return;
    char f[MAX_PATH], l[900];
    sprintf_s(f, "%s\\upgrades.txt", g_dir);
    size_t n = strlen(g_plusOf);
    std::string all, was;
    if (FILE* o = _fsopen(f, "rb", _SH_DENYNO)) {
        while (fgets(l, sizeof l, o)) {
            was += l;
            if (strncmp(l, g_plusOf, n) || l[n] != '|') all += l;
        }
        fclose(o);
    }
    PurseLook();
    BoughtLook();
    BoughtSave();
    bool any = g_gearOwn != 0;
    for (auto& of : g_purse)
        for (int m : of) any |= m >= 0;
    for (u64 h : g_plusHas) any |= h != 0;
    if (any) {
        all += std::string(g_plusOf) + "|";
        for (int k = 0; k < 37; k++)
            if (g_plusHas[k]) sprintf_s(l, "%d:%llx ", k, g_plusHas[k]), all += l;
        if (g_gearOwn) sprintf_s(l, "0:%x ", g_gearOwn), all += l;
        for (int k = 0; k < 4; k++)
            for (int i = 1; i <= MAXP; i++)
                if (g_purse[k][i] >= 0) sprintf_s(l, "%d:%x ", -50 - 10 * k - i, g_purse[k][i]), all += l;
        all += "\r\n";
    }
    if (all == was) return;
    if (FILE* o = _fsopen(f, "wb", _SH_DENYNO)) fwrite(all.data(), 1, all.size(), o), fclose(o);
}

// The record has the game's values and those of the fitted parts; ours come on top (arms.h, ArmFit)
// "steps" has been held against what is bought already (PlusFits); drawn ones need not be bought (report 202: here they were cut
// down to the bought ones once more, so drawn guns said "Scope 2" and had none)
static void PlusApply(u8* t, u8* am, int type, u64 want) {
    u64 steps = 0;
    for (int k = 0; k < PLUSES; k++)
        if (PlusFor(type, k)) steps = PlusWith(steps, k, PlusStep(want, k));
    if (!steps) return;
    float by[PLUSES] = {};
    for (int k = 0; k < PLUSES; k++)
        if (int s = PlusStep(steps, k)) by[k] = PLUS[k].pct[s - 1] / 100.0f;
    auto mul = [&](u8* p, float f) { *(float*)p *= f; };
    mul(t + 0x170, 1 - by[PLUS_RECOIL]), mul(t + 0x174, 1 - by[PLUS_RECOIL]);  // to the side, up
    const bool found = LoadOwn(type) < 0;
    if (int s = PlusStep(steps, PLUS_MUTE)) {  // guide: ESilencerType, ZHM3ItemWeapon::FireRound: 2 = 7 m, 3 = 3 m, 4 = nobody
        int& is = *(int*)(t + (found ? 0x19C : 0x1AC));
        is = max(is, s + 1);
    }
    // guide: HasSniperMode. Night vision brings one (report 207)
    if (PlusStep(steps, PLUS_SCOPE) || PlusStep(steps, PLUS_NIGHT)) {
        int& is = *(int*)(t + (found ? 0x178 : 0x1B0));
        is = max(is, 1);
    }
    mul(t + 0xC8, (1 - by[PLUS_AIM]) * (1 - by[PLUS_CHOKE]));
    mul(t + 0xD8, 1 + by[PLUS_HEAVY]);
    // full damage up to the first, the least from the second on, where the bullet is gone as well (guide: CalcDamage,
    // ZProjectile::SetProjectileInfo). A Silverballer has 5 m and 30 m, a shotgun 5 and 25: steps of 15 to 50 % were not felt
    // (report 288)
    mul(t + 0xCC, 1 + by[PLUS_FAR]), mul(t + 0xD0, 1 + by[PLUS_FAR]);
    mul(t + 0xDC, 1 / (1 + by[PLUS_FAST]));
    if (!am) return;
    mul(am + 0x7C, 1 + by[PLUS_HARD]), mul(am + 0x80, 1 + by[PLUS_HARD]);
    int& holds = *(int*)(am + 0x74);
    holds = (int)ceilf(holds * (1 + by[PLUS_MAGAZINE]) - 0.001f);
}
