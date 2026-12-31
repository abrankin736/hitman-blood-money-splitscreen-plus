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
    // fights with the original's own script (report 217), and what his script is still to be told
    bool own, drew, brave;
    int order, rounds;  // order: 1 attack, 2 stop
    float asked, held, woken, scared, on;  // on: when he last had his target in sight
    int scares;
    u32 fright[2];  // how he answered a fright before (guide: objectInteraction, respondToThreat)
    float range;  // range: how far he engaged before he had a gun
    u32 state;
} g_rager[40];

static bool RaSeen(u8* t), RaKeepGun(u8* t);  // randomiser.h
static std::vector<u32> RaGuns(u8** all, int n);

static Rager* RagerOf(void* t) {
    for (auto& r : g_rager)
        if (r.who && r.who == t) return &r;
    return 0;
}

// Fighting as the original does it (report 217, agreed 30 December): cover, moving, following, reloading. Every person's script
// can do that, a civilian only has no gun and so runs away (guide: Alllevels_Human, AttackTargetState_run). When somebody picks
// up
// a gun the original does three things (GrabWeaponState_run): the weapon's values are loaded, which also marks him as armed, the
// target is set, and he goes over to attacking. The functions for it stand in the table each person's script carries, in the same
// place in all 14 files of the PC version (looked through: 385 kinds of people), and "attack this one" takes any person, not only
// 47. We call them the way a script does when it gets a message, while the engine is handing one out (guide: ZScriptC::Command,
// __ob_rt_call). armedown=0: as before, he stands still and shoots.
struct Creator {  // guide: SCRIPTCREATOR
    const char* name;
    int size, stateSize;
    void* state;
    Creator* parent;
};

struct ScriptSlot {  // guide: FUNCTIONCONTROLLER
    float(__cdecl* run)(void*);
    WORD size, data;
    void* strings;
};

struct ScriptFrame {  // guide: LocalVarEntry, then what the function is given
    const ScriptSlot* of;
    ScriptFrame *next, *before;
    WORD at, exit, nextSize, pad;
    u32 give[59];
};

enum { SCRIPT_IDLE = 3, SCRIPT_LOAD = 110, SCRIPT_HOLSTER = 111, SCRIPT_ATTACK = 117, STATE_ATTACK = 8, STATE_FLEE = 15 };

static const ScriptSlot* const* ScriptTable(u32* st) {  // 0: not the script of a person
    const Creator* const kind = (const Creator*)st[1];
    bool person = false;
    int deep = 0;
    for (const Creator* k = kind; k && deep < 12 && !person; k = k->parent, deep++) person = !strcmp(k->name, "Alllevels_Human");
    if (!person || !kind->state) return 0;
    const ScriptSlot* const* const t = ((const ScriptSlot* const**)kind->state)[4];
    return t[SCRIPT_LOAD]->size == 0x20 && t[SCRIPT_HOLSTER]->size == 0x18 && t[SCRIPT_ATTACK]->size == 0x1C ? t : 0;
}

static void ScriptCall(u32* st, const ScriptSlot* f, u32 a, u32 b, u32 c) {
    ScriptFrame mine;
    memset(&mine, 0, sizeof mine);
    if (f->size > sizeof mine) return;
    mine.of = f, mine.exit = 0x7FFF;
    mine.give[0] = a, mine.give[1] = b, mine.give[2] = c;
    const u32 top = st[3];
    st[3] = (u32)&mine;
    for (int k = 0; k < 1000 && st[3] && ((ScriptFrame*)st[3])->of; k++) ((ScriptFrame*)st[3])->of->run(st);
    st[3] = top;
}

// Everything he got from us for the fight is taken back: an ordinary person again, who runs away the next time
static void RageUndo(Rager& r, u8* vars) {
    if (r.range <= 0) return;
    *(u32*)(vars + 0xEC) &= ~0x80u;
    *(float*)(vars + 0x19C) = r.range;
    if (!r.brave) *(u32*)vars &= ~0x400u;
    if (r.fright[0]) *(u32*)(vars + 0x20) = r.fright[0];
    if (r.fright[1]) *(u32*)(vars + 0x34) = r.fright[1];
    r.range = 0;
}

static struct {
    u32* st;
    u32 state;  // the one he is really in
    Rager* r;
} g_order;

static void __cdecl RageOrder(u32* st, u32, void*) {  // stands in for his script's answer to one message
    if (st != g_order.st || !g_order.r) return;
    Rager& r = *g_order.r;
    g_order.r = 0;
    st[5] = g_order.state;
    const ScriptSlot* const* const t = ScriptTable(st);
    u8* const vars = (u8*)st[0];
    const auto ask = [&](u32 slot) { return ((u32(__fastcall*)(void*, void*))(*(void***)r.who)[slot / 4])(r.who, 0); };
    if (r.order == 1) {
        const u32 gun = ask(0x66C);
        if (!(*(u32*)(vars + 0xEC) & 0x80)) {  // a guard has all this from the level
            u32 like = ask(0x674);
            if (!like && GeomOf(gun))
                like = RefOf((*(u8 * (__fastcall***)(void*, void*)) GeomOf(gun))[0x274 / 4](GeomOf(gun), 0));
            r.range = *(float*)(vars + 0x19C);
            // The first 1: he fights like a guard. With 0 he stands still, empties the magazine once and runs away, as the
            // original's civilians do who pick up a gun (guide: AttackTargetState_run, flag 0x400; run gf2). The last 0: he aims
            // as badly as those.
            r.brave = (*(u32*)vars & 0x400) != 0;
            ScriptCall(st, t[SCRIPT_LOAD], 1, like, 0);
            // A fright, each shot is one, would throw him out of the fight, and a civilian's answer to it ends in running away
            // (guide: Alllevels_Civilian_PerceptionReactionState_run; runs gr2, gfl). The original's armed people have a state of
            // the fight in that place (Alllevels_Armed_SetThreatAndObjectResponseStates), so he has too, as long as it lasts.
            const u32 fight = (*(u32**)(st[1] + 0x14))[STATE_ATTACK];
            int k = 0;
            for (int at : { 0x20, 0x34 }) {
                u32& is = *(u32*)(vars + at);
                r.fright[k++] = is;
                if (is) is = fight;
            }
        }
        *(u32*)(vars + 0x17C) |= 0x10000000;  // the gun is in his hand already
        *(float*)(vars + 0x194) = GameSeconds();  // "last attack"
        ScriptCall(st, t[SCRIPT_ATTACK], r.target, 0, 0);
    } else {
        ScriptCall(st, t[SCRIPT_HOLSTER], 0, 0, 0);
        ScriptCall(st, t[SCRIPT_IDLE], 0, 0, 0);
    }
    Log("rampage: %p is told to %s; script '%s', armed %d, range %.0f, flags %x", r.who, r.order == 1 ? "attack" : "stop",
        ((const Creator*)st[1])->name, *(u32*)(vars + 0xEC) >> 7 & 1, *(float*)(vars + 0x19C), HIWORD(st[8]));
    if (r.order == 2) RageUndo(r, vars);
}

static u8* g_rageLast;  // test (rageafter=1)
static u32* g_rageLastIs;

static u32* ScriptOf(void* script) {
    u32** const st = *(u32***)(*(u8**)((u8*)script + 0x28) + 0x10);
    return st && *st ? *st : 0;
}

// This message (a fuse box is mended) carries four bytes. Sent without them the game only minded when the same one still waited
// in
// his queue: it compares the two and read from nowhere (crash in Death on the Mississippi, 31 December, report 308)
static u32 g_rageData[1];

static bool RageTell(void* script, Rager& r) {  // true: his script has been told
    u32* const st = ScriptOf(script);
    // not while he is changing from one state to another, waits for somebody else's script or takes no messages
    if (!st || !st[3] || !st[5] || (HIWORD(st[8]) & (0x10 | 0x20 | 0x100)) || !ScriptTable(st)) return false;
    static u32 stand[8];
    const int i = ByRef(r.target);
    Guard* const g = i ? GuardOf(r.who) : 0;
    if (g && r.order == 1 && g->who != i && g_n > 1) Turn2(g, i, 0);
    memcpy(stand, (void*)st[5], sizeof stand);
    stand[3] = (u32)RageOrder;
    g_order.st = st, g_order.state = st[5], g_order.r = &r;
    st[5] = (u32)stand;
    {
        About a(i);
        Acting acting(r.who);
        oScriptMsg(script, 0, 0x86C, g_rageData);  // a message no person answers (a fuse box is mended)
    }
    if (g_order.r) {
        st[5] = g_order.state, g_order.r = 0;
        return false;
    }
    return true;
}

static void RageOwn(void* script, Rager& r) {  // his script is about to have its turn
    u32* const st = ScriptOf(script);
    if (!st || !ScriptTable(st)) return;
    const float now = GameSeconds();
    if (r.order) {
        if (RageTell(script, r)) {
            if (r.order == 2) g_rageLast = r.who, g_rageLastIs = st, r.who = 0;
            r.order = 0, r.asked = now;
        } else if (now - r.asked > 4) {
            Log("rampage: %p could not be told, %s", r.who, r.order == 1 ? "he fights as before" : "he is left alone");
            if (r.order == 2) r.who = 0;
            r.order = 0, r.own = false;
        }
        return;
    }
    if (st[5] == r.state) return;
    r.state = st[5];
    const u32* const states = *(u32**)(st[1] + 0x14);
    HMODULE m = 0;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)st[5], &m);
    Log("rampage: %p goes over to state %lx%s", r.who, st[5] - (u32)m,
        st[5] == states[STATE_ATTACK] ? " (attacks)"
        : st[5] == states[STATE_FLEE] ? " (runs away)"
                                      : "");
    // something else makes him run away: as long as he is to fight he goes on fighting
    if (st[5] != states[STATE_FLEE] && st[5] != r.fright[0] && st[5] != r.fright[1]) return;
    if (now - r.scared < 1 && ++r.scares > 8) {
        Log("rampage: %p cannot be kept from running away, he fights as before", r.who);
        r.own = false;
        return;
    }
    if (now - r.scared >= 1) r.scares = 0;
    r.scared = now, r.order = 1, r.asked = r.from = now;
    if (RageTell(script, r)) r.order = 0;
}

static bool RageAsked(void* script, u32 msg) {  // scripts.h: our own message, for somebody whose script is asleep
    if (msg != 0x86C) return false;
    u8* const o = *(u8**)((u8*)script + 0x24);
    Rager* const r = o && Readable(o, 4) && WordAt(o) == 0x795334 ? RagerOf(o) : 0;
    if (!r || !r->own || !r->order || (r->order == 1 && (!r->target || !r->drew))) return false;
    RageOwn(script, *r);
    return true;
}

// Everybody armed: "who would run from a player shoots at him instead". Who only heard the shot runs as well, but never counted
// as
// having seen anything (run gfi: three people beside the shot, none drew). armedruns=0: only who has seen it.
static bool g_armedOn;

static struct {
    u8* who;
    float at;
} g_runs[32];

static void RunNote(void* script, u8* o) {
    static const int on = Ini("armedruns", 1);
    u32* const st = on ? ScriptOf(script) : 0;
    if (!st || !st[5] || !ScriptTable(st) || st[5] != (*(u32**)(st[1] + 0x14))[STATE_FLEE]) return;
    int k = 0;
    for (int n = 0; n < 32; n++) {
        if (g_runs[n].who == o) {
            k = n;
            break;
        }
        if (g_runs[n].at < g_runs[k].at) k = n;
    }
    g_runs[k] = { o, GameSeconds() };
}

static bool Runs(u8* g) {
    for (auto& r : g_runs)
        if (r.who == g) return fabsf(GameSeconds() - r.at) < 1.5f;
    return false;
}

static bool RageStops(void* script) {  // scripts.h: no turn for his script
    if (g_armedOn) {
        u8* const o = *(u8**)((u8*)script + 0x24);
        if (o && Readable(o, 4) && WordAt(o) == 0x795334) RunNote(script, o);
    }
    int any = 0;
    for (auto& r : g_rager) any += r.who != 0;
    if (!any) return false;
    u8* o = *(u8**)((u8*)script + 0x24);
    if (!o || !Readable(o, 4) || WordAt(o) != 0x795334) return false;
    if (Rager* const own = RagerOf(o))
        if (own->own) {
            // first the gun has to be in his hand, and he needs somebody to shoot at
            if (own->order == 1 && (!own->target || (!own->drew && GameSeconds() - own->from < 3))) return true;
            RageOwn(script, *own);
            if (own->own || !own->who) return false;
        }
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
    if (r->own && msg != 0x92D && msg != 0x92E && msg != 0x932) return;  // his script sees to it
    if (Guard* const g = r->own && r->range > 0 ? GuardOf((u8*)t) : 0)  // he wakes up as an ordinary person
        if (g->var) RageUndo(*r, (u8*)g->var);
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
    static const int own = Ini("armedown", 3);  // 1: everybody armed, 2: rampage rounds
    r->own = (own & (by ? 2 : 1)) != 0, r->order = r->own ? 1 : 0, r->asked = now;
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
    if (Human(g) && (r.own || r.range > 0)) {  // his own script puts the gun away and goes back to what he did
        if (r.order != 2) Log("rampage: %p ends his fight after %d shots", g, r.shots);
        if (r.order != 2) r.asked = GameSeconds();
        r.own = true, r.order = 2;
        return;
    }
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
    g_armedOn = who != 0;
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
                static const int log = Ini("armedlog", 0);  // test: who could draw a gun and does not
                static int said;
                if (log && away < 1500 && said++ < 400)
                    Log("armed: '%s' %.0f from player %d, sees %x, bad %d, deals with %d, runs %d", WhoIs(g.geom), away, i,
                        g.sees, Bad(i, &g), g.who, Runs(g.geom));
                if (away < best && (any || ((g.sees >> i & 1) && Bad(i, &g) >= 4) || (g.who == i && Runs(g.geom))))
                    best = away, is = g.geom;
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

static void RagePass(Rager& r) {  // nobody left to shoot at
    u8* const g = r.who;
    RageEnd(r);
    Log("rampage: %p finds nobody any more and passes out", g);
    (*(int(__fastcall***)(void*, void*, u32, void*, void*))g)[0x120 / 4](g, 0, 0x92D, 0, 0);
}

// Against anybody but 47 the original's fighters take cover, close in and aim, but never fire (run gr3: 30 seconds beside others
// without a shot). So the shot comes from us, when he holds the gun, sees his man and faces him.
static void RageShot(Rager& r, u8* item, u8* at, float now) {
    if (now < r.next) return;
    float a[3], b[3], m[9], root[3];
    WorldPos(r.who, a), WorldPos(at, b);
    RootOf(r.who, m, root);
    const float fx = -m[0], fz = -m[2], tx = b[0] - a[0], tz = b[2] - a[2];
    if (fx * tx + fz * tz < 0.9f * sqrtf((fx * fx + fz * fz) * (tx * tx + tz * tz))) return;
    r.next = now + (r.by ? 0.35f + KitRand(40) * 0.01f : 1.2f + KitRand(120) * 0.01f);
    Acting he(r.who);
    ((void(__fastcall*)(void*, void*, u32, bool, float, bool))(*(void***)r.who)[0x678 / 4])(r.who, 0, RefOf(item), true,
                                                                                            r.by ? 8.0f : 12.0f, true);
}

// Somebody who fights with his own script: only whom, and when it is over
static void RageWatch(Rager& r, float now) {
    // His script may sleep for a long time, in the middle of a dance for instance (run gf6): a message reaches him at once
    if (r.order && now - r.asked > 0.5f && now >= r.woken) {
        r.woken = now + 0.5f;
        (*(int(__fastcall***)(void*, void*, u32, void*, void*))r.who)[0x120 / 4](r.who, 0, 0x86C, g_rageData, 0);
        if (!r.who) return;
    }
    if (r.order == 2) return;  // waits for his script's next turn
    u8* const item = GeomOf(((u32(__fastcall*)(void*, void*))(*(void***)r.who)[0x66C / 4])(r.who, 0));
    const bool held = item && (*(u8 * (__fastcall***)(void*, void*)) r.who)[0x4CC / 4](r.who, 0) == item;
    if (held) r.drew = true, r.held = now;
    if (r.order == 1 && !r.target) {
        if (now < r.look) return;
        r.look = now + 0.6f;
        if (u8* const at = RageTarget(r))
            r.target = RefOf(at), r.asked = r.from = r.seen = now;
        else if (now - r.seen > 10)
            RagePass(r);
        return;
    }
    if (r.order == 1) {
        if (now - r.from > 8) {
            Log("rampage: %p has no script that can be told, he fights as before", r.who);
            r.own = false, r.order = 0;
        }
        return;
    }
    if (held) {  // the rounds in the magazine: how often he really fired
        const int left = *(int*)(item + 0x94);
        if (left < r.rounds) r.shots += r.rounds - left;
        r.rounds = left;
    }
    const int whom = ByRef(r.target);
    if (held && !whom && now - r.on < 0.9f)
        if (u8* const his = GeomOf(r.target))
            if (Human(his)) RageShot(r, item, his, now);
    if (now < r.look) return;
    r.look = now + 0.6f;
    static const int log = Ini("ragelog", 0);
    static int at_;
    if (log && (at_ = (at_ + 1) % (log * 8)) < 8) {
        float a[3];
        WorldPos(r.who, a);
        const int i = ByRef(r.target);
        Log("rampage: %p at %.0f %.0f %.0f, against %s %d, gun %s, %d rounds, in his hand %p", r.who, a[0], a[1], a[2],
            i ? "player" : "somebody", i,
            !item  ? "none"
            : held ? "held"
                   : "not held",
            item ? *(int*)(item + 0x94) : 0, (*(void*(__fastcall***)(void*, void*))r.who)[0x4C4 / 4](r.who, 0));
    }
    // his script has put it away: the fight is over for it. Not at once, he may be loading it
    if (!item || (now - r.held > 4 && now - r.asked > 4)) return RageEnd(r);
    u8* const at = RageTarget(r);
    if (at) r.seen = now;
    if (at && RefOf(at) == r.target) r.on = now;
    if (!r.by) {
        static const int looks = Ini("armedlooks", 25);
        r.until = r.seen + looks;  // so long he may look for him
        return;
    }
    if (at) ShootBack(r.who);
    u8* const his = r.target ? GeomOf(r.target) : 0;
    const bool lives = his && (whom ? !Gone(whom) && !Dying(whom) : Human(his));
    if (at && RefOf(at) != r.target && (!lives || now - max(r.on, r.asked) > 2)) {  // the next one
        r.target = RefOf(at), r.order = 1, r.asked = r.from = now;
    } else if (now - r.seen > 10) {
        RagePass(r);
    }
}

static void RageTurn() {  // once a frame
    static const bool moves = Ini("ragemoves", 0) != 0, after = Ini("rageafter", 0) != 0;
    static float next;
    if (after && fabsf(GameSeconds() - next) > 2) {  // test: what becomes of the last one who stopped
        next = GameSeconds();
        float a[3];
        if (Human(g_rageLast) && !RagerOf(g_rageLast)) {
            WorldPos(g_rageLast, a);
            Log("rampage: %p afterwards at %.0f %.0f %.0f, in his hand %p, state %x, armed %d", g_rageLast, a[0], a[1], a[2],
                (*(void*(__fastcall***)(void*, void*))g_rageLast)[0x4C4 / 4](g_rageLast, 0), g_rageLastIs ? g_rageLastIs[5] : 0,
                g_rageLastIs ? *(u8*)(g_rageLastIs[0] + 0xEC) >> 7 : 0);
        }
    }
    if (moves) RageMoves();
    EverybodyArmed();
    const float now = GameSeconds();
    for (auto& r : g_rager) {
        if (!r.who) continue;
        u8* const his = !r.by && !ByRef(r.target) ? GeomOf(r.target) : 0;
        const bool over = !r.by && !ByRef(r.target) && (!his || !Human(his));
        if (!Human(r.who) || over || now >= r.until || now < r.from) {
            if (!Human(r.who)) r.own = false, r.range = 0;
            RageEnd(r);
            continue;
        }
        if (r.own) {
            RageWatch(r, now);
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
            RagePass(r);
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

static void RageForget() { memset(g_rager, 0, sizeof g_rager), g_rageLast = 0, memset(g_runs, 0, sizeof g_runs); }

static void RageHit(u8* g, u32 by) {  // hits.h: somebody's bullet, no player's
    u8* const from = GeomOf(by);
    Rager* const r = from ? RagerOf(from) : 0;
    static int said;
    if (r && said++ < 80)
        Log("rampage: %p hits %p ('%s', %d left before it)", from, g, WhoIs(g), ((int(__fastcall*)(void*, void*))0x501EC0)(g, 0));
}
