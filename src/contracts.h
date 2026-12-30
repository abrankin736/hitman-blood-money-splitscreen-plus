// Contracts: a race (wish of the owner, 23 December 2026). Somebody on the map is the target and has to die in a given way;
// whoever does that first gets a point, whoever has enough points first wins. After a target the map starts again, or (option)
// the next one is somebody else on the same map.
// The choice of people, the ways and what counts as which follow the guide's own contracts (port/builtin_mods/contracts:
// generate.lua, rules.lua, levels.lua). Ours: points, time limit, the way back after a death.
// Two kinds (owner, 23 December, evening). "Kill and escape", the usual one: friendly fire is off until somebody has killed the
// target in the given way. He is marked for all the others then, everybody can hurt everybody, and he has to get to one of the
// mission's own ways out.
// There he gets a point, and one more if the game itself would call his own work Professional or Silent Assassin; the map starts
// again. If he goes down on the way, nobody gets anything and the map starts again. "First to kill" is the race as it was.
// While it runs the mission has no end of its own: failed (0x6ABF00), completed (0x6ABA80) and completed2 (0x6AEC80, the one that
// writes money and progress into the profile) are held back, and nobody can leave.
// A person (guide: ZHM3Actor): role +0x900 (3 target, 2 VIP, 6 optional target, 4 animal), clothes +0x904, bits +0xA3F: 8 died by
// accident, 0x80 the last hit was a 47's. Role and map picture together: 0x6A47E0. Every hit comes as message 0x921
// (zmsg_actordamage): [6] damage, [7] who, [9] bone (1 head), [10] kind, [12] weapon.
enum { CM_ANY, CM_GUN, CM_HEAD, CM_WIRE, CM_POISON, CM_CLOSE, CM_THROWN, CM_ACCIDENT, CM_BOMB, CM_N };

enum { C_OFF, C_WAIT, C_HUNT, C_SHOW, C_LOAD, C_OVER, C_FLEE };

#define C_BLADES                                                                                                                 \
    "CC_Knife_Kitchen_01", "CC_Hammer_01", "CC_Knife_Bowie_01", "CC_Screwdriver_01", "CC_Knife_MeatCleaver_01",                  \
        "CC_Shovel_01"  // the only one with movements in Till Death Do Us Part

static const struct {
    const char* text;
    int weight;
    const char* tool[6];
} CWAY[CM_N] = { { "Any method", 0 },
                 { "Gun", 5 },
                 { "Headshot", 4 },
                 { "Fiber wire", 6, { "CC_FiberWire_01" } },
                 { "Poison syringe", 4, { "CC_Syringe_Poison_01" } },
                 { "Melee weapon", 5, { C_BLADES } },
                 { "Thrown item", 4, { C_BLADES } },
                 { "Accident", 4 },
                 { "Bomb", 3, { "Equip_Bomb_01" } } };

static struct {
    int state;
    DWORD at;
    u8* target;
    u32 ref;
    int way, round, winner, loud, worth;
    bool changed;
    char name[80], clothes[80], place[64], news[240];
    DWORD placeAt;
    int points[MAXP + 1];
    float home[MAXP + 1][3];
    DWORD out[MAXP + 1];
    u32 last[8], story[8];
    int stories;
    int marked;
    bool gone;
} g_c;

static struct CHit {
    int by, kind, bone;
    DWORD at;
    bool thrown, other;  // other: it was somebody of the mission, a guard for example
    char weapon[64];
} g_cHit;

static LONG g_cChange;

static struct Deed {
    int who, kind;
    DWORD at;
    float place[3];
} g_deed[64];

static int g_deeds;

static bool ContractOn() { return g_c.state != C_OFF; }

// Option "Own target for each player" (owner, 24 December): everybody has a target and a way of his own; who finishes his first
// is the one who scores (or has to get away). What belongs to a target is what stands in Goal; it is put into g_c for its turn.
// Without the option there is one, number 0, for all.
static struct Goal {
    u8* target;
    u32 ref;
    int way;
    bool changed;
    char name[80], clothes[80], place[64], note[120];
    DWORD placeAt, at, next, noteAt, gone;
    CHit hit;
} g_goal[MAXP + 1];

static int g_goalOf;
static char g_goalNote[120];
static DWORD g_goalAt, g_goalNext, g_goalNoteAt, g_goalGone;

static bool Own() { return Opt(O_OWN) && g_n > 1; }

static void UseGoal(int k) {
    if (k == g_goalOf) return;
    for (int in = 0; in < 2; in++) {
        Goal& o = g_goal[in ? k : g_goalOf];
        auto move = [&](auto& mine, auto& kept) {
            if (in)
                memcpy(&mine, &kept, sizeof mine);
            else
                memcpy(&kept, &mine, sizeof mine);
        };
        move(g_c.target, o.target);
        move(g_c.ref, o.ref);
        move(g_c.way, o.way);
        move(g_c.changed, o.changed);
        move(g_c.name, o.name);
        move(g_c.clothes, o.clothes);
        move(g_c.place, o.place);
        move(g_goalNote, o.note);
        move(g_c.placeAt, o.placeAt);
        move(g_goalAt, o.at);
        move(g_goalNext, o.next);
        move(g_goalNoteAt, o.noteAt);
        move(g_goalGone, o.gone);
        move(g_cHit, o.hit);
    }
    g_goalOf = k;
}

static void NoGoals() {
    memset(g_goal, 0, sizeof g_goal);
    g_goalOf = 0;
    g_c.target = 0;
    g_c.ref = 0;
    g_goalAt = g_goalNext = g_goalNoteAt = g_goalGone = 0;
    memset(&g_cHit, 0, sizeof g_cHit);
}

struct GoalOf {
    int was;

    GoalOf(int k) : was(g_goalOf) { UseGoal(k); }

    ~GoalOf() { UseGoal(was); }
};

static bool SomebodysGoal(u32 ref) {
    if (Own())
        for (int k = 1; k <= g_n; k++)
            if ((k == g_goalOf ? g_c.ref : g_goal[k].ref) == ref) return true;
    return false;
}

static bool Escape() { return OptNum(O_RULES) != 1; }

static bool Elusive() { return OptNum(O_RULES) == 2 || Special(SR_BLACKOUT); }

static bool PlayersHurt() {
    if (ContractOn() && Special(SR_OPEN)) return true;
    return ContractOn() && Escape() ? g_c.state == C_FLEE : Opt(O_HURT);
}

// The ways out: every "Escape" action of the mission (exits.h) at the place of what it hangs on, a box counts with its size. The
// story may still keep it closed, so being there is enough. M10 hangs it on 47 himself once he has the case; its place was seen
// in run exit3.
static bool IsWayOut(u8* a);

static struct Exit {
    float w[3], half;
} g_exits[8];

static int g_exitN;
static LONG g_exitOf = -1;

static void FindExits() {
    if (g_exitOf == g_changes) return;
    g_exitOf = g_changes;
    g_exitN = 0;
    static u8* o[4000];
    int n = Things(100, o, 4000);
    for (int j = 0; j < n && g_exitN < 8; j++) {
        if (!IsWayOut(o[j])) continue;
        u8* g = *(u8**)(o[j] + 0x24);
        if (IndexOf(g)) continue;
        Exit& x = g_exits[g_exitN];
        WorldPos(g, x.w);
        x.half = 0;
        const char* c = ClassName(g);
        if (c && strstr(c, "Box")) {
            float mid[3] = {}, z[3];
            ((void(__fastcall*)(void*, void*, float*))0x4E5340)(g, 0, mid);
            ((void(__fastcall*)(void*, void*, float*))0x4E5DC0)(g, 0, mid);
            memcpy(z, g + 0xB0, 12);
            memcpy(x.w, mid, 12);
            x.half = min(600.0f, max(fabsf(z[0]), fabsf(z[2])));
        }
        Log("contract: way out '%s' at %.0f %.0f %.0f, %.0f wide", GeomName(g), x.w[0], x.w[1], x.w[2], x.half);
        g_exitN++;
    }
    u8* sc = *(u8**)(Engine() + 0x24);
    if (strstr((char*)sc + 2, "M10")) {
        g_exits[0] = { { -3389, -598, 518 }, 0 };
        g_exitN = 1;
    }
    if (!g_exitN) Log("contract: this mission has no way out that is known");
}

static float NearestExit(int i, float* to) {  // how far it still is; -1: there is none
    FindExits();
    float p[3], least = -1;
    WorldPos(P[i].geom, p);
    for (int k = 0; k < g_exitN; k++) {
        Exit& x = g_exits[k];
        float a = p[0] - x.w[0], b = p[1] - x.w[1], c = p[2] - x.w[2], d = max(0.0f, sqrtf(a * a + c * c) - x.half);
        if (fabsf(b) > 300) d += fabsf(b);
        if (least < 0 || d < least) {
            least = d;
            if (to) memcpy(to, x.w, 12);
        }
    }
    return least;
}

static const float EXIT_THERE = 250;  // ours: that close to it (and at most 3 m above or below) he is out

// One player's own rating by the game's own rule (0x6CFE80, guide: ZRatingSystem::CalculateRating). The game keeps one table for
// all (0x9B2538), so a copy gets his own deeds: killed and wounded people, failed searches, covers blown (stats.h). Witnesses
// are only counted at the end of a mission (guide: MissionCompleted2): here those of them who are alive. Bodies that were found
// count for him as far as he has killed others than the target. A camera's tape counts for the one who is on it (left.h). The
// original's witnesses (0x6AC280, guide: ZHM3LevelControl::AddWitness): whoever sees a 47 attack, drag a body, pick a lock,
// hold somebody or carry a visible weapon, and whoever sees through his clothes. Noted for the player who is the current one at
// that moment.
static struct {
    u32 ref, of;
    DWORD at[MAXP + 1];  // when he last saw which player (special.h)
} g_seen[512];

static int g_seenN;
static LONG g_seenOf;
typedef void(__fastcall* Witness_t)(void*, void*, u32);
static Witness_t oWitness;

static void __fastcall hWitness(void* t, void* e, u32 ref) {
    if (g_seenOf != g_changes) g_seenOf = g_changes, g_seenN = 0;
    if (int i = g_n > 1 ? IndexOf(Current().ptr) : 1) {
        int k = 0;
        while (k < g_seenN && g_seen[k].ref != ref) k++;
        if (k < 512) {
            if (k == g_seenN) g_seen[g_seenN++] = { ref, 0 };
            g_seen[k].at[i] = GetTickCount();
            if (!(g_seen[k].of >> i & 1)) {
                g_seen[k].of |= 1u << i;
                static int told;
                if (told++ < 60) Log("witness: %p has seen what player %d does", GeomOf(ref), i);
            }
        }
    }
    oWitness(t, e, ref);
}
