// Places that watch "Hitman". In the game they look only at player 1 or at the current 47, so the others walked through metal
// detectors and boxed security zones unseen, and scenes that start when Hitman gets somewhere waited for player 1.
//  ZSecurityZone::FrameUpdate (PC 0x5BAD70), CMetalDetector::TimeUpdate (0x5D5820): once per player, each with his own "is
//      inside" mark.
//  CCheckInside::TimeUpdate (0x5428E0, also for ZMirrorIntact), HM3CheckInsideMulti (0x5C6150), ZCheckInsideRoom (0x5DE500): one
//      mark for the team. Somebody is inside from the first who enters until the last has left.
//  ZHFlow::FlowInstanceCollision (0x5ADF20): the crowd makes room for everybody; it runs away from whoever shot last.
//      ZSecurityCamera::Command (0x5BBFC0): about the player it sees.
static struct Zone {
    u8* t;
    int who;
    u8 is[MAXP + 1];
    u8 dress, watch, again;
} g_zone[1024];

static int g_zones;
static Zone* g_multi;
static Void1_t oSecure, oMetal, oInside, oMulti, oRoom, oFlow, oFlowPush;
static Command_t oTape;

static Zone* ZoneOf(void* t) {
    u32 h = ((u32)t >> 4) * 2654435761u >> 22;
    for (int k = 0; k < 1024; k++, h = (h + 1) & 1023) {
        if (g_zone[h].t == t) return &g_zone[h];
        if (!g_zone[h].t) {
            if (g_zones > 900) return 0;
            g_zones++;
            g_zone[h].t = (u8*)t;
            g_zone[h].who = 1;
            return &g_zone[h];
        }
    }
    return 0;
}

static void EscapeForget();

static void ZonesForget() {
    memset(g_zone, 0, sizeof g_zone);
    g_zones = 0;
    g_multi = 0;
    g_firePlace = 0;
    g_loud = 1;
    EscapeForget();
    SleepForget();
}

static bool ZonesOn() {
    static int on = Ini("zones", 1);
    return on && g_n > 1;
}

static const char* ZoneName(u8* t) {
    u8* g = *(u8**)(t + 0x24);
    return g ? GeomName(g) : "-";
}

static void ZoneSays(u8* t, const char* what, int i, bool in) {
    static int said;
    if (said++ < 400) Log("zone %s '%s': player %d %s", what, ZoneName(t), i, in ? "is in" : "has left");
}

// one mark per player; player 1's stays the one in the object, which is saved with the level
template<int AT, Void1_t* OLD> static void __fastcall hEach(u8* t, void* e) {
    Zone* z = ZonesOn() ? ZoneOf(t) : 0;
    if (!z) {
        (*OLD)(t, e);
        return;
    }
    z->is[1] = t[AT];
    for (int i = 1; i <= g_n; i++) {
        t[AT] = z->is[i];
        g_zoneOf = i;
        {
            About a(i);
            (*OLD)(t, e);
        }
        g_zoneOf = 0;
        if (!t[AT] != !z->is[i]) ZoneSays(t, AT == 0xA4 ? "metal detector" : "security", i, t[AT] != 0);
        z->is[i] = t[AT];
    }
    t[AT] = z->is[1];
}

// nobody living is inside: then a living one is asked about, not the body of the one who was (it kept the place occupied)
static int Living(int i) {
    if (!Gone(i)) return i;
    for (int k = 1; k <= g_n; k++)
        if (!Gone(k)) return k;
    return i;
}

// the trigger whose messages are being sent, and whether somebody came in (asleep.h)
static u8* g_trigNow;
static bool g_trigIn;

// M03: two boxes at the winch each follow one remote bomb, in the order the 47s got theirs: those of players 3 and 4 had none,
// and the worker stood still beside their bomb (guide: ZHM3LevelControlM03::BombAddedToHitman, two at most; PC 0x6B8EC0, what is
// followed +0x30). A bomb that lies in such a box is the one it follows.
static void WinchBomb(u8* t) {
    if (g_n < 2 || !strstr(g_scene, "\\M03_") || !strstr(ZoneName(t), "BoxHitmanBomb")) return;
    static int look = Ini("winchlog", 0);
    static DWORD said;
    bool tell = look && GetTickCount() - said > 1500;
    if (tell) {
        said = GetTickCount();
        float w[3];
        WorldPos(*(u8**)(t + 0x24), w);
        Log("winch: '%s' at %.0f %.0f %.0f follows %lx", ZoneName(t), w[0], w[1], w[2], *(u32*)(t + 0x30));
    }
    for (int i = 1; i <= g_n; i++) {
        u32* n = (u32*)(P[i].geom + 0x12B8);
        if (*n > 3) continue;
        if (tell)
            for (u32 j = 0; j < *n; j++) {
                float w[3];
                u8* b = ((u8**)(n + 1))[j];
                if (b)
                    WorldPos(b, w), Log("  bomb of player %d at %.0f %.0f %.0f, inside %d", i, w[0], w[1], w[2],
                                        ((bool(__fastcall*)(void*, void*, void*))0x5D44A0)(t, 0, b));
            }
        for (u32 j = 0; j < *n; j++) {
            u8* b = ((u8**)(n + 1))[j];
            if (!b || !Readable(b, 8) || !((bool(__fastcall*)(void*, void*, void*))0x5D44A0)(t, 0, b)) continue;
            u32 ref = IdOf(*(u8**)(b + 4));
            if (*(u32*)(t + 0x30) != ref) {
                Log("winch: '%s' follows player %d's bomb now", ZoneName(t), i);
                *(u32*)(t + 0x30) = ref;
            }
            return;
        }
    }
}

static void __fastcall hInside(u8* t, void* e) {
    WinchBomb(t);
    Zone* z = ZonesOn() ? ZoneOf(t) : 0;
    if (!z || ((u8 * (__fastcall*)(void*, void*))0x542340)(t, 0) != P[1].geom) {
        oInside(t, e);
        return;
    }
    // a dead player's body does not keep a place occupied
    static int dead = Ini("deadzone", 1);
    auto here = [&](int i) { return !(dead && Gone(i)) && ((bool(__fastcall*)(void*, void*, void*))0x5D44A0)(t, 0, P[i].geom); };
    int in = 0;
    for (int i = 1; i <= g_n && !in; i++)
        if (here(i)) in = i;
    bool was = t[0x4A] != 0;
    if (z->again)
        for (int i = 1; i <= g_n; i++) {
            bool h = here(i);
            if (h && !z->is[i] && was) {
                Log("zone trigger '%s': player %d comes in too", ZoneName(t), i);
                t[0x4A] = 0;
                was = false;
                in = i;
            }
            z->is[i] = h;
        }
    if (in)
        z->who = in;
    else if (dead)
        z->who = Living(z->who);
    if (!was) g_zoneOf = in;
    g_trigNow = t;
    g_trigIn = in != 0;
    {
        About a(z->who);
        ((void(__fastcall*)(void*, void*, void*))0x5425E0)(t, 0, P[in ? in : z->who].geom);
    }
    g_zoneOf = 0;
    g_trigNow = 0;
    t[0x4B] = 0;
    if (was != (t[0x4A] != 0)) ZoneSays(t, "trigger", z->who, !was), z->watch = 4;
    // Some rooms allow changing clothes (47 +0x102D, m_bChangingClothesAllowed; guide: ZHM3LevelControlM04::Command): the mission
    // marks only the one it takes for Hitman, for the others it was suspicious. Which trigger does it shows when the mark changes
    // right after somebody came in.
    if (z->watch && !z->dress && in) {
        z->watch--;
        if (P[z->who].geom[0x102D]) {
            bool other = false;
            for (int k = 0; k < 1024; k++) other |= g_zone[k].t && g_zone[k].dress;
            if (!other) z->dress = 1, Log("zone '%s': changing clothes is allowed in here, now for each player", ZoneName(t));
        }
    } else if (!in)
        z->watch = 0;
    // M04 counts how many of the two boxes of the medical wing are occupied (guide: m_iHitmanInMedWing, PC +0x724; observed:
    // coming into either adds one, leaving takes one off). One mark for the team is right for that: 0 when nobody living is in
    // either
    if (was != (t[0x4A] != 0) && strstr(g_scene, "\\M04_") && strstr(ZoneName(t), "MedicalWing"))
        Log("medical wing: the mission counts %d", *(int*)(*(u8**)(GameData() + 0xA48) + 0x724));
    if (z->dress)
        for (int i = 1; i <= g_n; i++) P[i].geom[0x102D] = ((bool(__fastcall*)(void*, void*, void*))0x5D44A0)(t, 0, P[i].geom);
}

// Some scripts look once, when somebody comes in, what he wears (guide: M03_M03_Stagecontroller, M06_M06_Assassinleader,
// M06_M06_Costumeguarddoor): with one mark for the team only the first one was looked at. Their triggers tell of each one who
// comes in.
static const char* ScriptName(void* ev, u32** var);

static void ZoneTold(void* script) {
    if (!g_trigNow || !g_trigIn || !ZonesOn()) return;
    static int on = Ini("zoneagain", 1);
    if (!on) return;
    Zone* z = ZoneOf(g_trigNow);
    if (!z || z->again) return;
    u32* v;
    const char* n = ScriptName(script, &v);
    if (!n) return;
    for (const char* s : { "Stagecontroller", "Assassinleader", "Costumeguarddoor", "Vipwaiteratdoor", "M09_Levelcontrol",
                           "Partyarranger", "Marineentrance", "Wardrobeguard", "Securitycheckpoint" })
        if (strlen(n) > strlen(s) && !_stricmp(n + strlen(n) - strlen(s), s)) {
            z->again = 1;
            for (int i = 1; i <= g_n; i++) z->is[i] = ((bool(__fastcall*)(void*, void*, void*))0x5D44A0)(g_trigNow, 0, P[i].geom);
            Log("zone '%s' tells '%s' of each player who comes in", ZoneName(g_trigNow), n);
        }
}

// M11: when the fire on the stage goes wrong, the arranger orders "Hitman" to die if anybody is standing in it (guide:
// M11_M11_Partyarranger, PyroAccidentState; his mark hitmanAtPyroShow, 0x800 at +0x2A0). That was the player he dealt with,
// wherever he was. Now it is everybody who stands in that place, and nobody else. Off: firewho=0.
static LONG g_fireOf;

static u32* FireMarks(void* script) {
    if (!strstr(g_scene, "\\M11_")) return 0;
    u32* v;
    const char* n = ScriptName(script, &v);
    size_t l = n ? strlen(n) : 0;
    return l > 13 && !_stricmp(n + l - 13, "Partyarranger") && v && Readable(v, 0x2A4) ? v + 0x2A0 / 4 : 0;
}

static void FirePlace() {
    if (!g_trigNow) return;
    g_firePlace = g_trigNow;
    g_fireOf = g_changes;
    Log("fire show: '%s' is the place of the fire", ZoneName(g_trigNow));
}

// player i was ordered to die: who stands in the fire? (one bit each; 0: this is not about the fire)
static int InFire(int i) {
    static int on = Ini("firewho", 1);
    if (!on || !g_firePlace || g_fireOf != g_changes || !g_asking || !FireMarks(g_askScript)) return 0;
    int all = 0;
    for (int k = 1; k <= g_n; k++)
        if (!Gone(k) && ((bool(__fastcall*)(void*, void*, void*))0x5D44A0)(g_firePlace, 0, P[k].geom)) all |= 1 << k;
    return all;
}

// ZCheckDistance (guide: background/checkdistance.cpp, PC table 0x78965C, every frame 0x5C65F0; M04 the targets' therapy, M10 the
// woman at the bar, M13 the journalist): measures a fixed list of things. Where player 1 is on it, whoever is nearest counts.
static Void1_t oDist;
static u8* g_dist;

static u8* __cdecl DistRef(u32 ref) {
    u8* g = ((u8 * (__cdecl*)(u32))0x4E5110)(ref);
    g_zoneOf = 0;
    if (!g_dist || !g || g != P[1].geom) return g;
    float at[3], p[3], most = 1e18f;
    WorldPos(*(u8**)(g_dist + 0x24), at);
    int w = 1;
    for (int i = 1; i <= g_n; i++) {
        if (Gone(i)) continue;
        WorldPos(P[i].geom, p);
        float d = (p[0] - at[0]) * (p[0] - at[0]) + (p[1] - at[1]) * (p[1] - at[1]) + (p[2] - at[2]) * (p[2] - at[2]);
        if (d < most) most = d, w = i;
    }
    g_zoneOf = w;
    Zone* z = ZoneOf(g_dist);
    if (z) z->who = w;
    return P[w].geom;
}

static void __fastcall hDist(u8* t, void* e) {
    static int on = Ini("distances", 1);
    Zone* z = on && ZonesOn() ? ZoneOf(t) : 0;
    int was = *(int*)(t + 0x54);
    if (z) g_dist = t;
    oDist(t, e);
    g_dist = 0;
    g_zoneOf = 0;
    if (z && !z->watch) z->watch = 1, Log("distance '%s': measured, within %.0f", ZoneName(t), *(float*)(t + 0x4C));
    if (z && was != *(int*)(t + 0x54))
        Log("distance '%s': %x -> %x (nearest: player %d)", ZoneName(t), was, *(int*)(t + 0x54), z->who);
}

static bool Within(u8* t, int i) {
    u8* g = *(u8**)(t + 0x24);
    float p[3] = {};
    if (!g) return false;
    ((void(__fastcall*)(void*, void*, float*))0x4E5340)(P[i].geom, 0, p);
    ((void(__fastcall*)(void*, void*, float*))0x4E5DC0)(P[i].geom, 0, p);
    ((void(__fastcall*)(void*, void*, float*))0x4E5E00)(g, 0, p);
    return ((bool(__fastcall*)(void*, void*, float*, float))(*(u32**)g)[0x170 / 4])(g, 0, p, -10.0f);
}

static u8* __cdecl MultiRef(u32 ref) {
    u8* g = ((u8 * (__cdecl*)(u32))0x4E5110)(ref);
    g_zoneOf = 0;
    if (!g_multi || g != P[1].geom) return g;
    int in = 0;
    for (int i = 1; i <= g_n && !in; i++)
        if (!Gone(i) && Within(g_multi->t, i)) in = i;
    g_multi->who = in ? in : Living(g_multi->who);
    g_zoneOf = in;
    return P[g_multi->who].geom;
}

static void __fastcall hMulti(u8* t, void* e) {
    Zone* z = ZonesOn() ? ZoneOf(t) : 0;
    int was = *(int*)(t + 0x58);
    g_multi = z;
    oMulti(t, e);
    g_multi = 0;
    g_zoneOf = 0;
    if (z && was != *(int*)(t + 0x58)) Log("zone list '%s': %x -> %x (player %d)", ZoneName(t), was, *(int*)(t + 0x58), z->who);
}

static void __fastcall hRoom(u8* t, void* e) {
    u8*& man = *(u8**)(t + 0x70);
    Zone* z = ZonesOn() && !*(u8**)(t + 0x74) && man == P[1].geom ? ZoneOf(t) : 0;
    if (!z) {
        oRoom(t, e);
        return;
    }
    int in = 0;
    void** rooms = (void**)(t + 0x30);
    typedef u32(__fastcall * Run_t)(void*, void*, void*);
    for (int i = 1; i <= g_n && !in; i++) {
        void* r = *(void**)(P[i].geom + 0x12D0);
        if (!r || Gone(i)) continue;
        u32 id = ((u32(__fastcall*)(void*, void*))0x4E50F0)(r, 0), run[8] = {};
        ((Run_t)((void**)*rooms)[0x50 / 4])(rooms, 0, run);
        for (u32 ref = ((Run_t)((void**)*rooms)[0x60 / 4])(rooms, 0, run); run[0] && !in;
             ref = ((Run_t)((void**)*rooms)[0x60 / 4])(rooms, 0, run))
            if (ref == id) in = i;
    }
    bool was = t[0x7C] != 0;
    z->who = in ? in : Living(z->who);
    if (!*(void**)(P[z->who].geom + 0x12D0)) return;
    man = P[z->who].geom;
    if (!was) g_zoneOf = in;
    {
        About a(z->who);
        oRoom(t, e);
    }
    g_zoneOf = 0;
    man = P[1].geom;
    if (was != (t[0x7C] != 0)) ZoneSays(t, "room", z->who, !was);
}

static void Taped(int i);

static int __fastcall hTape(void* t, void* e, u32 msg, void* data) {
    int i = g_n > 1 && data && Readable(data, 12) ? ByRef(*(u32*)data) : 0;
    About a(i);
    int& tape = ((int*)0x9B2538)[0xEC / 4];
    int had = tape, r;
    tape = 0;
    r = oTape(t, e, msg, data);
    if (tape) Taped(i ? i : g_n < 2 ? 1 : 0);
    tape = tape ? (tape == 1 && had == 2 ? 2 : tape) : had;
    return r;
}

static void __fastcall hFlow(void* t, void* e) {
    if (!ZonesOn()) {
        oFlow(t, e);
        return;
    }
    u8* was = Slot0();
    if (g_loud < 1 || g_loud > g_n) g_loud = 1;
    Slot0() = P[g_loud].geom;
    oFlow(t, e);
    Slot0() = was;
}

// The crowd (Mardi Gras) keeps what it draws in two stores that are emptied once a frame: 1000 figures and 256 skeletons
// (0x5B34E0). Every view takes up to 400 figures and always 24 + 96 skeletons, whether anybody is in sight or not: views 3 and 4
// got nothing (report 38). So both are four times as large (58 -> 230 KB). flowstore=0: as it was. flowlog=1: what each view
// gets.
typedef bool(__fastcall* FlowDraw_t)(u8*, void*, void*, void*);
static FlowDraw_t oFlowDraw;

static bool __fastcall hFlowDraw(u8* t, void* e, void* a, void* b) {
    static int log = Ini("flowlog", 0);
    if (!log) return oFlowDraw(t, e, a, b);
    u32 n = *(u32*)(t + 0x14), k = *(u32*)(t + 0x20);
    bool r = oFlowDraw(t, e, a, b);
    static DWORD at[MAXP + 1];
    if (g_pass >= 0 && g_pass <= MAXP && GetTickCount() - at[g_pass] > 1000) {
        at[g_pass] = GetTickCount();
        Log("crowd view %d: figures %lu -> %lu of %lu, skeletons %lu -> %lu of %lu, drawn %d, frame %lu", g_pass, n,
            *(u32*)(t + 0x14), *(u32*)(t + 0x10), k, *(u32*)(t + 0x20), *(u32*)(t + 0x1C), r, *(u32*)(*(u8**)0x81F820 + 0x44));
    }
    return r;
}

static void FlowHook() {
    // ZHFlow, ZMardiGrassHFlow, ZHFlowM11
    static const u8 want[] = { 0x68, 0xE8, 3, 0, 0, 0x68, 0, 1, 0, 0 };
    u8* c = (u8*)0x5B3562;
    if (memcmp(c, want, sizeof want)) {
        Log("crowd stores: the program looks different");
        return;
    }
    for (u32 t : { 0x786BE4, 0x786E0C, 0x78702C }) {
        void** v = (void**)(t + 0xE0);
        if ((u32)*v == 0x5AE7A0)
            oFlowDraw = (FlowDraw_t)PatchSlot(v, hFlowDraw);
        else
            Log("crowd drawing: the program looks different");
    }
    if (Ini("flowstore", 1)) {
        DWORD o;
        VirtualProtect(c, 10, PAGE_EXECUTE_READWRITE, &o);
        *(u32*)(c + 1) = 4000;
        *(u32*)(c + 6) = 1024;
        VirtualProtect(c, 10, o, &o);
        FlushInstructionCache(GetCurrentProcess(), c, 10);
        Log("crowd stores: four times the room");
    }
}

static void __fastcall hFlowPush(u8* t, void* e) {
    oFlowPush(t, e);
    if (!ZonesOn()) return;
    u8* data = *(u8**)(t + 0x104);
    int sx = *(int*)(data + 0x10), sy = *(int*)(data + 0x14);
    float scale = (sx / (*(float*)(t + 0x13C) * 100) + sy / (*(float*)(t + 0x140) * 100)) * 0.5f;
    for (int i = 1; i <= g_n; i++)
        if (i != g_loud) {
            float w[3] = {}, m[3];
            void* out[64];
            WorldPos(P[i].geom, w);
            ((void(__fastcall*)(void*, void*, float*, float*, int, int))0x5AC290)(t, 0, m, w, sx, sy);
            ((int(__fastcall*)(void*, void*, float*, float, float, void*, void**, u32))0x5AB880)(t, 0, m, scale * 60, 1.0f, 0,
                                                                                                 out, 7);
        }
}

// Doors (guide: CDoorAnim::CheckMovement, PC 0x5B95F0; SetupVariableArcordingToHitman 0x5B6350): a swinging door stopped only for
// player 1's body and was quiet only if player 1 was sneaking.
typedef float(__fastcall* DoorMove_t)(void*, void*, const float*, const float*, float*, float*);
static DoorMove_t oDoorMove;

// what is left of the way for one is what the next is asked about
static float __fastcall hDoorMove(void* t, void* e, const float* m0, const float* p0, float* m1, float* p1) {
    if (!ZonesOn()) return oDoorMove(t, e, m0, p0, m1, p1);
    float all = 1;
    u8* was = Slot0();
    for (int i = 1; i <= g_n; i++) {
        Slot0() = P[i].geom;
        all *= oDoorMove(t, e, m0, p0, m1, p1);
    }
    Slot0() = was;
    return all;
}

static void __fastcall hDoorHow(void* t, void* e, u8* by) {
    u8* was = Slot0();
    if (g_n > 1 && by && IndexOf(by)) Slot0() = by;
    ((void(__fastcall*)(void*, void*, u8*))0x5B6350)(t, 0, by);
    Slot0() = was;
}

// hanging things are pushed by everybody (guide: ZPhysicsBasedAnimated::Collision)
static void __fastcall hHang(void* t, void* e) {
    typedef void(__fastcall * F)(void*, void*);
    if (!ZonesOn()) {
        ((F)0x57BC40)(t, 0);
        return;
    }
    u8* was = Slot0();
    for (int i = 1; i <= g_n; i++) Slot0() = P[i].geom, ((F)0x57BC40)(t, 0);
    Slot0() = was;
}

// The two women of the duel in M11 (guide: ZHM3LevelControlM11::DoColiCheck, PC 0x6C72B0): their blades only noticed the current
// 47, so players 2-4 could not be hurt.
static void __fastcall hBlade(void* t, void* e, void* item, void* actor, float len) {
    typedef void(__fastcall * F)(void*, void*, void*, void*, float);
    if (!ZonesOn()) {
        ((F)0x6C72B0)(t, 0, item, actor, len);
        return;
    }
    for (int i = 1; i <= g_n; i++) {
        About a(i);
        ((F)0x6C72B0)(t, 0, item, actor, len);
    }
}

// A thrown knife (guide: ZKnifeThrower::FrameUpdate, PC 0x5BE5A0; who threw it: +0x3C) says "Hitman did it" when it hits: that
// has to be the one who threw it.
// g_foeKnife: thrown by somebody who is no player (M11): the game still says it was the 47 of the moment, and with friendly fire
// off it hurt nobody but player 1
static Void1_t oKnife;

static void __fastcall hKnife(u8* t, void* e) {
    u32 by = *(u32*)(t + 0x3C);
    int i = ZonesOn() ? ByRef(by) : 0;
    static u8* last;
    if (i && t != last) {
        last = t;
        Log("knife thrown by player %d", i);
    }
    About a(i);
    g_foeKnife = ZonesOn() && by && !i;
    oKnife(t, e);
    g_foeKnife = false;
}

// When it kills somebody it stays in the body; for that the game reads how the first part of its template is turned (guide:
// m_pGroupFirst, GetMat; PC 0x5BEC07). A knife whose model is not in this mission has no parts: crash at 435acb, also with one
// player (kn40, ct9). Then: not turned.
static void __fastcall hKnifeMat(void* part, void* e, float* m) {
    if (part) {
        ((void(__fastcall*)(void*, void*, float*))0x431490)(part, 0, m);
        return;
    }
    for (int k = 0; k < 9; k++) m[k] = k % 4 ? 0.f : 1.f;
    Log("this knife has no model in this mission");
}

// The way out of M10 (guide: ZHM3LevelControlM10::Command, PC 0x6C3D60; case with the diamonds +0x5F0, message "mission complete"
// +0x5F4): the diamonds only counted if the player who pressed "Escape" carried them himself. Now any player may.
// "Escape" itself (+0x600, messages 0x8F3 on, 0x8F4 off) is an action that the game hangs on the one Hitman, the first time
// somebody stands at the exit or when the last target dies. With several players it stayed with whoever was the current 47
// at that moment, wherever he was, and nobody else got it. Now everybody has his own, and it shows while he stands in the exit
// area himself (guide: ZAction::Show 0x52B140, Hide 0x52A580).
static u8* g_escape[MAXP + 1];
static bool g_escapeOn;
static signed char g_escapeSeen[MAXP + 1];
static Command_t oOut10;

static void EscapeForget() {
    memset(g_escape, 0, sizeof g_escape);
    g_escapeOn = false;
}

static bool AtExit(int i) {
    bool any = false;
    for (auto& z : g_zone)
        if (z.t && Readable(z.t, 0x28) && strstr(ZoneName(z.t), "ExitAreas")) {
            any = true;
            if (Within(z.t, i)) return true;
        }
    if (!any) {
        static bool said;
        if (!said) {
            said = true;
            Log("way out: no exit area known");
        }
        return true;
    }
    return false;
}

static void ExitsShow() {
    static DWORD at;
    DWORD now = GetTickCount();
    if (!g_escapeOn || g_n < 2 || now - at < 200) return;
    at = now;
    for (int i = 1; i <= g_n; i++)
        if (g_escape[i]) {
            bool in = AtExit(i);
            if (g_escapeSeen[i] == (in ? 1 : 0)) continue;
            g_escapeSeen[i] = in;
            Log("way out: %s for player %d", in ? "offered" : "not offered", i);
            ((Void1_t)(in ? 0x52B140 : 0x52A580))(g_escape[i], 0);
        }
}

static int __fastcall hOut10(u8* t, void* e, u32 msg, void* data) {
    int i = 0;
    u32 m = msg & 0xFFFF;
    u8*& own = *(u8**)(t + 0x600);
    if (ZonesOn() && (m == 0x8F3 || m == 0x8F4)) {
        int r = 0;
        if (!g_escape[1]) g_escape[1] = own;
        for (int k = 1; k <= g_n; k++) {
            own = g_escape[k];
            {
                About a(k);
                r = oOut10(t, e, msg, data);
            }
            g_escape[k] = own;
        }
        own = g_escape[1];
        g_escapeOn = m == 0x8F3;
        memset(g_escapeSeen, -1, sizeof g_escapeSeen);
        Log("way out: %s, actions %p %p %p %p", g_escapeOn ? "open" : "closed", g_escape[1], g_escape[2], g_escape[3],
            g_escape[4]);
        return r;
    }
    // the game reads the missing case and crashes (0x6C3D8B)
    if (ZonesOn() && m == *(unsigned short*)(t + 0x5F4)) {
        u8* c = ((u8 * (__cdecl*)(u32))0x4E5110)(*(u32*)(t + 0x5F0));
        if (c) i = IndexOf(((void*(__fastcall*)(void*, void*))(*(void***)c)[0x280 / 4])(c, 0));
        Log("way out: the diamonds are with player %d", i);
        if (!c) {
            Log("way out: the diamonds are gone, the mission ends without them");
            ((Command_t)0x6ABCA0)(t, e, msg, data);
            ((Void1_t)(*(void***)t)[0xF8 / 4])(t, 0);
            return 0;
        }
    }
    About a(i);
    return oOut10(t, e, msg, data);
}

static void ZonesHook() {
    if (*(u32*)(0x78965C + 0x68) == 0x5C65F0 && PatchCall(0x5C6651, 0x4E5110, DistRef))
        oDist = (Void1_t)PatchSlot((void**)(0x78965C + 0x68), hDist);
    else
        Log("distances: the program looks different");
    if (*(u32*)(0x7AEF44 + 0x70) == 0x6C3D60)
        oOut10 = (Command_t)PatchSlot((void**)(0x7AEF44 + 0x70), hOut10);
    else
        Log("M10 code differs");
    if (!PatchCall(0x6C75FF, 0x6C72B0, hBlade) || !PatchCall(0x6C7623, 0x6C72B0, hBlade)) Log("blades: code differs");
    if (*(u32*)(0x78898C + 0x6C) == 0x5BE5A0)
        oKnife = (Void1_t)PatchSlot((void**)(0x78898C + 0x6C), hKnife);
    else
        Log("knife code differs");
    if (!PatchCall(0x5BEC07, 0x431490, hKnifeMat)) Log("knife: code differs");
    if (!PatchCall(0x57C4EA, 0x57BC40, hHang)) Log("hanging things: code differs");
    {
        u32 T[] = { 0x787BE8, 0x787BFC, 0x787CEC };
        bool same = true;
        for (u32 a : T) same &= *(u32*)a == 0x5B95F0;
        if (same)
            for (u32 a : T) oDoorMove = (DoorMove_t)PatchSlot((void**)a, hDoorMove);
        if (!same || !PatchCall(0x5B8C0B, 0x5B6350, hDoorHow) || !PatchCall(0x5B8EB3, 0x5B6350, hDoorHow))
            Log("door code differs");
    }

    struct {
        u32 slot, want;
        void* to;
        void** old;
        const char* name;
    } H[] = { { 0x78844C + 0x6C, 0x5BAD70, hEach<0x34, &oSecure>, (void**)&oSecure, "security zone" },
              { 0x78AECC + 0x68, 0x5D5820, hEach<0xA4, &oMetal>, (void**)&oMetal, "metal detector" },
              { 0x779DDC + 0x68, 0x5428E0, hInside, (void**)&oInside, "trigger zone" },
              { 0x78A984 + 0x68, 0x5428E0, hInside, (void**)&oInside, "mirror" },
              { 0x789584 + 0x68, 0x5C6150, hMulti, (void**)&oMulti, "zone list" },
              { 0x78C87C + 0x68, 0x5DE500, hRoom, (void**)&oRoom, "room watch" },
              { 0x78850C + 0x70, 0x5BBFC0, hTape, (void**)&oTape, "security camera" },
              { 0x786BE4 + 0x15C, 0x5B31F0, hFlow, (void**)&oFlow, "crowd" },
              { 0x786BE4 + 0x204, 0x5ADF20, hFlowPush, (void**)&oFlowPush, "crowd pushing" } };

    if (!PatchCall(0x5C61B1, 0x4E5110, MultiRef)) Log("zone list code differs");
    for (auto& h : H)
        if (*(u32*)h.slot == h.want)
            *h.old = PatchSlot((void**)h.slot, h.to);
        else
            Log("%s code differs, left alone", h.name);
    // The crowds of M06 and M11 are classes of their own with their own tables; M06 calls the pushing directly (0x5B1DF3). Until
    // 24 Dec only the common table was changed.
    if (oFlow && oFlowPush && *(u32*)(0x786E0C + 0x15C) == 0x5B3340 && *(u32*)(0x78702C + 0x15C) == 0x5B31F0 &&
        *(u32*)(0x78702C + 0x204) == 0x5ADF20 && PatchCall(0x5B1DF3, 0x5ADF20, hFlowPush)) {
        PatchSlot((void**)(0x786E0C + 0x15C), hFlow);
        PatchSlot((void**)(0x78702C + 0x15C), hFlow);
        PatchSlot((void**)(0x78702C + 0x204), hFlowPush);
    } else
        Log("crowds of M06 and M11: code differs, left alone");
}

// Test driver bot=14: puts player tour= (4) into the middle of every zone the level has (or those with tourname= in their name),
// one after the other, and back to where he stood in between.
static void Tour() {
    static int bot = Ini("bot", 0), i = Ini("tour", 4), stay = Ini("stay", 700), from = Ini("tourfrom", 0);
    if (bot != 14 || g_n < g_want || g_n < i || !g_cam) return;
    static u8* todo[1024];
    static int n = -1, k;
    static DWORD at;
    static bool in;
    static float home[3];
    DWORD now = GetTickCount();
    if (now - g_botStart < 5000) return;
    if (n < 0) {
        n = 0;
        char only[100], file[MAX_PATH];
        sprintf_s(file, "%s\\splitscreen.ini", g_dir);
        GetPrivateProfileStringA("test", "tourname", "", only, sizeof only, file);
        for (auto& z : g_zone)
            if (z.t && *(u8**)(z.t + 0x24) && (!*only || strstr(GeomName(*(u8**)(z.t + 0x24)), only))) todo[n++] = z.t;
        k = from;
        WorldPos(P[i].geom, home);
        Log("tour: %d zones, player %d starts at %.0f %.0f %.0f", n, i, home[0], home[1], home[2]);
        for (int j = 0; j < n; j++) {
            const char* c = ClassName(todo[j]);
            u8* g = *(u8**)(todo[j] + 0x24);
            float w[3];
            WorldPos(g, w);
            Log("  zone %d: %s '%s' at %.0f %.0f %.0f", j, c ? c : "-", GeomName(g), w[0], w[1], w[2]);
        }
    }
    if (now - at < (DWORD)stay) return;
    at = now;
    if (in) {
        MovePlayer(i, home);
        in = false;
        return;
    }
    if (k > n) return;
    if (k == n) {
        Log("tour: end");
        k++;
        return;
    }
    u8* g = *(u8**)(todo[k] + 0x24);
    float w[3] = {};
    ((void(__fastcall*)(void*, void*, float*))0x4E5340)(g, 0, w);
    ((void(__fastcall*)(void*, void*, float*))0x4E5DC0)(g, 0, w);
    Log("tour: zone %d '%s'", k, GeomName(g));
    MovePlayer(i, w);
    in = true;
    k++;
}
