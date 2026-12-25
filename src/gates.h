// Gates where people are searched.

// Gates where people are searched (guide: ZFriskBox) also know only the current 47. Their notes about him (inside, coming in or
// out, dealt with, case looked at) are kept per player.
// g_zoneOf: a place this player just came to sends messages (zones.h); g_loud: who shot last
static DWORD g_loudAt;
static int g_zoneOf, g_loud = 1;
static int g_searchOf;

static struct Gate {
    u8* box;
    unsigned short is[MAXP + 1];
} g_gate[24];

static int g_atGate;
static u8* g_gateBox;
static Void1_t oGate;
static const unsigned short GATE = 0x47F;

// The gate notes which guard is searching somebody (m_rActorFriskingHM, +0x69A0), one note for the whole level, and starts no
// other search meanwhile. Only the guard's search takes it back when it ends (guide: Alllevels_Guard_FriskSearchState_destroy).
// If he never gets to it (knocked out or killed at that moment, or the order lost against something worse he had just noticed),
// nobody in the level was searched any more, and everybody passed as an intruder. isFrisking is mark 8 at +0x290 of his script.
// Off: gatefree=0.
static u8* g_searchBox;

static void SearchStuck() {
    static int on = Ini("gatefree", 1), at, idle;
    static u32 was;
    if (!on || g_frame == at) return;
    at = g_frame;
    u32& note = *(u32*)(GameData() + 0x69A0);
    if (!note || note != was) {
        was = note;
        idle = 0;
        return;
    }
    u8* man = GeomOf(note);
    bool awake = man && Readable(man, 0x5E3) && man[0x5E2] == 1;
    Guard* g = awake && *(u32*)man == 0x795334 ? GuardOf(man) : 0;
    bool known = g && g->var && GetTickCount() - g->varAt < 2000 && Readable(g->var, 0x294);
    if (awake && (!known || g->var[0x290 / 4] & 8)) {
        idle = 0;
        return;
    }
    if (++idle < 150) return;
    Log("gate: guard %p was to search player %d and does not (%s): the gates may search again", man, g_searchOf,
        awake ? "busy with something else" : "not awake");
    note = was = 0;
    idle = 0;
    if (g_searchOf >= 1 && g_searchOf <= g_n)
        for (auto& q : g_gate)
            if (q.box && q.box == g_searchBox) q.is[g_searchOf] &= ~0x10;
    g_searchOf = 0;
}

static void __fastcall hGate(u8* t, void* e) {
    if (g_n < 2 || !g_guardFix) {
        g_gateBox = t;
        oGate(t, e);
        g_gateBox = 0;
        return;
    }
    SearchStuck();
    Gate* q = 0;
    for (auto& x : g_gate)
        if (x.box == t || !x.box) {
            q = &x;
            break;
        }
    if (!q) {
        oGate(t, e);
        return;
    }
    unsigned short& now = *(unsigned short*)(t + 0x1D8);
    if (!q->box) {
        q->box = t;
        for (auto& v : q->is) v = 0;
        q->is[1] = now & GATE;
    }
    for (int i = 1; i <= g_n; i++) {
        unsigned short was = q->is[i];
        now = (now & ~GATE) | was;
        g_atGate = i;
        g_gateBox = t;
        if (!*(u32*)(GameData() + 0x69A0)) g_searchOf = 0;
        {
            About a(i);
            oGate(t, e);
        }
        g_atGate = 0;
        g_gateBox = 0;
        q->is[i] = now & GATE;
        if ((q->is[i] ^ was) & 0x7F)
            Log("gate %p: player %d %s%s%s%s", t, i, q->is[i] & 0x20 ? "coming in " : "", q->is[i] & 0x40 ? "going out " : "",
                q->is[i] & 8 ? "inside " : "outside ", q->is[i] & 0x10 ? "dealt with" : "");
    }
    now = (now & ~GATE) | q->is[1];
}

static Command_t oGateMsg;

static int __fastcall hGateMsg(void* t, void* e, u32 msg, void* data) {
    int i = 0;
    static int told;
    if (told++ < 100) Log("gate %p: message %lx", t, msg);
    if (g_n > 1 && g_guardFix && data && Readable(data, 8)) {
        i = ByRef(((u32*)data)[0]);
        if (!i) i = ByRef(((u32*)data)[1]);
    }
    About a(i);
    return oGateMsg(t, e, msg, data);
}

// "Searched and let through" is noted per suit (guide: ZFriskBox::IsAccessGranted, AccesDenied, ResetAccessGranted,
// AccessGranted), and all players wear the same one: searching player 2 took player 1's permission away while he was still
// walking through, so he counted as an intruder. Players 2-4 have their own notes here; player 1's stay with the game, which
// saves them.
static struct Pass {
    u8* box;
    int who;
    u32 suit;
    int no;
    bool yes;
} g_may[64];

static int g_mays;
typedef bool(__fastcall* May_t)(void*, void*, void*);
typedef int(__fastcall* Deny_t)(void*, void*, void*, u32);
static May_t oMay;
static Deny_t oDeny;
static Command_t oUnpass, oPass;

static Pass* PassOf(void* box, void* geom) {
    int i = g_n > 1 && g_guardFix ? IndexOf((u8*)geom) : 0;
    if (i < 2) return 0;
    u32 suit = *(u32*)((u8*)geom + 0xFD0);
    for (auto& p : g_may)
        if (p.box == box && p.who == i && p.suit == suit) return &p;
    Pass* p = &g_may[g_mays++ % 64];
    *p = { (u8*)box, i, suit, 0, false };
    return p;
}

static void PassSays(void* box, int i, const char* what) {
    static int said;
    if (said++ < 200) Log("gate %p: player %d %s (player 1 may pass: %s)", box, i, what, oMay(box, 0, P[1].geom) ? "yes" : "no");
}

static bool __fastcall hMay(void* t, void* e, void* geom) {
    Pass* p = PassOf(t, geom);
    return p ? p->yes : oMay(t, e, geom);
}

static int __fastcall hDeny(void* t, void* e, void* geom, u32 count) {
    static int told;
    if (told++ < 100) Log("gate %p: refusal, counted %lu, during a gate's turn: %s", t, count & 0xFF, g_gateBox ? "yes" : "no");
    Pass* p = PassOf(t, geom);
    if (!p) return oDeny(t, e, geom, count);
    p->yes = false;
    if (count & 0xFF) p->no++;
    PassSays(t, p->who, "is refused");
    return p->no;
}

static void __fastcall hUnpass(void* t, void* e, void* geom) {
    Pass* p = PassOf(t, geom);
    if (!p) {
        static int told;
        if (told++ < 50) Log("gate %p: player 1 is to be searched", t);
        ((void(__fastcall*)(void*, void*, void*))oUnpass)(t, e, geom);
        return;
    }
    p->yes = false;
    PassSays(t, p->who, "is to be searched");
}

static void __fastcall hPass(void* t, void* e, void* geom) {
    Pass* p = PassOf(t, geom);
    if (!p) {
        static int told;
        if (told++ < 50) Log("gate %p: player 1 may pass", t);
        ((void(__fastcall*)(void*, void*, void*))oPass)(t, e, geom);
        return;
    }
    p->yes = true;
    p->no = 0;
    PassSays(t, p->who, "may pass");
}

// the saved names in the level's script file: export "Scripts" -> scripts from number 1 (name +0, table of saved values +0x20: 8
// bytes each, address at +4)
static u32* g_guardVals;

static void FindSaved() {
    g_owns = 0;
    g_ownOf = 1;
    g_nNames47 = 0;
    g_guards = 0;
    memset(g_guard, 0, sizeof g_guard);
    memset(g_bar, 0, sizeof g_bar);
    HMODULE m[400];
    DWORD need = 0;
    if (!EnumProcessModules(GetCurrentProcess(), m, sizeof m, &need)) return;
    for (u32 k = 0; k < need / sizeof *m && k < 400; k++) {
        u32* list = (u32*)GetProcAddress(m[k], "Scripts");
        if (!list) continue;
        char name[MAX_PATH];
        GetModuleFileNameA(m[k], name, MAX_PATH);
        int found = 0;
        for (int j = 1; j < 0x3B4 && Readable(list + j, 4); j++) {
            u8* sc = (u8*)list[j];
            if (!sc || !Readable(sc, 0x24)) break;
            const char* n = *(const char**)sc;
            if (!Readable(n, 32)) break;
            int from, to;
            if (!strcmp(n, "Alllevels_Perceptionconverter")) {
                from = 4, to = 5;
                // Whether a famous face is recognised is rolled once a second, with one clock for the whole level (guide:
                // RollRecognitionLevel, saved value 11; -1 at the start): with four players each was recognised a quarter as
                // often. And who warns a trespasser or somebody at a lock is one name each for civilians and guards
                // (Alllevels_Civilian, 1 and 2). ownrolls=0: off.
                u32* w = *(u32**)(sc + 0x20);
                if (Ini("ownrolls", 1) && Readable(w + 22, 8) && Readable((void*)w[23], 4) && *(float*)w[23] >= -1 &&
                    *(float*)w[23] < 1e6f && g_owns < 8) {
                    g_own[g_owns] = { (u32*)w[23], {}, false, true };
                    for (u32& v : g_own[g_owns].of) v = *(u32*)w[23];
                    g_owns++;
                    Log("guards: recognised at %p (now %.2f)", w[23], *(float*)w[23]);
                } else
                    Log("guards: recognised: not as expected");
            } else if (!strcmp(n, "Alllevels_Civilian")) {
                u32* w = *(u32**)(sc + 0x20);
                if (Ini("ownrolls", 1))
                    for (int q : { 1, 2 })
                        if (Readable(w + q * 2, 8) && Readable((void*)w[q * 2 + 1], 4) && g_owns < 8) {
                            g_own[g_owns++] = { (u32*)w[q * 2 + 1], {}, true };
                            Log("guards: civilian value %d at %p (now %lx)", q, w[q * 2 + 1], *(u32*)w[q * 2 + 1]);
                        }
                continue;
            } else if (!strcmp(n, "Alllevels_Baseboid"))
                from = to = 0;
            else if (!strcmp(n, "Alllevels_Guard")) {
                u32* w = *(u32**)(sc + 0x20);
                g_guardVals = w;
                if (Readable(w + 2, 16) && Readable((void*)w[3], 4) && Readable((void*)w[5], 4) && g_owns < 7) {
                    g_own[g_owns++] = { (u32*)w[3], {}, true };
                    g_own[g_owns++] = { (u32*)w[5] };
                    Log("guards: who warns %p (now %lx), last checked %p (now %.2f)", w[3], *(u32*)w[3], w[5], *(float*)w[5]);
                }
                continue;
            } else
                continue;
            u32* t = *(u32**)(sc + 0x20);
            for (int q = from; q <= to; q++) {
                if (!Readable(t + q * 2, 8)) break;
                u32* v = (u32*)t[q * 2 + 1];
                if (Readable(v, 4) && *v == P[1].ref && g_nNames47 < 16) {
                    g_names47[g_nNames47++] = v;
                    found++;
                } else
                    Log("guards: %s value %d at %p is not player 1 (%lx)", n, q, v, Readable(v, 4) ? *v : 0);
            }
        }
        Log("guards: %d saved names in %s", found, strrchr(name, '\\') + 1);
    }
}

static u32 Doing(int i) { return *(u32*)(P[i].geom + 0xB7C); }  // m_iObjectVisibleFlags[0]

static u32 SuitOf(int i) {
    u8* s = *(u8**)(P[i].geom + 0xFD0);
    return s && Readable(s, 8) ? ((u32(__fastcall*)(void*, void*))0x4E50F0)(s, 0) : 0;
}

// the same man in the same clothes
static bool Known(Guard* g, int i) { return g_memory && g->known[i] && g->known[i] == SuitOf(i); }

static bool Gone(int i) { return (*(u32*)(P[i].geom + 0x3D8) & 0x40000) != 0; }  // dead (not: dying)

static int Ticks() { return *(int*)(*(u8**)0x81F820 + 0x48); }

static Track TrackOf(u8* a) {
    Track t;
    memcpy(t.t, a + 0x99C, 16);
    t.marks = *(unsigned short*)(a + 0x9D8) & ABOUT47;
    return t;
}

static void TrackTo(u8* a, const Track& t) {
    memcpy(a + 0x99C, t.t, 16);
    unsigned short& m = *(unsigned short*)(a + 0x9D8);
    m = (m & ~ABOUT47) | t.marks;
}

// he sees a player he does not deal with: the clocks run for him as well (guide: ZHM3Actor::OnObjectVisible, CheckRunningHitman,
// CheckStealthyHitman; PC 0x631F80, 0x631FF0)
static void Notice(Guard* g, int i) {
    Track& t = g->track[i];
    u32 f = Doing(i);
    int now = Ticks();
    t.t[0] = now;
    if (!(f & 0x20000))
        t.t[1] = 0, t.marks &= ~8;
    else if (!t.t[1])
        t.t[1] = now;
    if (!(f & 0x810000))
        t.t[3] = 0, t.marks &= ~0x10;
    else if ((f & 0x800000) && !t.t[3])
        t.t[3] = now;
    if (!t.t[1] && !t.t[3]) return;
    if (t.t[1] && now - t.t[1] > (Away(g, i) > 300 ? 0x1800 : 0x600)) t.marks |= 8;
    if (t.t[3] && now - t.t[3] > 0xC00) t.marks |= 0x10;
}
