// How bad does a player look to a guard, whom does he take.

// guide: sDifficultySettings, RunSuspiciousRange
static float RunRange() {
    static DWORD at;
    static float v;
    if (!at || GetTickCount() - at > 1000) {
        u8 set[0x200] = {};
        ((void*(__fastcall*)(void*, void*, void*))0x69D000)(GameData(), 0, set);
        float r = *(float*)(set + 0x18);
        if (r != v || !at) Log("guards: running too long is suspicious from %.0f", r);
        at = GetTickCount();
        v = r;
    }
    return v;
}

// suspicious: sneaking too long nearer than 3 m, running too long nearer than the difficulty says
static int TooLong(Guard* g, int i) {
    if (!g_memory) return 0;
    int m = (i == g->who ? *(unsigned short*)(g->geom + 0x9D8) : g->track[i].marks) & 0x18;
    if (!m) return 0;
    float a = Away(g, i);
    return ((m & 0x10) && a < 300) || ((m & 8) && a < RunRange()) ? 3 : 0;
}

// How bad does what player i is doing look to this guard? The game's own scale (guide: Alllevels_Perceptionconverter,
// "suspicious" = 3, "threatening" = 4); an actual attack counts more (5), which is this mod's rule.
// guide: eCharacterType: enemy, target, policeman, optional target; the others notice less
static bool Keen(u8* actor) {
    int t = *(int*)(actor + 0x900);
    return t == 1 || t == 3 || t == 5 || t == 6;
}

// guide: sDifficultySettings, SmallWeaponVisibleMultiplier (difficultysettings.xml): guards 1 / 1 / 2 / 2.5, civilians 0.4 / 0.8
// / 1.2 / 1.6
static float SmallGun(bool keen) {
    static DWORD at;
    static float v[2] = { 1, 1 };
    if (!at || GetTickCount() - at > 1000) {
        u8 set[0x200] = {};
        ((void*(__fastcall*)(void*, void*, void*))0x69D000)(GameData(), 0, set);
        float c = *(float*)(set + 0x68), k = *(float*)(set + 0x6C);
        if (c != v[0] || k != v[1] || !at)
            Log("guards: a pistol is noticed from %.0f by guards, %.0f by civilians", k * 500, c * 500);
        at = GetTickCount();
        v[0] = c;
        v[1] = k;
    }
    return 500 * v[keen];
}

// Visibly armed (guide: ZHM3Actor::CheckArmedHitman, PC 0x632050): the right hand, then the left one. The fibre wire only when it
// is drawn tight; what can be hidden at most 5 m away, one-handed by the difficulty, two-handed 30 m.
static bool Armed(int i, Guard* g, float away) {
    typedef u8*(__fastcall * F)(void*, void*);
    typedef int(__fastcall * H)(void*, void*);
    u8* p = P[i].geom;
    float small_ = SmallGun(Keen(g->geom));
    bool right = true;
    for (int slot : { 0x4CC, 0x4C8 }) {
        u8* w = (*(F**)p)[slot / 4](p, 0);
        bool r = right;
        right = false;
        if (!w) continue;
        if (((int(__cdecl*)(void*))0x64CA70)(w) == 0x26 && !((bool(__fastcall*)(void*, void*))0x5EC800)(p, 0)) return false;
        u8* kind = (*(F**)w)[0x2E4 / 4](w, 0);
        float far_ = ((bool(__fastcall*)(void*, void*, void*))0x5EE560)(p, 0, w) ? (r ? min(small_, 500.0f) : 500.0f)
                     : (*(H**)kind)[0x27C / 4](kind, 0) == 1                     ? small_
                                                                                 : 3000.0f;
        if (away < far_) return true;
    }
    return false;
}

static float Away(Guard* g, int i) {
    float a[3], b[3];
    WorldPos(P[i].geom, a);
    WorldPos(g->geom, b);
    return sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}

static int Bad(int i, Guard* g) {
    // attacking; dragging a body, changing clothes in sight, past a gate without being searched, human shield, visibly armed
    if (g_memory && Gone(i)) return 0;
    u32 f = Doing(i);
    if (f & 0x1000000) return 5;
    if (f & 0x1000) return 3;
    if (f & 0x4680800 || Known(g, i)) return 4;
    // once he is alarmed, any weapon these clothes do not allow (guide: Perceptionconverter, alertLevel >= 3)
    if (!(f & 0xA141000)) return TooLong(g, i);
    float away = Away(g, i);
    if ((f & 0x2000000) && (g->mad || g->grudge >= 3 || Armed(i, g, away))) return 4;

    bool pick = (f & 0x100000) && away < (Keen(g->geom) ? 3000 : 800);  // guide: CheckLockpickingHitman, PC 0x6322D0
    // climbing; off limits, and picking a lock there. Whose script has the "civilian" mark does not mind either (guide:
    // PERCEPTION_FLAG_CIVILIAN_PERCEPTION)
    if (!g->civil) {
        if (f & 0x40000) return 3;
        if (f & 0x8000000) return pick ? 4 : 3;
    }
    return pick ? 3 : TooLong(g, i);
}  // picking a lock, in a closet

// ZGEOM::SendCommand in the table of ZHM3Actor
typedef int(__fastcall* Send_t)(void*, void*, u32, void*, void*);
static Send_t oSend;

// Everybody who sees Hitman in a disguise looks him over (guide: ZHM3Actor::OnObjectVisible, PC 0x63871B). That was done by the
// message he got about the player he deals with only: beside player 1 in a guard's sight the others walked past in any clothes.
// inspects=0: as before.
static void LookOver(Guard* g, int i, bool begin) {
    static int on = Ini("inspects", 1);
    if (!on || (begin && (g->geom[0xA3E] & 0x20))) return;
    u32 ref = ((u32(__fastcall*)(void*, void*))0x4E50F0)(g->geom, 0);
    About a(i);
    {
        static int log = Ini("inspectlog", 0);
        if (log && log++ < 200)
            Log("inspects: guard %p (deals with %d) %s player %d, ref %lx, flags %x, list %p", g->geom, g->who,
                begin ? "begins with" : "stops with", i, ref, g->geom[0xA3E], i == 1 ? ClothSlot() : g_cloth[i]);
    }
    if (begin)
        hInspect<0>(P[i].geom, 0, ref);
    else
        hInspect<1>(P[i].geom, 0, ref);
}

static void Turn2(Guard* g, int to, void* sender) {  // the guard changes over to another player
    // the message wipes the notes about the old one, whom he still sees
    int from = g->who;
    Log("guard %p: from player %d (seen %d, bad %d, worst %d) to player %d (bad %d); sees%s%s%s%s", g->geom, from,
        g->sees >> from & 1, Bad(from, g), g->grudge, to, Bad(to, g), g->sees & 2 ? " 1" : "", g->sees & 4 ? " 2" : "",
        g->sees & 8 ? " 3" : "", g->sees & 16 ? " 4" : "");
    if (g->sees >> from & 1) {
        Track his = TrackOf(g->geom);
        {
            About a(from);
            u32 d[3] = { P[from].ref, 0, 0 };
            oSend(g->geom, 0, 0x809, d, sender);
        }
        g->track[from] = his;
        LookOver(g, from, true);
    } else
        g->track[from] = {};
    Unwarn(((u32(__fastcall*)(void*, void*))0x4E50F0)(g->geom, 0), from, to);
    g->worst[from] = g->grudge;
    g->who = to;
    g->mad = 0;
    g->grudge = Bad(to, g);
    if (g_memory && g->worst[to] > g->grudge) g->grudge = g->worst[to];
    g->since = GetTickCount();
    if (!g_memory) return;
    TrackTo(g->geom, g->track[to]);
    if (g->known[to] && g->var && GetTickCount() - g->varAt < 2000 && Readable(g->var, 0x50)) {
        g->var[0x13] = g->fights = P[to].ref;
        g->var[6] = g->known[to];
        static int said;
        if (said++ < 100) Log("guard %p remembers player %d%s", g->geom, to, Known(g, to) ? "" : ", but not in these clothes");
    }
}

// Two who are equally bad: he keeps the one he has, unless the other is much nearer (60 %), and changes at most every three
// seconds. In the first half second simply the nearer one: the game looks at player 1 first, which would make him the one every
// time.
// Sharing out (option O_SHARE; ours, the game has only one 47): how many guards are after a player already. A guard goes to the
// one who has two fewer, and never to the one who has as many or more.
static int Hunters(int i, DWORD now) {
    int n = 0;
    for (auto& g : g_guard)
        if (g.geom && g.who == i && g.grudge >= 3 && now - g.lives < 1000 &&
            ((g.sees >> i & 1) || g.mad == i || now - g.since < 2000))
            n++;
    return n;
}

// he is searching his man at a gate (m_rActorFriskingHM)
static bool Nearer(Guard* g, int i, DWORD now) {
    if (u32 f = *(u32*)(GameData() + 0x69A0))
        if (f == ((u32(__fastcall*)(void*, void*))0x4E50F0)(g->geom, 0)) return false;
    DWORD t = now - g->since;
    if (t >= 500 && t < 3000) return false;
    if (Opt(O_SHARE)) {
        int his = Hunters(g->who, now), its = Hunters(i, now);
        if (his >= its + 2) {
            static int said;
            if (said++ < 100) Log("guard %p leaves player %d (%d guards) for player %d (%d)", g->geom, g->who, his, i, its);
            return true;
        }
        if (his <= its) return false;
    }
    return Away(g, i) < Away(g, g->who) * (t < 500 ? 1.0f : 0.6f);
}
