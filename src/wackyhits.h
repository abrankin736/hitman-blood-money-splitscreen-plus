// Wacky upgrades, second part: what a hit does, where a coin lands, frozen people, the second life and the rubber vest.
// Rounds that only play a trick do no harm (WackyBefore says so to hits.h), otherwise most people would be dead before the trick.

// the pattern of a thing by its type, if this mission has loaded it (as at 0x617BD0, "give him a thing")
static u8* TemplateOf(int type) {
    const char* name = ItemName(type);
    if (!name || !*name) return 0;
    static const u32 GROUPS[] = { 0x7893D4, 0x7893C8, 0x7893B8, 0x793138 };
    for (u32 g : GROUPS) {
        void* all = ((void*(__fastcall*)(void*, void*))0x45AE10)(Engine(), 0);
        u32 ref = 0;
        (*(void(__fastcall***)(void*, void*, u32, u32*))all)[0x7C / 4](all, 0, g, &ref);
        u8* in = GeomOf(ref);
        if (!in) continue;
        if (u8* t = ((u8 * (__cdecl*)(u8*, const char*))0x64B010)(in, name)) return t;
    }
    return 0;
}

static u8* MakeThing(u8* tmpl, const float* at) {
    u8* root = RootGroup();
    u8* c = (*(u8 * (__fastcall***)(void*, void*, void*, u32, int, int)) tmpl)[0x24C / 4](tmpl, 0, root, 0x4954454D, 0, 0);
    if (!c) return 0;
    (*(void(__fastcall***)(void*, void*, int, int))c)[0x25C / 4](c, 0, 2, 0);  // as at 0x5C4E23
    float p[3] = { at[0], at[1], at[2] };
    (*(void(__fastcall***)(void*, void*, float*))c)[0x98 / 4](c, 0, p);
    return c;
}

// ---- explosions: one of the game's own mines, made at that place and set off a moment later
static struct Bang {
    u8* bomb;
    int who;
    float at;  // seconds of the game
} g_bang[24];

static void BangLater(u8* bomb, int who, float after) {
    for (auto& b : g_bang)
        if (b.bomb == bomb) return;
    for (auto& b : g_bang)
        if (!b.bomb) {
            b = { bomb, who, GameSeconds() + after };
            return;
        }
}

static void Blast(int i, const float* at) {
    static float last;
    const float now = GameSeconds();
    if (now >= last && now - last < 0.25f) return;
    last = now;
    u8* tmpl = TemplateOf(8);
    u8* b = tmpl ? MakeThing(tmpl, at) : 0;
    Log("wacky: explosion of player %d at %.0f %.0f %.0f%s", i, at[0], at[1], at[2], b ? "" : ": no mine in this mission");
    if (!b) return;
    for (auto& o : g_bomb)
        if (!o.bomb) {
            o.bomb = b, o.who = i;
            break;
        }
    BangLater(b, i, 0.05f);
}

static struct {
    int who;
    float at[3];
} g_blastAt;

static void BlastAt(int i, const float* at) {  // in the next picture: the bullet is still being dealt with
    if (!g_blastAt.who) g_blastAt.who = i, memcpy(g_blastAt.at, at, 12);
}

static void BlastDue() {
    if (!g_blastAt.who) return;
    const int i = g_blastAt.who;
    g_blastAt.who = 0;
    Blast(i, g_blastAt.at);
}

static void ChainFrom(int who, u8* bomb) {  // one of his mines goes off (bombs.h)
    if (who < 1 || !WackyHas(who, W_CHAIN)) return;
    int n = 0;
    for (auto& o : g_bomb)
        if (o.bomb && o.bomb != bomb && o.who == who && Readable(o.bomb, 0x160) && !o.bomb[0x15C] && !o.bomb[0x15D])
            BangLater(o.bomb, who, 0.3f * ++n);
    if (n) Log("wacky: %d more mines of player %d follow", n, who);
}

// ---- hits
static void WackyPush(u8* g, int by, float far_, float high, bool pull) {
    float at[3];
    WorldPos(P[by].geom, at);
    ((void(__fastcall*)(void*, void*, float*, int, int))0x634460)(g, 0, at, 1, 0);
    Fly(g, by, far_, high, pull);
}

static void WackyPlaces(int i, u8* g) {
    float a[3], b[3], m[9];
    WorldPos(P[i].geom, a);
    RootOf(g, m, b);
    MovePlayer(i, b);
    PersonTo(g, a);  // not only his body, or the game puts him back (report 229)
    Log("wacky: player %d and %p swap places, %.0f %.0f %.0f and %.0f %.0f %.0f", i, g, a[0], a[1], a[2], b[0], b[1], b[2]);
}

// The same hit once more, on somebody else. The record (guide: SHitInfo, COLI) names the place in the world: it moves along.
static void HitToo(int i, u8* from, u8* to, void* info) {
    u32 v[6];
    u8 coli[0x68];
    memcpy(v, info, sizeof v);
    if (!Readable((void*)v[0], sizeof coli)) return;
    memcpy(coli, (void*)v[0], sizeof coli);
    v[0] = (u32)coli;
    if (from != to) {
        float a[3], b[3];
        WorldPos(from, a), WorldPos(to, b);
        for (int k = 3; k <= 6; k += 3) {  // the place is one of the two, the other is a direction
            float* p = (float*)coli + k;
            if (fabsf(p[0] - a[0]) + fabsf(p[1] - a[1]) + fabsf(p[2] - a[2]) < 500)
                for (int q = 0; q < 3; q++) p[q] += b[q] - a[q];
        }
    }
    About a(g_n < 2 ? 0 : i);
    oHit(to, 0, v);
}

static int PeopleNear(u8* of, float far_, u8** out, int most) {  // alive, nearest first
    float a[3], p[3], d[16];
    int n = 0;
    most = min(most, 16);
    WorldPos(of, a);
    for (auto& g : g_guard) {
        if (!g.geom || g.geom == of || !Human(g.geom)) continue;
        WorldPos(g.geom, p);
        const float x = p[0] - a[0], z = p[2] - a[2], w = sqrtf(x * x + z * z);
        if (w > far_ || fabsf(p[1] - a[1]) > 250) continue;
        int k = n < most ? n++ : n;
        if (k == most && d[--k] <= w) continue;
        for (; k > 0 && d[k - 1] > w; k--) d[k] = d[k - 1], out[k] = out[k - 1];
        d[k] = w, out[k] = g.geom;
    }
    return n;
}

#include "limp.h"

static bool WackyNew(int i) {  // the pellets of one shell count once
    static DWORD last[MAXP + 1];
    const DWORD now = GetTickCount();
    const bool is = now - last[i] >= 60;
    if (is) last[i] = now;
    return is;
}

static bool Rage(u8* g, int by, u32 target, float lasts);  // rampage.h
static void RageTurn(), RageForget(), AmmoTurn();
static bool Rampant(u8* g), IsZombie(u8* g);  // zombies.h
static void MakeZombie(u8* g);

static bool TrickRounds(int i) { return WackyHas(i, W_ZOMBIE) || WackyHas(i, W_SLEEPY) || WackyHas(i, W_RAMPAGE); }

// Swap, magnet and party rounds hurt like any other shot, and then comes the trick, whether he lives or not (owner, 31 December:
// they were "useless in a gun fight").
static bool ThrowRounds(int i) { return WackyHas(i, W_SWAP) || WackyHas(i, W_MAGNET) || WackyHas(i, W_PARTY); }

static void ThrowNow(int i, u8* g) {
    if (WackyHas(i, W_MAGNET)) {
        float a[3], b[3];
        WorldPos(P[i].geom, a), WorldPos(g, b);
        // the air and the floor hold him back
        const float x = b[0] - a[0], z = b[2] - a[2], l = max(1.0f, sqrtf(x * x + z * z)),
                    way = min(3000.0f, max(0.0f, l - 60)) * 1.7f;
        const float t = 0.5f + way / 2500, v[3] = { -x / l * way / t, (a[1] - b[1]) / t + LIMP_G * t / 2, -z / l * way / t };
        if (!LimpThrow(i, g, v)) WackyPush(g, i, max(0.0f, l - 120), 160, true);
    } else if (WackyHas(i, W_PARTY)) {
        const float v[3] = { 0, 1250, 0 };
        if (!LimpThrow(i, g, v)) WackyPush(g, i, 30, 260, false);
    }
    if (WackyHas(i, W_PARTY)) {
        const float up[3] = { 0, 5, 0 };
        float a[3];
        WorldPos(g, a);
        a[1] += 120;
        Coins(5, a, up, 3);
    }
    if (WackyHas(i, W_SWAP)) WackyPlaces(i, g);
}

static int HandStep(int i, int k);  // ammo.h
static bool DartGun(int i);

// "Knockback rounds" (wish 289), to buy: whoever is hit becomes a rag doll and flies some metres away from the shooter. The shot
// hurts as ever. Not together with darts, whoever sleeps stays where he is; the free rounds of the wacky upgrades go first.
static void KnockBack(int i, u8* g) {
    const int step = HandStep(i, PLUS_KNOCK);
    if (!step || !Human(g) || DartGun(i) || g == g_dartHit || TrickRounds(i) || WackyHas(i, W_CANNON) || Rampant(g) ||
        IsZombie(g))
        return;
    if (Limp* l = LimpOf(g))
        if (GameSeconds() - l->at < 0.3f) return;  // one shot of a shotgun hits several times
    float a[3], b[3];
    WorldPos(P[i].geom, a), WorldPos(g, b);
    static const float AWAY[3] = { 330, 740, 1190 }, UP[3] = { 290, 370, 450 };  // cm a second, measured for 2, 4 and 6 m
    const float x = b[0] - a[0], z = b[2] - a[2], l = max(1.0f, sqrtf(x * x + z * z)), way = AWAY[step - 1] / l;
    const float v[3] = { x * way, UP[step - 1], z * way };
    const bool ok = LimpThrow(i, g, v);
    Log("ammo: player %d, knockback rounds %d: %p %s", i, step, g, ok ? "flies" : "stays");
}

static bool TricksOn(int i, u8* g) {
    if (!TrickRounds(i) || !Human(g) || Rampant(g) || IsZombie(g)) return false;  // a zombie can be shot down
    if (!WackyNew(i)) return true;
    Log("wacky: player %d plays a trick on %p", i, g);
    ThrowNow(i, g);
    if (WackyHas(i, W_ZOMBIE) && !IsZombie(g)) MakeZombie(g);
    if (WackyHas(i, W_SLEEPY) && g != g_dartHit)
        (*(int(__fastcall***)(void*, void*, u32, void*, void*))g)[0x120 / 4](g, 0, 0x92D, 0, 0);
    if (WackyHas(i, W_RAMPAGE)) Rage(g, i, 0, 1e9f);
    return true;
}

static int g_wackyFaults;
static u8* g_livedBefore;  // whom this shot meets, if he was alive
static int g_headsBefore;
static int HeadShots(int i);

static bool CannonShot(int i, u8* g, void* info);

static bool WackyBefore(int i, u8* g, void* info) {  // hits.h: true if the shot itself does nothing, or not yet
    if (g_wackyFaults > 2 || i < 1 || !WackyAny() || !Readable(g, 0xA4C)) return false;
    __try {
        g_livedBefore = Dead_(g) ? 0 : g;
        g_headsBefore = HeadShots(i);
        return TricksOn(i, g) || CannonShot(i, g, info);
    } __except (1) { Log("wacky: a trick failed"), g_wackyFaults++; }
    return false;
}

static bool RaSeen(u8* t);  // randomiser.h

static int g_rouletteLast;  // test: "hold" without a number

static void Roulette(int i) {  // a gun he does not have yet, small enough to put away
    Kinds from, all = KitHas(ALL_SMALL);
    for (int t : KitHas(ALL_SMG)) all.push_back(t);
    for (int t : all)
        // below 10: the agency's own, which have a model only if somebody packed them in the menu (reports 151 and 162)
        if (t >= 10 && !Carried(i, t) && RaSeen(TemplateOf(t)) && (u32)((int(__cdecl*)(int))0x648F00)(t) <= 1) from.push_back(t);
    if (from.empty()) return;
    const int type = from[KitRand((u32)from.size())], was = SwitchTo(i);
    ((void*(__fastcall*)(void*, void*, int, bool))0x617DC0)(P[i].geom + 0xB40, 0, type, true);
    SwitchTo(was);
    g_rouletteLast = type;
    Log("wacky: gun roulette, player %d gets '%s'", i, ItemName(type));
}

static DWORD g_slowUntil;
static const float SLOW = 0.25f;

static void SlowTime(bool on) {  // guide: Set_TimeMultiplier; does nothing while the last stand holds it (0x443320)
    ((float(__fastcall*)(void*, void*, float))0x4432F0)(Sys(), 0, on ? SLOW : 1);
    g_slowUntil = on ? GetTickCount() + 1500 : 0;
}

// What a hit takes away is taken in his script's next turn, so whether he died of it, and by the head, is seen a moment later.
static struct {
    u8* who;
    DWORD at;
    int heads;
} g_lastHit[MAXP + 1];

static int HeadShots(int i) { return g_n < 2 ? *(int*)(0x9B2538 + 0x28) : g_stat[i][S_HEAD]; }  // stats.h: the game's own count

static void HitsEnd() {  // once a frame
    BlastDue();
    for (int i = 1; i <= g_n; i++) {
        auto& h = g_lastHit[i];
        if (!h.at) continue;
        if (HeadShots(i) > h.heads) {
            h.heads = HeadShots(i);
            if (WackyHas(i, W_SLOWHEAD) && WackySays(i, W_SLOWHEAD)) SlowTime(true);
        }
        const bool dead = h.who && Dead_(h.who);
        if (dead) h.who = 0;
        if (dead && WackyHas(i, W_ROULETTE)) Roulette(i);
        if (GetTickCount() - h.at > 1500) h.at = 0;
    }
}

static void Rounds(int i, u8* g, void* info) {
    if (*(u32*)g != 0x795334 || *(u32*)(g + 0xA48)) return;
    if (g_livedBefore == g) {
        auto& h = g_lastHit[i];
        if (!h.at) h.heads = g_headsBefore;
        h.who = g, h.at = GetTickCount();
    }
    g_livedBefore = 0;
    if (WackyHas(i, W_GOLDEN)) {
        if (!Dead_(g)) {  // guide: ZHM3Actor::DieByForce. What a hit takes away is only taken in his script's next turn
            float at[3], d[3] = { 0, 0, 1 };
            WorldPos(g, at);
            Hurt(g, i);
            About a(i);
            (*(void(__fastcall***)(void*, void*, float*, float*, float, u32))g)[0x5F4 / 4](g, 0, at, d, 0.1f, P[i].ref);
            Log("wacky: golden gun of player %d%s", i, Dead_(g) ? "" : ", he still lives");
        }
    }
    if (WackyHas(i, W_VAMPIRE)) {
        const float was = Health(P[i].geom);
        ((void(__fastcall*)(void*, void*, float, bool))0x5FB880)(P[i].geom, 0, 10, false);
        char t[40];
        sprintf_s(t, "%.0f -> %.0f", was, Health(P[i].geom));
        WackySays(i, W_VAMPIRE, t);
    }
    u8* near_[16];
    if (WackyHas(i, W_SHARED)) {
        const int n = PeopleNear(g, 500, near_, 8);
        for (int k = 0; k < n; k++) HitToo(i, g, near_[k], info);
        Log("wacky: %d others feel the shot of player %d", n, i);
    } else if (WackyHas(i, W_RICOCHET) && PeopleNear(g, 1000, near_, 1)) {
        Log("wacky: the shot of player %d goes on to %p", i, near_[0]);
        HitToo(i, g, near_[0], info);
    }
    if (!WackyNew(i)) return;
    if (WackyHas(i, W_BLAST)) {
        float a[3];
        WorldPos(g, a);
        a[1] += 100;
        Blast(i, a);
    }
    if (WackyHas(i, W_LUCKY)) Lucky(i, g);
}

static void WackyHit(int i, u8* g, void* info) {  // hits.h, after the shot
    static bool in;
    if (in || g_wackyFaults > 2 || i < 1 || !info || !WackyAny() || !Readable(g, 0xA4C)) return;
    in = true;
    __try {
        // alive before the shot; he only falls when his script gets its turn, so he can be moved now
        if (ThrowRounds(i) && g_livedBefore == g && Human(g) && !Rampant(g) && !IsZombie(g) && WackyNew(i)) {
            Log("wacky: player %d hits %p and plays a trick", i, g);
            ThrowNow(i, g);
        }
        Rounds(i, g, info);
    } __except (1) { Log("wacky: a round failed"), g_wackyFaults++; }
    in = false;
}

// Hair trigger, on every gun: a gun remembers when it fired last (guide: ZItemWeapon::m_fTimeLastShot, +0xA4) and is ready again
// after the time that is the same for all guns of its kind (+0xDC of the pattern). So the gun in his hand is told that its last
// shot was earlier; everybody else's guns of that kind stay as they are.
static void HairTrigger(int i) {
    static float told[MAXP + 1];
    u8* gun = WackyHas(i, W_HAIR) && !Gone(i) ? (u8*)InHand(i) : 0;
    if (!gun || !Readable(gun, 0xB0) || !IsKind(gun, 0x771B64 + 0x38)) return;
    float& last = *(float*)(gun + 0xA4);
    if (last <= 0 || last == told[i]) return;
    u8* kind = (*(u8 * (__fastcall***)(void*, void*)) gun)[0x274 / 4](gun, 0);
    if (!kind || !Readable(kind, 0xE0)) return;
    const float wait = *(float*)(kind + 0xDC);
    if (wait > 0 && wait < 5) last -= wait * 2 / 3, WackySays(i, W_HAIR);
    told[i] = last;
}

// Cannon rounds: the shot counts at once, and the body that falls gets a push many times as strong (report 237). The original
// pushes every falling body in one place (guide: CRagdoll2::Hit, PC 0x570550; +0x238 whose body it is). People only fall when
// their script gets its turn (run ca1: 12 hits in one go, still standing). So whoever still stands after a moment is hit again;
// whom the mission protects flies as he stands, and the shot counts when he comes down.
struct Shot {
    u8* who;
    int by;
    u32 v[6];
    u8 coli[0x68];
    float at, from[3];
    int hits;
    bool thrown;  // he is in the air already
};

static Shot g_flung[8], g_cannoned[8];

static void ShotAgain(Shot& s) {  // the same shot, where he is now
    float p[3];
    WorldPos(s.who, p);
    for (int k = 3; k <= 6; k += 3) {
        float* c = (float*)s.coli + k;
        if (fabsf(c[0] - s.from[0]) + fabsf(c[1] - s.from[1]) + fabsf(c[2] - s.from[2]) < 500)
            for (int q = 0; q < 3; q++) c[q] += p[q] - s.from[q];
    }
    memcpy(s.from, p, 12);
    s.v[0] = (u32)s.coli;
    HitToo(s.by, s.who, s.who, s.v);
}

static void ShotKeep(Shot& s, int i, u8* g, void* info, float at) {
    s.who = g, s.by = i, s.at = at, s.hits = 0, s.thrown = false;
    memcpy(s.v, info, sizeof s.v);
    memcpy(s.coli, (void*)s.v[0], sizeof s.coli);
    WorldPos(g, s.from);
}

typedef void(__fastcall* BodyHit_t)(u8*, void*, const float*, const float*, float);
static BodyHit_t oBodyHit;

static void __fastcall hBodyHit(u8* body, void* e, const float* at, const float* dir, float force) {
    u8* const who = *(u8**)(body + 0x238);
    for (auto& f : g_flung) {
        if (!f.who || f.who != who || GameSeconds() - f.at > 2.5f) continue;
        if (f.thrown) return;  // the shot that counts: no second push against his way
        static const float times = Ini("cannon", 800) / 100.0f;
        const float l = max(sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]), 1e-3f);
        const float up[3] = { dir[0], dir[1] + l * .35f, dir[2] };  // not along the floor
        Log("wacky: player %d, cannon: body of %p pushed with %.2f instead of %.2f", f.by, who, max(force, .5f) * times, force);
        f.who = 0;
        return oBodyHit(body, e, at, up, max(force, .5f) * times);
    }
    // the shot that made him fly also pushes him when he dies, away from the shooter: not against a magnet round
    if (Limp* l = LimpOf(who))
        if (GameSeconds() - l->at < 1.5f) return;
    oBodyHit(body, e, at, dir, force);
}

static void CannonHook() {
    const u8 was[] = { 0x81, 0xEC, 0x90, 0, 0, 0, 0x56, 0x8B, 0xB4, 0x24, 0x9C, 0, 0, 0 };
    if (!Detour(0x570550, was, sizeof was, (void*)hBodyHit, (void**)&oBodyHit)) Log("wacky: bodies are pushed in another way");
}

static bool Flung(int i, u8* g, void* info) {
    if (!oBodyHit) return false;
    for (auto& f : g_flung)
        if (f.who == g && Human(g)) return true;
    Shot* f = &g_flung[0];
    for (auto& o : g_flung)
        if (!o.who || GameSeconds() - o.at > 2.5f) f = &o;
    ShotKeep(*f, i, g, info, GameSeconds());
    f->hits = 1;
    Log("wacky: player %d, cannon: %p at %.0f %.0f %.0f", i, g, f->from[0], f->from[1], f->from[2]);
    HitToo(i, g, g, info);
    float a[3];
    WorldPos(P[i].geom, a);
    const float x = f->from[0] - a[0], z = f->from[2] - a[2], l = max(1.0f, sqrtf(x * x + z * z));
    const float v[3] = { x / l * 5000, 1200, z / l * 5000 };  // "maybe make the cannon rounds throw even further"
    f->thrown = LimpThrow(i, g, v);
    return true;
}

static void FlungTurn() {
    for (auto& f : g_flung) {
        const float age = GameSeconds() - f.at;
        if (!f.who || (age < .4f && age >= 0)) continue;
        if (!Human(f.who)) {
            if (age > 2.5f || age < 0) f.who = 0;
            continue;
        }
        if (f.hits < 6) {
            f.at = GameSeconds(), f.hits++;
            ShotAgain(f);
            continue;
        }
        if (f.thrown) {  // the mission protects him: he gets up again (LimpTurn)
            f.who = 0;
            continue;
        }
        Log("wacky: cannon: %p does not fall, he flies as he stands", f.who);
        for (auto& s : g_cannoned)
            if (!s.who) {
                s = f, s.at = GameSeconds() + FLY_SECS + 0.1f;
                WackyPush(f.who, f.by, 1200, 260, false);
                break;
            }
        f.who = 0;
    }
}

static bool CannonShot(int i, u8* g, void* info) {
    if (!WackyHas(i, W_CANNON) || !Human(g) || !info || !Readable((void*)*(u32*)info, 0x68)) return false;
    for (auto& s : g_cannoned)
        if (s.who == g) return true;  // in the air already
    if (Flung(i, g, info)) return true;
    for (auto& s : g_cannoned) {
        if (s.who) continue;
        ShotKeep(s, i, g, info, GameSeconds() + FLY_SECS + 0.1f);
        WackyPush(g, i, 1200, 260, false);
        return true;
    }
    return false;
}

static void ShotsLand() {
    FlungTurn();
    LimpTurn();
    for (auto& s : g_cannoned) {
        if (!s.who || GameSeconds() < s.at) continue;
        if (Human(s.who)) ShotAgain(s);
        s.who = 0;
    }
}

// ---- where a coin lands
static struct Landing {
    u8* coin;
    int who;
    float thrown, still, at[3];
    float fell;  // how far in the last frame
} g_landing[8];

static void WatchCoin(int i, u8* coin) {
    if (!WackyHas(i, W_SWAPCOIN) && !WackyHas(i, W_BLASTCOIN) && !WackyHas(i, W_GIANT)) return;
    Landing* f = &g_landing[0];
    for (auto& l : g_landing)
        if (!l.coin || l.thrown < f->thrown) f = &l;
    *f = { coin, i, GameSeconds(), GameSeconds(), { 0, 0, 0 }, 0 };
}

static void GiantCoin(int i, u8* coin) {
    u8* near_[16];
    const int n = PeopleNear(coin, 300, near_, 16);
    for (int k = 0; k < n; k++)
        (*(int(__fastcall***)(void*, void*, u32, void*, void*))near_[k])[0x120 / 4](near_[k], 0, 0x92D, 0, 0);
    float m[9], p[3];
    GetXf(coin, m, p);
    for (float& f : m) f *= 25;
    p[1] += 5;
    (*(void(__fastcall***)(void*, void*, float*, float*))coin)[0x94 / 4](coin, 0, m, p);
    Log("wacky: the giant coin of player %d knocks out %d", i, n);
}

// At once when it touches the ground (wish of the owner, 28 December: "I want it instantly"), not only when it has come to
// rest: a floor close under it while it comes down, or a bounce. Where nobody could stand it may roll on until it lies still.
static void CoinsLand() {
    ThrowLook();
    const float now = GameSeconds();
    for (auto& l : g_landing) {
        if (!l.coin) continue;
        if (now < l.thrown || now - l.thrown > 15 || !Readable(l.coin, 0x60) || Gone(l.who)) {
            l.coin = 0;
            continue;
        }
        float p[3], h, on[3];
        WorldPos(l.coin, p);
        const bool first = !l.at[0] && !l.at[2];
        const float down = first ? 0 : l.at[1] - p[1];
        if (fabsf(p[0] - l.at[0]) + fabsf(p[1] - l.at[1]) + fabsf(p[2] - l.at[2]) > 3) l.still = now;
        const float over[3] = { p[0], p[1] + 8, p[2] };
        const bool lies = now - l.thrown > 0.5f && now - l.still > 0.25f,
                   touches = now - l.thrown > 0.15f && (down > 0 || l.fell > 1) && Blocked(over, 0, -28, 0, 0x40, on);
        l.fell = down;
        memcpy(l.at, p, 12);
        if (!lies && !touches) continue;
        // a floor that carries a 47, not only one the eye sees
        const float top[3] = { p[0], p[1] + 60, p[2] };
        const bool stands = FloorAt(p[0], p[1] + 50, p[2], &h) && Blocked(top, 0, -120, 0, 0x40, on),
                   swaps = WackyHas(l.who, W_SWAPCOIN) && !WackyHas(l.who, W_BLASTCOIN);
        if (swaps && !stands && !lies) continue;
        u8* const coin = l.coin;
        l.coin = 0;
        Log("wacky: the coin of player %d %s at %.0f %.0f %.0f, %.1f s after the throw", l.who, lies ? "lies" : "lands", p[0],
            p[1], p[2], now - l.thrown);
        if (WackyHas(l.who, W_GIANT)) GiantCoin(l.who, coin);
        if (WackyHas(l.who, W_BLASTCOIN)) {
            p[1] += 20;
            Blast(l.who, p);
        } else if (swaps && stands) {
            p[1] = on[1] + 2;
            MovePlayer(l.who, p);
        } else if (swaps)
            Log("wacky: nobody can stand there");
    }
}

// ---- mines
static struct Frozen {
    u8* who;
    float m[9], p[3], until;
} g_iced[32];

static void MineTrick(u8* bomb, int who, bool freeze) {
    u8* near_[16];
    const int n = PeopleNear(bomb, 600, near_, 16);
    Log("wacky: %s mine of player %d, %d people", freeze ? "freeze" : "party", who, n);
    for (int k = 0; k < n; k++) {
        if (!freeze) {
            WackyPush(near_[k], who, 60, 280, false);
            continue;
        }
        for (auto& f : g_iced)
            if (!f.who || f.who == near_[k]) {
                f.who = near_[k], f.until = GameSeconds() + 10;
                RootOf(f.who, f.m, f.p);
                break;
            }
    }
    if (!freeze) {
        const float up[3] = { 0, 6, 0 };
        float a[3];
        WorldPos(bomb, a);
        a[1] += 40;
        Coins(12, a, up, 4);
    }
}

static void MineHop(u8* bomb) {
    static float last;
    const float now = GameSeconds();
    if (now >= last && now - last < 0.8f) return;
    last = now;
    const float v[3] = { (rand() % 601 - 300) / 100.0f, 7, (rand() % 601 - 300) / 100.0f };
    Toss(bomb, v);
}

// Rubber duck: people near it hear something odd, as they hear a coin (guide: ZHM3Actor::OnSound takes a list of what there is to
// hear; this one has a single entry).
static struct {
    void** table;
    Heard one;
} g_quack;

static void __fastcall QuackInit(void* t, void* e, int* run) { *run = 0; }

static Heard* __fastcall QuackNext(void* t, void* e, int* run) { return (*run)++ ? 0 : &g_quack.one; }

static void DuckTurn(u8* bomb) {
    static float last;
    const float now = GameSeconds();
    if (!oSound || (now >= last && now - last < 1.5f)) return;
    last = now;
    static void* table[0x80 / 4];
    table[0x50 / 4] = (void*)QuackInit, table[0x68 / 4] = (void*)QuackNext;
    g_quack.table = table;
    WorldPos(bomb, g_quack.one.at);
    g_quack.one.what = 17;
    g_quack.one.whose = g_quack.one.from = IdOf(*(u8**)(bomb + 4));
    u8* near_[16];
    const int n = PeopleNear(bomb, 1500, near_, 16);
    for (int k = 0; k < n; k++) {
        float p[3];
        WorldPos(near_[k], p);
        const float x = p[0] - g_quack.one.at[0], z = p[2] - g_quack.one.at[2];
        g_quack.one.far_ = sqrtf(x * x + z * z);
        oSound(near_[k], 0, &g_quack);
    }
    static int said;
    if (said++ < 20) Log("wacky: the duck calls, %d people hear it", n);
}

// ---- on the player
static float g_truth[MAXP + 1], g_fast[MAXP + 1];  // until when, seconds of the game

static bool WackyKey(int i) {  // gear.h, cards.h: every lock opens for him
    if (i < 1 || i > MAXP) return false;
    const float left = g_truth[i] - GameSeconds();
    if (WackyHas(i, W_KEY)) return WackySays(i, W_KEY);
    return left > 0 && left <= 120 && WackySays(i, W_TRUTH, "opens a lock");
}

// Stimulant (a normal upgrade, report 223): a third faster for 60 s. Energy drink (wacky): two and a half times as fast for 20 s.
// The faster one counts.
static const float STIM_FOR = 60, STIM_MORE = 0.35f, DRINK_FOR = 20, DRINK_MORE = 1.5f;
static float g_stim[MAXP + 1];  // until when, seconds of the game

static float Left(const float* until, int i, float most) {  // 0: not, or a saved game has turned the clock back
    const float left = until[i] - GameSeconds();
    return left > 0 && left <= most ? left : 0;
}

static void EnergyDrink(int i) {  // gear.h: painkillers or adrenaline
    if (i < 1 || i > MAXP) return;
    if (WackyHas(i, W_ENERGY) && WackySays(i, W_ENERGY)) g_fast[i] = GameSeconds() + DRINK_FOR;
    if (!GearHas(i, OG_STIM)) return;
    g_stim[i] = GameSeconds() + STIM_FOR;
    Log("health: the stimulant makes player %d faster for %.0f s", i, STIM_FOR);
}

// The original works out his step in one place (guide: ZHM3MovementPrimaryMove::CalcNewSpeed, PC 0x61D710, slot 27 of the table
// at
// 0x793274) and then looks for walls, floors and stairs and turns the legs by the way he has gone: so all of that fits by itself.
// (Pushing him along afterwards did not work: the game puts a 47 back after a small step. Run st1: nothing at all instead of a
// third, a fifth instead of twice as fast.)
typedef void(__fastcall* Speed_t)(u8*, void*, const float*, const float*, float*, float*);
static Speed_t oSpeed;

static void __fastcall hSpeed(u8* t, void* e, const float* m, const float* p, float* speed, float* angle) {
    oSpeed(t, e, m, p, speed, angle);
    const int i = IndexOf(*(u8**)(t + 0x38));
    if (i < 1 || i > MAXP || !speed) return;
    const float more = Left(g_fast, i, DRINK_FOR) ? DRINK_MORE : Left(g_stim, i, STIM_FOR) ? STIM_MORE : 0;
    speed[0] *= 1 + more, speed[2] *= 1 + more;
}

static void SpeedHook() {
    void** s = (void**)0x793274 + 27;
    if ((u32)*s == 0x61D710)
        oSpeed = (Speed_t)PatchSlot(s, (void*)hSpeed);
    else
        Log("wacky: walking differs, nobody gets faster");
}

static bool ThroughScope(int v);

static void EnergyText(int W, int H) {  // above the health: how long he stays fast
    if (!g_mission || Paused()) return;
    const float d = HudDots(), s = RankSize(d);
    for (int v = 1; v <= g_n; v++) {
        const float drink = Left(g_fast, v, DRINK_FOR), left = drink ? drink : Left(g_stim, v, STIM_FOR);
        float x, y;
        if (!left || Gone(v) || ThroughScope(v) || !RankCorner(v, W, H, &x, &y)) continue;
        char t[40];
        sprintf_s(t, "%s %d", drink ? "ENERGY DRINK" : "STIMULANT", (int)ceilf(left));
        y -= floorf(42 * d + .5f);
        OvWord(x + max(1.0f, d), y + max(1.0f, d), s, t, 0xB0000000);
        OvWord(x, y, s, t, drink ? 0xFFD9A6FF : 0xFFEEF0F0);
    }
}

// Quick change: both ways to change clothes play their movement at a speed that stands in the program as a number (guide:
// ZHitmanActionChangeClothesFromBody and FromBundle, Execute). It is raised while his own begins.
static const u32 FROM_BODY = 0x790664, FROM_BUNDLE = 0x7906D4;
typedef bool(__fastcall* Clothes_t)(u8*, void*);
static Clothes_t oFromBody, oFromBundle;

static bool ClothesFast(Clothes_t begin, u8* a, u32 speedAt) {
    float& speed = *(float*)speedAt;
    const bool fast = WackyHas(IndexOf(*(void**)(a + 0x10)), W_CLOTHES);
    if (fast) speed = 4, FlushInstructionCache(GetCurrentProcess(), &speed, 4);
    const bool is = begin(a, 0);
    if (fast) speed = 1, FlushInstructionCache(GetCurrentProcess(), &speed, 4);
    if (fast) Log("wacky: a quick change of clothes");
    return is;
}

static bool __fastcall hFromBody(u8* a, void* e) { return ClothesFast(oFromBody, a, 0x60D9FD); }

static bool __fastcall hFromBundle(u8* a, void* e) { return ClothesFast(oFromBundle, a, 0x60DD7A); }

static void LowGravity() {  // guide: g_lGravity, particle.cpp; for bodies and things, not for people on their feet
    int& g = *(int*)0x7FD570;
    bool low = false;
    for (int i = 1; i <= g_n; i++) low |= WackyHas(i, W_GRAVITY);
    if (g != (low ? 1500 : 300)) return;
    g = low ? 300 : 1500;
    Log("wacky: gravity %d", g);
}

static bool g_livedOn[MAXP + 1];

static bool SecondLife(int i, u8* h, float hurt) {  // gear.h: this would be the end of him
    if (i < 1 || g_livedOn[i] || !WackyHas(i, W_SECOND) || *(float*)(h + 0xFA4) <= 0 || hurt < *(float*)(h + 0xFA4)) return false;
    g_livedOn[i] = true;
    *(float*)(h + 0xFA4) = *(float*)(h + 0xFA8);
    Log("wacky: the second life of player %d begins", i);
    return true;
}

static float RubberVest(int i, float hurt) {  // gear.h: a shot hits him
    if (i < 1 || !WackyHas(i, W_RUBBER)) return hurt;
    static DWORD last;
    if (g_acting && !g_struckBang && GetTickCount() - last > 800 && Human(g_acting->geom)) {
        last = GetTickCount();
        WackyPush(g_acting->geom, i, 350, 120, false);
    }
    return hurt * 0.2f;
}

// "nobody sees him": when he first falls below 40 % of his health, once per mission
static float g_ghost[MAXP + 1];  // seconds of the game when it began

static bool GhostNow(int i) {  // hits.h: is he to be seen?
    static const int test = Ini("unseen", 0);  // test: never
    if (test) return true;
    const float t = GameSeconds() - g_ghost[i];
    return g_ghost[i] > 0 && t >= 0 && t < 10;
}

static void GhostFrame(int i) {
    if (g_ghost[i] || !WackyHas(i, W_GHOST) || Gone(i)) return;
    const float h = Health(P[i].geom);
    if (h <= 0 || h >= 40) return;
    g_ghost[i] = max(0.01f, GameSeconds());
    Log("wacky: nobody sees player %d for 10 s", i);
}

// Something from a syringe reaches somebody: true if he is a zombie now and nothing else is to happen to him.
static bool Injected(int i, u8* g) {
    if (i && WackyHas(i, W_TRUTH) && Human(g)) {
        g_truth[i] = GameSeconds() + 120;
        Log("wacky: player %d has heard everything about the locks", i);
    }
    if (!i || !WackyHas(i, W_ZOMBIEDART) || !Human(g)) return false;
    Log("wacky: the syringe of player %d makes a zombie of %p", i, g);
    MakeZombie(g);
    return true;
}

// by way of food or drink (hits.h, every kind of harm comes past there): kind 13 poison, 14 anaesthetic
static bool ZombieDart(u8* g, u32* v) {
    const u32 kind = v[0x80 / 4];
    return (kind == 13 || kind == 14) && Injected(ByRef(v[3]), g);
}

// The needle itself does no harm of a kind of its own: the attack from behind says "dead" or "unconscious" to the victim (guide:
// ZHM3MovementKillTargetAnimLineup::SendDamageCommand and ForceTargetRagdoll). Attack: attacker +0x4DC, victim +0x4E0, weapon
// +0x5EC, "kills" +0x503, "has fallen" +0x4D5.
static int Needle(u8* a) {  // the kind of syringe, 0: it is something else
    u8* const w = GeomOf(*(u32*)(a + 0x5EC));
    const int type = w && Readable(w, 8) ? ((int(__cdecl*)(void*))0x617EB0)(w) : 0;  // as the game asks there
    return (type >= 51 && type <= 54) || type == 199 ? type : 0;
}

static void __fastcall hStabFalls(u8* a, void* e) {
    if (Needle(a) && WackyHas(IndexOf(*(void**)(a + 0x4DC)), W_ZOMBIEDART)) return;  // he stays on his feet
    ((void(__fastcall*)(void*, void*))0x6267B0)(a, 0);
}

static void __fastcall hStabDone(u8* a, void* e) {
    const int type = Needle(a);
    if (type && Injected(IndexOf(*(void**)(a + 0x4DC)), *(u8**)(a + 0x4E0))) {
        u8* const level = *(u8**)(*(u8**)0x81F83C + 0xA48);
        if (level) (*(void(__fastcall***)(void*, void*, int))level)[0x18C / 4](level, 0, type);  // guide: OnHitmanUseSyringe
        return;
    }
    ((void(__fastcall*)(void*, void*))0x6265E0)(a, 0);
}

// Decoy rounds: the sound of the bullet going into a wall counts as the clink of a coin (event 17 in place of 11), so they come
// to look instead of being alarmed. The shot itself makes no sound at all, for people and for the players (report 242): the sound
// of a shot and what people hear of it are one call (guide: ZHM3ItemWeapon::FireRound, PC 0x64DCA6 and following).
// The same for tranquilliser and sleepy rounds, and where they land nobody hears it either (report 287).
static bool DartGun(int i);  // ammo.h

static void __fastcall hDecoyShot(void* gun, void* e, u32 sound, u32 event) {
    if (gun == g_loudGun && GetTickCount() - g_loudAt < 300 &&
        (WackyHas(g_loud, W_DECOY) || WackyHas(g_loud, W_TELE) || DartGun(g_loud))) {
        static int said;
        if (said++ < 20) Log("wacky: silent round of player %d, no sound %lu, event %lu", g_loud, sound, event);
        return;
    }
    ((void(__fastcall*)(void*, void*, u32, u32))0x64B840)(gun, 0, sound, event);
}

// Teleport rounds (report 243): the player follows his bullet, a little before the wall and down to the floor below. Done in the
// next frame, not while the bullet is still flying.
static struct {
    bool on;
    float at[3];
    DWORD last;
} g_tele[MAXP + 1];

static void TeleTurn() {
    for (int i = 1; i <= g_n; i++) {
        auto& t = g_tele[i];
        if (!t.on) continue;
        t.on = false;
        if (Gone(i)) continue;
        float a[3], on[3], h;
        WorldPos(P[i].geom, a);
        float d[3] = { a[0] - t.at[0], a[1] + 140 - t.at[1], a[2] - t.at[2] };
        const float l = max(sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), 1.0f);
        bool went = false;
        for (float back : { 50.0f, 90.0f, 140.0f }) {
            if (went || back > l) break;
            const float p[3] = { t.at[0] + d[0] / l * back, t.at[1] + d[1] / l * back + 10, t.at[2] + d[2] / l * back };
            if (!Blocked(p, 0, -3000, 0, 0x40, on) || !FloorAt(on[0], on[1] + 50, on[2], &h)) continue;
            const float foot[3] = { on[0], on[1] + 20, on[2] };
            float roof[3];
            if (Blocked(foot, 0, 160, 0, 0x40, roof)) continue;  // no room for him
            const float to[3] = { on[0], on[1] + 2, on[2] };
            MovePlayer(i, to);
            went = true;
            Log("wacky: player %d follows the bullet from %.0f %.0f %.0f to %.0f %.0f %.0f", i, a[0], a[1], a[2], to[0], to[1],
                to[2]);
        }
        if (!went) Log("wacky: player %d: nobody can stand at %.0f %.0f %.0f", i, t.at[0], t.at[1], t.at[2]);
    }
}

// Every bullet that meets something (guide: ZProjectileBase::ShotImpact; bullet +0x38 the gun, COLI +0x18 the place in the world.
// The place the sound gets is the room's own, not the world's).
static int g_landsBy;  // whose bullet it is that lands just now, 0: nobody's of the players

static void __cdecl TeleSeen(u8* bullet, float* coli) {
    g_landsBy = 0;
    void* const gun = GeomOf(*(u32*)(bullet + 0x38));
    if (gun && Readable(gun, 0x100)) g_landsBy = IndexOf(ItemOwner(gun));
    static const int tell = Ini("landlog", 0);  // test: how far away it lands
    if (tell && g_landsBy) {
        float a[3];
        WorldPos(P[g_landsBy].geom, a);
        Log("bullet of player %d lands %.0f away", g_landsBy, sqrtf(powf(a[0] - coli[6], 2) + powf(a[2] - coli[8], 2)));
    }
    for (int i = 1; i <= g_n && WackyAny(); i++) {
        auto& t = g_tele[i];
        if (!gun || gun != InHand(i) || !WackyHas(i, W_TELE) || GetTickCount() - t.last < 250) continue;
        t.last = GetTickCount(), t.on = true;
        memcpy(t.at, coli + 6, 12);
    }
}

static __declspec(naked) void hLands() {
    __asm {
        push edi
        push ebx
        call TeleSeen
        add esp, 8
        mov eax, 0x4E5110
        jmp eax
    }
}

static u32 __fastcall hImpact(void* room, void* e, void* m, void* at, u32 sound, u32 event, u32 from, u32 x) {
    // Whose bullet it is, and not who has fired just now: at a short distance it lands before the shot is known, and a guard's
    // could
    // be taken for his (report 242, run rr1)
    const int i = g_landsBy;
    if (event == 11 && i && WackyHas(i, W_DECOY) && WackySays(i, W_DECOY)) event = 17;
    if (event == 11 && i && (WackyHas(i, W_TELE) || DartGun(i))) event = 0;
    return ((u32(__fastcall*)(void*, void*, void*, void*, u32, u32, u32, u32))0x4E9F30)(room, 0, m, at, sound, event, from, x);
}

static void RageHook();  // rampage.h

static void WackyHitsHook() {
    SpeedHook();
    RageHook();
    for (u32 at : { 0x64DD03, 0x64DD18, 0x64DD26, 0x64DD34, 0x64DD42, 0x64DD50 })
        if (!PatchCall(at, 0x64B840, (void*)hDecoyShot)) Log("wacky: a shot sounds in another way (%lx)", at);
    if (!PatchCall(0x53F4BC, 0x4E5110, (void*)hLands)) Log("wacky: bullets land in another way");
    if (!PatchCall(0x53F599, 0x4E9F30, (void*)hImpact)) Log("wacky: a bullet's impact works in another way");
    if (!PatchCall(0x629A9E, 0x6267B0, (void*)hStabFalls) || !PatchCall(0x629ACD, 0x6265E0, (void*)hStabDone))
        Log("wacky: syringes work in another way");
    DWORD o;
    if (*(float*)0x60D9FD == 1 && *(float*)0x60DD7A == 1 && *(u32*)FROM_BODY == 0x60D9A0 && *(u32*)FROM_BUNDLE == 0x60DD50) {
        VirtualProtect((void*)0x60D9FD, 0x400, PAGE_EXECUTE_READWRITE, &o);
        oFromBody = (Clothes_t)PatchSlot((void**)FROM_BODY, hFromBody);
        oFromBundle = (Clothes_t)PatchSlot((void**)FROM_BUNDLE, hFromBundle);
    } else
        Log("wacky: clothes are changed in another way");
}

static void WackyTurn() {  // once a frame
    TeleTurn();
    RageTurn();
    AmmoTurn();
    const float now = GameSeconds();
    if (g_slowUntil && GetTickCount() > g_slowUntil) SlowTime(false);
    for (auto& b : g_bang) {
        if (!b.bomb || now < b.at) continue;
        u8* t = b.bomb;
        b.bomb = 0;
        if (Readable(t, 0x160) && !t[0x15C] && !t[0x15D]) hBombMsg(t, 0, *(u32*)0x9B03EC, 0);
    }
    for (auto& f : g_iced) {
        if (!f.who) continue;
        if (now > f.until || f.until - now > 11 || !Human(f.who))
            f.who = 0;
        else
            RootTo(f.who, f.m, f.p);
    }
    CoinsLand();
    ShotsLand();
    HitsEnd();
    LowGravity();
    for (int i = 1; i <= g_n; i++) HairTrigger(i), GhostFrame(i);
}

static void WackyHitsForget() {
    RageForget();
    memset(g_bang, 0, sizeof g_bang);
    memset(g_landing, 0, sizeof g_landing);
    memset(g_iced, 0, sizeof g_iced);
    memset(g_tele, 0, sizeof g_tele), memset(g_cannoned, 0, sizeof g_cannoned), memset(g_flung, 0, sizeof g_flung),
        memset(g_limp, 0, sizeof g_limp), memset(g_glide, 0, sizeof g_glide), g_riseOf = 0, memset(g_shoved, 0, sizeof g_shoved);
    memset(g_livedOn, 0, sizeof g_livedOn);
    memset(g_lastHit, 0, sizeof g_lastHit);
    memset(g_ghost, 0, sizeof g_ghost);
    memset(g_truth, 0, sizeof g_truth);
    memset(g_fast, 0, sizeof g_fast);
    memset(g_stim, 0, sizeof g_stim);
    if (g_slowUntil) SlowTime(false);
}
