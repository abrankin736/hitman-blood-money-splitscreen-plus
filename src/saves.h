// Saving and loading with several players. A save (guide: ZEngineDataBase::SaveGame) is a list of all objects, a list of all
// their events and what every group contains. Loading makes objects that are not
// in the mission file anew, but empty; an extra player's tie then crashes the game (0x57FE01, run load3). So the extra players
// are left out: a save made by four players is an ordinary save of one. What they had is
// kept here, per slot, and given back after loading. In memory only: the game itself throws a mission's saves away when it is
// left (guide: ZHM3SaveBase, m_bKeepSave).
static void BundlesStart(int from), BundlesKeep(int slot);
static u8* g_more[160];
static int g_moreN;  // bundles.h

// kind 1 ammunition, 2 weapon, 0 other; tmpl: the item's template in the mission (the same object after loading); real: the item
// itself, if it is one of the mission's own
static int ArmSetOf(u8* item);
static void ArmBelongs(u8* item, int set), ArmsKeep(int slot), ArmsBack(int slot), ArmsAgain(int who);  // arms.h

struct Owned {
    u32 tmpl;
    int kind, ammo, mag;
    bool chamber, hand;
    short set;  // whose own weapon it is (arms.h)
    u32 real;
};

// what is kept of a player with each save
struct Kept {
    u32 ref[6];  // his number in the level, and those he had before earlier loads
    bool on, both, dead;
    int left, right;
    float grp[12], own[12], health;
    Owned item[60];
    int items;
    u32 suit, hat[6];
    char hats;
    bool bloody;
    u32 syringe[3];
    int bombs;

    struct {
        u32 kind;
        float at[3];
    } bomb[3];
};

static Kept g_kept[8][MAXP + 1];
static int g_slot = -1;  // slot in use
static LONG g_loadFor;

// Both lists are tables with a use counter per place (guide: ZFixedSizeMemoryManagerBase: +4 size of a place, +8 places, +0xC
// data, +0x10 counters); a place whose counter is negative is free and is not saved.
struct Table {
    u32 x, step, n;
    u8* data;
    short* id;
};

static Table* Geoms() { return *(Table**)(*(u8**)0x8B90C0 + 0xC); }

static Table* EventsTable() { return *(Table**)(*(u8**)0x8B90B8 + 4); }

// everything that is changed for the moment of saving, put back in reverse order
struct Undo {
    void* at;
    u32 was;
    int size;
};

static Undo g_undo[9000];
static int g_nUndo;

static void Change(void* at, u32 v, int size) {
    if (g_nUndo >= 9000) return;
    Undo& u = g_undo[g_nUndo++];
    u.at = at;
    u.size = size;
    u.was = size == 2 ? *(unsigned short*)at : *(u32*)at;
    if (size == 2)
        *(unsigned short*)at = (unsigned short)v;
    else
        *(u32*)at = v;
}

static void ShowOthers() {
    while (g_nUndo) {
        Undo& u = g_undo[--g_nUndo];
        if (u.size == 2)
            *(unsigned short*)u.at = (unsigned short)u.was;
        else
            *(u32*)u.at = u.was;
    }
}

static u8 g_out[65536];

static u32 Place(Table* g, void* b) {
    u32 d = (u32)b - (u32)g->data;
    return (u8*)b >= g->data && d % 112 == 0 && d / 112 < g->n ? d / 112 : ~0u;
}

// A carried item is not part of his group; it names its owner (guide: ZItem, m_rItemTemplate +0x50, m_rItemOwner +0x58). Class
// test as in the guide (IsGeomType): kind and mask of ZItem are at 0x99A950.
static bool IsItem(u8* o) {
    return o && Readable(o, 0x60) &&
           (((u32(__fastcall*)(void*, void*))(*(void***)o)[0x34 / 4])(o, 0) & *(u32*)0x99A954) == *(u32*)0x99A950;
}

static int OwnedBy(u32 ref) {
    for (int i = 1; i <= g_n; i++)
        if (ref && ref == P[i].ref) return i;
    return 0;
}

template<class F> static void EachItem(F f) {
    Table* g = Geoms();
    if (!g || g->step != 112) return;
    for (u32 k = 0; k < g->n; k++) {
        if (g->id[k] < 0) continue;
        u8* b = g->data + k * 112;
        u8* o = *(u8**)(b + 0x60);
        if (IsItem(o))
            if (int who = OwnedBy(*(u32*)(o + 0x58))) f(b, o, who);
    }
}

// Things that belong to the mission itself (the case with the diamonds, a guard's gun): the mission knows them by their number.
// Left out of the save they were deleted when it was loaded, and the player got a new one the mission does not know: "Escape" in
// M10 would then have crashed (0x6C3D8B, audit of 25 December).
// So they stay in the save, without an owner for that moment, and afterwards that very object goes back to the player. Which
// ones: noted before the extra players are made. missionitems=0: as before.
static short g_missionId[65536];

static void MissionItems() {
    memset(g_missionId, -1, sizeof g_missionId);
    Table* g = Geoms();
    if (!g || g->step != 112) return;
    int n = 0;
    const u32 one = *(u32*)(GameData() + 0xA44); /* P[1].ref is not filled in yet */
    for (u32 k = 0; k < g->n && k < 65536; k++) {
        if (g->id[k] < 0) continue;
        u8* o = *(u8**)(g->data + k * 112 + 0x60);
        if (!IsItem(o) || (one && *(u32*)(o + 0x58) == one)) continue;
        g_missionId[k] = g->id[k];
        n++;
    }
    Log("save: %d things belong to the mission", n);
}

static bool OfMission(u8* o) {
    Table* g = Geoms();
    u32 k = g ? Place(g, *(u8**)(o + 4)) : ~0u;
    return k < 65536 && g->id[k] >= 0 && g->id[k] == g_missionId[k];
}

static bool LeaveOut(Table* g, u8* b, int& geoms) {  // an object with everything in it
    u32 k = Place(g, b);
    if (k == ~0u || g->id[k] < 0) return false;
    if (g_out[k]) return true;
    u8* o = *(u8**)(b + 0x60);
    typedef void(__fastcall * Next_t)(void*, void*, u8**);
    g_out[k] = 1;
    geoms++;
    for (u8* it = *(u8**)(o + 4); it; (*(Next_t**)o)[0x80 / 4](o, 0, &it)) {
        u32 q = Place(g, it);
        if (q != ~0u && !g_out[q]) g_out[q] = 1, geoms++;
    }
    // out of the list of his parent: the neighbours (+0x5C previous, +0x5E next, as numbers) and the parent's first and last
    // (+0x3C, +0x40)
    u8* pb = *(u8**)(b + 0x50);
    u8* top = pb ? *(u8**)(pb + 0x60) : 0;
    if (!top) return false;
    unsigned short prev = *(unsigned short*)(b + 0x5C), next = *(unsigned short*)(b + 0x5E);
    u8 *pr = 0, *nx = next ? g->data + (next - 1) * 112 : 0;
    if (*(u8**)(top + 0x3C) != b) {
        typedef u8*(__fastcall * N_t)(u8*, void*);
        int n = 0;
        for (pr = *(u8**)(top + 0x3C); pr && ((N_t)0x431830)(pr, 0) != b && n++ < 100000;) pr = ((N_t)0x431830)(pr, 0);
        if (!pr) return false;
    }
    if (pr)
        Change(pr + 0x5E, next, 2);
    else
        Change(top + 0x3C, (u32)nx, 4);
    if (nx) Change(nx + 0x5C, prev, 2);
    if (*(u8**)(top + 0x40) == b) Change(top + 0x40, (u32)pr, 4);
    return true;
}

static bool HideOthers() {
    Table *g = Geoms(), *ev = EventsTable();
    g_nUndo = 0;
    memset(g_out, 0, sizeof g_out);
    if (!g || !ev || g->step != 112 || g->n > sizeof g_out) {
        Log("save: the tables look different");
        return false;
    }
    int geoms = 0, events = 0, items = 0;
    for (int i = 2; i <= g_n; i++)
        if (!LeaveOut(g, *(u8**)(P[i].grp + 4), geoms)) Log("save: player %d's group could not be taken out", i);
    int stay = 0;
    EachItem([&](u8* b, u8* o, int who) {
        if (who > 1) {
            u32 at = Place(g, b);
            if (at != ~0u && !g_out[at] && OfMission(o)) {
                bool in = false;
                for (u8* up = *(u8**)(b + 0x50); up && Readable(up, 112) && !in; up = *(u8**)(up + 0x50)) {
                    u32 q = Place(g, up);
                    if (q == ~0u) break;
                    in = g_out[q] != 0;
                }
                Log("save: '%s' of the mission, player %d's: %s", GeomName(o), who,
                    in ? "part of him, left out" : "stays in, without an owner");
                if (!in) {
                    Change(o + 0x58, 0, 4);
                    stay++;
                    return;
                }
            }
            items++;
            if (!LeaveOut(g, b, geoms)) Log("save: '%s' of player %d could not be taken out", GeomName(o), who);
        }
    });
    // clothes on the floor
    for (int j = 0; j < g_moreN; j++)
        if (!LeaveOut(g, *(u8**)(g_more[j] + 4), geoms)) Log("save: an added bundle could not be taken out");
    for (u32 k = 0; k < ev->n; k++) {
        if (ev->id[k] < 0) continue;
        u8* e = *(u8**)(ev->data + k * ev->step);
        u8* o = e ? *(u8**)(e + 0x24) : 0;
        u8* b = o && Readable(o, 8) ? *(u8**)(o + 4) : 0;
        u32 q = Place(g, b);
        if (q != ~0u && g_out[q]) {
            Change(&ev->id[k], (u32)~ev->id[k], 2);
            events++;
        }
    }
    for (u32 k = 0; k < g->n; k++)
        if (g_out[k] && g->id[k] >= 0) Change(&g->id[k], (u32)~g->id[k], 2);
    Log("save: %d objects (%d carried items) and %d events of the other players left out, %d things of the mission stay in",
        geoms, items, events, stay);
    return true;
}

static void Belongings(const char* when) {
    for (int i = 1; i <= g_n; i++) {
        char t[600] = "";
        const char* names[60];
        int count[60], n = 0;
        EachItem([&](u8* b, u8* o, int who) {
            if (who != i) return;
            const char* c = GeomName(o);
            int k = 0;
            while (k < n && strcmp(names[k], c)) k++;
            if (k == n) {
                if (n >= 60) return;
                names[n] = c;
                count[n++] = 0;
            }
            count[k]++;
        });
        for (int k = 0; k < n && strlen(t) < 540; k++)
            sprintf_s(t + strlen(t), sizeof t - strlen(t), count[k] > 1 ? " %.40s x%d" : " %.40s", names[k], count[k]);
        Log("%s: player %d has%s", when, i, t);
    }
}

// table: address of slot 0x38 in the class's function table
static bool IsKind(u8* o, u32 table) {
    u32 id = 0, mask = 0;
    ((void(__fastcall*)(void*, void*, u32*, u32*)) * (void**)table)(0, 0, &id, &mask);
    return (((u32(__fastcall*)(void*, void*))(*(void***)o)[0x34 / 4])(o, 0) & mask) == id;
}

static void* InventoryOf(int i) {
    return ((void*(__fastcall*)(void*, void*, void*))(*(u32**)P[i].geom)[0x100 / 4])(P[i].geom, 0, (void*)0x78945C);
}

// What he carries. A pair of pistols is one item, "Custom_Pistol_PICKUP"; the two in his hands are made from it (guide:
// ZHitman3::IsDualWeapon, DualWeaponsEquip), so they are not items of their own.
static void Things(int i, Kept& k) {
    void* h = InHand(i);
    u8* p = P[i].geom;
    auto held = [&](int slot) { return (*(u8 * (__fastcall***)(void*, void*)) p)[slot / 4](p, 0); };
    u8 *right = held(0x4CC), *left = held(0x4C8);
    bool pair = false;
    k.items = 0;
    k.both = false;
    EachItem([&](u8* b, u8* o, int who) {
        if (who != i || k.items >= 60) return;
        bool gun = IsKind(o, 0x771B64 + 0x38);
        if (gun && ((bool(__fastcall*)(void*, void*, void*))0x5EBD30)(p, 0, o)) {
            if (o == right) k.right = *(int*)(o + 0x94);
            if (o == left) k.left = *(int*)(o + 0x94);
            return;
        }
        if (gun && strstr(GeomName(o), "_PICKUP")) pair = true;
        Owned& w = k.item[k.items++];
        memset(&w, 0, sizeof w);
        w.tmpl = *(u32*)(o + 0x50);
        w.real = OfMission(o) ? IdOf(b) : 0;
        w.hand = o == h;
        if (IsKind(o, 0x771EA4 + 0x38))
            w.kind = 1, w.ammo = *(int*)(o + 0x84);
        else if (gun)
            w.kind = 2, w.mag = *(int*)(o + 0x94), w.chamber = o[0x98] != 0, w.set = (short)ArmSetOf(o);
    });
    auto one = [&](u8* o) {
        return o && Readable(o, 0x9C) && IsKind(o, 0x771B64 + 0x38) &&
               ((bool(__fastcall*)(void*, void*, void*))0x5EBD30)(p, 0, o);
    };
    k.both = pair && one(right) && one(left);
}

// his turn, references unlocked. The ammunition last, so that its number stays as it was; then the pair is taken in both hands
static int Hand(int i, Kept& k) {
    u8* p = P[i].geom;
    void* inv = InventoryOf(i);
    int given = 0;
    u8 *pair = 0, *ammo[60] = {};
    if (!inv) return 0;
    for (int pass = 1; pass <= 2; pass++)
        for (int j = 0; j < k.items; j++) {
            Owned& w = k.item[j];
            if ((w.kind == 1) != (pass == 2) || !GeomOf(w.tmpl)) continue;
            u8* it = w.real ? GeomOf(w.real) : 0;
            if (it && (!IsItem(it) || *(u32*)(it + 0x50) != w.tmpl || *(u32*)(it + 0x58))) it = 0;
            if (w.real)
                Log("load: player %d: '%s' of the mission %s", i, GeomName(GeomOf(w.tmpl)),
                    it ? "is his again" : "is not there, he gets a new one");
            u8* o = ((u8 * (__fastcall*)(void*, void*, u32))0x5C4C00)(inv, 0, it ? w.real : w.tmpl);
            if (!o) continue;
            given++;
            // ForceRHandItem
            if (w.kind == 1) *(int*)(o + 0x84) = w.ammo, ammo[j] = o;
            if (w.kind == 2) *(int*)(o + 0x94) = w.mag, o[0x98] = w.chamber;
            if (w.set) ArmBelongs(o, w.set);
            if (w.hand) (*(void(__fastcall***)(void*, void*, void*, int))p)[0x510 / 4](p, 0, o, 0);
            if (w.kind == 2 && strstr(GeomName(o), "_PICKUP")) pair = o;
        }
    if (k.both && pair) ((bool(__fastcall*)(void*, void*, u32, bool, bool))0x604270)(p, 0, IdOf(*(u8**)(pair + 4)), false, true);
    // the function shares the bullets out by what this player last had in each hand, which a new one has not: set them as they
    // were
    if (k.both && pair) {
        u8* o[2] = { (*(u8 * (__fastcall***)(void*, void*)) p)[0x4CC / 4](p, 0),
                     (*(u8 * (__fastcall***)(void*, void*)) p)[0x4C8 / 4](p, 0) };
        if (o[0] && o[1]) {
            *(int*)(o[0] + 0x94) = k.right;
            *(int*)(o[1] + 0x94) = k.left;
            for (int j = 0; j < k.items; j++)
                if (ammo[j]) *(int*)(ammo[j] + 0x84) = k.item[j].ammo;
            for (int j = 0; j < k.items; j++)
                if (k.item[j].kind == 2 && k.item[j].tmpl == *(u32*)(pair + 0x50)) *(int*)(pair + 0x94) = k.item[j].mag;
        }
    }
    // his display shows what he holds (guide: ZHM3OSD::ActionGetItem; the kind from the template, GetHM3ItemType)
    for (int j = 0; j < k.items; j++) {
        Owned& w = k.item[j];
        u8* t = GeomOf(w.tmpl);
        if (w.kind == 2 && t && Osd() && (w.hand || (k.both && pair && w.tmpl == *(u32*)(pair + 0x50))))
            ((void(__fastcall*)(void*, void*, int))0x660470)(Osd(), 0, (*(int(__fastcall***)(void*, void*))t)[0x300 / 4](t, 0));
    }
    return given;
}

// The game hands the weapons a mission starts with to player 1 only (guide: PostInit2, m_BeginningItems). Whatever he has more of
// than another player, that player gets too.
static bool KitOwn(const char* name), PackOwn(const char* name);  // kit.h, packs.h

static void Share(int i) {
    static Kept one, his;
    Things(1, one);
    Things(i, his);
    int n = 0;
    for (int j = 0; j < one.items; j++) {
        int need = 0, has = 0;
        for (int q = 0; q <= j; q++) need += one.item[q].tmpl == one.item[j].tmpl;
        for (int q = 0; q < his.items; q++) has += his.item[q].tmpl == one.item[j].tmpl;
        if (has < need && !KitOwn(GeomName(GeomOf(one.item[j].tmpl))) && !PackOwn(GeomName(GeomOf(one.item[j].tmpl))))
            one.item[n] = one.item[j], one.item[n++].real = 0;
    }
    one.items = n;
    if (!n) return;
    int was = SwitchTo(i);
    u8* sys = Sys();
    bool locked = sys[0x953] != 0;
    if (locked) ((void(__fastcall*)(void*, void*))(*(void***)sys)[0xC / 4])(sys, 0);
    int given = Hand(i, one);
    if (locked) ((void(__fastcall*)(void*, void*))(*(void***)sys)[0x8 / 4])(sys, 0);
    SwitchTo(was);
    Log("player %d gets %d of %d things that only player 1 had", i, given, n);
}

// the statistics per player at the time of each save
static struct {
    bool on;
    int stat[MAXP + 1][S_N], total[S_N];
} g_statKept[8];

// The remote bombs he has put down (47 +0x12B8 how many, +0x12BC three of them, see bombs.h). The bombs themselves are in the
// game's save, player 1's list as well (guide: hm3properties, m_PlantedBombs); a list of the others is not, and as copies of
// player 1 they would come back with his.
static void BombsKeep(int i, Kept& k) {
    u32* n = (u32*)(P[i].geom + 0x12B8);
    k.bombs = 0;
    if (*n > 3) return;
    for (u32 j = 0; j < *n; j++) {
        u8* b = ((u8**)(n + 1))[j];
        if (!b || !Readable(b, 0x160)) continue;
        auto& x = k.bomb[k.bombs++];
        x.kind = *(u32*)b;
        WorldPos(b, x.at);
        Log("save: a bomb of player %d lies at %.0f %.0f %.0f", i, x.at[0], x.at[1], x.at[2]);
    }
}

static void BombsBack(int i, const Kept* k) {  // k 0: he has none
    u32* n = (u32*)(P[i].geom + 0x12B8);
    if (*n) Log("load: player %d had %u bombs of player 1 in his list", i, *n);
    *n = 0;
    Table* g = Geoms();
    if (!k || !g || g->step != 112) return;
    for (int j = 0; j < k->bombs && *n < 3; j++) {
        u8* best = 0;
        float least = 200;
        for (u32 q = 0; q < g->n; q++) {
            if (g->id[q] < 0) continue;
            u8* o = *(u8**)(g->data + q * 112 + 0x60);
            if (!o || !Readable(o, 0x160) || WordAt(o) != k->bomb[j].kind || OwnedBy(*(u32*)(o + 0x58))) continue;
            bool had = false;
            for (u32 m = 0; m < *n; m++) had |= ((u8**)(n + 1))[m] == o;
            if (had) continue;
            float w[3];
            WorldPos(o, w);
            float d = sqrtf((w[0] - k->bomb[j].at[0]) * (w[0] - k->bomb[j].at[0]) +
                            (w[1] - k->bomb[j].at[1]) * (w[1] - k->bomb[j].at[1]) +
                            (w[2] - k->bomb[j].at[2]) * (w[2] - k->bomb[j].at[2]));
            if (d < least) {
                least = d;
                best = o;
            }
        }
        if (best) ((u8**)(n + 1))[(*n)++] = best;
        Log("load: a bomb of player %d %s (%.0f away)", i, best ? "is his again" : "was not found", least);
    }
}

// left.h
static void DeedsKeep(int slot), DeedsStart(int slot), SleepKeep(int slot), SleepStart(int slot), LevelKeep(int slot),
    LevelBack(int slot);

// Players 2 to 4 are made anew after loading and get new numbers. Scripts of the mission come back out of the save and still
// know the old one: the guard at the helicopter in M02 asked whether he sees it, and the game crashed (key_lot, 31 December).
// So an old number leads to the same player again, in the one function that turns numbers into things (guide: ZGEOM from a ref).
// oldrefs=0: as before.
static u32 g_oldRef[MAXP + 1][6];

typedef u8*(__cdecl* ByRef_t)(u32);
static ByRef_t oByRef;

static u8* __cdecl hByRef(u32 ref) {
    u8* g = oByRef(ref);
    if (g || !ref) return g;
    for (int i = 2; i <= g_n; i++)
        for (u32 old : g_oldRef[i])
            if (old == ref && P[i].geom) {
                static u32 said[MAXP + 1];
                if (said[i] != ref) said[i] = ref, Log("load: %x is asked for: player %d, now %x", ref, i, RefOf(P[i].geom));
                return P[i].geom;
            }
    return 0;
}

static void OldRefsForget() { memset(g_oldRef, 0, sizeof g_oldRef); }

static void OldRefs(int i, const u32* was) { memcpy(g_oldRef[i], was, sizeof g_oldRef[i]); }

static void Keep(int slot) {
    if (slot < 0 || slot >= 8) return;
    for (int i = 1; i <= MAXP; i++) memset(&g_kept[slot][i], 0, sizeof(Kept));
    CountFor(0, 0);
    g_statKept[slot].on = true;
    memcpy(g_statKept[slot].stat, g_stat, sizeof g_stat);
    memcpy(g_statKept[slot].total, g_statTotal, sizeof g_statTotal);
    DeedsKeep(slot);
    SleepKeep(slot);
    LevelKeep(slot);
    ArmsKeep(slot);
    for (int i = 2; i <= g_n; i++) {
        Kept& k = g_kept[slot][i];
        u8* p = P[i].geom;
        k.on = true;
        k.ref[0] = RefOf(p);
        for (int c = 1, n = 0; n < 6 && c < 6; n++)
            if (g_oldRef[i][n] && g_oldRef[i][n] != k.ref[0]) k.ref[c++] = g_oldRef[i][n];
        GetXf(P[i].grp, k.grp, k.grp + 9);
        ((GetXf_t)0x4E5370)(p, 0, k.own, k.own + 9);
        if (const float* a = Stood(i)) {
            float w[3];
            WorldPos(p, w);
            for (int c = 0; c < 3; c++) k.grp[9 + c] += a[c] - w[c];
            Log("save: player %d is climbing (state %d): kept where he last stood", i, State(p));
        }
        // guide: m_aAccessoryGeoms, m_iNumAccessoryGeoms, m_bBloodyDress
        k.health = *(float*)(p + 0xFA4);
        k.dead = Gone(i);
        u8* s = *(u8**)(p + 0xFD0);
        k.suit = s && Readable(s, 8) ? IdOf(*(u8**)(s + 4)) : 0;
        k.hats = max(0, min(3, *(char*)(p + 0xFF4)));
        memcpy(k.hat, p + 0xFDC, sizeof k.hat);
        k.bloody = p[0x1344] != 0;
        SyringesKeep(i, k.syringe);
        void* h = InHand(i);
        Things(i, k);
        BombsKeep(i, k);
        Log("save: slot %d, player %d at %.0f %.0f %.0f, health %.0f, wears '%s', %d accessories, in his hand '%s', %d things",
            slot, i, k.grp[9], k.grp[10], k.grp[11], k.health, Suit(i), k.hats, h ? GeomName((u8*)h) : "nothing", k.items);
    }
}

// A save counts for the level that comes with it, the very next one. It stayed noted when it was loaded with one player, and a
// later start with four got the places and things of that old save.
static void LoadOver() {
    if (g_load >= 0 && g_changes != g_loadFor) {
        Log("load: slot %d was for another level (%ld, now %ld), left alone", g_load, g_loadFor, g_changes);
        g_load = -1;
    }
}

static bool KeptPlace(int who, float* m, float* pos, float* own) {
    LoadOver();
    if (g_load < 0 || g_load >= 8 || !g_kept[g_load][who].on) return false;
    Kept& k = g_kept[g_load][who];
    memcpy(m, k.grp, 36);
    memcpy(pos, k.grp + 9, 12);
    memcpy(own, k.own, 48);
    return true;
}

// guide: ZHitman3::ChangeIntoNewClothes
static void Dress(int i, u32 suit, bool bloody, u32* hat, int hats) {
    ((void(__fastcall*)(void*, void*, void*, void*, int, void*, int))0x5F62B0)(P[i].geom, 0, GeomOf(suit), 0, bloody, hat, hats);
}

static void GiveBack(int i, Kept& k) {
    int was = SwitchTo(i);
    OldRefs(i, k.ref);
    u8* p = P[i].geom;
    *(float*)(p + 0xFA4) = max(1.0f, k.health);
    SyringesBack(k.syringe);
    u8* sys = Sys();
    bool locked = sys[0x953] != 0;
    if (locked) ((void(__fastcall*)(void*, void*))(*(void***)sys)[0xC / 4])(sys, 0);
    // Clothes. He was copied from player 1, whose hat must not be taken off through him.
    p[0xFF4] = 0;
    u8* s = *(u8**)(p + 0xFD0);
    u32 now = s && Readable(s, 8) ? IdOf(*(u8**)(s + 4)) : 0;
    if (GeomOf(k.suit) && (now != k.suit || k.hats || k.bloody != (p[0x1344] != 0))) Dress(i, k.suit, k.bloody, k.hat, k.hats);
    // guide: CInventory::RemoveAll, AddItem (makes the item when it is handed a template)
    void* inv = InventoryOf(i);
    int given = 0;
    if (inv) {
        u32 mine[80];
        int n = 0;
        EachItem([&](u8* b, u8* o, int who) {
            if (who == i && n < 80) mine[n++] = IdOf(b);
        });
        for (int j = 0; j < n; j++) {
            u8* o = GeomOf(mine[j]);
            if (!o) continue;
            ((void(__fastcall*)(void*, void*, u32))0x5C4F80)(inv, 0, mine[j]);
            (*(void(__fastcall***)(void*, void*))o)[0x298 / 4](o, 0);
        }
        given = Hand(i, k);
    }
    if (locked) ((void(__fastcall*)(void*, void*))(*(void***)sys)[0x8 / 4])(sys, 0);
    float x[12];
    GetXf(P[i].grp, x, x + 9);
    void* h = InHand(i);
    // dead when it was saved ("mission fails: if everyone dies"): he came back standing, with no health, neither alive nor dead
    Log("load: player %d is back at %.0f %.0f %.0f, health %.0f, wears '%s', %d accessories, in his hand '%s', %d of %d things, "
        "syringes %u %u %u",
        i, x[9], x[10], x[11], *(float*)(p + 0xFA4), Suit(i), *(char*)(p + 0xFF4), h ? GeomName((u8*)h) : "nothing", given,
        k.items, k.syringe[0], k.syringe[1], k.syringe[2]);
    if (k.dead) {
        Log("load: player %d was dead", i);
        (*(Command_t**)p)[0x164 / 4](p, 0, *(unsigned short*)(p + 0xF80), 0);
    }
    SwitchTo(was);
}

// Test (differ=1): two seconds after the start every other player gets a gun, 3 and 4 other clothes, 2 is hurt and 4 holds his
// gun.
static void TestLying();

static void TestDiffer() {
    static bool done;
    if (done || !Ini("differ", 0) || g_n < 2 || GetTickCount() - g_botStart < 2000) return;
    done = true;
    static const int GUNS[] = { 29, 12, 33, 27, 11, 10, 24, 25, 26, 34, 35, 36 };
    bool used[99] = {};
    u32 suits[8];
    int n = 0;
    Table* g = Geoms();
    for (u32 k = 0; k < g->n && n < 8; k++)
        if (g->id[k] >= 0) {
            u8* o = *(u8**)(g->data + k * 112 + 0x60);
            const char* c = o && Readable(o, 8) ? ClassName(o) : 0;
            if (c && strstr(c, "HmAs") && !strstr(GeomName(o), "Hitman")) {
                Log("test: clothes '%s' %s", GeomName(o), c);
                suits[n++] = IdOf(g->data + k * 112);
            }
        }
    for (int i = 2; i <= g_n; i++) {
        int was = SwitchTo(i);
        u8* p = P[i].geom;
        void* inv = InventoryOf(i);
        for (int t : GUNS)
            if (!used[t]) {
                used[t] = true;
                ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, ItemName(t));
                if (Carried(i, t)) break;
            }
        if (i == 2) *(float*)(p + 0xFA4) = 120;
        if (i > 2 && i - 3 < n) Dress(i, suits[i - 3], false, 0, 0);
        if (i == 4) {
            u8* gun = 0;
            EachItem([&](u8* b, u8* o, int who) {
                if (who == 4 && IsKind(o, 0x771B64 + 0x38) && !strncmp(GeomName(o), "W", 1)) gun = o;
            });
            if (gun) {
                *(int*)(gun + 0x94) = 3;
                (*(void(__fastcall***)(void*, void*, void*, int))p)[0x510 / 4](p, 0, gun, 0);
            }
        }
        SwitchTo(was);
    }
    for (int i = 1; i <= g_n; i++)
        g_stat[i][S_KILLS] = i, g_stat[i][S_FIRED] = 10 * i, g_statTotal[S_KILLS] += i, g_statTotal[S_FIRED] += 10 * i;
    TestLying();
    Belongings("test: made different");
}

typedef bool(__fastcall* Save_t)(void*, void*, void*, void*);
static Save_t oSave;  // 0x45E770 ZEngineDataBase::SaveGame

static void MinesKeep(int slot), MinesBack(int slot);  // minekinds.h
static void KeptAlone(int slot);  // left.h
static void RandKeep(int slot);  // randomiser.h

static bool __fastcall hSave(void* t, void* e, void* a, void* b) {
    if (g_slot >= 0 && g_slot < 8) MinesKeep(g_slot), RandKeep(g_slot);
    if (g_n < 2 || !Ini("saves", 1)) {
        if (g_slot >= 0 && g_slot < 8) {
            memset(g_kept[g_slot], 0, sizeof g_kept[0]), g_statKept[g_slot].on = false;
            KeptAlone(g_slot);
            if (g_n == 1) ArmsKeep(g_slot);
        }
        const bool ok = oSave(t, e, a, b);
        if (g_n == 1) ArmsAgain(1);
        return ok;
    }
    int was = SwitchTo(1);
    MarksFor(1);
    Keep(g_slot);
    BundlesKeep(g_slot);
    Belongings("saving");
    bool cut = HideOthers();
    bool ok = oSave(t, e, a, b);
    if (cut) ShowOthers();
    SwitchTo(was);
    if (was != 1) MarksFor(was);
    Log("saved: %d", ok);
    return ok;
}

// ZSavePC slots 0x44, 0x48; 0x70 = which slot
typedef int(__fastcall* Slot_t)(void*, void*, int);
static Slot_t oSaveSlot, oLoadSlot;

static int SlotOf(void* t) { return ((int(__fastcall*)(void*, void*))(*(void***)t)[0x70 / 4])(t, 0); }

static int __fastcall hSaveSlot(void* t, void* e, int check) {
    g_slot = SlotOf(t);
    int r = oSaveSlot(t, e, check);
    if (!(check & 0xFF)) Log("save into slot %d: answer %d", g_slot, r);
    return r;
}

static int __fastcall hLoadSlot(void* t, void* e, int check) {
    int s = SlotOf(t);
    if (!(check & 0xFF)) g_load = s, g_loadFor = g_changes + 1;
    int r = oLoadSlot(t, e, check);
    if (!(check & 0xFF)) Log("load slot %d: answer %d", s, r);
    return r;
}

static void SaveHooks() {
    static const u8 byRef[] = { 0xA1, 0xC0, 0x90, 0x8B, 0x00 };
    if (Ini("oldrefs", 1) && !Detour(0x4E5110, byRef, 5, (void*)hByRef, (void**)&oByRef)) Log("load: old numbers: code differs");
    static const u8 save[] = { 0x64, 0xA1, 0, 0, 0, 0, 0x6A, 0xFF };
    if (!Detour(0x45E770, save, 8, hSave, (void**)&oSave)) {
        Log("save function differs");
        return;
    }
    void** t = (void**)0x7A188C;
    if ((u32)t[0x44 / 4] == 0x675950 && (u32)t[0x48 / 4] == 0x675CF0) {
        oSaveSlot = (Slot_t)PatchSlot(t + 0x44 / 4, hSaveSlot);
        oLoadSlot = (Slot_t)PatchSlot(t + 0x48 / 4, hLoadSlot);
    } else
        Log("save slots differ");
}

// Called when all players are in the level.
static void SaveBack() {
    LoadOver();
    int from = g_load;
    g_load = -1;
    if (g_want < 2) {
        if (from >= 0 && from < 8 && g_n == 1) ArmsBack(from), ArmsAgain(1);
        return;
    }
    SleepStart(from);
    LevelBack(from);
    __try {
        BundlesStart(from);
    } __except (1) { Log("clothes on the floor: failed"); }
    if (from < 0 || from >= 8) {
        for (int i = 2; i <= g_n; i++) __try {
                Share(i);
            } __except (1) { Log("sharing player 1's things with player %d failed", i); }
        Belongings("at the start");
        DeedsStart(-1);
        return;
    }
    if (g_statKept[from].on) {
        memcpy(g_stat, g_statKept[from].stat, sizeof g_stat);
        memcpy(g_statTotal, g_statKept[from].total, sizeof g_statTotal);
        Log("load: statistics as they were: kills %d %d %d %d, shots %d %d %d %d", g_stat[1][S_KILLS], g_stat[2][S_KILLS],
            g_stat[3][S_KILLS], g_stat[4][S_KILLS], g_stat[1][S_FIRED], g_stat[2][S_FIRED], g_stat[3][S_FIRED],
            g_stat[4][S_FIRED]);
    }
    // The save has his health and whether he is dead, but not that his last stand is running (guide: hm3properties): saved
    // while he was down, player 1 came back standing with no health, neither alive nor dead.
    float& one = *(float*)(P[1].geom + 0xFA4);
    Log("load: player 1 has health %.0f%s, controls locked %d times", one, Gone(1) ? ", dead" : "", *(int*)(P[1].geom + 0x5A0));
    if (!Gone(1) && one < 1) one = 1;
    Belongings("copied from player 1");
    ArmsBack(from);
    for (int i = 2; i <= g_n; i++) __try {
            BombsBack(i, g_kept[from][i].on ? &g_kept[from][i] : 0);
        } __except (1) { Log("load: the bombs of player %d failed", i); }
    for (int i = 2; i <= g_n; i++)
        if (g_kept[from][i].on) {
            __try {
                GiveBack(i, g_kept[from][i]);
            } __except (1) { Log("load: giving things back to player %d failed", i); }
        } else
            __try {
                Share(i);
            } __except (1) { Log("sharing player 1's things with player %d failed", i); }
    Belongings("after loading");
    DeedsStart(from);
}
