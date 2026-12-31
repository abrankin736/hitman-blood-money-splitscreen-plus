// Scripts of the mission: which player do they mean.

struct OthersTurn {  // a guard's script, a guard's bullet: his weapon is as it always was (arms.h)
    bool on;
    OthersTurn(bool on);
    ~OthersTurn();
};

static Guard* g_acting;  // the guard whose code is running

struct Acting : OthersTurn {  // his script has its turn, or he does what we want him to
    Guard* before;

    Acting(u8* g) : OthersTurn(g != 0), before(g_acting) {
        if (g) g_acting = GuardOf(g);
    }

    ~Acting() { g_acting = before; }
};

static LONG g_smith = -1;
static u8* g_smithIs;
static void* g_scriptOf;

static int WhoseScript(void* ev) {
    u8* o = *(u8**)((u8*)ev + 0x24);
    if (!o) return 0;
    if (*(u32*)o != 0x795334) {
        if (!Readable(o + 0x60, 4)) return 0;
        // One box in M06 gets 900 messages a frame. Each time Windows was asked whether the number at +0x60 is a place in memory.
        // Like a yes (Readable), a no holds for the same 16 ms now. (g_abOld: AbTest)
        static u8 *no, *noIs;
        static DWORD noAt;
        u8* of = o;
        o = *(u8**)(o + 0x60);
        if (of == no && o == noIs && !(g_abOld & 64) && GetTickCount() == noAt) return 0;
        if (!o || !Readable(o, 4) || WordAt(o) != 0x795334) {
            no = of, noIs = o, noAt = GetTickCount();
            return 0;
        }
    }
    Guard* g = GuardOf(o);
    g_scriptOf = o;
    if (!g) return 0;
    if (u8* in = *(u8**)((u8*)ev + 0x28))
        if (u32** st = *(u32***)(in + 0x10))
            if (u32* root = *st)
                if (u32* var = *(u32**)root) {
                    bool civil = (*var >> 9 & 1) != 0;
                    static int said;
                    if (civil != g->civil && said++ < 60) {
                        const char* n = root[1] ? *(const char**)root[1] : 0;
                        Log("guards: '%s' type %d, script %s, civilian %d", GeomName(o), *(int*)(o + 0x900),
                            n && Readable((void*)n, 8) ? n : "?", civil);
                    }
                    g->civil = civil;
                    if (g->var && g->var != var && GetTickCount() - g->varAt < 2000) {
                        static int two;
                        if (two++ < 30)
                            Log("guards: '%s' has two scripts (%s)", GeomName(o), root[1] ? *(const char**)root[1] : "?");
                    }
                    g->var = var;
                    g->varAt = GetTickCount();
                    // the agent notes once whom he follows (guide: M04_M04_Agentsmith, variables->hitman)
                    if (g_smith != g_changes && SceneIs("\\M04_") && strstr(GeomName(o), "AgentSmith"))
                        g_smith = g_changes, g_smithIs = o;
                    if (o == g_smithIs && g_smith == g_changes && ByRef(var[0x2AC / 4])) var[0x2AC / 4] = P[g->who].ref;
                    if (var[0x13] != g->fights) {
                        g->fights = var[0x13];
                        int k = ByRef(g->fights);
                        g->wants = k && k != g->who ? k : 0;
                    }
                    // guide: ZScriptC, ScriptState; the flags are the first value of the person's script
                    if (int k = ByRef(var[0x13]))
                        if (u32 suit = var[6])
                            if (g->known[k] != suit) {
                                static int fought;
                                if (fought++ < 200)
                                    Log("guard %p fights player %d and remembers his clothes (%lx%s)", o, k, suit,
                                        suit == SuitOf(k) ? "" : ", he wears others now");
                                g->known[k] = suit;
                            }
                }
    return g->who;
}

typedef int(__fastcall* Sched_t)(void*, void*);
static Sched_t oSched;
// Scripts of things, not of people (the x-ray machine and the checkpoint in M12, mission scripts): they start when a player does
// something and ask for "Hitman" seconds later. For eight seconds they go on in the name of the player who set them off:
// the one whose place or turn it is, or the one named in the message (its size: 0x43C2C0).
// guide: ZMSG_M04_HitmanPickedUpKeyCard, a fixed number
static u32 ClothesMsg();

static u32 CardMsg() { return SceneIs("\\M04_") ? 0x8A1 : ~0u; }

// level.h, zones.h
static Command_t oScriptMsg;
static void LevelIn(void* t, bool person, int who, bool msg), LevelOut(void* t, bool msg), ZoneTold(void* script);

// M11, the fire on the stage (zones.h)
static u8* g_firePlace;
static u32* FireMarks(void* script);
static void FirePlace();

static int SetOffBy(void* script) {
    for (auto& x : g_setOff)
        if (x.script == script && GetTickCount() - x.at < x.lasts) return x.who;
    return 0;
}

// "Talk to him" and the like is an action on a person that sends his script a message (guide: ZAction::Run). The script then asks
// things like "has Hitman got the coat?" (guide: M03_M03_Wardrobeguard, m03_talklobby) and means the one 47 it knows, at that
// moment always player 1:
// only he could set off the scenes that begin so. Now the person deals with whoever spoke to him, in the message and afterwards
// (what he says, films and hands over).
static int g_actBy;  // whose action is running (exits.h)

static void SpokenTo(u8* person, int i, u32 msg) {
    Guard* g = GuardOf(person);
    if (!g) return;
    bool busy = g->who != i && Bad(g->who, g) >= 4 && (g->sees >> g->who & 1);
    Log("player %d speaks to '%s' (%p, message %lx), who dealt with player %d%s", i, GeomName(person), person, msg, g->who,
        busy ? " and is fighting him: he stays with him" : "");
    if (busy) return;
    if (g->who != i) Turn2(g, i, 0);
    g->talks = i;
    g->hush = GetTickCount();
}

// A person's script asks who has a thing of his and compares that with the one Hitman it knows (guide: M08_Keyguard, his key;
// M05_M05_Donutguard, M03_M03_Carpenter ...). If another player had it than the one he dealt with, it looked to him as if it were
// just gone. Unless he talks to somebody or fights, he now turns to the one who has it: for the rest of this turn as the
// "current" one, afterwards for good (hOwner, film.h). Off: hasit=0.
static Guard* g_asking;
static void* g_askScript;
static void* g_scriptNow;  // the script that is running, also with one player and while it gets a message (cards.h)

static bool g_scriptTold;  // it is getting a message

struct Running {
    void* was = g_scriptNow;
    bool told = g_scriptTold;

    Running(void* script, bool msg) { g_scriptNow = script, g_scriptTold = msg; }

    ~Running() { g_scriptNow = was, g_scriptTold = told; }
};

static About* g_askMid;
static int g_askTo;

static int AskWho(int has, bool near_ = false) {
    static int said;
    Guard* g = g_asking;
    if (!g || !g_nNames47 || !has || has > g_n || g_askTo || Gone(has)) return 0;
    if (ByRef(*g_names47[0]) == has || g->who == has) return 0;
    if (g->talks || Angry(g) || (g->grudge && (g->sees >> g->who & 1))) return 0;
    if (said++ < 100)
        Log(near_ ? "'%s' (%p) waits for somebody to come near: player %d is there, not player %d"
                  : "'%s' (%p) looks for his thing: player %d has it, not player %d",
            GeomName(g->geom), g->geom, has, g->who);
    g_askTo = has;
    g_askMid = new About(has);
    return has;
}

// a message to somebody else in the middle of it is another matter
struct NoAsk {
    Guard* was = g_asking;

    NoAsk() { g_asking = 0; }

    ~NoAsk() { g_asking = was; }
};

static const char* ScriptName(void* ev, u32** var);  // level.h

// A thing's script that a player has set off tells a person what to do, and says "Hitman" without a name: the person took the
// player he had dealt with last. In Amendment XXV somebody else was put before the assassin in the Oval Office than the one who
// had opened the door, and the guards at the metal detector and the x-ray machine went for the wrong one (guide:
// M12_M12_Levelcontrol, ShowdownState; M12_M12_Securitycheckpoint; M12_M12_Securityxray). Now he turns to the one who set it off.
// The same between two people: the dancer in M06 calls the guard of the hotel, the dog handler in M05 sets his dog on "Hitman":
// the one he deals with himself.
// passon=0: as before. The log lists all such messages, also those that are left as they are.
static struct {
    void* script;
    int who;
} g_sender;

struct Sends {
    decltype(g_sender) was = g_sender;

    Sends(void* script, int who) { g_sender = { script, who }; }

    ~Sends() { g_sender = was; }
};

static bool Ends(const char* n, const char* with) {
    size_t a = n ? strlen(n) : 0, b = strlen(with);
    return a >= b && !_stricmp(n + a - b, with);
}

static int DealsWith(void* man) {
    Guard* g = man ? GuardOf((u8*)man) : 0;
    return g ? g->who : 0;
}

static int PassedOn(u8* man, void* script, u32 msg) {
    static const struct {
        const char *from, *to;
        bool talk;
    } PASS[] = { { "M12_Levelcontrol", "Albinoassassin", true },
                 { "Securitycheckpoint", "", false },
                 { "Securityxray", "", false },
                 { "Hotelroomgirldance", "", false },
                 { "Dogguard", "", false } };

    static int on = Ini("passon", 1);
    int i = g_sender.who;
    if (!i || i > g_n || g_sender.script == script) return 0;
    Guard* g = GuardOf(man);
    if (!g) return 0;
    u32* v;
    const char *from = ScriptName(g_sender.script, &v), *to = ScriptName(script, &v);
    if (!from || !to) return 0;
    bool pass = false, talk = false;
    for (auto& p : PASS)
        if (Ends(from, p.from) && (!*p.to || Ends(to, p.to))) pass = true, talk = p.talk;
    static int said;
    if (said++ < 300)
        Log("script '%s' tells '%s' (%s) %lx, set off by player %d; he deals with player %d%s", from, to, GeomName(man), msg, i,
            g->who, pass && on ? ": passed on" : "");
    if (!pass || !on) return 0;
    if (g->who != i) Turn2(g, i, 0);
    if (talk) g->talks = i, g->hush = GetTickCount();
    return i;
}

// The checkpoint of M12 notes in one place "somebody is inside" and "he has only just come in" (guide:
// M12_M12_Securitycheckpoint,
// bits 0 and 1 of its first value), and the guard searches only whoever has just come in (M12_M12_Marinexray,
// QueryCheckpointFirstFlag): with one player inside the detector's alarm did nothing for all the others. Now each player has his
// own two marks: they are put there when the checkpoint hears of him and when the guard deals with him. gatemarks=0: as before.
static struct {
    u32* var;
    LONG of;
    u32 is[MAXP + 1];
} g_check;

static void CheckPut(int i) {
    if (g_check.var && g_check.of == g_changes && i > 0 && i <= g_n && Readable(g_check.var, 4))
        *g_check.var = (*g_check.var & ~3u) | g_check.is[i];
}

static bool CheckOwn(void* script) {  // is it the checkpoint?
    static int on = Ini("gatemarks", 1);
    if (!on || !SceneIs("\\M12_")) return false;
    u32* v;
    if (!Ends(ScriptName(script, &v), "Securitycheckpoint")) return false;
    if (g_check.var != v || g_check.of != g_changes) {
        g_check = { v, g_changes };
        for (auto& m : g_check.is) m = *v & 3;
    }
    return true;
}

// The detector may give its alarm a frame before the checkpoint hears that the player is inside; the guard would then let him go.
static bool CheckLate(int i) {
    static int on = Ini("gatemarks", 1);
    if (!on || !SceneIs("\\M12_")) return false;
    return g_check.of != g_changes || !g_check.var || !(g_check.is[i] & 1);
}

// test: msglog=1 lists every message to people whose script's name contains msgto=, and every state their script goes into
// (guide:
// ScriptState::m_pStateController, +0x14)
static bool MsgLog(void* script) {
    static int on = Ini("msglog", 0);
    if (!on) return false;
    static char to[40];
    if (!to[0]) {
        char f[MAX_PATH];
        sprintf_s(f, "%s\\splitscreen.ini", g_dir);
        GetPrivateProfileStringA("test", "msgto", "Albino", to, sizeof to, f);
    }
    u32* v;
    const char* n = ScriptName(script, &v);
    return n && strstr(n, to);
}

static void StateLog(void* script, void* man) {
    static struct {
        void* script;
        u32 state;
    } was[8];

    if (!MsgLog(script)) return;
    u32* st = **(u32***)(*(u8**)((u8*)script + 0x28) + 0x10);
    for (auto& w : was)
        if (!w.script || w.script == script) {
            if (w.state != st[5]) Log("script of %p goes from state %lx to %lx", man, w.state, st[5]);
            w = { script, st[5] };
            return;
        }
}

static bool RageAsked(void* script, u32 msg);  // rampage.h

static int __fastcall hScriptMsg(void* t, void* e, u32 msg, void* data) {
    if (RageAsked(t, msg)) return 0;
    Running now(t, true);
    if (g_n < 2 || !g_guardFix) {
        if (MsgLog(t)) Log("message %lx (%p), one player", msg, data);
        return oScriptMsg(t, e, msg, data);
    }
    NoAsk quiet;
    void* was = g_scriptOf;
    g_scriptOf = 0;
    WhoseScript(t);
    u8* man = (u8*)g_scriptOf;
    bool person = man != 0;
    g_scriptOf = was;
    if (person && MsgLog(t))
        Log("message %lx (%p) to %p, turn of %d, he deals with %d", msg, data, man, IndexOf(Current().ptr), DealsWith(man));
    if (person && g_actBy && data == (void*)P[g_actBy].ref) {
        int i = g_actBy;
        SpokenTo(man, i, msg);
        About a(i);
        LevelIn(t, true, i, true);
        return oScriptMsg(t, e, msg, data);
    }
    if (!person) {
        // whoever uses something: known by name also when it is player 1, in whose turn everything else runs as well
        static int act = Ini("passon", 1);
        int i = g_zoneOf   ? g_zoneOf
                : g_inTurn ? g_player
                : act      ? g_actBy
                           : 0,
            size = !i && data ? ((int(__cdecl*)(u32))0x43C2C0)(msg) : 0;
        if (size >= 4 && Readable(data, size))
            for (int k = 0; k < min(size / 4, 4) && !i; k++) i = ByRef(((u32*)data)[k]);
        if (i) {
            SetOff* s = 0;
            for (auto& x : g_setOff)
                if (x.script == t) s = &x;
            if (!s) s = &g_setOff[g_setOffs++ % 64];
            static int said;
            if ((s->script != t || s->who != i) && said++ < 200) {
                u8* o = *(u8**)((u8*)t + 0x24);
                Log("script of '%s': set off by player %d (message %lx)", o && Readable(o, 8) ? GeomName(o) : "-", i, msg);
            }
            u32* v;
            // the belt of the x-ray machine takes its time
            *s = { t, i, GetTickCount(), Ends(ScriptName(t, &v), "Securityxray") ? 60000ul : 8000ul };
        }
    }
    if (person)
        if (int i = PassedOn(man, t, msg)) {
            About a(i);
            LevelIn(t, true, i, true);
            return oScriptMsg(t, e, msg, data);
        }
    Sends by(t, person ? DealsWith(man) : SetOffBy(t));
    // he watches his keycard (guide: M04_M04_Metaldoorguard): did he see the one who took it? He only knew about the player he
    // deals with
    if (person && (msg & 0xFFFF) == CardMsg()) {
        int i = IndexOf(Current().ptr);
        Guard* g = i ? GuardOf(man) : 0;
        if (g) {
            bool sees = g->sees >> i & 1;
            Log("'%s': player %d takes the card he watches, %s", GeomName(man), i, sees ? "he sees it" : "he does not see it");
            if (!sees) return 0;
            if (g->who != i) Turn2(g, i, 0);
            About a(i);
            return oScriptMsg(t, e, msg, data);
        }
    }
    // Somebody took a thing a person looks after (guide: ZItemWatch::OnPutdown, message 0x823 with the thing and 0; the painter
    // and the carpenter in M03, the captain and the guard with the key in M08, the tourist in M12): if he sees "Hitman" he goes
    // for him. That was the player he dealt with, who may have been standing beside it innocently. Off: thief=0.
    if (person && (msg & 0xFFFF) == 0x823 && data && Readable(data, 8) && !((u32*)data)[1]) {
        int i = IndexOf(Current().ptr);
        Guard* g = i ? GuardOf(man) : 0;
        if (g && g->who != i) {
            bool sees = g->sees >> i & 1, busy = Angry(g) || (g->grudge && (g->sees >> g->who & 1));
            Log("'%s': player %d takes a thing he looks after, %s (dealt with player %d%s)", GeomName(man), i,
                sees ? "he sees it" : "he does not see it", g->who, busy ? ", fights him" : "");
            if (sees && !busy) {
                Turn2(g, i, 0);
                About a(i);
                return oScriptMsg(t, e, msg, data);
            }
            if (!sees) {  // "is Hitman in sight" (0x6A40C0) is not about the thief: no
                u8 saw = man[0xA3E] & 0x10;
                man[0xA3E] &= ~0x10;
                int r = oScriptMsg(t, e, msg, data);
                man[0xA3E] |= saw;
                return r;
            }
        }
    }
    if (int i = person ? 0 : IndexOf(Current().ptr))
        if (CheckOwn(t)) {
            if (g_zoneOf) i = g_zoneOf;
            CheckPut(i);
            int r = oScriptMsg(t, e, msg, data);
            u32 is = *g_check.var & 3;
            if (is != g_check.is[i])
                Log("checkpoint: player %d is %s%s", i, is & 2 ? "inside" : "out", is & 1 ? ", just came in" : "");
            g_check.is[i] = is;
            return r;
        }
    const bool dress = (msg & 0xFFFF) == ClothesMsg();
    ZoneTold(t);
    LevelIn(t, person, IndexOf(Current().ptr), dress);
    u32* marks = person ? FireMarks(t) : 0;
    bool fire = marks && *marks & 0x800;
    int r = oScriptMsg(t, e, msg, data);
    if (marks && !fire && *marks & 0x800) FirePlace();
    LevelOut(t, dress);
    return r;
}

static void ValsLine();

static bool RageStops(void* script);  // rampage.h
static void CardAskers(void* script);  // cards.h, test

static int __fastcall hSched(void* t, void* e) {
    if (RageStops(t)) return 0;
    Running now(t, false);
    CardAskers(t);
    u8* const of = *(u8**)((u8*)t + 0x24);
    Acting acting(of && *(u32*)of == 0x795334 ? of : 0);
    static bool stage = Ini("bot", 0) == 13;
    if (g_n == 1 && (stage || WackyHas(1, W_ARMED))) WhoseScript(t);  // who is a civilian (EverybodyArmed)
    if (g_n < 2 || !g_guardFix) {
        int r = oSched(t, e);
        StateLog(t, 0);
        return r;
    }
    g_scriptOf = 0;
    int i = WhoseScript(t), r;
    void* g = g_scriptOf;
    CountFor(0, 0);
    int by = g ? 0 : SetOffBy(t), zone = g_zoneOf;
    Sends as(t, g ? DealsWith(g) : by);
    if (by) i = g_zoneOf = by;
    {
        About a(i);
        LevelIn(t, g != 0, i, false);
        Guard* before = g_asking;
        g_asking = g ? GuardOf((u8*)g) : 0;
        if (g_check.var && g) CheckPut(DealsWith(g));
        g_askScript = t;
        g_askTo = 0;
        // test: the order the arranger gives when the fire goes wrong, always for player 1 (zones.h)
        static int fire = Ini("firetest", 0);
        static DWORD lit;
        if (fire && g_firePlace && !lit) lit = GetTickCount();
        if (fire && lit && GetTickCount() - lit > 4000 && FireMarks(t)) {
            fire = 0;
            Log("test: the arranger orders player 1 to die");
            ((bool(__fastcall*)(void*, void*, u32, u32))(*(u32**)P[1].geom)[0x638 / 4])(P[1].geom, 0, 1, 0);
        }
        r = oSched(t, e);
        StateLog(t, g);
        delete g_askMid;
        g_askMid = 0;
        if (g_askTo && g_asking && g_asking->who != g_askTo) Turn2(g_asking, g_askTo, 0);
        g_askTo = 0;
        g_asking = before;
        LevelOut(t, false);
        if (g_guardVals) ValsLine();
    }
    g_zoneOf = zone;
    CountFor(g ? HurtBy(g) : 0, i);
    return r;
}
