// Contracts: who did it, was it the given way, the points for it
// Whose accident was it? The game does not know: a falling lamp hurts in nobody's name (guide:
// ZCollisionDamage::SendDamageMessage). So it is noted who did what and where: 0 used something (the generic action of a level:
// sabotage, switches), 1 fired, 2 hurt somebody with an explosion.
// It is his who (a) was the last to hurt the target, at most 20 s ago (pushed over the edge); (b) had used something within 8 m
// of the place in this round; (c) fired or had an explosion in the last 6 s; (d) stands nearest, up to 15 m.
static void DeedBy(int who, int kind, u8* thing) {
    if (g_c.state != C_HUNT || who < 1 || who > g_n) return;
    Deed& d = g_deed[g_deeds++ & 63];
    d.who = who;
    d.kind = kind;
    d.at = GetTickCount();
    WorldPos(thing ? thing : P[who].geom, d.place);
    if (!kind) Log("contract: player %d uses '%s' at %.0f %.0f %.0f", who, GeomName(thing), d.place[0], d.place[1], d.place[2]);
}

static int WhoseAccident(u8* t) {
    DWORD now = GetTickCount();
    float w[3], p[3];
    WorldPos(t, w);
    auto away = [&](const float* q) {
        return sqrtf((q[0] - w[0]) * (q[0] - w[0]) + (q[1] - w[1]) * (q[1] - w[1]) + (q[2] - w[2]) * (q[2] - w[2]));
    };
    if (g_cHit.by && now - g_cHit.at < 20000) return g_cHit.by;
    for (int pass = 0; pass < 2; pass++)
        for (int k = g_deeds - 1; k >= 0 && k > g_deeds - 64; k--) {
            Deed& d = g_deed[k & 63];
            if (pass ? d.kind > 0 && now - d.at < 6000 : !d.kind && away(d.place) < 800) {
                Log("contract: the accident is player %d's, who %s", d.who, pass ? "fired just now" : "used something here");
                return d.who;
            }
        }
    int best = 0;
    float least = 1500;
    for (int i = 1; i <= g_n; i++) {
        if (Dead_(P[i].geom)) continue;
        WorldPos(P[i].geom, p);
        float d = away(p);
        if (d < least) least = d, best = i;
    }
    if (best) Log("contract: the accident goes to player %d, the nearest one", best);
    return best;
}

static int BombOf(u8* bomb);

static void ContractHit(u8* who, u32* d) {  // from hSend: the target is hurt
    // an explosion names the bomb as the owner of the weapon (guide: ZHM3ItemBomb::ProjectileHitEvent)
    // own targets on the same map: the others go on while "... scores" is shown
    if (g_c.state != C_HUNT && !(Own() && !g_c.loud && (g_c.state == C_SHOW || g_c.state == C_WAIT || g_c.state == C_FLEE)))
        return;
    if (!g_goalOf && Own()) {
        if (d[10] == 7) DeedBy(ByRef(d[7]), 2, who);
        for (int k = 1; k <= g_n; k++) {
            GoalOf o(k);
            if (who == g_c.target) ContractHit(who, d);
        }
        return;
    }
    if (d[10] == 7 && !g_goalOf) DeedBy(ByRef(d[7]), 2, who);
    if (who != g_c.target) return;
    int by = ByRef(d[7]);
    u8* w = d[12] ? GeomOf(d[12]) : 0;
    if (!by && d[10] == 7 && w) by = BombOf(w);
    g_cHit.by = by;
    g_cHit.kind = d[10];
    g_cHit.bone = d[9];
    g_cHit.at = GetTickCount();
    u8* actor = by ? 0 : GeomOf(d[7]);
    g_cHit.other = actor && Readable(actor, 8) && WordAt(actor) == 0x795334;
    strncpy_s(g_cHit.weapon, w && Readable(w, 8) ? GeomName(w) : "", _TRUNCATE);
    g_cHit.thrown = by && w && InHand(by) != w && (strstr(g_cHit.weapon, "CC_") != 0 || d[10] != 1) && d[10] != 7 && d[10] != 4 &&
                    d[10] != 13;
    Log("contract: the target is hurt by player %d, kind %lu, bone %lu, %lu points, '%s'%s", by, d[10], d[9], d[6], g_cHit.weapon,
        g_cHit.thrown ? ", not in his hand" : "");
}

// fiber wire, syringes, explosions (guide: ZHM3LevelControl::WeaponUsed)
typedef void(__fastcall* Used_t)(void*, void*, u32, u32);
static Used_t oUsed;

static void __fastcall hUsed(void* t, void* e, u32 weapon, u32 victim) {
    int k = 0;
    if (Own())
        for (int i = 1; i <= g_n; i++)
            if (g_goal[i].ref == victim) k = i;
    {
        GoalOf o(k);
        if (g_c.state == C_HUNT && victim == g_c.ref) {
            u8* w = GeomOf(weapon);
            strncpy_s(g_cHit.weapon, w && Readable(w, 8) ? GeomName(w) : "", _TRUNCATE);
            if (int i = IndexOf(Current().ptr))
                if (GetTickCount() - g_cHit.at > 1500)
                    g_cHit.by = i, g_cHit.at = GetTickCount(), g_cHit.kind = 0, g_cHit.thrown = g_cHit.other = false;
            Log("contract: '%s' was used on the target, current player %d", g_cHit.weapon, IndexOf(Current().ptr));
        }
    }
    if (g_statOf > 1) {
        u8 *w = GeomOf(weapon), *v = GeomOf(victim);
        int by = v ? HurtBy(v) : 0;
        if (!by) by = IndexOf(Current().ptr);
        int type = w && Readable(w, 8) ? TypeOf(w) : 0;
        HitWith(by, type);
    }
    oUsed(t, e, weapon, victim);
}

// a syringe kills with the same kind of damage as the wire (guide: ZHM3MovementKillTargetAnimLineup::SendDamageCommand,
// STRANGULATE), only the weapon tells them apart
static bool WayMet(int way, bool accident) {
    auto& h = g_cHit;
    bool needle = strstr(h.weapon, "Syringe") != 0,
         wire = !needle && (h.kind == 4 || h.kind == 16 || strstr(h.weapon, "FiberWire")),
         poison = h.kind == 13 || strstr(h.weapon, "Poison"), cc = strstr(h.weapon, "CC_") != 0,
         gun = h.kind == 1 && !cc && !h.thrown && h.weapon[0];
    switch (way) {
    case CM_ANY:
        return true;
    case CM_ACCIDENT:
        return accident;
    }
    if (accident) return false;
    switch (way) {
    case CM_GUN:
        return gun;
    case CM_HEAD:
        return gun && h.bone == 1;
    case CM_WIRE:
        return wire;
    case CM_POISON:
        return poison;
    case CM_CLOSE:
        return !h.thrown && !wire && !poison && (cc || h.kind == 5 || h.kind == 6 || h.kind == 8 || h.kind == 9 || h.kind == 10);
    case CM_THROWN:
        return h.thrown;
    case CM_BOMB:
        return h.kind == 7 || strstr(h.weapon, "Bomb");
    }
    return false;
}

static const char* HowItWas(bool accident) {
    for (int w : { CM_ACCIDENT, CM_HEAD, CM_GUN, CM_WIRE, CM_POISON, CM_THROWN, CM_BOMB, CM_CLOSE })
        if (WayMet(w, accident)) return CWAY[w].text;
    return "other";
}

static int PointsToWin() {
    static int n = Ini("points", 0);
    return n ? n : max(1, OptNum(O_POINTS));
}

static void LevelAgain() {
    u8* en = Engine();
    u8* sc = *(u8**)(en + 0x24);
    Log("level starts again: a player could not be made");
    *(int*)(en + 0xB8) = 2;
    sc[0] = 1;
}

static void MapAgain() {
    u8* en = Engine();
    u8* sc = *(u8**)(en + 0x24);
    Log("contract: the map starts again ('%.60s')", (char*)sc + 2);
    *(int*)(en + 0xB8) = 2;
    sc[0] = 1;
    g_c.state = C_LOAD;
    g_c.at = GetTickCount();
    g_c.target = 0;
}

// not in the training, the funeral and the hideout (guide: levels.lua leaves them out too)
static bool RaceLevel() {
    u8* en = Engine();
    u8* sc = en ? *(u8**)(en + 0x24) : 0;
    if (!sc) return false;
    const char* n = (char*)sc + 2;
    for (const char* no : { "M00", "M13", "Hideout", "hideout", "HIDEOUT" })
        if (strstr(n, no)) return false;
    return true;
}

static int g_downBy[MAXP + 1];
static DWORD g_downAt[MAXP + 1];  // which player hurt him last (fell.h, HurtNote)

// Option "Random starting places": each player somewhere else, beside somebody who stands or walks there (so it is a place people
// get to), with a floor, away from the others and from the usual start. "Public areas": only where he may be in what he wears.
// "In disguise" (owner, 27 December): in a restricted area, in clothes of this mission that are allowed there.
// The game's own rule for that (guide: ZHitman3::UpdateClearance, OnRoomChange, PC 0x5F4440, 0x5F0EA0): a marked box he stands in
// decides, otherwise the room, and his clothes know which zones they are good for (table slot +0x250). Only the boxes were asked
// before, and a restricted room is no box: players started in the middle of one (report 103).
static u32 BoxZone(const float* w) {
    u32 zone = 0;
    for (auto& z : g_zone) {
        if (!z.t || !Readable(z.t, 0x44) || WordAt(z.t) != 0x78844C) continue;
        u8* g = *(u8**)(z.t + 0x24);
        float p[3] = { w[0], w[1], w[2] };
        if (!g || !Readable(g, 8)) continue;
        u32 kind = ((u32(__fastcall*)(void*, void*))(*(void***)g)[0x34 / 4])(g, 0);
        if ((kind & *(u32*)0x979ED8) == *(u32*)0x979ED4) continue;  // a room
        ((void(__fastcall*)(void*, void*, float*))0x4E5E00)(g, 0, p);
        bool in = (kind & *(u32*)0x971214) == *(u32*)0x971210  // a grid of cubes has a test of its own
                      ? ((bool(__fastcall*)(void*, void*, float*))0x4E4880)(g, 0, p)
                      : ((bool(__fastcall*)(void*, void*, float*, float))(*(u32**)g)[0x170 / 4])(g, 0, p, -10.0f);
        if (in) zone = *(u32*)(z.t + 0x3C);
    }
    return zone;
}

static u32 RoomZone(int i, u8* room) {  // what the game would note for him in that room
    u8* p = P[i].geom;
    u32 was = *(u32*)(p + 0x12D4), zone = 0;
    u8 out = p[0x12B4];
    AsPlayer(i, [&] { ((void(__fastcall*)(void*, void*, void*))0x5F0EA0)(p, 0, room); });
    zone = *(u32*)(p + 0x12D4);
    *(u32*)(p + 0x12D4) = was;
    p[0x12B4] = out;
    return zone;
}

static bool GoodFor(u8* suit, u32 zone) {
    return !zone || (suit && ((bool(__fastcall*)(void*, void*, u32))(*(void***)suit)[0x250 / 4])(suit, 0, zone));
}

// Does anybody have these clothes, or do they lie somewhere? Outfits left over from the making of the game have no body: in A
// Vintage
// Year 47 was invisible as "SoldierChileanMilitia_04" (report 304)
static bool ClothesUsed(u8* suit) {
    static u8* all[900];
    const u32 ref = RefOf(suit);
    bool yes = false;
    for (int k = Everybody(all, 900) - 1; k >= 0 && !yes; k--) yes = *(u32*)(all[k] + 0x904) == ref;
    EachOf(0x7876B4, [&](u8* b) { yes |= *(u32*)(b + 0x10) == ref; });
    return yes;
}

// all clothes of the mission (guide: ZHM3HmAs) that nobody of us has on; one for that zone, drawn by lot, or none
static u8* ClothesFor(u32 zone) {
    static std::vector<u8*> all;
    static LONG of = -1;
    u8* own = *(u8**)(P[1].geom + 0xFD4);
    if (!own) return 0;
    if (of != g_changes) {
        of = g_changes;
        all.clear();
        const u32 top = Entities();
        for (u32 k = 0; k < top; k++) {
            u8* b = EntityAt(k + 1);
            u8* o = Readable(b, 0x70) ? *(u8**)(b + 0x60) : 0;
            if (!o || ((u32)o & 3) || !Readable(o, 8) || *(u8**)(o + 4) != b || *(u32*)o != *(u32*)own || o == own) continue;
            // the change of clothes needs the figure in them and does not ask whether there is one (0x5F62C5)
            if (!((void*(__fastcall*)(void*, void*, const char*, int))(*(void***)o)[0x1EC / 4])(o, 0, (const char*)0x78FABC, 0))
                continue;
            if (ClothesUsed(o))
                all.push_back(o);
            else
                Log("contract: nobody wears '%s' here and it lies nowhere: left out", GeomName(o));
        }
        Log("contract: %d kinds of clothes in this mission", (int)all.size());
    }
    std::vector<u8*> good;
    for (u8* o : all) {
        bool worn = false;
        for (int i = 1; i <= g_n; i++) worn |= *(u8**)(P[i].geom + 0xFD0) == o || *(u8**)(P[i].geom + 0xFD4) == o;
        if (!worn && GoodFor(o, zone)) good.push_back(o);
    }
    return good.empty() ? 0 : good[rand() % good.size()];
}

// the mission in which players were put into other clothes: their suit is not left behind (left.h)
static bool ZoneAt(int i, u8* beside, const float* to, u32& zone) {
    u8* b = *(u8**)(beside + 4);
    u8* room = b ? ((u8 * (__fastcall*)(void*, void*))0x432900)(b, 0) : 0;
    if (!room) return false;
    zone = BoxZone(to);
    if (!zone) zone = RoomZone(i, room);
    return true;
}

// a moment later the game has judged for itself
static DWORD g_placesAt;
static LONG g_placesIn;  // the frame in which they are drawn: a few after the start, then the marked boxes are known

static void PlacesCheck() {
    if (!g_placesAt || GetTickCount() - g_placesAt < 1000) return;
    g_placesAt = 0;
    for (int i = 1; i <= g_n; i++) {
        u8* p = P[i].geom;
        Log("contract: player %d at the start: %s (room zone %lx, box zone %lx), wears '%s'", i,
            p[0x12DC] ? "allowed here" : "RESTRICTED", *(u32*)(p + 0x12D4), *(u32*)(p + 0x12D8), Suit(i));
    }
}

static void RandomPlaces(int how) {
    enum { PUBLIC = 1, DISGUISE, ANYWHERE };

    g_placesAt = GetTickCount();
    static u8* all[900];
    int n = Everybody(all, 900);
    float at[MAXP + 1][3];
    WorldPos(P[1].geom, at[0]);
    srand(RandOn() ? RandRun() : GetTickCount());
    for (int k = n - 1; k > 0; k--) {
        int j = rand() % (k + 1);
        u8* t = all[k];
        all[k] = all[j];
        all[j] = t;
    }
    if (Ini("placelist", 0))
        for (int k = 0; k < n; k++) {
            float w[3];
            char room[64] = "-";
            WorldPos(all[k], w);
            Place(all[k], room, sizeof room);
            Log("somebody: %.0f %.0f %.0f (%s) here %d sign %d '%s'", w[0], w[1], w[2], room, !NotHere(all[k]),
                (int)MapIcon(RefOf(all[k])), WhoIs(all[k]));
        }
    int from = 0;
    for (int i = 1; i <= g_n; i++) {
        bool ok = false;
        // in disguise: a restricted place first; where there is none (or no clothes for it) a public one
        for (int pass = how == DISGUISE ? 0 : 3; pass < 6 && !ok; pass++) {
            float apart = pass % 3 == 0 ? 2500.0f : pass % 3 == 1 ? 1200.0f : 500.0f;
            u8* suit = *(u8**)(P[i].geom + 0xFD0);
            for (int k = 0; k < n && !ok; k++) {
                u8* g = all[(from + k) % n];
                if (Dead_(g) || *(int*)(g + 0x900) == 4 || NotHere(g) || !MapIcon(RefOf(g))) continue;
                float w[3], h;
                char room[64];
                WorldPos(g, w);
                bool close = false;
                for (int q = 0; q < i; q++) close |= Gap(at[q], w) < apart;
                if (close || !Place(g, room, sizeof room)) continue;
                for (int q = 0; q < 8 && !ok; q++) {
                    float x = cosf(q * 0.7854f), z = sinf(q * 0.7854f), up[3] = { w[0], w[1] + 90, w[2] },
                          to[3] = { w[0] + x * 90, w[1], w[2] + z * 90 };
                    if (Blocked(up, x * 125, 0, z * 125, 0x40, 0) || !FloorAt(to[0], to[1], to[2], &h) || fabsf(h - w[1]) > 40)
                        continue;
                    to[1] = h + 2;
                    u32 zone = 0;
                    u8* clothes = 0;
                    if (how != ANYWHERE) {
                        if (!ZoneAt(i, g, to, zone)) continue;
                        bool may = GoodFor(suit, zone);
                        if (pass < 3 ? may || !(clothes = ClothesFor(zone)) : !may) continue;
                    }
                    ok = true;
                    from += k + 1;
                    memcpy(at[i], to, 12);
                    MovePlayer(i, to);
                    Log("contract: player %d starts at %.0f %.0f %.0f (%s), beside '%s'", i, to[0], to[1], to[2], room, WhoIs(g));
                    if (clothes) {
                        if (g_dressedOf != g_changes) g_dressedOf = g_changes, g_dressed = 0;
                        g_dressed |= 1u << i;
                        int was = SwitchTo(i);
                        Dress(i, IdOf(*(u8**)(clothes + 4)), false, 0, 0);
                        SwitchTo(was);
                        Log("contract: player %d starts in disguise: '%s'", i, Suit(i));
                    }
                }
            }
        }
        if (!ok) {
            WorldPos(P[i].geom, at[i]);
            Log("contract: no other place for player %d", i);
        }
    }
}

static const char* Points(int n) {
    static char t[24];
    sprintf_s(t, n == 1 || n == -1 ? "%d point" : "%d points", n);
    return t;
}

static void Score(int i, int n) {
    g_c.points[i] += n;
    RecAdd(i, R_POINTS, n);
}

// a wrong method can cost a point, but nobody gets below none
static bool LosesPoint(int i, int worth) {
    if (worth >= 0 || g_c.points[i] <= 0) return false;
    g_c.points[i]--;
    Log("contract: player %d loses a point", i);
    return true;
}

static void WinsNow(int i, const char* before, DWORD now) {  // has he won with that?
    if (g_c.points[i] < PointsToWin()) return;
    g_c.state = C_OVER;
    g_c.at = now;  // it is read for 15 seconds from here on
    g_c.winner = i;
    RecRace(i);
    sprintf_s(g_c.news, "%s%s wins!", before, Who(i));
    Log("contract: player %d wins", i);
}

// The target is dead: whose work, and what does it bring? mine: the player whose own target it was (0: one target for all).
static void Settle(u8* t, int mine, DWORD now) {
    // a shot gas can names nobody: whoever hurt him last (hits.h, hBlast)
    bool accident = (t[0xA3F] & 8) != 0;
    int by = accident ? WhoseAccident(t) : g_cHit.by && now - g_cHit.at < 20000 ? g_cHit.by : 0;
    // a guard's shot that killed him is nobody's, even if a player had hurt him before
    if (!by && !(g_cHit.other && now - g_cHit.at < 3000)) by = HurtBy(t);
    bool given = WayMet(g_c.way, accident);
    // special rounds: "No guns", "Silent"
    const char* no = SpecialNo(by, !accident && (WayMet(CM_GUN, false) || WayMet(CM_HEAD, false)), now);
    int worth = no ? 0 : Twice(given ? OptNum(O_GIVEN) : OptNum(O_OTHER) - 1);
    bool ok = by && (!mine || by == mine) && worth > 0;
    const char *how = HowItWas(accident), *wrong = no ? no : "Wrong method";
    if (no && by) Log("contract: this round it does not count: %s", no);
    // his target is gone: he gets another one, the rest go on
    Log("contract: the target is dead, by player %d, %s ('%s', kind %d, bone %d, accident %d), wanted %s: %s", by, how,
        g_cHit.weapon, g_cHit.kind, g_cHit.bone, accident, CWAY[g_c.way].text, ok ? Points(worth) : "no point");
    // "Keep the map" (all types since 27 December, wish of the owner): the next target is drawn on the same map
    g_c.loud = Opt(O_SAMEMAP) ? 0 : 1;
    if (ok && Escape() && NearestExit(by, 0) >= 0) {
        if (mine) g_c.target = 0;  // done with, or it would count again on the same map
        g_c.marked = by;
        g_c.worth = worth;
        g_c.gone = false;
        g_c.state = C_FLEE;
        g_c.at = now;
        Log("contract: player %d is marked, %.0f from the way out, players can hurt each other now", by, NearestExit(by, 0));
        return;
    }
    if (mine && !ok) {
        if (by == mine && LosesPoint(by, worth))
            sprintf_s(g_goalNote, "Wrong method: %s\n-1 point", how);
        else if (by == mine)
            sprintf_s(g_goalNote, "%s: %s\nNo points", wrong, how);
        else if (by)
            sprintf_s(g_goalNote, "%s killed your target", Who(by));
        else
            strcpy_s(g_goalNote, "Target lost");
        NoTarget(g_c.ref);
        g_c.target = 0;
        g_goalNoteAt = now;
        g_goalNext = now + 5000;
        return;
    }
    if (ok) {
        Score(by, worth);
        sprintf_s(g_c.news, "%s scores\n%s%s", Who(by), Points(worth), given ? "" : ", other method");
        if (mine) g_c.target = 0;  // done with; the others' targets stay
    } else if (!by)
        strcpy_s(g_c.news, "Target lost. No points.");
    else if (LosesPoint(by, worth))
        sprintf_s(g_c.news, "%s: wrong method\n%s, -1 point", Who(by), how);
    else
        sprintf_s(g_c.news, "%s: %s\n%s, no points", Who(by), no ? no : "wrong method", how);
    g_c.state = C_SHOW;
    g_c.at = now;
    if (ok) WinsNow(by, "", now);
}
