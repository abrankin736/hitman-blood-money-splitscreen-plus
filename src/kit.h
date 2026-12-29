// Random loadout (wish of the owner, 27 December; option "Random loadout": off, contracts only, always). Every player gets a
// main weapon, a pistol and something for close range of his own. The game itself does the handing out, with bullets and rifle
// cases: ZHitman3::InitializeLevelLinking (0x5FEA50) runs once for each 47 and goes through the suitcase list in the profile.
// Only while it runs, the weapons in that list are other ones; the profile keeps what was chosen.
//   main weapon   the same kind for all, so that it is fair: a machine pistol, or the sniper rifle in its case (47's own; the
//                 other three have no case and end up in the weapon crate, run kit1)
//   "All weapons in random loadout" (owner, 27 December): machine pistols, rifles, shotguns or sniper rifles, every pistol, and
//                 the big things for close range too; whatever this mission has a model of. Many are carried openly.
//   not in        the training mission and Requiem, where the original gives no loadout either (guide: GiveDefaultWeapons)
struct Kit {
    int gun, small_, tool;
};

static Kit g_kit[MAXP + 1];
static bool g_kitOn;

typedef std::vector<int> Kinds;
// hm3itemtype.h; not in: the empty Mauser of the opera (15), the tranquilizer rifle (22: it kills nobody)
static const Kinds KIT_SMG = { 32, 33, 34, 35, 36 }, KIT_FAR = { 4 }, KIT_SMALL = { 11, 12, 13, 17, 18, 19 },
                   KIT_CLOSE = { 40, 41, 42, 43, 44, 48 }, ALL_SMG = { 5, 32, 33, 34, 35, 36 }, ALL_RIFLE = { 6, 23, 24, 25, 27 },
                   ALL_SHOTGUN = { 7, 26 }, ALL_SNIPER = { 4, 29, 30, 31 },
                   ALL_SMALL = { 2, 10, 11, 12, 13, 14, 16, 17, 18, 19, 20 },
                   ALL_CLOSE = { 37, 39, 40, 41, 42, 43, 44, 46, 47, 48, 49, 50, 55, 56 };
static bool HasModel(const char* tool, bool list);

static Kinds KitHas(const Kinds& from) {  // those the mission has a model of
    Kinds has;
    for (int t : from) {
        const char* n = ItemName(t);
        if (n && HasModel(n, false)) has.push_back(t);
    }
    return has;
}

static u32 g_kitSeed;

static u32 KitRand(u32 below) {
    if (!g_kitSeed) g_kitSeed = Ini("seed", 0) ? Ini("seed", 0) : GetTickCount() | 1;
    g_kitSeed = g_kitSeed * 1664525 + 1013904223;
    return (g_kitSeed >> 16) % below;
}

// one after the other from a shuffled list, so that they differ as long as there are enough
static void KitDeal(Kinds list, int Kit::*what) {
    int n = (int)list.size();
    for (int k = n - 1; k > 0; k--) {
        int o = KitRand(k + 1), t = list[k];
        list[k] = list[o], list[o] = t;
    }
    for (int i = 1; i <= MAXP; i++) g_kit[i].*what = list[(i - 1) % n];
}

static bool KitAll() { return Opt(O_KITALL) || Special(SR_LUCKY) || RandBox(O_RKIT); }

static bool KitWanted() {  // asked once, when the mission loads
    char s[80];
    strcpy_s(s, g_scene);
    _strupr_s(s);
    int how = OptNum(O_KIT);
    bool here = strstr(s, "_MAIN") && !strstr(s, "HIDEOUT") && !strstr(s, "\\M00_") && !strstr(s, "\\M13_");
    SpecialLoad(here && !RandOn());
    if (here) RandAgain();
    if (here && RandBox(O_RKIT)) {
        g_kitSeed = RandRun() * 7919 + 1;
        return true;
    }
    return here && (how == 2 || (how == 1 && g_want > 1 && Opt(O_CONTRACT)) || Special(SR_LUCKY));
}

static bool KitGun(int type) { return type >= 2 && type <= 36 && type != 8 && type != 9; }

static u8 g_kitList[64 * 0x20];
static int g_kitCount[2];
static u8* g_kitHead;

// GiveDefaultWeapons, the first thing in there: now the list of the profile is complete
static bool LoadExtra();
static void PacksLoad(), PacksHook(), PackOnes(u8* h), PackInto(u8* h, int i), PackGear(u8* h, int i),
    PackSpare(u8* h, int i);  // packs.h
static bool PackWants(int i);
static void __fastcall hDefaults(void* t, void* e);  // menu.h: the game's 0x69D3D0

static void __fastcall hKitList(u8* gd, void* e) {
    hDefaults(gd, e);
    int i = g_new ? g_n + 1 : 1;
    if (i == 1) {
        g_kitOn = KitWanted();
        if (g_kitOn) {
            memset(g_kit, 0, sizeof g_kit);
            Kinds small_ = KIT_SMALL, gun = KitRand(3) ? KIT_SMG : KIT_FAR;
            if (KitAll()) {
                std::vector<Kinds> kinds;
                for (const Kinds* k : { &ALL_SMG, &ALL_RIFLE, &ALL_SHOTGUN, &ALL_SNIPER }) {
                    Kinds has = KitHas(*k);
                    Log("random loadout: %d of %d main weapons like %s have a model here", (int)has.size(), (int)k->size(),
                        ItemName(k->back()));
                    if (!has.empty()) kinds.push_back(has);
                }
                if (!kinds.empty()) gun = kinds[KitRand((u32)kinds.size())];
                Kinds has = KitHas(ALL_SMALL);
                Log("random loadout: %d of %d pistols have a model here", (int)has.size(), (int)ALL_SMALL.size());
                if (!has.empty()) small_ = has;
            }
            KitDeal(gun, &Kit::gun);
            KitDeal(small_, &Kit::small_);
        }
    }
    u32 at = *(u32*)(gd + 0xA58 + 0x5C0C);
    if (i > MAXP || at > 3) return;
    u8* h = gd + 0xA58 + 0x48 + at * 0x16F0;
    if (i == 1) {
        ArmsForget();
        g_armsOn = !g_kitOn && LoadExtra();
        if (g_armsOn) PacksLoad(), PackOnes(h);
    }
    if (!g_kitOn && !g_armsOn) return;
    int &in = *(int*)(h + 0x2C), &n = *(int*)(h + 0x30);
    if (n < 0 || n > 62) return;
    memcpy(g_kitList, h + 0xDE0, sizeof g_kitList);
    g_kitCount[0] = in, g_kitCount[1] = n;
    g_kitHead = h;
    if (!g_kitOn) {
        if (PackWants(i)) PackInto(h, i);
        PackGear(h, i);
        PackSpare(h, i);
        return;
    }
    for (int want : { g_kit[i].gun, g_kit[i].small_ }) {
        int k = 0;
        while (k < n && *(int*)(h + 0xDE0 + k * 0x20) != want) k++;
        if (k < n) continue;
        u8* it = h + 0xDE0 + n++ * 0x20;
        memset(it, 0, 0x20);
        *(int*)it = want;
        *(u32*)(it + 8) = 0xFFFFFFFF;
    }
    in = 0;
    for (int k = 0; k < n; k++) {
        u8* it = h + 0xDE0 + k * 0x20;
        int t = *(int*)it;
        if (KitGun(t)) it[0x18] = t == g_kit[i].gun || t == g_kit[i].small_;
        in += it[0x18] != 0;
    }
    Log("random loadout: player %d: %s, %s", i, ItemName(g_kit[i].gun), ItemName(g_kit[i].small_));
}

typedef void(__fastcall* Equip_t)(u8*, void*);
static Equip_t oEquip;  // 0x5FEA50

static void __fastcall hEquip(u8* t, void* e) {
    g_kitHead = 0;
    oEquip(t, e);
    if (!g_kitHead) return;
    memcpy(g_kitHead + 0xDE0, g_kitList, sizeof g_kitList);
    *(int*)(g_kitHead + 0x2C) = g_kitCount[0], *(int*)(g_kitHead + 0x30) = g_kitCount[1];
    g_kitHead = 0;
}

// Everybody is there (saves.h, SaveBack): the thing for close range, one the mission has a model of (HasModel, targets.h)
static void KitTools() {
    if (!g_kitOn) return;
    Kinds can = KitHas(KitAll() ? ALL_CLOSE : KIT_CLOSE);
    int n = (int)can.size();
    if (n) KitDeal(can, &Kit::tool);
    for (int i = 1; i <= g_n; i++) {
        int was = SwitchTo(i);
        void* inv = InventoryOf(i);
        if (n && inv && !Carried(i, g_kit[i].tool))
            ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, ItemName(g_kit[i].tool));
        Log("random loadout: player %d has main %d, pistol %d, close range %s %d", i, Carried(i, g_kit[i].gun) != 0,
            Carried(i, g_kit[i].small_) != 0, n ? ItemName(g_kit[i].tool) : "-", n && Carried(i, g_kit[i].tool));
        SwitchTo(was);
    }
}

// what player 1 has from the draw is not shared with the others (saves.h, Share)
static bool KitOwn(const char* name) {
    if (!g_kitOn || !name) return false;
    if (strstr(name, "SuitcaseSniper") || !strncmp(name, "Ammo", 4)) return true;
    for (int t : { g_kit[1].gun, g_kit[1].small_ })
        if (!strcmp(name, ItemName(t))) return true;
    return false;
}

// A weapon carried out of a mission goes into the collection (guide: ZLevelLinking::AddAvailableItem(ZItem*), 0x6B08F0); not
// one that was only drawn.
static bool __fastcall hKitBring(void* link, void* e, u8* item, bool upgrades) {
    if (g_kitOn) {
        int t = ((int(__cdecl*)(u8*))0x64CA70)(item);
        for (int i = 1; i <= MAXP; i++)
            if (t == g_kit[i].gun || t == g_kit[i].small_) {
                Log("random loadout: %s was drawn, it is not kept", ItemName(t));
                return true;
            }
    }
    return ((bool(__fastcall*)(void*, void*, u8*, bool))0x6B08F0)(link, e, item, upgrades);
}

static void KitHook() {
    static const u8 equip[] = { 0x6A, 0xFF, 0x68, 0x2B, 0x4D, 0x73, 0 };
    bool ok = PatchCall(0x5FEA7A, 0x69D3D0, (void*)hKitList) && Detour(0x5FEA50, equip, 7, (void*)hEquip, (void**)&oEquip);
    for (u32 at : { 0x6AE307, 0x6AE3BD, 0x656A3B }) ok &= PatchCall(at, 0x6B08F0, (void*)hKitBring);
    PacksHook();
    Log("random loadout: %s", ok ? "ready" : "code differs");
}
