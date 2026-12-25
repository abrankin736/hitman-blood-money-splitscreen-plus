// Scripts of the mission: which player do they mean.

static LONG g_smith = -1;
static u8* g_smithIs;
static void* g_scriptOf;

static int WhoseScript(void* ev) {
    u8* o = *(u8**)((u8*)ev + 0x24);
    if (!o) return 0;
    if (*(u32*)o != 0x795334) {
        if (!Readable(o + 0x60, 4)) return 0;
        o = *(u8**)(o + 0x60);
        if (!o || !Readable(o, 4) || *(u32*)o != 0x795334) return 0;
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
                    if (g_smith != g_changes && strstr(g_scene, "\\M04_") && strstr(GeomName(o), "AgentSmith"))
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

static u32 CardMsg() { return strstr(g_scene, "\\M04_") ? 0x8A1 : ~0u; }

// level.h, zones.h
static Command_t oScriptMsg;
static void LevelIn(void* t, bool person, int who, bool msg), LevelOut(void* t, bool msg), ZoneTold(void* script);

static int SetOffBy(void* script) {
    for (auto& x : g_setOff)
        if (x.script == script && GetTickCount() - x.at < 8000) return x.who;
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

static int __fastcall hScriptMsg(void* t, void* e, u32 msg, void* data) {
    if (g_n < 2 || !g_guardFix) return oScriptMsg(t, e, msg, data);
    void* was = g_scriptOf;
    g_scriptOf = 0;
    WhoseScript(t);
    u8* man = (u8*)g_scriptOf;
    bool person = man != 0;
    g_scriptOf = was;
    if (person && g_actBy && data == (void*)P[g_actBy].ref) {
        int i = g_actBy;
        SpokenTo(man, i, msg);
        About a(i);
        LevelIn(t, true, i, true);
        return oScriptMsg(t, e, msg, data);
    }
    if (!person) {
        int i = g_zoneOf ? g_zoneOf : g_inTurn ? g_player : 0, size = !i && data ? ((int(__cdecl*)(u32))0x43C2C0)(msg) : 0;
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
            *s = { t, i, GetTickCount() };
        }
    }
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
    const bool dress = (msg & 0xFFFF) == ClothesMsg();
    ZoneTold(t);
    LevelIn(t, person, IndexOf(Current().ptr), dress);
    int r = oScriptMsg(t, e, msg, data);
    LevelOut(t, dress);
    return r;
}

static void ValsLine();

static int __fastcall hSched(void* t, void* e) {
    static bool stage = Ini("bot", 0) == 13;
    if (stage && g_n == 1) WhoseScript(t);
    if (g_n < 2 || !g_guardFix) return oSched(t, e);
    g_scriptOf = 0;
    int i = WhoseScript(t), r;
    void* g = g_scriptOf;
    CountFor(0, 0);
    int by = g ? 0 : SetOffBy(t), zone = g_zoneOf;
    if (by) i = g_zoneOf = by;
    {
        About a(i);
        LevelIn(t, g != 0, i, false);
        r = oSched(t, e);
        LevelOut(t, false);
        if (g_guardVals) ValsLine();
    }
    g_zoneOf = zone;
    CountFor(g ? HurtBy(g) : 0, i);
    return r;
}
