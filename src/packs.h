// What players 2 to 4 take along, when everybody chooses for himself (option "Own loadout for each player"; owner, 27 December).
// Money, bought weapons and bought parts are shared: they are in the game's profile, and so is what player 1 takes. The choices
// of the others stay beside the mod, one line per profile and player, in loadout.txt:
//     profile|player|kind:parts kind:parts        parts: EUpgradeType, one bit each, hexadecimal
// A player without a line takes what player 1 takes. The handing out is the game's own, see kit.h.
struct Pack {
    bool on;
    int n;

    struct {
        int type;
        u64 mask;
    } it[8];
};

static Pack g_pack[MAXP + 1];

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
    p.on = true, p.n = 0;
    while (p.n < 8) {
        int type = 0, used = 0;
        u64 mask = 0;
        if (sscanf_s(s, " %d:%llx%n", &type, &mask, &used) != 2) break;
        s += used;
        if (KitGun(type)) p.it[p.n].type = type, p.it[p.n++].mask = mask;
    }
}

static void PacksLoad() {
    memset(g_pack, 0, sizeof g_pack);
    char f[MAX_PATH], l[600];
    sprintf_s(f, "%s\\loadout.txt", g_dir);
    const char* who = PackWho();
    size_t n = strlen(who);
    FILE* o = _fsopen(f, "rb", _SH_DENYNO);
    while (o && fgets(l, sizeof l, o))
        if (!strncmp(l, who, n) && l[n] == '|' && l[n + 1] >= '2' && l[n + 1] <= '0' + MAXP && l[n + 2] == '|')
            PackRead(g_pack[l[n + 1] - '0'], l + n + 3);
    if (o) fclose(o);
    sprintf_s(f, "%s\\splitscreen.ini", g_dir);
    for (int i = 2; i <= MAXP; i++) {  // test: arms2=2:3805000200 4:0
        char k[8], v[300] = "";
        sprintf_s(k, "arms%d", i);
        GetPrivateProfileStringA("test", k, "", v, sizeof v, f);
        if (*v) PackRead(g_pack[i], v);
    }
}

static void PacksSave() {
    char f[MAX_PATH], l[600];
    sprintf_s(f, "%s\\loadout.txt", g_dir);
    const char* who = PackWho();
    size_t n = strlen(who);
    std::string all;
    if (FILE* o = _fsopen(f, "rb", _SH_DENYNO)) {
        while (fgets(l, sizeof l, o))
            if (strncmp(l, who, n) || l[n] != '|') all += l;
        fclose(o);
    }
    for (int i = 2; i <= MAXP; i++) {
        Pack& p = g_pack[i];
        if (!p.on) continue;
        sprintf_s(l, "%s|%d|", who, i);
        all += l;
        for (int k = 0; k < p.n; k++) sprintf_s(l, "%s%d:%llx", k ? " " : "", p.it[k].type, p.it[k].mask), all += l;
        all += "\r\n";
    }
    if (FILE* o = _fsopen(f, "wb", _SH_DENYNO)) fwrite(all.data(), 1, all.size(), o), fclose(o);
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
        e[k].fitted = p.it[j].mask & may, e[k].in = true;
    }
    in = 0;
    for (int k = 0; k < n; k++) in += e[k].in;
}

static bool PackWants(int i) { return g_armsOn && i >= 2 && g_pack[i].on; }

static int g_packOne[8], g_packOnes;  // what player 1 has from the loadout: not shared with the others (saves.h, Share)

static void PackOnes(u8* h) {
    g_packOnes = 0;
    for (int k = 0; k < *(int*)(h + 0x30) && g_packOnes < 8; k++)
        if (CaseList(h)[k].in && KitGun(CaseList(h)[k].type)) g_packOne[g_packOnes++] = CaseList(h)[k].type;
}

static bool PackOwn(const char* name) {
    if (!g_armsOn || !name) return false;
    if (strstr(name, "SuitcaseSniper") || !strncmp(name, "Ammo", 4)) return true;
    for (int k = 0; k < g_packOnes; k++)
        if (!strcmp(name, ItemName(g_packOne[k]))) return true;
    return false;
}

// "Start mission" tells the level which models of weapons to bring (guide: GetSuitcaseWeaponPrims, slot 0x74): those of everybody
typedef void(__fastcall* Prims_t)(u8*, void*, int*, u32*);
static Prims_t oPrims;

static void __fastcall hPrims(u8* gd, void* e, int* count, u32* prims) {
    u8* h = PackHead();
    if (!Opt(O_OWNLOAD) || !h || OptNum(O_PLAYERS) < 2 || *(int*)(h + 0x30) > 62) return oPrims(gd, e, count, prims);
    static CaseThing was[64], all[64];
    int in = *(int*)(h + 0x2C), n = *(int*)(h + 0x30), m = n;
    memcpy(was, CaseList(h), sizeof was);
    memcpy(all, was, sizeof all);
    PacksLoad();
    for (int i = 2; i <= MAXP; i++) {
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
