// Weapons with values of their own per player (wish of the owner, 27 December: everybody chooses weapons and fitted upgrades).
// The game keeps one record for each kind of 47's own weapons (guide: ZHM3ItemWeaponCustomTemplate): damage, range, recoil,
// magazine, sights, and the list of what is fitted; every copy of the weapon asks that record. Here every player's weapon has a
// set of those values, and the set of whoever's turn it is lies in the record. A set belongs to the weapon, not to the person:
// a pistol somebody else picks up stays as it was built.
//   the record    +0xA0 kinds of fire, +0xC4 to +0xE2 speed, precision, ranges, damage, impact, time between shots,
//                 +0x16C to +0x178 recoil and scope, +0x19C silencer, +0x1AC to +0x1BD what is fitted, +0x1A0 the list
//   ammunition    +0x74 to +0x83 bullets per magazine and shot, damage near and far; +0xBC goes through
// The list is asked through one function (0x649E70), which gets its answer from the set; the list itself is only put right where
// the game walks through it (fitting the parts, saving).
// Weapons found in missions have such a record too, but guards who carry the same kind use it as well. There set 0 holds the
// original's values, and it lies in the record whenever a guard's script runs or a guard's bullet arrives (OthersTurn).
struct ArmSet {
    bool on;
    u64 mask;  // EUpgradeType, one bit each
    u64 plus;  // steps of our own (plus.h)
    u8 v[0x5C], am[0x14];
};

const int ARMS = 40, ARM_ITEMS = 256;

struct Arm {
    u8* t;
    u32 ref;
    int type, now;  // whose set lies in the record
    bool plain;  // found in a mission: guards have it too
    ArmSet set[MAXP + 1];
};

static Arm g_arm[ARMS];
static int g_armN;
static bool g_armsOn;
static short g_armWho[MAXP + 1][ARMS];  // the set of the weapon he carries

static struct ArmItem {
    u32 ref;
    short set;
} g_armItem[ARM_ITEMS];

static int g_armItems;
static u8* g_fitting;  // the weapon the game is fitting parts to, and which
static u64 g_fitMask;

static u8* ArmAmmo(u8* t) {
    u8* am = (*(u8 * (__fastcall***)(void*, void*, int)) t)[0x2C0 / 4](t, 0, 0);
    return am && (*(u32*)am == 0x797F14 || *(u32*)am == 0x79796C) ? am : 0;  // 47's own, any other
}

static void ArmCopy(u8* t, ArmSet& s, bool out, bool plain = false) {  // out: from the record into the set

    static const struct {
        short at, n;
    } PART[] = { { 0xA0, 4 }, { 0xC4, 0x1F }, { 0x16C, 16 }, { 0x19C, 4 }, { 0x1AC, 0x12 } };

    int k = 0;
    auto one = [&](u8* p, u8* q, int n) { out ? memcpy(q, p, n) : memcpy(p, q, n); };
    for (auto& p : PART) {
        if (!plain || p.at < 0x1AC) one(t + p.at, s.v + k, p.n);  // the last part only 47's own have
        k += p.n;
    }
    if (u8* am = ArmAmmo(t)) {
        one(am + 0x74, s.am, 16);
        if (*(u32*)am == 0x797F14) one(am + 0xBC, s.am + 16, 1);  // the other record is shorter
    }
}

static Arm* ArmOf(void* t) {
    for (int k = 0; k < g_armN; k++)
        if (g_arm[k].t == t) return &g_arm[k];
    return 0;
}

static void ArmLoad(Arm& a, int set) {
    if (set == a.now || !a.set[set].on) return;
    if (a.set[a.now].on) ArmCopy(a.t, a.set[a.now], true, a.plain);  // the kind of fire can be changed while playing
    ArmCopy(a.t, a.set[set], false, a.plain);
    a.now = set;
}

static int ArmSetOf(u8* item) {  // 0: not known
    u32 ref = item ? IdOf(*(u8**)(item + 4)) : 0;
    for (int k = 0; k < g_armItems && ref; k++)
        if (g_armItem[k].ref == ref) return g_armItem[k].set;
    return 0;
}

static void ArmBelongs(u8* item, int set) {
    u32 ref = IdOf(*(u8**)(item + 4));
    int k = 0;
    while (k < g_armItems && g_armItem[k].ref != ref) k++;
    if (k == ARM_ITEMS) return;
    if (k == g_armItems) g_armItems++;
    g_armItem[k].ref = ref, g_armItem[k].set = (short)set;
}

// Which sets he carries. The two of a pair are made anew whenever he takes them in his hands, so they go by the pair in his
// pocket.
static void ArmsLook(int who) {
    for (int k = 0; k < g_armN; k++) {
        Arm& a = g_arm[k];
        int set = 0;
        if (u8* it = (u8*)Carried(who, a.type)) set = ArmSetOf(it);
        if (!set && a.type == 2)
            if (u8* it = (u8*)Carried(who, 3)) set = ArmSetOf(it);
        g_armWho[who][k] = (short)(set ? set : a.plain ? 0 : who);
    }
}

static int g_othersTurn;

static void ArmsUse(int who) {  // SwitchTo: his turn
    if (!g_armsOn || who < 1 || who > g_n) return;
    static LONG seen[MAXP + 1];
    if (g_frame - seen[who] >= 6 || g_frame < seen[who]) seen[who] = g_frame, ArmsLook(who);
    for (int k = 0; k < g_armN; k++) ArmLoad(g_arm[k], g_othersTurn && g_arm[k].plain ? 0 : g_armWho[who][k]);
}

OthersTurn::OthersTurn(bool on) : on(on) {  // scripts.h
    if (!on || g_othersTurn++ || !g_armsOn) return;
    for (int k = 0; k < g_armN; k++)
        if (g_arm[k].plain) ArmLoad(g_arm[k], 0);
}

OthersTurn::~OthersTurn() {
    if (!on || --g_othersTurn || !g_armsOn || g_player < 1 || g_player > MAXP) return;
    for (int k = 0; k < g_armN; k++)
        if (g_arm[k].plain) ArmLoad(g_arm[k], g_armWho[g_player][k]);
}

static void ArmList(Arm& a) {  // the list as the set says
    void* l = *(void**)(a.t + 0x1A0);
    if (a.plain || !l || !a.set[a.now].on) return;
    ((void(__fastcall*)(void*, void*))(*(void***)l)[0xC / 4])(l, 0);
    for (int b = 0; b < 47; b++)
        if (a.set[a.now].mask >> b & 1) ((int(__fastcall*)(void*, void*, int))(*(void***)l)[4 / 4])(l, 0, b);
}

typedef bool(__fastcall* Fitted_t)(u8*, void*, int);
static Fitted_t oFitted;

static bool __fastcall hFitted(u8* t, void* e, int what) {
    Arm* a = g_armsOn ? ArmOf(t) : 0;
    return a && a->set[a->now].on ? a->set[a->now].mask >> (what & 63) & 1 : oFitted(t, e, what);
}

static void __fastcall hFit(u8* w, void* e, int what) {  // the parts of a player's weapon, one after the other
    if (g_fitting != w) g_fitting = w, g_fitMask = 0;
    if (what == 46) return;  // spare magazines (packs.h, PackSpare): nothing to put on the weapon
    g_fitMask |= 1ull << (what & 63);
    ((void(__fastcall*)(u8*, void*, int))0x64A050)(w, e, what);
}

static u64 PackPlus(int i, int type), RandPlus(int i, int type);  // packs.h

// A player's own weapon gets its parts (upgrades.h, hUpgrades). Without "effect" only the visible parts change: a pair is fitted
// three times, but its values count once.
static bool ArmFit(u8* w, u8* t, bool effect, int who) {
    if (!g_armsOn || who < 1 || who > MAXP) return false;
    Arm* a = ArmOf(t);
    if (!a) {
        if (g_armN == ARMS) return false;
        a = &g_arm[g_armN++];
        memset(a, 0, sizeof *a);
        a->t = t, a->ref = IdOf(*(u8**)(t + 4));
        a->type = (*(int(__fastcall***)(void*, void*))t)[0x300 / 4](t, 0);
        a->now = who;
    }
    ArmSet& s = a->set[who];
    if (a->now != who && a->set[a->now].on) ArmCopy(t, a->set[a->now], true);
    bool first = a->now != who || !s.on;
    a->now = who;
    s.on = true, s.mask = g_fitting == w ? g_fitMask : 0;
    if (first || effect) {
        ((void(__fastcall*)(void*, void*))0x649D50)(t, 0);
        if (u8* am = ArmAmmo(t)) memcpy(am + 0x74, am + 0xA8, 16), am[0xBC] = am[0xB8];
    }
    ((void(__fastcall*)(void*, void*, bool))0x64FEA0)(w, 0, effect);  // hApply puts the list right first
    if (effect) {
        s.plus = PlusFits(PackPlus(who, PlusAt(a->type)), a->type, who);
        PlusApply(t, ArmAmmo(t), a->type, s.plus);
    }
    ArmCopy(t, s, true);
    ArmBelongs(w, who);
    // it was made while the record still held the magazine of the player before
    if (first || effect)
        if (u8* am = ArmAmmo(t)) *(int*)(w + 0x94) = *(int*)(am + 0x74);
    for (int i = 1; i <= MAXP; i++) g_armWho[i][a - g_arm] = (short)i;
    u8* am = ArmAmmo(t);
    Log("own weapon of player %d: '%s', parts %llx, effect %d: magazine %d, damage %.1f/%.1f, recoil %.2f, precision %.2f, range %.0f to %.0f m",
        who, GeomName(w), s.mask, effect, am ? *(int*)(am + 0x74) : -1, am ? *(float*)(am + 0x7C) : 0,
        am ? *(float*)(am + 0x80) : 0, *(float*)(t + 0x170), *(float*)(t + 0xC8), *(float*)(t + 0xCC) / 100,
        *(float*)(t + 0xD0) / 100);
    return true;
}

// A weapon found in a mission, which he takes along with steps of ours: called for every weapon he gets at the start (PC
// 0x5FEEB9, guide: ZHitman3::InitializeLevelLinking)
static void ArmPlain(u8* w, int who, bool found = false) {  // found: picked up, it keeps its bullets
    u8* t = g_armsOn && w && who >= 1 && who <= MAXP ? (*(u8 * (__fastcall***)(void*, void*)) w)[0x274 / 4](w, 0) : 0;
    if (!t || *(u32*)t != 0x798F54) return;
    const int type = (*(int(__fastcall***)(void*, void*))t)[0x300 / 4](t, 0);
    u64 want = PlusFits(PackPlus(who, type), type, who);
    if (!want) want = RandPlus(who, type);
    if (!want) return;
    u8* const am = ArmAmmo(t);
    Arm* a = ArmOf(t);
    if (!a) {
        if (g_armN == ARMS) return;
        for (int k = 0; k < g_armN; k++)
            if (am && ArmAmmo(g_arm[k].t) == am)
                Log("own weapon: '%s' shares its ammunition with '%s'", GeomName(t), GeomName(g_arm[k].t));
        a = &g_arm[g_armN++];
        memset(a, 0, sizeof *a);
        a->t = t, a->ref = IdOf(*(u8**)(t + 4)), a->type = type, a->plain = true;
        a->set[0].on = true;
        ArmCopy(t, a->set[0], true, true);
        for (auto& i : g_armWho) i[a - g_arm] = 0;
    }
    ArmLoad(*a, 0);
    PlusApply(t, am, type, want);
    ArmSet& s = a->set[who];
    s.on = true, s.mask = 0, s.plus = want;
    ArmCopy(t, s, true, true);
    a->now = who, g_armWho[who][a - g_arm] = (short)who;
    ArmBelongs(w, who);
    const ArmSet& o = a->set[0];
    if (am && !found) *(int*)(w + 0x94) = *(int*)(am + 0x74);
    Log("own weapon of player %d: '%s' (kind %d, found), steps %llx: magazine %d (%d), damage %.1f (%.1f), precision %.2f (%.2f), "
        "recoil %.2f (%.2f), between shots %.3f (%.3f), range %.0f to %.0f m",
        who, GeomName(w), type, want, am ? *(int*)(am + 0x74) : -1, *(int*)o.am, am ? *(float*)(am + 0x7C) : 0,
        *(float*)(o.am + 8), *(float*)(t + 0xC8), *(float*)(o.v + 8), *(float*)(t + 0x170), *(float*)(o.v + 4 + 0x1F + 4),
        *(float*)(t + 0xDC), *(float*)(o.v + 4 + 0x18), *(float*)(t + 0xCC) / 100, *(float*)(t + 0xD0) / 100);
}

// Randomiser, "Upgrades on guns you find": whoever takes one in his hand for the first time draws steps for it
static void ArmsFound() {
    if (!g_armsOn || !RandBox(O_RPLUSALL)) return;
    static u32 had[MAXP + 1];
    for (int i = 1; i <= g_n; i++) {
        u8* const w = Gone(i) ? 0 : (u8*)InHand(i);
        const u32 ref = w ? RefOf(w) : 0;
        if (ref == had[i]) continue;
        had[i] = ref;
        if (!w || PlusGun(TypeOf(w)) < 0 || ArmSetOf(w)) continue;
        const int was = SwitchTo(i);
        ArmPlain(w, i, true);
        SwitchTo(was);
    }
}

static int __cdecl hTaken(u8* w) {
    ArmPlain(w, g_new ? g_n + 1 : 1);
    return ((int(__cdecl*)(u8*))0x617EB0)(w);
}

typedef void(__fastcall* Apply_t)(u8*, void*, bool);
static Apply_t oApply;

static void __fastcall hApply(u8* w, void* e, bool effect) {  // the pictures of the inventory: the list has to be right
    u8* t = g_armsOn ? (*(u8 * (__fastcall***)(void*, void*)) w)[0x274 / 4](w, 0) : 0;
    if (Arm* a = t ? ArmOf(t) : 0) ArmList(*a);
    oApply(w, e, effect);
}

static void ArmsForget() {
    g_armN = g_armItems = 0;
    g_fitting = 0;
    memset(g_armWho, 0, sizeof g_armWho);
}

// With every save the sets are kept, in memory like everything else of the others (saves.h). The game's own save holds the record
// as it is in player 1's turn.
static struct {
    bool on, alone;  // alone: by one player
    int arms, items;
    Arm arm[ARMS];
    ArmItem item[ARM_ITEMS];
} g_armKept[8];

static void ArmsKeep(int slot) {
    auto& k = g_armKept[slot];
    k.on = g_armsOn, k.alone = g_n < 2;
    if (!g_armsOn) return;
    for (int j = 0; j < g_armN; j++) {
        Arm& a = g_arm[j];
        if (a.set[a.now].on) ArmCopy(a.t, a.set[a.now], true, a.plain);
        if (a.plain) ArmLoad(a, 0);  // the game's own save gets the original's values
        ArmList(a);
    }
    k.arms = g_armN, k.items = g_armItems;
    memcpy(k.arm, g_arm, sizeof g_arm);
    memcpy(k.item, g_armItem, sizeof g_armItem);
}

static void ArmsAgain(int who) {  // his values into the records at once, without waiting for his turn (one player has none)
    ArmsLook(who);
    for (int k = 0; k < g_armN; k++) ArmLoad(g_arm[k], g_armWho[who][k]);
}

// A save made by one player and loaded by several: the others have just been given their weapons, player 1's come on top.
static void ArmsBackAlone(int slot) {
    auto& k = g_armKept[slot];
    int n = 0;
    for (int j = 0; j < k.arms; j++) {
        Arm& was = k.arm[j];
        u8* t = GeomOf(was.ref);
        if (!t || *(u32*)t != (was.plain ? 0x798F54 : 0x79930C)) continue;
        Arm* a = ArmOf(t);
        if (!a) {
            if (g_armN == ARMS) break;
            a = &g_arm[g_armN++];
            *a = was, a->t = t;
            if (a->plain) ArmCopy(t, a->set[0], false, true), a->now = 0;
            for (int i = 1; i <= MAXP; i++) g_armWho[i][a - g_arm] = (short)(a->plain ? 0 : i);
        } else
            a->set[1] = was.set[1];
        n++;
    }
    for (int j = 0; j < k.items; j++)
        if (u8* it = GeomOf(k.item[j].ref)) ArmBelongs(it, k.item[j].set);
    Log("load: own weapons of a save made alone: %d of %d kinds are back", n, k.arms);
}

static void ArmsBack(int slot) {
    auto& k = g_armKept[slot];
    if (g_n > 1 && k.alone) {
        if (k.on) ArmsBackAlone(slot);
        return;
    }
    ArmsForget();
    g_armsOn = k.on;
    if (!k.on) return;
    for (int j = 0; j < k.arms; j++) {
        u8* t = GeomOf(k.arm[j].ref);
        if (!t || *(u32*)t != (k.arm[j].plain ? 0x798F54 : 0x79930C)) continue;
        g_arm[g_armN] = k.arm[j];
        if (k.arm[j].plain) ArmCopy(t, g_arm[g_armN].set[0], false, true), g_arm[g_armN].now = 0;
        g_arm[g_armN++].t = t;
    }
    memcpy(g_armItem, k.item, sizeof g_armItem);
    g_armItems = k.items;
    for (int i = 1; i <= MAXP; i++)
        for (int j = 0; j < g_armN; j++) g_armWho[i][j] = (short)(g_arm[j].plain ? 0 : i);
    Log("load: own weapons: %d of %d kinds are back", g_armN, k.arms);
}

static void GearSay();  // packs.h

static void ArmsSay() {  // test step "arms": what every player's weapons can do in his turn
    for (int i = 1; i <= g_n; i++) {
        int was = SwitchTo(i);
        ArmsLook(i);
        ArmsUse(i);
        for (int k = 0; k < g_armN; k++) {
            Arm& a = g_arm[k];
            u8 *am = ArmAmmo(a.t), *it = (u8*)Carried(i, a.type);
            char parts[200] = "";
            for (int b = 1; b < 47; b++)
                if (((bool(__fastcall*)(void*, void*, int))0x649E70)(a.t, 0, b)) sprintf_s(parts + strlen(parts), 8, " %d", b);
            int spare = -1;  // guide: ZHitman3::GetInventoryAmmo
            if (void* kind = it ? (*(void*(__fastcall***)(void*, void*))it)[0x2BC / 4](it, 0) : am)
                if (u8* box = ((u8 * (__fastcall*)(void*, void*, void*))0x5F7400)(P[i].geom, 0, kind))
                    spare = *(int*)(box + 0x84);
            Log("play: p%d %s '%s' (kind %d), set %d: magazine %d, damage %.2f/%.2f, recoil %.2f, precision %.2f, impact %.2f, range %.0f/%.0f, "
                "between shots %.3f, parts%s; "
                "%d in the magazine, %d spare",
                i, it ? "has" : "without", GeomName(a.t), a.type, a.now, am ? *(int*)(am + 0x74) : -1,
                am ? *(float*)(am + 0x7C) : 0, am ? *(float*)(am + 0x80) : 0, *(float*)(a.t + 0x170), *(float*)(a.t + 0xC8),
                *(float*)(a.t + 0xD8), *(float*)(a.t + 0xCC), *(float*)(a.t + 0xD0), *(float*)(a.t + 0xDC), parts,
                it ? *(int*)(it + 0x94) : -1, spare);
        }
        SwitchTo(was);
    }
    GearSay();
}

// "Quick hands": 47's reload goes by the time since it began (guide: ZActionReloadItem::Update, PC 0x5206F0; start +0x30, time in
// the round that is being loaded +0x34, where in the animation such a round begins +0x38), so the time is moved on a little
typedef bool(__fastcall* Reload_t)(u8*, void*);
static Reload_t oReload;

static bool __fastcall hReload(u8* a, void* e) {
    u8* hand = *(u8**)(a + 0xC);
    u8* w = g_armsOn && hand ? (*(u8 * (__fastcall***)(void*, void*)) hand)[0xC / 4](hand, 0) : 0;
    u8* t = w ? (*(u8 * (__fastcall***)(void*, void*)) w)[0x274 / 4](w, 0) : 0;
    Arm* m = t ? ArmOf(t) : 0;
    const int step = m && m->set[m->now].on ? PlusStep(m->set[m->now].plus, PLUS_HANDS) : 0;
    if (step) {
        u8* sys = Sys();
        const float now = *(int*)(sys + 0x48) * *(float*)0x756108,
                    more = *(float*)(sys + 0x50) * PLUS[PLUS_HANDS].pct[step - 1] / 100;
        float *begin = (float*)(a + 0x30), single = *(float*)(a + 0x38);
        if (single != 0 && now - *begin >= single)
            *(float*)(a + 0x34) += more;
        else
            *begin -= more;
    }
    static int say = -1;  // test: how long a reload takes
    if (say < 0) say = Ini("reloadlog", 0);
    if (!say) return oReload(a, e);

    static struct {
        u8* a;
        DWORD from, last;
    } seen[8];

    const DWORD t0 = GetTickCount();
    bool r = oReload(a, e);
    int k = 0;
    while (k < 7 && seen[k].a != a && seen[k].a) k++;
    auto& x = seen[k];
    if (x.a != a || t0 - x.last > 300) {
        x = { a, t0, t0 };
        Log("play: p%d reloads '%s', quick hands %d", g_player, w ? GeomName(w) : "?", step);
    }
    x.last = t0;
    if (!r) {
        Log("play: reload over after %.2f s", (t0 - x.from) / 1000.0f);
        x.a = 0;
    }
    return r;
}

static void ArmsHook() {
    static const u8 fitted[] = { 0x83, 0xEC, 0x0C, 0x56, 0x8B, 0xF1 }, apply[] = { 0x56, 0x8B, 0xF1, 0x8B, 0x06, 0x57 };
    bool ok = Detour(0x649E70, fitted, 6, (void*)hFitted, (void**)&oFitted) &&
              Detour(0x64FEA0, apply, 6, (void*)hApply, (void**)&oApply) && PatchCall(0x5FED97, 0x64A050, (void*)hFit);
    ok &= PatchCall(0x5FEEB9, 0x617EB0, (void*)hTaken);
    if (!ok) Log("own weapons: code differs");
    void** reload = (void**)(0x7926D4 + 4 * 4);
    if ((u32)*reload == 0x5206F0) oReload = (Reload_t)PatchSlot(reload, hReload);
}
