// Wacky upgrades, third part: people who shoot. Rampage rounds: whoever is hit gets a gun and fires at whoever is nearest, the
// players too, until somebody kills him, or until he has found nobody for 10 seconds: then he passes out. Guards who see him
// shoot back. Everybody armed: civilians who would run from a player
// shoot at him instead, for a while.
// All of it is the original's own: every person can hold, aim and fire a weapon (guide: ZHM3Actor::CreateItemFromItemTemplate,
// SetWeapon, ActivateItem, ZLNKWHANDS::SetAimTarget, ZHM3Actor::FireWeapon). Only his script does not get its turn meanwhile, or
// it would make him run away or put the gun back.
static struct Rager {
    u8* who;
    int by;  // the player whose round it was, 0: everybody armed
    u32 target;  // whom he shoots at; by == 0: always this one
    float from, until, next, look, seen;  // seen: when he last had somebody in sight
    int shots;
    float hurt;  // until then his script has its turn, to take the hit
} g_rager[40];

static bool RaSeen(u8* t), RaKeepGun(u8* t);  // randomiser.h
static std::vector<u32> RaGuns(u8** all, int n);

static Rager* RagerOf(void* t) {
    for (auto& r : g_rager)
        if (r.who && r.who == t) return &r;
    return 0;
}

static bool RageStops(void* script) {  // scripts.h: no turn for his script
    int any = 0;
    for (auto& r : g_rager) any += r.who != 0;
    if (!any) return false;
    u8* o = *(u8**)((u8*)script + 0x24);
    if (!o || !Readable(o, 4) || *(u32*)o != 0x795334) return false;
    Rager* const r = RagerOf(o);  // with nobody in sight he goes on as his script wants, until the next one comes along
    return r && GameSeconds() - r->seen < 2 && GameSeconds() >= r->hurt;
}

// Being hit only leaves a note in his script: the health goes, he staggers or dies in its next turn (guide:
// Alllevels_Basefunc_on_actordamage calls ApplyDamage, DeadState). Without a turn nobody who had drawn a gun could be hurt
// (report 161). So a hit gives him his turns back for as long as it takes to stagger; whatever takes hold of him ends it
// (guide: zscriptc_messages.h, hm3actor.cpp: a shield 0x924, pushed 0x92B, falling 0x92C, unconscious 0x92D, dead 0x92E,
// disarmed 0x932, strangled 0x933). ragehurt=0: as before.
static void RageTold(void* t, u32 msg) {  // guards.h: every message to a person
    static const int on = Ini("ragehurt", 1);
    const bool hit = msg == 0x921 || msg == 0x92F;
    if (!on || (!hit && msg != 0x924 && msg != 0x933 && msg != 0x932 && (msg < 0x92B || msg > 0x92E))) return;
    Rager* const r = RagerOf(t);
    if (!r) return;
    static int said;
    if (said++ < 100) Log("rampage: %p is told %lx", t, msg);
    if (hit)
        r->hurt = GameSeconds() + 1.5f, r->next = max(r->next, r->hurt + 0.3f);
    else
        r->who = 0;
}

static bool Rampant(u8* g) {  // wackyhits.h: from now on a hit is a hit, whatever the rounds are
    Rager* const r = RagerOf(g);
    return r && r->by && GameSeconds() - r->from > 0.2f;  // not the other pellets of the same shell
}

static bool Fires(u8* t) {  // a pattern with a magazine: no wire, no knife
    // Only patterns of weapons have the question for their ammunition. An ordinary thing has another function in that place, and
    // the game crashed at the first shot in Till Death Do Us Part (report 204, "Sounds of guns")
    if (!t || (*(u32**)t)[0x2C0 / 4] != 0x50E9E0) return false;
    u8* const am = (*(u8 * (__fastcall***)(void*, void*, int)) t)[0x2C0 / 4](t, 0, 0);
    return am && *(int*)(am + 0x74) > 0;
}

// the pattern: of his own weapon, or any gun this mission has
static u8* RageGun(u8* g, int by) {
    const u32 own = ((u32(__fastcall*)(void*, void*))(*(void***)g)[0x674 / 4])(g, 0);
    if (u8* t = GeomOf(own))
        if (Fires(t)) return t;
    // like the gun he was hit with only if there is no choice: it was often 47's own Silverballer (report 217)
    static const int lot = Ini("armedlot", 1);
    u8* const mine = by && !lot ? (u8*)InHand(by) : 0;
    if (mine && IsKind(mine, 0x771B64 + 0x38)) {
        u8* const t = (*(u8 * (__fastcall***)(void*, void*)) mine)[0x274 / 4](mine, 0);
        if (Fires(t)) return t;
    }
    // by lot out of every gun this mission has loaded (owner, 30 December), never the same twice in a row. The list is the
    // Randomiser's: none that cannot be seen, none of the agency's. armedlot=0: always the first small one
    static std::vector<u32> guns;
    static LONG of = -1;
    static u32 last;
    if (lot && of != g_changes) {
        static u8* all[900];
        of = g_changes, last = 0;
        guns = RaGuns(all, Everybody(all, 900));
        for (size_t k = guns.size(); k-- > 0;)
            if (RaKeepGun(GeomOf(guns[k]))) guns.erase(guns.begin() + k);
        Log("rampage: %d kinds of guns to draw from", (int)guns.size());
    }
    for (int tries = 0; lot && !guns.empty() && tries < 8; tries++) {
        const u32 ref = guns[KitRand((u32)guns.size())];
        u8* const t = GeomOf(ref);
        if (!t || (ref == last && guns.size() > 1)) continue;
        last = ref;
        return t;
    }
    u8* other = 0;
    for (int type : KitHas(ALL_SMALL)) {
        u8* const t = TemplateOf(type);
        if (t && type >= 10 && RaSeen(t)) return t;  // one that can be seen, as in Roulette
        if (t && !other) other = t;
    }
    return other;
}

// Which movement a person has for drawing a gun and for holding a pistol (the places of both in the game's list of movements)
static const char* RageMove(u8* g, u32 at) {
    u8* const h = ((u8 * (__fastcall*)(void*, void*, int, int, float))0x517A00)(g, 0, *(WORD*)at, 0, 0.5f);
    const char* const n = h && Readable(h, 0x40) ? *(const char**)(h + 0x3C) : 0;
    return n && Readable((void*)n, 16) ? n : "none";
}

static void RageMoves() {  // test (ragemoves=1): everybody's, once in a mission
    static LONG of;
    static u8* all[900];
    if (of == g_changes) return;
    of = g_changes;
    const int n = Everybody(all, 900);
    for (int k = 0; k < n; k++)
        Log("rampage: '%s' (kind %d) draws like '%s', holds like '%s'", WhoIs(all[k]), *(int*)(all[k] + 0x900),
            RageMove(all[k], 0x7FB9B4), RageMove(all[k], 0x801CC4));
}

static bool Rage(u8* g, int by, u32 target, float lasts) {
    if (!Human(g) || RagerOf(g)) return false;
    Rager* r = 0;
    for (auto& q : g_rager)
        if (!q.who) r = &q;
    if (!r) return false;
    u32 gun = ((u32(__fastcall*)(void*, void*))(*(void***)g)[0x66C / 4])(g, 0);
    if (!gun) {
        u8* const t = RageGun(g, by);
        if (!t) {
            Log("rampage: this mission has no gun for %p", g);
            return false;
        }
        u8* item = ((u8 * (__fastcall*)(void*, void*, u32))(*(void***)g)[0x6B4 / 4])(g, 0, RefOf(t));
        if (!item) {
            Log("rampage: no gun was made for %p", g);
            return false;
        }
        gun = RefOf(item);
        ((void(__fastcall*)(void*, void*, u32))(*(void***)g)[0x668 / 4])(g, 0, gun);
    }
    ((void(__fastcall*)(void*, void*, u32, int))(*(void***)g)[0x6B8 / 4])(g, 0, gun, 8);  // 8 = LNKACTION_GetItemAlt
    const float now = GameSeconds();
    // civilians are slower and worse at it than guards (whose error is 4 to 7 of 100, guide: Alllevels_Human_GetAimDelay)
    *r = { g, by, target, now, now + lasts, now + (by ? 1.2f : 2.0f + KitRand(100) * 0.01f), 0, now };
    u8* const has = GeomOf(gun);
    Log("rampage: %p starts%s, with '%s'", g, by ? "" : ", he is armed like everybody", has ? GeomName(has) : "-");
    return true;
}

static void RageAim(Rager& r, u8* at) {
    float a[3], b[3], m[9], n[9], root[3];
    WorldPos(r.who, a), WorldPos(at, b);
    RootOf(r.who, m, root);
    // all of him turns, a quarter of the way each frame; the arms do the rest
    const float fx = -m[0], fz = -m[2], tx = b[0] - a[0], tz = b[2] - a[2];
    float turn = atan2f(fx * tz - fz * tx, fx * tx + fz * tz) * 0.25f;
    const float c = cosf(turn), s = sinf(turn);
    for (int k = 0; k < 9; k += 3) n[k] = m[k] * c - m[k + 2] * s, n[k + 1] = m[k + 1], n[k + 2] = m[k] * s + m[k + 2] * c;
    RootTo(r.who, n, root);
    const float none[3] = { 0, 0, 0 };
    ((void(__fastcall*)(void*, void*, u32, const float*, float, int, int, int, int, int))(*(void***)r.who)[0x464 / 4])(
        r.who, 0, RefOf(at), none, 0.2f, 0, 0, 0, 0, 4);  // 4 = Neck, as his script does it
}

static u8* RageTarget(Rager& r) {
    float a[3], best = 2500, p[3];
    u8* is = 0;
    WorldPos(r.who, a);
    const float eyes[3] = { a[0], a[1] + 150, a[2] };
    auto look = [&](u8* g) {
        WorldPos(g, p);
        const float x = p[0] - a[0], y = p[1] - a[1], z = p[2] - a[2], d = sqrtf(x * x + y * y + z * z);
        if (d < best && !Blocked(eyes, x * 0.95f, y - 20, z * 0.95f, 0x40, 0)) best = d, is = g;
    };
    if (!r.by) {
        const int i = ByRef(r.target);
        u8* const g = i ? (Gone(i) || Dying(i) ? 0 : (u8*)P[i].geom) : GeomOf(r.target);
        if (g && (i || Human(g))) look(g);
        return is;
    }
    static const int people = Ini("ragequiet", 0);  // test: he leaves the players alone
    for (int i = 1; i <= g_n && !people; i++)
        if (!Gone(i) && !Dying(i)) look((u8*)P[i].geom);
    u8* near_[16];
    const int n = PeopleNear(r.who, 2500, near_, 16);
    for (int k = 0; k < n; k++) look(near_[k]);
    return is;
}

static void RageEnd(Rager& r) {
    u8* const g = r.who;
    Log("rampage: %p ends after %d shots%s", g, r.shots, Human(g) ? "" : ", dead");
    r.who = 0;
    if (!Human(g)) return;
    ((void(__fastcall*)(void*, void*, float, int, int, int, int))(*(void***)g)[0x46C / 4])(g, 0, 0.0f, 0, 0, 0, 0);
    // alive: the gun goes back into the pocket and his script has its turn again
    ((bool(__fastcall*)(void*, void*, u32, int))(*(void***)g)[0x6BC / 4])(
        g, 0, ((u32(__fastcall*)(void*, void*))(*(void***)g)[0x66C / 4])(g, 0), 1);
}

// Civilians who have seen a player do something he should not. Not all at once: whoever stood in a crowd was dead before he saw
// a gun (report 159). Up to three against each player, the nearest first, one after the other. armedmany=40: all of them.
static void EverybodyArmed() {
    static const int most = Ini("armedmany", 3), any = Ini("armedtest", 0);  // test: nobody has to have done anything
    static DWORD at;
    const DWORD now = GetTickCount();
    int who = 0;
    for (int i = 1; i <= g_n; i++)
        if (WackyHas(i, W_ARMED)) who = i;
    if (!who || now - at < 700) return;
    at = now;
    for (int i = 1; i <= g_n; i++) {
        if (Gone(i) || Dying(i)) continue;
        int n = 0;
        for (auto& r : g_rager) n += r.who && !r.by && r.target == P[i].ref;
        while (n < most) {
            u8* is = 0;
            float best = 1500;
            for (auto& g : g_guard) {
                if (!g.geom || !g.civil || !Human(g.geom) || RagerOf(g.geom) || NotHere(g.geom)) continue;
                const float away = Away(&g, i);
                if (away < best && (any || ((g.sees >> i & 1) && Bad(i, &g) >= 4))) best = away, is = g.geom;
            }
            if (!is || !Rage(is, 0, P[i].ref, 12)) break;
            n++;
            if (most < 40) break;  // the next one takes his gun out a moment later
        }
    }
}

static void ShootBack(u8* at) {  // guards near him who are not busy with a player
    float a[3], p[3];
    WorldPos(at, a);
    int n = 0;
    for (auto& r : g_rager) n += r.who && !r.by && r.target == RefOf(at);
    for (auto& g : g_guard) {
        if (n >= 4) return;
        if (!g.geom || g.geom == at || g.civil || !Human(g.geom) || RagerOf(g.geom) || NotHere(g.geom) || Angry(&g)) continue;
        if (!((u32(__fastcall*)(void*, void*))(*(void***)g.geom)[0x674 / 4])(g.geom, 0)) continue;  // has no weapon of his own
        WorldPos(g.geom, p);
        const float x = a[0] - p[0], y = a[1] - p[1], z = a[2] - p[2];
        const float eyes[3] = { p[0], p[1] + 150, p[2] };
        if (x * x + z * z > 2000 * 2000.0f || Blocked(eyes, x * 0.95f, y - 20, z * 0.95f, 0x40, 0)) continue;
        if (Rage(g.geom, 0, RefOf(at), 10)) n++;
    }
}

static void RageTurn() {  // once a frame
    static const bool moves = Ini("ragemoves", 0) != 0;
    if (moves) RageMoves();
    EverybodyArmed();
    const float now = GameSeconds();
    for (auto& r : g_rager) {
        if (!r.who) continue;
        u8* const his = !r.by && !ByRef(r.target) ? GeomOf(r.target) : 0;
        const bool over = !r.by && !ByRef(r.target) && (!his || !Human(his));
        if (!Human(r.who) || over || now >= r.until || now < r.from) {
            RageEnd(r);
            continue;
        }
        if (now < r.hurt) continue;
        u8* at = r.target ? GeomOf(r.target) : 0;
        bool none = !at || now - r.seen > 0.7f;
        if (now >= r.look) {
            r.look = now + 0.6f;
            at = RageTarget(r);
            if (r.by) r.target = at ? RefOf(at) : 0;
            if (at) r.seen = now;
            // as long as he sees him he does not put the gun away (report 217: it was gone after twelve seconds, whatever
            // happened)
            if (at && !r.by) r.until = max(r.until, now + 8);
            none = !at;
            if (at && r.by) ShootBack(r.who);
        }
        if (none && r.by && now - r.seen > 10) {  // nobody left to shoot at
            u8* const g = r.who;
            RageEnd(r);
            Log("rampage: %p finds nobody any more and passes out", g);
            (*(int(__fastcall***)(void*, void*, u32, void*, void*))g)[0x120 / 4](g, 0, 0x92D, 0, 0);
            continue;
        }
        if (none) {
            r.next = now + 0.8f;
            r.look = min(r.look, now + 0.3f);
            continue;
        }
        RageAim(r, at);
        if (now < r.next) continue;
        const u32 gun = ((u32(__fastcall*)(void*, void*))(*(void***)r.who)[0x66C / 4])(r.who, 0);
        u8* item = GeomOf(gun);
        if (!item || !IsKind(item, 0x771B64 + 0x38)) {
            RageEnd(r);
            continue;
        }
        if ((*(u8 * (__fastcall***)(void*, void*)) r.who)[0x4CC / 4](r.who, 0) != item) {  // put away in the meantime
            ((void(__fastcall*)(void*, void*, u32, int))(*(void***)r.who)[0x6B8 / 4])(r.who, 0, gun, 8);
            r.next = now + 0.8f;
            continue;
        }
        r.next = now + (r.by ? 0.35f + KitRand(40) * 0.01f : 1.2f + KitRand(120) * 0.01f);
        if (*(int*)(item + 0x94) < 5) *(int*)(item + 0x94) = 5;  // he does not reload
        Acting he(r.who);
        ((void(__fastcall*)(void*, void*, u32, bool, float, bool))(*(void***)r.who)[0x678 / 4])(r.who, 0, gun, true,
                                                                                                r.by ? 8.0f : 12.0f, true);
        r.shots++;
    }
}

// Putting something away ends with what the hand holds then, and the original asks whether there is anything only after it has
// used it (guide: ZActionPutItem::CallBack; PC 0x520080, table 0x7748A0: begin, end, each frame). With a gun from us and his own
// script both at it the hand was empty: crash at 0x520094 (report 159). Now an empty hand is the end of it. emptyhand=0: as
// before.
typedef bool(__fastcall* PutAway_t)(u8*, void*);
static PutAway_t oHandBegin, oHandEnd, oHandFrame;

static bool HandEmpty(u8* act) {
    static const int on = Ini("emptyhand", 1);
    u8* const hand = on ? *(u8**)(act + 0xC) : 0;
    if (!hand || (*(u8 * (__fastcall***)(void*, void*)) hand)[0xC / 4](hand, 0)) return false;
    static int said;
    if (said++ < 20) Log("hand: nothing in it to put away (%p)", *(u8**)(act + 8));
    return true;
}

static bool __fastcall hHandBegin(u8* t, void* e) { return !HandEmpty(t) && oHandBegin(t, e); }

static bool __fastcall hHandEnd(u8* t, void* e) { return !HandEmpty(t) && oHandEnd(t, e); }

static bool __fastcall hHandFrame(u8* t, void* e) { return HandEmpty(t) || oHandFrame(t, e); }

static void RageHook() {
    void** const s = (void**)0x7748A0;
    if ((u32)s[0] != 0x51FEF0 || (u32)s[1] != 0x520080 || (u32)s[2] != 0x520010) {
        Log("hand: things are put away in another way");
        return;
    }
    oHandBegin = (PutAway_t)PatchSlot(s, (void*)hHandBegin);
    oHandEnd = (PutAway_t)PatchSlot(s + 1, (void*)hHandEnd);
    oHandFrame = (PutAway_t)PatchSlot(s + 2, (void*)hHandFrame);
}

static void RageForget() { memset(g_rager, 0, sizeof g_rager); }

static void RageHit(u8* g, u32 by) {  // hits.h: somebody's bullet, no player's
    u8* const from = GeomOf(by);
    Rager* const r = from ? RagerOf(from) : 0;
    static int said;
    if (r && said++ < 80) Log("rampage: %p hits %p", from, g);
}
