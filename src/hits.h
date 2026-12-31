// Shots, explosions, hits and orders: who did it, whom does it meet.

// A round leaves a player's gun (guide: ZHM3WeaponsControl::WeaponRoundFire, his 47 at +4). The later rounds of a burst are fired
// by the weapon itself, outside his turn. And a bullet hits somebody (guide: ZHM3Actor::OnProjectileDamage, SHitInfo: the
// shooter's reference is the fourth value): the game takes the camera of "the" 47 to decide which way the bullet pushes, so
// this has to be about the shooter.
typedef void(__fastcall* Round_t)(u8*, void*, void*);
static Round_t oRound, oHit;
static void ShakeShot(int i, void* gun);
static void* g_loudGun;  // the gun of a player that is firing just now

static void __fastcall hRound(u8* t, void* e, void* gun) {
    int i = IndexOf(*(void**)(t + 4));
    if (i) ShakeShot(i, gun), g_loudGun = gun;
    if (g_n < 2 || !i) {
        if (i) g_loud = i, g_loudAt = GetTickCount();  // decoy rounds and quiet ammunition ask for it
        oRound(t, e, gun);
        return;
    }
    int turn = g_inTurn ? g_player : 0;
    CountFor(turn, turn);
    g_loud = i;
    g_loudAt = GetTickCount();
    {
        About a(i);
        oRound(t, e, gun);
    }
    CountFor(i, i);
}

// How long until somebody who was shot lies on the ground: his own script lets him fall when it gets its turn (guide:
// ZHM3Actor::OnProjectileDamage). From the last hit to being dead.
static struct {
    u8* who;
    DWORD at;
} g_fall[32];

static int g_falls;

static void FallFrom(u8* t) {
    for (auto& f : g_fall)
        if (f.who == t) {
            f.at = GetTickCount();
            return;
        }
    g_fall[g_falls++ % 32] = { t, GetTickCount() };
}

static bool Dead_(u8* g);

static void Falls() {
    DWORD now = GetTickCount();
    for (auto& f : g_fall)
        if (f.who) {
            if (now - f.at > 30000 || !Readable(f.who, 8) || !Readable(f.who + 0x5E2, 1))
                f.who = 0;
            else if (!IndexOf(f.who) && Dead_(f.who)) {
                static int said;
                if (said++ < 200) Log("shot person %p is dead %lu ms after the last hit", f.who, now - f.at);
                f.who = 0;
            }
        }
}

static void HitLine(u8* t, void* info) {
    static int said;
    if (said++ > 80) return;
    u32* v = (u32*)info;
    u8* tpl = (u8*)GeomOf(v[4]);
    void* gun = GeomOf(v[2]);
    float* c = (float*)v[0];
    if (!tpl) return;
    float base = ((float(__fastcall*)(void*, void*, void*, float))(*(void***)tpl)[0x2E0 / 4])(tpl, 0, gun, ((float*)info)[5]);
    unsigned char bone[4] = {};
    ((void*(__fastcall*)(void*, void*, void*, float*, float*))(*(void***)t)[0x328 / 4])(t, 0, bone, c + 6, c + 3);
    Log("  hit: range %.0f, damage before the body %.1f, body part %d %d, '%s'", ((float*)info)[5], base, bone[0], bone[1],
        gun ? GeomName((u8*)gun) : "no gun");
}

static int TypeOf(void* item);  // inv.h

static bool WackyBefore(int i, u8* g, void* info);  // wackyhits.h
static void WackyHit(int i, u8* g, void* info);
static bool GhostNow(int i), ZombieDart(u8* g, u32* v);
static int g_hitBy;  // ammo.h
static u8* g_dartHit;  // ammo.h: who has been put to sleep by the hit that is being worked on
static void AmmoHit(int i, u8* g), RageHit(u8* g, u32 by);

static void __fastcall hHit(u8* t, void* e, void* info) {
    HitLine(t, info);
    FallFrom(t);
    int i = info ? ByRef(((u32*)info)[3]) : 0;
    OthersTurn others(!i);
    if (!i && info) RageHit(t, ((u32*)info)[3]);
    if (i && WackyBefore(i, t, info)) return;

    struct By {
        By(int i) { g_hitBy = i, g_dartHit = 0; }

        ~By() { g_hitBy = 0; }
    } by(i);

    if (!i || g_n < 2) {
        oHit(t, e, info);
        static int alone;
        if (i && alone++ < 60) Log("player %d hits %p", i, t);
        if (i) WackyHit(i, t, info), AmmoHit(i, t);
        return;
    }
    u8* gun = GeomOf(((u32*)info)[2]);
    if (gun && Readable(gun, 8)) HitWith(i, TypeOf(gun));
    int turn = g_inTurn ? g_player : 0;
    CountFor(turn, turn);
    {
        About a(i);
        oHit(t, e, info);
    }
    CountFor(i, i);
    static int said;
    if (said++ < 60) Log("player %d hits %p", i, t);
    WackyHit(i, t, info);
    AmmoHit(i, t);
}

// An explosion names itself as the one who did it (guide: ZHM3ItemBomb::ProjectileHitEvent, CExplosionController), so these kills
// were nobody's. They are his who placed the bomb, or who fired in the last three seconds (a gas can that was shot). It has to be
// noted here (0x63E630, guide: ZHM3Actor::OnZHM3Damage;
// kind +0x80, 7 explosive): an explosion that is stronger than what is left of somebody's life kills at once, without the message
// 0x921.
static Round_t oBlast;

static void __fastcall hBlast(u8* t, void* e, void* info) {
    u32* v = (u32*)info;
    if (v && ZombieDart(t, v)) return;
    if (g_n < 2 || !v || v[0x80 / 4] != 7 || ByRef(v[3])) {
        oBlast(t, e, info);
        return;
    }
    u8* b = v[2] ? GeomOf(v[2]) : 0;
    int by = b ? BombOf(b) : 0;
    if (by) g_loud = by, g_loudAt = GetTickCount();  // what the bomb sets off is his too
    if (!by && g_loudAt && GetTickCount() - g_loudAt < 3000) by = g_loud;
    static int said;
    if (said++ < 60) Log("explosion '%s' hits %p: player %d's", b && Readable(b, 8) ? GeomName(b) : "-", t, by);
    if (by < 1 || by > g_n) {
        oBlast(t, e, info);
        return;
    }
    int turn = g_inTurn ? g_player : 0;
    CountFor(turn, turn);
    Hurt(t, by);
    {
        About a(by);
        oBlast(t, e, info);
    }
    CountFor(by, by);
}

// Close combat (guide: ZHitmanActionCloseCombatHit, CallBack and ExecuteKillDamage; PC 0x60F020, 0x60F190) takes whoever is hit
// for an ordinary person and calls ZHM3Actor::OnZHM3Damage without asking. With one 47 that is always right. Another player is
// a 47: the place and direction of the hit went into the middle of a list of texts of his (+0x980; the mark into +0xA3F), and
// when the level ended and he was cleared away the game fell over (report 133: M00 could not be finished, crash at 0x44D310). A
// 47 has a function of his own for it (0x6004C0, used by the game in M11). With friendly fire off nothing happens.
template<class F> static void AsPlayer(int i, F f);  // talk.h

static void __fastcall hMelee(u8* t, void* e, void* info) {
    static int fix = Ini("meleefix", 1);  // 0: as before, for tests
    const int i = IndexOf(t);
    if (!i || !fix) {
        if (i) Log("close combat: player %d is hit like an ordinary person", i);
        return ((Round_t)0x63E630)(t, e, info);
    }
    const float was = Health(t), hurt = *(float*)((u8*)info + 0x88);
    const int by = ByRef(((u32*)info)[3]);
    if (PlayersHurt() && by != i && !Gone(i)) AsPlayer(i, [&] { ((Round_t)0x6004C0)(t, 0, info); });
    static int said;
    if (said++ < 60) Log("close combat: player %d hits player %d (%.0f): health %.0f -> %.0f", by, i, hurt, was, Health(t));
}

// ZCheckVisible::UpdateVisible(seer, seen, visible, force)
typedef void(__fastcall* Visible_t)(void*, void*, u32, u32, u32, u32);
static Visible_t oVisible;
// how often guards were asked about each player, and how often he was in sight
static u8* g_vision;
static int g_looks[MAXP + 1], g_yes[MAXP + 1];

static void __fastcall hVisible(u8* t, void* e, u32 seer, u32 seen, u32 vis, u32 force) {
    int i = 0;
    g_vision = t;
    if (int q = IndexOf(*(u8**)(t + 0x127C0 + (seen & 0xFF) * 24))) {
        if (GhostNow(q)) vis &= ~0xFFu;
        g_looks[q]++;
        if (vis & 0xFF) g_yes[q]++;
    }
    if (g_n > 1 && g_guardFix) i = IndexOf(*(u8**)(t + 0x127C0 + (seen & 0xFF) * 24));
    About a(i);
    oVisible(t, e, seer, seen, vis, force);
}

static void GuardLine() {
    char b[900];
    int n[MAXP + 1] = {}, s[MAXP + 1] = {};
    for (auto& g : g_guard)
        if (g.geom)
            for (int i = 1; i <= g_n; i++) {
                if (g.who == i) n[i]++;
                if (g.sees >> i & 1) s[i]++;
            }
    int k = 0;
    for (int i = 1; i <= g_n; i++)
        k += sprintf_s(
            b + k, sizeof b - k,
            " p%d: asked %d, in sight %d, seen by %d, dealt with by %d, doing %lx, health %.0f, bar %.0f, clothes %.0f |", i,
            g_looks[i], g_yes[i], s[i], n[i], Doing(i), Health(P[i].geom), g_bar[i].value, g_bar[i].worn),
            g_looks[i] = g_yes[i] = 0;
    Log("guards:%s", b);
    for (auto& g : g_guard)
        if (g.geom && g.grudge && g.sees) {
            char l[200] = "";
            for (int i = 1; i <= g_n; i++)
                if (g.sees >> i & 1)
                    sprintf_s(l + strlen(l), sizeof l - strlen(l), " %d (bad %d, %.0f away)", i, Bad(i, &g), Away(&g, i));
            Log("  guard %p is after player %d (worst %d); sees%s", g.geom, g.who, g.grudge, l);
        }
    static int once;
    if (g_vision && once++ < 3)
        for (int k = 0; k < 200; k++) {
            u8* q = g_vision + 0x127C0 + k * 24;
            if (int i = IndexOf(*(u8**)q))
                Log("  seeable %d: p%d type %d at %.0f %.0f %.0f", k, i, *(unsigned short*)(q + 0x14), *(float*)(q + 8),
                    *(float*)(q + 12), *(float*)(q + 16));
        }
}

// read once: this runs after every turn of every character, and reading the ini file each time used up nearly all of their time
static void ValsLine() {
    static u32 was[16];
    static int on = Ini("vals", 0);
    if (on == 2) Ini("vals", 0);
    if (!g_guardVals || on != 1) return;
    for (int k = 0; k < 8; k++) {
        u32* at = (u32*)g_guardVals[k * 2 + 1];
        if (!Readable(g_guardVals + k * 2, 8) || !Readable(at, 4)) break;
        if (*at != was[k]) {
            was[k] = *at;
            u8* g = *at < 0x20000 ? GeomOf(*at) : 0;
            Log("guard value %d (kind %lx) at %p: %lx = %.2f = %p", k, g_guardVals[k * 2], at, *at, *(float*)at, g);
        }
    }
}

static void WarnLine() {
    static u32 was[MAXP + 1];
    if (g_owns)
        for (int i = 1; i <= g_n; i++) {
            static int w;
            while (w < g_owns && !g_own[w].guard) w++;
            if (w >= g_owns) {
                w = 0;
                return;
            }
            u32 v = i == g_ownOf ? *g_own[w].at : g_own[w].of[i];
            if (v == was[i]) continue;
            was[i] = v;
            u8* g = GeomOf(v);
            Log("warning guard of player %d: %p%s", i, g, Opt(O_WARN) ? "" : " (one for all)");
        }
}

static float Health(u8* p) {
    float m = *(float*)(p + 0xFA8);
    return m > 0 ? *(float*)(p + 0xFA4) * 100 / m : 0;
}

// what the movement code says he is doing
static int State(u8* p) {
    typedef int(__fastcall * F)(void*, void*);
    return (*(F**)p)[0x5A4 / 4](p, 0);
}

// for the log: who hurt player i, and whom was he after? (the shooter is named somewhere in the message, by number or address)
static void HitBy(int i, u32* data) {
    Guard* who = g_acting;
    for (int k = 0; !who && k < 40 && Readable(data + k, 4); k++)
        for (auto& g : g_guard)
            if (g.geom && Readable(g.geom, 8) && WordAt(g.geom) == 0x795334 &&
                (data[k] == (u32)g.geom || data[k] == *(u32*)(g.geom + 4) || (data[k] && data[k] == IdOf(*(u8**)(g.geom + 4))))) {
                who = &g;
                break;
            }
    if (!who) {
        Log("  by: unknown");
        return;
    }
    float a[3], b[3], c[3];
    WorldPos(who->geom, a);
    WorldPos(P[i].geom, b);
    int w = who->who;
    WorldPos(P[w].geom, c);
    float x = c[0] - a[0], z = c[2] - a[2], l = sqrtf(x * x + z * z), px = b[0] - a[0], pz = b[2] - a[2];
    if (l < 1) l = 1;
    Log("  by: guard %p, who is after player %d%s; player %d stands %.0f along and %.0f beside his line of fire (%.0f long)",
        who->geom, w, w == i ? "" : " (STRAY)", i, (px * x + pz * z) / l, fabsf(px * z - pz * x) / l, l);
}

static int __fastcall hCommand(void* t, void* e, u32 msg, void* data) {
    int i = g_n > 1 ? IndexOf(t) : 0;
    if (!i) return oCommand(t, e, msg, data);
    // "ProjectileHit" (guide: SHitInfo: place, shot, weapon, owner; PC 0x600760). An explosion names the bomb as its owner. His
    // own bomb still hurts him
    if (!PlayersHurt() && !g_foeKnife && (short)msg == *(short*)((u8*)t + 0xF68) && Readable(data, 24) && ((u32*)data)[2] &&
        ((u32*)data)[3]) {
        u32 ref = ((u32*)data)[3];
        int by = ByRef(ref);
        if (!by)
            if (u8* b = GeomOf(ref)) by = BombOf(b);
        if (by && by != i) {
            static DWORD last;
            if (GetTickCount() - last > 500) {
                last = GetTickCount();
                Log("player %d hit player %d: does not count", by, i);
            }
            return 0;
        }
    }
    // inside an "About" somebody else is the current 47 although it is his turn, and SwitchTo has nothing to do then
    float h = Health((u8*)t);
    Cur cur = Current();
    void* slot = g_slot0 ? Slot0() : 0;
    int was = SwitchTo(i), ui = g_uiOf;
    if (Current().ptr != t) {
        Current() = { P[i].geom, P[i].ref };
        if (slot) Slot0() = P[i].geom;
    }
    // a hit closes the map: his own, not somebody else's (guide: TakeDamage)
    if (g_mapOf) UiSwap(i);
    // special round "One hit": whatever takes something off takes all
    float &hp = *(float*)((u8*)t + 0xFA4), full = hp;
    const float LAST = 0.01f;
    bool one = Special(SR_ONEHIT) && ContractOn() && hp > LAST;
    if (one) hp = LAST;
    int r = oCommand(t, e, msg, data);
    if (one && hp == LAST) hp = full;
    if (g_mapOf || g_uiOf != ui) UiSwap(ui);
    SwitchTo(was);
    if (g_n && cur.ptr) {
        Current() = cur;
        if (slot) Slot0() = (decltype(Slot0()))slot;
    }
    if (P[i].geom && Health(P[i].geom) != h)
        Log("player %d was hurt: health %.0f -> %.0f, state %d", i, h, Health(P[i].geom), State(P[i].geom)), HitBy(i, (u32*)data);
    return r;
}
