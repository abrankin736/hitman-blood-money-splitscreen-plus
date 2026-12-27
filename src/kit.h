// Random loadout (wish of the owner, 27 December; option "Random loadout": off, contracts only, always). Every player gets a
// main weapon, a pistol and something for close range of his own. The game itself does the handing out, with bullets and rifle
// cases: ZHitman3::InitializeLevelLinking (0x5FEA50) runs once for each 47 and goes through the suitcase list in the profile.
// Only
// while it runs, the weapons in that list are other ones; the profile keeps what was chosen.
//   main weapon   the same kind for all, so that it is fair: a machine pistol, or the sniper rifle in its case (47's own; the
//                 other three have no case and end up in the weapon crate, run kit1). Long guns that he would carry openly are
//                 left out: guards would shoot at the start.
//   not in        the training mission and Requiem, where the original gives no loadout either (guide: GiveDefaultWeapons)
struct Kit {
    int gun, small_, tool;
};

static Kit g_kit[MAXP + 1];
static bool g_kitOn;

static const int KIT_SMG[] = { 32, 33, 34, 35, 36 }, KIT_FAR[] = { 4 }, KIT_SMALL[] = { 11, 12, 13, 17, 18, 19 },
                 KIT_CLOSE[] = { 40, 41, 42, 43, 44, 48 };

static u32 KitRand(u32 below) {
    static u32 s = Ini("seed", 0) ? Ini("seed", 0) : GetTickCount();
    s = s * 1664525 + 1013904223;
    return (s >> 16) % below;
}

// one after the other from a shuffled list, so that they differ as long as there are enough
static void KitDeal(const int* from, int n, int Kit::*what) {
    int list[12];
    for (int k = 0; k < n; k++) list[k] = from[k];
    for (int k = n - 1; k > 0; k--) {
        int o = KitRand(k + 1), t = list[k];
        list[k] = list[o], list[o] = t;
    }
    for (int i = 1; i <= MAXP; i++) g_kit[i].*what = list[(i - 1) % n];
}

static bool KitWanted() {
    char s[80];
    strcpy_s(s, g_scene);
    _strupr_s(s);
    int how = OptNum(O_KIT);
    return (how == 2 || (how == 1 && Opt(O_CONTRACT))) && strstr(s, "_MAIN") && !strstr(s, "HIDEOUT") && !strstr(s, "\\M00_") &&
           !strstr(s, "\\M13_");
}

static bool KitGun(int type) { return type >= 2 && type <= 36 && type != 8 && type != 9; }

static u8 g_kitList[64 * 0x20];
static int g_kitCount[2];
static u8* g_kitHead;

// GiveDefaultWeapons, the first thing in there: now the list of the profile is complete
static void __fastcall hKitList(u8* gd, void* e) {
    ((void(__fastcall*)(u8*, void*))0x69D3D0)(gd, e);
    int i = g_new ? g_n + 1 : 1;
    if (i == 1) {
        g_kitOn = KitWanted();
        if (g_kitOn) {
            memset(g_kit, 0, sizeof g_kit);
            bool far_ = KitRand(3) == 0;
            KitDeal(far_ ? KIT_FAR : KIT_SMG, far_ ? 1 : 5, &Kit::gun);
            KitDeal(KIT_SMALL, 6, &Kit::small_);
        }
    }
    u32 at = *(u32*)(gd + 0xA58 + 0x5C0C);
    if (!g_kitOn || i > MAXP || at > 3) return;
    u8* h = gd + 0xA58 + 0x48 + at * 0x16F0;
    int &in = *(int*)(h + 0x2C), &n = *(int*)(h + 0x30);
    if (n < 0 || n > 62) return;
    memcpy(g_kitList, h + 0xDE0, sizeof g_kitList);
    g_kitCount[0] = in, g_kitCount[1] = n;
    g_kitHead = h;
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

// Everybody is there (saves.h, SaveBack): the thing for close range, one the mission has a model of (HasModel, contracts.h)
static void KitTools() {
    if (!g_kitOn) return;
    int can[8], n = 0;
    for (int t : KIT_CLOSE)
        if (HasModel(ItemName(t))) can[n++] = t;
    if (n) KitDeal(can, n, &Kit::tool);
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
    if (strstr(name, "ContainerSuitcaseSniper") || strstr(name, "Container_Suitcase_Sniper") || !strncmp(name, "Ammo", 4))
        return true;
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
    Log("random loadout: %s", ok ? "ready" : "code differs");
}
