// Random loadout (wish of the owner, 27 December; option "Random loadout": off, contracts only, always). Every player gets
// (owner, 30 December) a pistol, another gun that he can holster, a two-handed weapon and something for close range of his own;
// fiber wire, syringes and all else stay as they are. The game itself does the handing out, with bullets and rifle
// cases: ZHitman3::InitializeLevelLinking (0x5FEA50) runs once for each 47 and goes through the suitcase list in the profile.
// Only while it runs, the weapons in that list are other ones; the profile keeps what was chosen.
//   holstered     what the game itself calls small (ZItemTemplate::GetItemSize, +0x50): a submachine gun; where a mission has
//       none,
//                 a second pistol
//   two-handed    the same kind for all, so that it is fair: 47's own sniper rifle. It is among his things like the others and
//                 only seen once he takes it out (owner, 30 December): it counts as small for the one who drew it (KitSmall), so
//                 the game puts it neither into the weapon crate nor into his hand, and the rifle gets no case
//   "All weapons in random loadout" (owner, 27 December): rifles, shotguns, sniper rifles or large submachine guns, every
//                 pistol, and the big things for close range too; whatever this mission has a model of. Many are carried openly.
//   not in        the training mission and Requiem, where the original gives no loadout either (guide: GiveDefaultWeapons)
struct Kit {
    int gun, small_, side, tool;  // two-handed, pistol, the other one for the holster, for close range

    bool drawn(int t) const { return t && (t == gun || t == small_ || t == side); }
};

static Kit g_kit[MAXP + 1];
static bool g_kitOn;

typedef std::vector<int> Kinds;
// hm3itemtype.h; not in: the empty Mauser of the opera (15), the tranquilizer rifle (22: it kills nobody)
static const Kinds KIT_SMG = { 32, 33, 34, 35, 36 }, KIT_FAR = { 4 }, KIT_SMALL = { 11, 12, 13, 17, 18, 19 },
                   KIT_CLOSE = { 40, 41, 42, 43, 44, 48 }, ALL_SMG = { 5, 32, 33, 34, 35, 36 }, ALL_RIFLE = { 6, 23, 24, 25, 27 },
                   ALL_SHOTGUN = { 7, 26 }, ALL_SNIPER = { 4, 29, 30, 31 },
                   ALL_SMALL = { 2, 10, 11, 12, 13, 14, 16, 17, 18, 19, 20 },
                   ALL_CLOSE = { 37, 39, 40, 41, 42, 43, 44, 46, 47, 48, 49, 50, 55, 56, 188, 200, 201, 202, 235, 285 };

// What 47 does with a thing for close range: every mission brings only some of these movements, and with one missing the game
// falls over at the first blow (0x6067F4, 0x58B79B; run ka5). Guide: ZHitman3::GetAnims, StartActionCloseCombat...
struct Blow {
    Kinds kinds;
    const char* move[7];
};

static const Blow BLOWS[] = {
    { { 40, 41, 42, 43, 44, 188, 200 }, { "Stab_01", "Stab_02", "UB_Hold_Knife", "UB_TightenKnife" } },
    { { 48, 49, 50, 285 }, { "Stab_Sword_Behind", "Swing_Sword", "UB_Hold_Sword", "UB_Tighten_Sword" } },
    { { 37 }, { "Swing_Bat_Behind", "Swing_baseballbat", "UB_Hold_Baseballbat", "UB_Tighten_baseballbat" } },
    { { 46 }, { "Swing_Pickaxe", "Swing_Pickaxe_Behind", "UB_Hold_Baseballbat", "UB_Tighten_baseballbat" } },
    { { 39 },
      { "Swing_FireExtinguisher", "Swing_FireExtinguisher_Behind", "UB_Hold_Fireextinguisher", "UB_Tighten_FireExtinguisher" } },
    { { 47 }, { "Stab_Stungun", "Stab_Stungun_Behind", "UB_Hold_Stungun", "UB_Tighten_Stungun", "UB_Tighten_Stungun_Behind" } },
    { { 55 },
      { "Stab_HedgeCutter", "Stab_HedgeCutter_Behind", "UB_HoldHedgeCutter", "UB_Miss_HedgeCutter", "UB_Tighten_HedgeCutter",
        "UB_Tighten_HedgeCutter_Behind" } },
    { { 56 }, { "Stab_Pitchfork", "Stab_Pitchfork_Behind", "UB_Hold_Pitchfork", "UB_Tighten_Pitchfork" } },
    { { 201 }, { "Swing_Hammer", "Swing_Hammer_Behind", "UB_Hold_Hammer", "UB_Tighten_Hammer" } },
    { { 202 }, { "Swing_Shovel", "Swing_Shovel_behind", "UB_Hold_Shovel", "UB_Thighten_Shovel" } },
    { { 235 },
      { "Stab_Screwdriver", "Stab_Screwdriver_Behind", "UB_Hold_Screwdriver", "UB_Tighten_Scredriver",
        "UB_Tighten_Screwdriver_Behind" } },
};

static const Blow* BlowOf(int type) {
    for (auto& b : BLOWS)
        for (int t : b.kinds)
            if (t == type) return &b;
    return 0;
}

static bool HasMove(const char* m) {
    char name[80];
    sprintf_s(name, "/CloseCombat/%s", m);
    return ((void*(__fastcall*)(void*, void*, const char*))0x519040)(P[1].geom, 0, name) != 0;
}

static bool CanStrike(int type) {  // has this mission all of it? True for whatever is not one of these things
    const Blow* b = BlowOf(type);
    if (!b) return true;
    if (!P[1].geom) return false;
    for (auto m : b->move) {
        if (!m) break;
        if (!HasMove(m)) return false;
    }
    return true;
}

static bool HasModel(const char* tool, bool list);

static Kinds KitHas(const Kinds& from) {  // those the mission has a model of, and the movements for
    Kinds has;
    for (int t : from) {
        const char* n = ItemName(t);
        if (n && HasModel(n, false) && CanStrike(t)) has.push_back(t);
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

static bool KitLarge(int type) {
    u8* t = TemplateOf(type);
    return t && *(int*)(t + 0x50) == 1;
}

static bool KitPlus();  // packs.h: upgrades for what was drawn
static u8 g_kitList[64 * 0x20];
static int g_kitCount[2];
static u8* g_kitHead;

// GiveDefaultWeapons, the first thing in there: now the list of the profile is complete
static bool LoadExtra();
static void PacksLoad(), PacksHook(), PackOnes(u8* h), PackInto(u8* h, int i), PackGear(u8* h, int i),
    PackSpare(u8* h, int i);  // packs.h
static bool PackWants(int i);
static void __fastcall hDefaults(void* t, void* e);  // menu.h: the game's 0x69D3D0

// Everybody gets at least one of the agency's five weapons (report 208): by lot alone it was every second or third mission
static void KitAgency(bool smg) {
    for (int p = 1; p <= MAXP; p++) {
        Kit& k = g_kit[p];
        if (LoadOwn(k.gun) >= 0 || LoadOwn(k.small_) >= 0 || LoadOwn(k.side) >= 0) continue;
        Kinds can;
        for (int t : LOAD_OWN)
            if ((t != 5 || smg) && !KitHas({ t }).empty()) can.push_back(t);
        if (can.empty()) return;
        const int t = can[KitRand((u32)can.size())];
        (t == 2 ? k.small_ : t == 5 ? k.side : k.gun) = t;
    }
}

static void __fastcall hKitList(u8* gd, void* e) {
    hDefaults(gd, e);
    int i = g_new ? g_n + 1 : 1;
    if (i == 1) {
        g_kitOn = KitWanted();
        if (g_kitOn) {
            memset(g_kit, 0, sizeof g_kit);
            Kinds small_ = KIT_SMALL, gun = KIT_FAR, side, large;
            for (int t : KitAll() ? ALL_SMG : KIT_SMG)
                if (!KitHas({ t }).empty()) (KitLarge(t) ? large : side).push_back(t);
            if (KitAll()) {
                std::vector<Kinds> kinds;
                if (!large.empty()) kinds.push_back(large);
                for (const Kinds* k : { &ALL_RIFLE, &ALL_SHOTGUN, &ALL_SNIPER }) {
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
            Log("random loadout: %d submachine guns fit the holster here, %d are large", (int)side.size(), (int)large.size());
            if (!side.empty())
                KitDeal(side, &Kit::side);
            else
                for (int p = 1; p <= MAXP; p++)  // a second pistol, not the same one
                    for (size_t k = 0; k < small_.size(); k++)
                        if (small_[k] == g_kit[p].small_) g_kit[p].side = small_[(k + 1) % small_.size()];
            if (KitAll()) KitAgency(std::find(side.begin(), side.end(), 5) != side.end());
        }
    }
    u32 at = *(u32*)(gd + 0xA58 + 0x5C0C);
    if (i > MAXP || at > 3) return;
    u8* h = gd + 0xA58 + 0x48 + at * 0x16F0;
    if (i == 1) {
        ArmsForget();
        g_armsOn = g_kitOn ? KitPlus() : LoadExtra();
        if (g_armsOn && !g_kitOn) PacksLoad(), PackOnes(h);
    }
    if (!g_kitOn && !g_armsOn) return;
    int &in = *(int*)(h + 0x2C), &n = *(int*)(h + 0x30);
    if (n < 0 || n > 60) return;
    memcpy(g_kitList, h + 0xDE0, sizeof g_kitList);
    g_kitCount[0] = in, g_kitCount[1] = n;
    g_kitHead = h;
    if (!g_kitOn) {
        if (PackWants(i)) PackInto(h, i);
        PackGear(h, i);
        PackSpare(h, i);
        return;
    }
    for (int want : { g_kit[i].gun, g_kit[i].small_, g_kit[i].side }) {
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
        if (KitGun(t)) it[0x18] = g_kit[i].drawn(t);
        in += it[0x18] != 0;
    }
    Log("random loadout: player %d: %s, %s, %s", i, ItemName(g_kit[i].gun), ItemName(g_kit[i].small_), ItemName(g_kit[i].side));
}

static int g_kitFor;  // who gets his things just now

static bool KitSmall(u8* t, int i) {  // ammo.h, hSize: is it the drawn two-handed weapon of this player?
    static LONG of = -1;
    static u8* his[MAXP + 1];
    if (!g_kitOn) return false;
    if (g_kitFor) i = g_kitFor;
    if (i < 1 || i > MAXP) return false;
    if (of != g_changes || g_kitFor) {
        for (int k = 1; k <= MAXP; k++) his[k] = TemplateOf(g_kit[k].gun);
        of = g_changes;
    }
    return t && t == his[i];
}

static void __fastcall hCaseAdd(void* inv, void*, int type, int more) {
    if (!g_kitOn) ((void(__fastcall*)(void*, void*, int, int))0x617DC0)(inv, 0, type, more);
}

static void* __fastcall hCaseGet(void* inv, void*, int type) {
    return g_kitOn ? 0 : ((void*(__fastcall*)(void*, void*, int))0x6177A0)(inv, 0, type);
}

typedef void(__fastcall* Equip_t)(u8*, void*);
static Equip_t oEquip;  // 0x5FEA50

static void __fastcall hEquip(u8* t, void* e) {
    g_kitHead = 0;
    g_kitFor = g_new ? g_n + 1 : 1;
    oEquip(t, e);
    g_kitFor = 0;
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
        Log("random loadout: player %d has two-handed %d, pistol %d, holstered %d, close range %s %d", i,
            Carried(i, g_kit[i].gun) != 0, Carried(i, g_kit[i].small_) != 0, Carried(i, g_kit[i].side) != 0,
            n ? ItemName(g_kit[i].tool) : "-", n && Carried(i, g_kit[i].tool));
        SwitchTo(was);
    }
}

// what player 1 has from the draw is not shared with the others (saves.h, Share)
static bool KitOwn(const char* name) {
    if (!g_kitOn || !name) return false;
    if (strstr(name, "SuitcaseSniper") || !strncmp(name, "Ammo", 4)) return true;
    for (int t : { g_kit[1].gun, g_kit[1].small_, g_kit[1].side })
        if (!strcmp(name, ItemName(t))) return true;
    return false;
}

// A weapon carried out of a mission goes into the collection (guide: ZLevelLinking::AddAvailableItem(ZItem*), 0x6B08F0); not
// one that was only drawn.
static bool __fastcall hKitBring(void* link, void* e, u8* item, bool upgrades) {
    if (g_kitOn) {
        int t = ((int(__cdecl*)(u8*))0x64CA70)(item);
        for (int i = 1; i <= MAXP; i++)
            if (g_kit[i].drawn(t)) {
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
    ok &= PatchCall(0x5FEE2F, 0x617DC0, (void*)hCaseAdd) && PatchCall(0x5FEE3B, 0x6177A0, (void*)hCaseGet);
    PacksHook();
    Log("random loadout: %s", ok ? "ready" : "code differs");
}
