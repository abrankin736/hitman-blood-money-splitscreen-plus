// More places that know of only one 47 (found by reading the guide for every use of "Hitman", 27 December; any47=0: as before).
static bool Any47() {
    static int on = Ini("any47", 1);
    return on && g_n > 1;
}

// A place for a bomb or a case (guide: hitman3/background/placebomb.cpp; PC table 0x78B164) remembers one thing for everybody,
// the one of whoever was asked last whether he can put something down there. With two players beside it the bomb of the other
// one was taken, or none at all, which is a crash. So the player who does it is asked again first.
typedef int(__fastcall* Place_t)(u8*, void*, u32, void*);
static Place_t oPlaceBomb, oPlaceItem;

static int __fastcall hPlaceBomb(u8* t, void* e, u32 msg, void* data) {
    if (Any47() && (msg & 0xFFFF) == *(u32*)0x9AEA24) {
        void* was = *(void**)(t + 0x5C);
        bool can = ((char(__fastcall*)(void*, void*))0x5D60D0)(t, 0) != 0;
        void* is = *(void**)(t + 0x5C);
        int i = IndexOf(Current().ptr);
        Log("place for a bomb: player %d, thing %p, before %p%s", i, is, was, !can ? ", he has nothing for it" : "");
        if (!can) return 0;
    }
    return oPlaceBomb(t, e, msg, data);
}

// The same for a place that takes one kind of thing (placeitemtopos.cpp; table 0x78B814): +0x58 the thing, +0x5C its kind. The
// thing of the first player stayed noted. If this player has not got that very thing, it is looked for in his hands anew.
static int __fastcall hPlaceItem(u8* t, void* e, u32 msg, void* data) {
    u32 &thing = *(u32*)(t + 0x58), &kind = *(u32*)(t + 0x5C);
    if (Any47() && (msg & 0xFFFF) == *(u32*)0x9AEDFC && thing && kind) {
        u32 k = kind;
        kind = 0;
        bool his = ((char(__fastcall*)(void*, void*))0x5D9ED0)(t, 0) != 0;
        kind = k;
        if (!his) {
            u32 was = thing;
            thing = 0;
            int r = oPlaceItem(t, e, msg, data);
            Log("place for a thing: player %d, thing %x, before %x", IndexOf(Current().ptr), thing, was);
            return r;
        }
    }
    return oPlaceItem(t, e, msg, data);
}

// The bomb in the west wing (guide: M12_M12_Wwbombcontroller, its second value is the bomb) threw player 1 to the floor wherever
// he was. Now it throws the player who is nearest to it.
typedef void(__cdecl* Void0_t)();
static Void0_t oFallForward;

static void __cdecl hFallForward() {
    u32* v = 0;
    u8* bomb = 0;
    if (Any47() && g_askScript && Ends(ScriptName(g_askScript, &v), "Wwbombcontroller") && Readable(v, 8)) bomb = GeomOf(v[1]);
    if (!bomb) {
        oFallForward();
        return;
    }
    float b[3], w[3], best = 0;
    int who = 0;
    WorldPos(bomb, b);
    for (int i = 1; i <= g_n; i++) {
        if (Gone(i)) continue;
        WorldPos(P[i].geom, w);
        float d = (w[0] - b[0]) * (w[0] - b[0]) + (w[1] - b[1]) * (w[1] - b[1]) + (w[2] - b[2]) * (w[2] - b[2]);
        if (!who || d < best) who = i, best = d;
    }
    if (!who) return;
    Log("the bomb in the west wing throws player %d, %.0f away", who, sqrtf(best));
    AsPlayer(who, [] { oFallForward(); });
}

// Guards ask where somebody who is climbing will come out (guide: Getclosestexitposforclimbinghitman, m_pActiveGuide 0x9AFB24):
// the pipe or ledge was the one of whoever is loaded, mostly player 1's.
typedef u8(__cdecl* ClimbExit_t)(float, float, float, float*);
static ClimbExit_t oClimbExit;

static u8 __cdecl hClimbExit(float x, float y, float z, float* to) {
    int i = Any47() ? IndexOf(Current().ptr) : 0;
    if (!i || i == g_player) return oClimbExit(x, y, z, to);
    u32* guide = (u32*)0x9AFB24;
    u32 was = guide[0];
    guide[0] = P[i].guide[0];
    u8 r = oClimbExit(x, y, z, to);
    guide[0] = was;
    static int said;
    if (r && said++ < 20) Log("a guard waits for player %d, who is climbing, at %.0f %.0f %.0f", i, to[0], to[1], to[2]);
    return r;
}

// A human shield is bent to the back of "Hitman" (guide: ZHM3Actor::LocalStateIK; PC 0x63B4E0): of the one who holds him
// (m_pHumanShieldTarget, PC +0x1050).
static Void1_t oShieldPose;

static void __fastcall hShieldPose(u8* t, void* e) {
    if (Any47() && (t[0x9D9] & 4))
        for (int i = 1; i <= g_n; i++)
            if (*(u8**)(P[i].geom + 0x1050) == t) {
                static int said;
                if (said++ < 6 && Current().ptr != P[i].geom) Log("shield %p is held by player %d", t, i);
                About a(i);
                oShieldPose(t, e);
                return;
            }
    oShieldPose(t, e);
}

// "Is Hitman near enough now?", "has he gone?": a person's script asks how far he is from the one 47 it knows (guide:
// Zgeom__Getdistancetoobject and Scene__Getdistancebetweenobjects, about 100 places). The guard at the gate of M00 waits like
// that before he starts the talk and the scene (M00_M00_Gateguard, 400): he had dealt with a player who was through the gate
// already (swap coin), and those who stood in front of him waited for ever (players, 28 December). If the one he deals with is
// further than 400 away and somebody else less than half as far, he turns to that one, unless he talks or fights (AskWho).
// waitnear=0: as before.
typedef float(__cdecl* Apart_t)(u32, u32);
static Apart_t oApart, oNear;

static float Nearer(Apart_t how, u32 a, u32 b, float r) {
    static int on = Ini("waitnear", 1);
    if (!on || !Any47() || !g_asking || g_askTo || !g_nNames47 || b != *g_names47[0] || GeomOf(a) != g_asking->geom) return r;
    // The two assassins in M11 lead a player away and wait when he is 500 behind: whoever was near or talked in the
    // last half minute stays the one, also if somebody else stands closer now.
    const DWORD now = GetTickCount();
    if (r <= 400 || g_asking->talks) g_asking->nearAt = now;
    if (r <= 400 || (g_asking->nearAt && now - g_asking->nearAt < 30000)) return r;
    int best = 0;
    float least = r / 2;
    for (int i = 1; i <= g_n; i++) {
        if (P[i].ref == b || !Fit(i)) continue;
        const float d = how(a, P[i].ref);
        if (d < least) least = d, best = i;
    }
    if (!best || !AskWho(best, true)) return r;
    static int said;
    if (said++ < 20) Log("  %.0f away, the other one %.0f", least, r);
    return least;
}

// Birds fly off when "Hitman" is near and are heard only near him (guide: Alllevels_Bird, M00_Entrancebird,
// M10_M10_Ledgerpigeon):
// that was player 1 alone. Now whoever is nearest. So with thunder in M12, which is heard only while he is outside
// (M12_M12_Thundercontroller): now while any player is. Only for scripts of things (g_asking is none). things47=0: as before.
typedef float(__cdecl* ToPos_t)(u32, float*);
typedef u8(__cdecl* Outside_t)();
static ToPos_t oToPos;
static Outside_t oOutside;

static bool ThingAsks(u32 who) {
    static int on = Ini("things47", 1);
    return on && Any47() && g_n > 1 && !g_asking && who == P[1].ref;
}

template<class F> static float Least(float r, F how) {  // the least distance of any player who is still up
    int by = 1;
    for (int i = 2; i <= g_n; i++) {
        const float d = Fit(i) ? how(P[i].ref) : r;
        if (d < r) r = d, by = i;
    }
    static int said;
    if (by > 1 && r < 1000 && said++ < 5) Log("a thing asks how far 47 is: %.0f, player %d", r, by);
    return r;
}

static float __cdecl hToPos(u32 a, float* pos) {
    const float r = oToPos(a, pos);
    return ThingAsks(a) ? Least(r, [&](u32 p) { return oToPos(p, pos); }) : r;
}

static u8 __cdecl hOutside() {
    u8 r = oOutside();
    if (r || !ThingAsks(P[1].ref)) return r;
    for (int i = 1; i <= g_n && !r; i++) {
        About a(i);
        r = oOutside();
    }
    return r;
}

static float __cdecl hNear(u32 a, u32 b) {
    const float r = oNear(a, b);
    return ThingAsks(b) ? Least(r, [&](u32 p) { return oNear(a, p); }) : Nearer(oNear, a, b, r);
}

// The same asked by the script of a thing (guide: Useable_Playanim and Riflestandguard, IsHitmanNearAndVisible: he breaks off
// what he is doing there when 47 comes near): from the player he deals with, the same one "is Hitman in sight" answers about,
// not from player 1.
static float __cdecl hApart(u32 a, u32 b) {
    if (Any47() && a && b && b == Current().ref) {
        Guard* g = GuardOf(GeomOf(a));
        if (g && g->who >= 1 && g->who <= g_n && P[g->who].ref != b) return oApart(a, P[g->who].ref);
    }
    return Nearer(oApart, a, b, oApart(a, b));
}

// People say nothing more once "Hitman" is dead (guide: Playactorspeech): with several players only once all of them are.
typedef void(__cdecl* Speech_t)(u32, int, int);
static Speech_t oSpeech;

static void __cdecl hSpeech(u32 man, int type, int event) {
    int i = Any47() ? IndexOf(Current().ptr) : 0, other = 0;
    if (i && Gone(i))
        for (int k = 1; k <= g_n && !other; k++)
            if (!Gone(k)) other = k;
    About a(other);
    oSpeech(man, type, event);
}

// A guard bags a body: whoever drags it lets go (guide: ZHM3Actor::DisableDrag, only for "the" 47; the body knows who drags it).
typedef void(__cdecl* NoDrag_t)(u32, u32);
static NoDrag_t oNoDrag;

static void __cdecl hNoDrag(u32 man, u32 body) {
    u8* b = Any47() ? GeomOf(body) : 0;
    int i = b ? DraggedBy(b) : 0;
    if (!i || P[i].geom == Current().ptr) {
        oNoDrag(man, body);
        return;
    }
    Log("a body is bagged: player %d lets go of it", i);
    AsPlayer(i, [&] { oNoDrag(man, body); });
}

// "Does this one see that?" and "is that before him?", asked by scripts about a thing that is gone: the original goes on with
// nothing and crashes (0x6A6321, 0x6A6375; run key_lot of 31 December, M02 after loading). What is gone is not seen.
// seesgone=0: as before.
typedef u32(__cdecl* Sees_t)(u32, u32);
static Sees_t oSees, oBefore;

static bool Gone(u32 who, u32 what, const char* asks) {
    static const int on = Ini("seesgone", 1);
    if (!what || GeomOf(what)) return false;
    static u32 said[40];
    static int n;
    bool old = false;
    for (int k = 0; k < n; k++) old |= said[k] == what;
    if (!old && n < 40) {
        said[n++] = what;
        u8* g = GeomOf(who);
        Log("script: '%s' is asked %s %x, which is gone (47s: %x %x %x %x)", g ? WhoIs(g) : "?", asks, what,
            g_n > 0 && P[1].geom ? RefOf(P[1].geom) : 0, g_n > 1 && P[2].geom ? RefOf(P[2].geom) : 0,
            g_n > 2 && P[3].geom ? RefOf(P[3].geom) : 0, g_n > 3 && P[4].geom ? RefOf(P[4].geom) : 0);
    }
    return on != 0;
}

static u32 __cdecl hSees(u32 who, u32 what) { return Gone(who, what, "whether he sees") ? 0 : oSees(who, what); }

static u32 __cdecl hBefore(u32 who, u32 what) { return Gone(who, what, "whether before him is") ? 0 : oBefore(who, what); }

static void Any47Hook() {
    static const u8 sees[] = { 0x8B, 0x44, 0x24, 0x04, 0x56, 0x50 }, before[] = { 0x8B, 0x44, 0x24, 0x04, 0x83, 0xEC, 0x0C };
    if (!Detour(0x6A62E0, sees, 6, (void*)hSees, (void**)&oSees) ||
        !Detour(0x6A6340, before, 7, (void*)hBefore, (void**)&oBefore))
        Log("any47: what people see: code differs");
    auto put = [](u32 slot, u32 want, void* to) -> void* {
        if (*(u32*)slot == want) return PatchSlot((void**)slot, to);
        Log("any47: the function at %x differs", slot);
        return (void*)want;
    };
    oPlaceBomb = (Place_t)put(0x78B1D4, 0x5D5E10, (void*)hPlaceBomb);
    oPlaceItem = (Place_t)put(0x78B884, 0x5D9D80, (void*)hPlaceItem);
    oFallForward = (Void0_t)put(0x7F260C, 0x6AB860, (void*)hFallForward);
    oClimbExit = (ClimbExit_t)put(0x7F22E4, 0x6A8C50, (void*)hClimbExit);
    oApart = (Apart_t)put(0x7F2788, 0x59EEA0, (void*)hApart);
    oNear = (Apart_t)put(0x7F247C, 0x5A0100, (void*)hNear);
    oToPos = (ToPos_t)put(0x7F2480, 0x5A0170, (void*)hToPos);
    oOutside = (Outside_t)put(0x7F2200, 0x6A8330, (void*)hOutside);
    oSpeech = (Speech_t)put(0x7F1FB8, 0x6A7810, (void*)hSpeech);
    oNoDrag = (NoDrag_t)put(0x7F2010, 0x6A3DD0, (void*)hNoDrag);
    oShieldPose = (Void1_t)put(0x79556C, 0x63B4E0, (void*)hShieldPose);
}
