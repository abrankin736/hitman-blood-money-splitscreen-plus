// Upgrades of our own for 47's five weapons, in three steps each (wishes of the owner, 27 December). The first eight are numbers
// only: the
// original's parts change the same values (guide: ZHM3WeaponUpgradeProperty), and every player's weapon has a set of its own
// (arms.h). Step k of a kind opens and costs like a part of the original's step k + 1.
// What is bought is shared like the original's parts, but the profile has no room for it: it stands in upgrades.txt, one line per
// profile, written when the game writes the profile, so that money and purchase are kept or lost together:
//     profile|kind:steps 0:equipment     steps: two bits for each of PLUS, hexadecimal; equipment: one bit each (packs.h)
// Which steps are fitted is each player's own choice (Pack, packs.h).
static const struct PlusKind {
    const char *name, *does;
    int sign, pct[3], steps = 3, guns = 31;  // guns: pistol 1, sniper rifle 2, submachine gun 4, assault rifle 8, shotgun 16
} PLUS[] = { { "Recoil spring", "%d %% less recoil", 357, { 20, 40, 60 } },
             { "Match barrel", "%d %% more precise", 358, { 15, 30, 50 } },
             { "Stronger rounds", "%d %% more damage", 359, { 10, 20, 35 } },
             { "Heavy rounds", "%d %% more impact", 360, { 25, 50, 100 } },
             { "Long barrel", "%d %% more range", 361, { 15, 30, 50 } },
             { "Bigger magazine", "%d %% more rounds", 362, { 25, 50, 100 } },
             { "Faster trigger", "%d %% faster fire", 363, { 10, 20, 35 } },
             { "Quick hands", "%d %% faster reload", 364, { 15, 30, 50 } },
             { "Piercing rounds", "Go through %d more people or doors", 359, { 1, 2, 4 } },
             { "Hollow points", "Arms and legs count %d %% of a body hit", 359, { 60, 80, 100 } },
             { "Tight choke", "%d %% tighter spread", 358, { 20, 40, 60 }, 3, 16 },
             { "Subsonic rounds", "Heard %d %% less far", 359, { 20, 35, 50 } },
             { "Marking rounds", "Shows who was hit for %d seconds", 359, { 30, 60, 120 } },
             { "Tranquilliser rounds", "Put people to sleep, nobody dies", 367, { 1 }, 1 },
             { "Folding stock", "Fits under the suit like a pistol", 369, { 1 }, 1, 8 | 16 },
             { "Night-vision scope", "See in the dark through the scope", 335, { 1 }, 1, 2 | 8 } };

static const int PLUSES = sizeof PLUS / sizeof *PLUS;

enum {
    PLUS_RECOIL, PLUS_AIM, PLUS_HARD, PLUS_HEAVY, PLUS_FAR, PLUS_MAGAZINE, PLUS_FAST, PLUS_HANDS, PLUS_PIERCE, PLUS_HOLLOW,
    PLUS_CHOKE, PLUS_QUIET, PLUS_MARK, PLUS_TRANQ, PLUS_FOLD, PLUS_NIGHT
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
    if (gun < 0 || (k == PLUS_NIGHT && gun == 3 && LoadOwn(type) < 0)) return false;  // no scope on those
    return PLUS[k].guns >> gun & 1;
}

static u32 g_plusHas[37], g_gearOwn;  // g_gearOwn: equipment of ours, bits OG_... (packs.h)
static char g_plusOf[65];

static int PlusStep(u32 steps, int k) { return steps >> 2 * k & 3; }

static u32 PlusWith(u32 steps, int k, int step) { return (steps & ~(3u << 2 * k)) | (u32)step << 2 * k; }

static u32 PlusMay(u32 want, int type) {  // no more than is bought
    u32 may = 0;
    for (int k = 0; k < PLUSES; k++)
        if (PlusFor(type, k)) may = PlusWith(may, k, min(PlusStep(want, k), PlusStep(g_plusHas[PlusAt(type)], k)));
    return may;
}

static const char* PackWho();  // packs.h

static const int g_plusTest = Ini("plusall", 0);

static void PlusLoad() {  // once for each profile: what was bought since is not in the file yet
    const char* who = PackWho();
    if (!strcmp(who, g_plusOf)) return;
    strcpy_s(g_plusOf, who);
    memset(g_plusHas, 0, sizeof g_plusHas);
    g_gearOwn = 0;
    if (g_plusTest) {  // test: everything is bought
        for (u32& has : g_plusHas)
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
        u32 has;
        while (sscanf_s(s, " %d:%x%n", &type, &has, &used) == 2) {
            if (!type) g_gearOwn = has;
            if (type > 0 && PlusGun(type) >= 0) g_plusHas[PlusAt(type)] = has;
            s += used;
        }
    }
    if (o) fclose(o);
}

static void PlusSave() {  // the game writes the profile (autosave.h)
    if (g_plusTest || !*g_plusOf || strcmp(PackWho(), g_plusOf)) return;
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
    bool any = g_gearOwn != 0;
    for (u32 h : g_plusHas) any |= h != 0;
    if (any) {
        all += std::string(g_plusOf) + "|";
        for (int k = 0; k < 37; k++)
            if (g_plusHas[k]) sprintf_s(l, "%d:%x ", k, g_plusHas[k]), all += l;
        if (g_gearOwn) sprintf_s(l, "0:%x ", g_gearOwn), all += l;
        all += "\r\n";
    }
    if (all == was) return;
    if (FILE* o = _fsopen(f, "wb", _SH_DENYNO)) fwrite(all.data(), 1, all.size(), o), fclose(o);
}

// The record has the game's values and those of the fitted parts; ours come on top (arms.h, ArmFit)
static void PlusApply(u8* t, u8* am, int type, u32 want) {
    const u32 steps = PlusMay(want, type);
    if (!steps) return;
    float by[PLUSES] = {};
    for (int k = 0; k < PLUSES; k++)
        if (int s = PlusStep(steps, k)) by[k] = PLUS[k].pct[s - 1] / 100.0f;
    auto mul = [&](u8* p, float f) { *(float*)p *= f; };
    mul(t + 0x16C, 1 - by[PLUS_RECOIL]), mul(t + 0x170, 1 - by[PLUS_RECOIL]);
    mul(t + 0xC8, (1 - by[PLUS_AIM]) * (1 - by[PLUS_CHOKE]));
    mul(t + 0xD8, 1 + by[PLUS_HEAVY]);
    mul(t + 0xCC, 1 + by[PLUS_FAR]), mul(t + 0xD0, 1 + by[PLUS_FAR]);
    mul(t + 0xDC, 1 / (1 + by[PLUS_FAST]));
    if (!am) return;
    mul(am + 0x7C, 1 + by[PLUS_HARD]), mul(am + 0x80, 1 + by[PLUS_HARD]);
    int& holds = *(int*)(am + 0x74);
    holds = (int)ceilf(holds * (1 + by[PLUS_MAGAZINE]) - 0.001f);
}
