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

#define C_BLADES "CC_Knife_Kitchen_01", "CC_Hammer_01", "CC_Knife_Bowie_01", "CC_Screwdriver_01", "CC_Knife_MeatCleaver_01"

static const struct {
    const char* text;
    int weight;
    const char* tool[5];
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

static bool Elusive() { return OptNum(O_RULES) == 2; }

static bool PlayersHurt() { return ContractOn() && Escape() ? g_c.state == C_FLEE : Opt(O_HURT); }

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
    u8* sc = *(u8**)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0x24);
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
// all (0x9B2538), so a copy gets his own deeds: killed and wounded people, failed searches, covers blown (stats.h). Witnesses are
// only counted
// at the end of a mission (guide: MissionCompleted2): here those of them who are alive. Bodies that were found count for him as
// far as he has killed others than the target. A camera's tape counts for whoever is marked.
// The original's witnesses (0x6AC280, guide: ZHM3LevelControl::AddWitness): whoever sees a 47 attack, drag a body, pick a lock,
// hold somebody or carry a visible weapon, and whoever sees through his clothes. Noted for the player who is the current one at
// that moment.
static struct {
    u32 ref, of;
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
            if (!(g_seen[k].of >> i & 1)) {
                g_seen[k].of |= 1u << i;
                static int told;
                if (told++ < 60) Log("witness: %p has seen what player %d does", GeomOf(ref), i);
            }
        }
    }
    oWitness(t, e, ref);
}

// the game's own words (text NewsPaper/Statistics/Rating, violence x noise); during a mission they are not loaded
static const char* const RANK[7][7] = {
    { "Silent Assassin", "Professional", "Hired Killer", "Murderer", "Mugger", "Messy Murderer", "Exhibitionist" },
    { "Hitman", "Specialist", "Contract Killer", "Gangster", "Perpetrator", "Fierce Offender", "Clumsy Killer" },
    { "Stalker", "The Ghost", "Hoodlum", "The Cleaner", "Thug", "Violent Thug", "Assailant" },
    { "Shadow Killer", "Phantom Killer", "The Eraser", "Killer", "Lunatic", "Madman", "Maniac" },
    { "Invisible killer", "The Undertaker", "Lean Killer", "Killer", "Loose Cannon", "Mad Butcher", "Berserker" },
    { "Serial Killer", "Serial Killer", "Deranged Slayer", "Terrorist", "Armed Madman", "Psychopath", "Psychopath" },
    { "Sociopath", "Serial Killer", "Deranged Slayer", "Terrorist", "Psychopath", "Psychopath", "Mass Murderer" }
};

// Bodies found (0x6AC650, guide: IncBodiesFound) count for the rank of the one who left them there: he who hurt them last. For
// the drugged and knocked out (0x9B2610) the script does not say who it was: at most as many as he has drugged.
static struct {
    int other, target;
} g_found[MAXP + 1];

static LONG g_foundOf;
typedef void(__fastcall* Found_t)(void*, void*, void*);

static void __fastcall hFound(void* lc, void* e, void* actor) {
    int *s = (int*)0x9B2538, a = s[0xD0 / 4], b = s[0xD4 / 4];
    ((Found_t)0x6AC650)(lc, e, actor);
    if (g_foundOf != g_changes) g_foundOf = g_changes, memset(g_found, 0, sizeof g_found);
    int by = actor ? HurtBy(actor) : 0;
    if (g_n < 2) by = 1;
    g_found[by].other += s[0xD0 / 4] - a;
    g_found[by].target += s[0xD4 / 4] - b;
    if (s[0xD0 / 4] != a || s[0xD4 / 4] != b) Log("body found: left by player %d", by);
}

static int SeenBy(int i) {
    int seen = 0;
    if (g_seenOf == g_changes)
        for (int k = 0; k < g_seenN; k++)
            if (!i || (g_seen[k].of >> i & 1)) {
                u8* g = GeomOf(g_seen[k].ref);
                if (g && Readable(g, 8) && !Dead_(g)) seen++;
            }
    return seen;
}

// the game's table with only his deeds in it; gives back how many others than the targets he has killed
static int Deeds(int i, int* st) {
    int others = 0;
    for (int k = 0; k < COUNTERS; k++) {
        st[COUNTER[k].at / 4] = g_did[i][k];
        if (COUNTER[k].at == 0x40 || COUNTER[k].at == 0x50 || COUNTER[k].at == 0x58) others += g_did[i][k];
    }
    bool now = g_foundOf == g_changes;
    st[0x3C / 4] = SeenBy(i);
    st[0xD0 / 4] = now ? g_found[i].other : 0;
    st[0xD4 / 4] = now ? g_found[i].target : 0;
    st[0xD8 / 4] = min(st[0xD8 / 4], Drugged(i));
    return others;
}

static const char* RankOf(int i, bool* top = 0, bool log = false) {  // i = 0: the team's, as the results page will show it
    CountFor(0, 0);
    int st[0x120 / 4];
    memcpy(st, (void*)0x9B2538, 0x10C);
    int others = i ? Deeds(i, st) : 0, seen = i ? st[0x3C / 4] : SeenBy(0);
    st[0x3C / 4] = seen;
    ((void(__fastcall*)(void*, void*, int*))0x6CFE80)(0, 0, st);
    int v = max(0, min(6, st[2])), q = max(0, min(6, st[1]));
    const char* name = RANK[v][q];
    if (top) *top = !v && q <= 1;
    if (log)
        Log("rank of player %d: %s (noise %d, violence %d; %d witnesses, %d others killed, %d covers blown, %d bodies found, camera %d)",
            i, name, st[4], st[5], seen, others, st[0xDC / 4], st[0xD0 / 4], st[0xEC / 4]);
    return name;
}

static const char* ItemName(int type) { return ((const char*(__cdecl*)(int))0x648CA0)(type); }

static int ItemType(const char* name) {
    for (int t = 1; t < 0x141; t++) {
        const char* n = ItemName(t);
        if (n && !strcmp(n, name)) return t;
    }
    return 0;
}

static u8* MapIcon(u32 ref) {
    u8* map = *(u8**)(GameData() + 0xA54);
    return map && Readable(map, 4) ? ((u8 * (__fastcall*)(void*, void*, u32))(*(void***)map)[0xD8 / 4])(map, 0, ref) : 0;
}

// On the harder difficulties the map leaves people out: guards from the third on, civilians on the hardest, only the targets of
// the
// mission always have an icon (guide: CIngameMap::AddIcon, s_aIconDefs; PC 0x663390, limits at 0x79F3A9, 0x14 apart). An icon is
// how we know that somebody really belongs to the mission, so on "Professional" only its own targets were ever drawn (report 85).
// Whoever is refused gets one that is not shown. hideicons=0: as before.
struct Icon {
    u32 ref;
    u8 seen, pad[3];
    u32 kind;
};

typedef void(__fastcall* AddIcon_t)(void*, void*, Icon*, u32);
static AddIcon_t oAddIcon;

static bool IconRefused(u32 kind) {
    return kind < 30 && ((u32(__fastcall*)(void*, void*))0x69CF50)(GameData(), 0) >= *(u8*)(0x79F3A9 + kind * 0x14);
}

static void __fastcall hAddIcon(void* map, void* e, Icon* icon, u32 force) {
    static int on = Ini("hideicons", 1);
    u8* g = on && g_want > 1 && !(force & 0xFF) && IconRefused(icon->kind) ? GeomOf(icon->ref) : 0;
    if (!g || !Readable(g, 8) || *(u32*)g != 0x795334) {
        oAddIcon(map, 0, icon, force);
        return;
    }
    Icon unseen = *icon;
    unseen.seen = 0;
    oAddIcon(map, 0, &unseen, 1);
}

static void Role(u32 ref, int type) {
    ((void(__cdecl*)(u32, int, int))0x6A47E0)(ref, type, 0);
    if (Icon* i = (Icon*)MapIcon(ref))
        if (type == 3 || IconRefused(i->kind)) i->seen = type == 3;
}

static u32 RefOf(u8* g) { return ((u32(__fastcall*)(void*, void*))0x4E50F0)(g, 0); }

static std::vector<std::string> Words(std::string t) {  // "YardReception_01a" -> Yard, Reception (guide: names.lua, words)
    std::vector<std::string> out;
    std::string w;
    auto done = [&] {
        size_t n = w.size(), i = 0;
        if (n) {
            if (isalpha((u8)w[0]) || w[0] == '#') i = 1;
            size_t k = i;
            while (k < n && isdigit((u8)w[k])) k++;
            bool number = k > i && (k == n || (!i && k + 1 == n && isalpha((u8)w[k])));
            while (n > 2 && isdigit((u8)w[n - 1]) && isalpha((u8)w[0])) w.resize(--n);
            if (n > 2 && w[n - 1] == '#') w.resize(--n);  // "PoliceMale#01"
            static const char* PLAIN[][2] = { { "Civ", "Civilian" }, { "Slut", "Woman" },     { "Noobs", "Guests" },
                                              { "Noob", "Guest" },   { "Nude", "Undressed" }, { "Hm", "" } };
            if (!number) {
                w[0] = (char)toupper((u8)w[0]);
                for (auto& p : PLAIN)
                    if (w == p[0]) {
                        w = p[1];
                        break;
                    }
                if (!w.empty()) out.push_back(w);
            }
        }
        w.clear();
    };
    for (size_t i = 0; i < t.size(); i++) {
        u8 c = t[i], was = i ? t[i - 1] : 0, next = i + 1 < t.size() ? t[i + 1] : 0;
        if (c == '_' || c == '-' || c == ' ') {
            done();
            continue;
        }
        if (isupper(c) && (islower(was) || ((isupper(was) || isdigit(was)) && islower(next)))) done();
        w += (char)c;
    }
    done();
    return out;
}

static std::string Joined(const std::vector<std::string>& w) {
    std::string t;
    for (auto& x : w) t += (t.empty() ? "" : " ") + x;
    return t;
}

static void Outfit(const char* raw, char* out, int size) {  // "Clothbundles!HM3AS_OperaActor_02-Mauser" -> "Opera Actor"
    const char* p = strrchr(raw, '!');
    std::string t = p ? p + 1 : raw;
    for (const char* pre : { "HM3AS_", "HMAS_", "HmAs_", "HMAS", "HmAs" })
        if (!t.compare(0, strlen(pre), pre)) {
            t.erase(0, strlen(pre));
            break;
        }
    size_t cut = t.find_first_of("-#");
    if (cut != t.npos) t.resize(cut);
    std::vector<std::string> kept;
    for (auto& w : Words(t))
        if (_stricmp(w.c_str(), "Hmas") && w != "Male" && w != "Female") kept.push_back(w);
    strcpy_s(out, size, Joined(kept).substr(0, size - 1).c_str());
}

// "Characters!Guards!Guard_KitchenGarden_Patrol" -> "Kitchen Garden Patrol"; a bare "Woman" takes the name of its group
static void Person(const char* raw, char* out, int size) {
    std::string t = raw, leaf = t.substr(t.rfind('!') + 1);
    auto w = Words(leaf);
    auto plain = [](const std::string& s) {
        for (const char* g : { "Male", "Female", "Man", "Woman", "Guard", "Civilian" })
            if (s == g) return true;
        return false;
    };
    if (w.size() == 1 && plain(w[0]) && t.size() > leaf.size()) {
        std::string up = t.substr(0, t.size() - leaf.size() - 1);
        w = Words(up.substr(up.rfind('!') + 1));
    }
    // "Guard Right", "Guard In Theatre" stay whole: "Right" alone says nothing
    bool place = w.size() > 1 && (w[1] == "In" || w[1] == "At" || w[1] == "On" || w[1] == "By");
    if (w.size() > 2 && !place && (w[0] == "Guard" || w[0] == "Civilian")) w.erase(w.begin());
    t = Joined(w);
    if (t.size() > 28) t = t.substr(0, 27) + ".";
    strcpy_s(out, size, t.empty() ? "Unknown" : t.c_str());
}

// "Elusive target" (wish of the players): nothing on the picture or the map leads to him, only who he is and in which part of the
// map he was seen last. Every room has a name: "M01_WineCellar_MainRoom_01a" -> "Wine Cellar, Main Room"; the room of a person is
// asked with 0x432900 (guide: ZBaseGeom::GetOwnerRoom).
// Codes of the makers in room names. The three bars of M06: the people in them are called BluesParty, SalsaParty and RockParty,
// and the mission's own words (LOC) name the places. Other codes of up to three capitals say nothing to a player and are left
// out.
static std::string PlaceWord(const std::string& w, int mission) {
    if (mission == 6) {
        if (w == "BP") return "Blues Oyster Bar";
        if (w == "SP") return "Latino Fever Bar";
        if (w == "RP") return "Rockers Choice Bar";
        if (w == "SS") return "Street";
    }
    if (mission == 12) {
        if (w == "WW") return "West Wing";
        if (w == "EW") return "East Wing";
        if (w == "MB") return "Main Building";
    }
    // M05: jogger, garbage man, caterer
    static const char* const SAY[][2] = { { "Bld", "Building" },
                                          { "Ent", "Entrance" },
                                          { "Med", "Medical" },
                                          { "Weiter", "Waiter" },
                                          { "Corr", "Corridor" },
                                          { "Rest", "Restaurant" },
                                          { "Secu", "Security" },
                                          { "Shit", "" },
                                          { "part", "" },
                                          { "toi", "Toilet" },
                                          { "Out", "Outside" },
                                          { "Bas", "Basement" },
                                          { "Gar", "Garage" },
                                          { "Arrivel", "Arrival" },
                                          { "Survaliance", "Surveillance" },
                                          { "Secretery", "Secretary" },
                                          { "Archade", "Arcade" },
                                          { "Chamb1st", "First" },
                                          { "Mid", "Middle" },
                                          { "Sec", "Secret" },
                                          { "Serv", "Service" },
                                          { "Temp", "" },
                                          { "Merge", "" },
                                          { "Mr", "" },
                                          { "Nr", "" },
                                          { "in", "" } };
    for (auto& s : SAY)
        if (!_stricmp(w.c_str(), s[0])) return s[1];
    if (mission == 5 && w == "Bottom") return "Outside";

    if (w.size() <= 3) {
        bool caps = true;
        for (char c : w) caps &= c >= 'A' && c <= 'Z';
        if (caps) return "";
    }
    return w;
}

static bool Place(u8* g, char* out, int size) {
    u8* b = *(u8**)(g + 4);
    u8* r = b && Readable(b + 0x3C, 4) ? ((u8 * (__fastcall*)(void*, void*))0x432900)(b, 0) : 0;
    if (!r || !Readable(r, 8) || r == *(u8**)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0x90)) return false;
    std::string t = GeomName(r), all, part;
    if (Ini("contractlist", 0)) {
        static std::vector<std::string> said;
        bool old = false;
        for (auto& x : said) old |= x == t;
        if (!old) {
            said.push_back(t);
            Log("room: %s", t.c_str());
        }
    }
    t = t.substr(t.rfind('!') + 1);
    int parts = 0, mission = t.size() > 2 && toupper((u8)t[0]) == 'M' ? atoi(t.c_str() + 1) : -1;
    t += '_';
    for (char c : t) {
        if (c != '_') {
            part += c;
            continue;
        }
        bool code = part.empty() || part.find('-') != part.npos || isdigit((u8)part[0]) ||
                    (part.size() <= 3 && toupper((u8)part[0]) == 'M' && isdigit((u8)part[1]));
        if (!code) {
            if (part == "off") part = "Office";
            std::vector<std::string> w;
            for (auto& x : Words(part)) {
                std::string y = PlaceWord(x, mission);
                if (!y.empty() && (w.empty() || w.back() != y)) w.push_back(y);
            }
            std::string s = Joined(w);
            bool said = all.size() >= s.size() && !_stricmp(all.c_str() + all.size() - s.size(), s.c_str());
            if (!s.empty() && !said && _stricmp(s.c_str(), "Room") && parts++ < 2) all += (all.empty() ? "" : ", ") + s;
        }
        part.clear();
    }
    if (all.empty()) return false;
    if ((int)all.size() >= size) all.resize(size - 1);
    strcpy_s(out, size, all.c_str());
    return true;
}

static void Sighting(bool now) {
    DWORD t = GetTickCount();
    if (!Elusive() || !Opt(O_SEEN)) {
        g_c.place[0] = 0;
        g_c.placeAt = t - 60000;
        return;
    }
    if (!now && t - g_c.placeAt < 60000) return;
    char s[64];
    if (!Place(g_c.target, s, sizeof s)) {
        if (now) {
            g_c.place[0] = 0;
            g_c.placeAt = t - 57000;
        }
        return;
    }
    g_c.placeAt = t;
    if (strcmp(s, g_c.place)) {
        strcpy_s(g_c.place, s);
        Log("contract: last seen: %s", s);
    }
}

// the person himself is always called "Ground", his group has the name
static const char* WhoIs(u8* g) {
    u8 *up = *(u8**)(*(u8**)(g + 4) + 0x50), *pg = up ? *(u8**)(up + 0x60) : 0;
    return pg && Readable(pg, 8) ? GeomName(pg) : GeomName(g);
}

// Some people only arrive later (M10: the scientist, the sheik and four bodyguards). Until then they are fastened to what brings
// them, their place is the zero point of it, and the game marks them (base +0x3C; guide: BASEGEOM_OwnerDraw 0x200000,
// set and taken away by linkbase.cpp; Hidden 0x800, Inactive 0x400, NoDraw 0x2000). Nobody could reach them, so they are drawn
// once they are there.
static bool NotHere(u8* g) { return (*(u32*)(*(u8**)(g + 4) + 0x3C) & 0x202C00) != 0; }

static bool CanBeTarget(u8* g, u32 ref) {
    static const struct {
        const char *level, *name;
    } NO[] = { { "", "!Backup!" },
               { "", "Reinforcement" },
               { "M02", "!Pilot" },
               { "M04", "AgentSmith" },
               { "M05", "StakeoutVan!" },
               { "M05", "BackupGuard" },
               { "M06", "FloatSecretService!" },
               { "M06", "Politician" },
               { "M11", "Limo" } };

    int role = *(int*)(g + 0x900);
    if (Dead_(g) || role == 3 || role == 6 || role == 4 || *(int*)(g + 0xA48) != 0 || !MapIcon(ref)) return false;
    if (NotHere(g)) {
        static u32 told[40];
        static int n;
        bool old = false;
        for (int k = 0; k < n; k++) old |= told[k] == ref;
        if (!old && n < 40) {
            told[n++] = ref;
            float w[3];
            WorldPos(g, w);
            Log("contract: '%s' is not here yet (at %.0f %.0f %.0f, flags %lx)", WhoIs(g), w[0], w[1], w[2],
                *(u32*)(*(u8**)(g + 4) + 0x3C));
        }
        return false;
    }
    char full[260];
    u8 *up = *(u8**)(*(u8**)(g + 4) + 0x50), *pg = up ? *(u8**)(up + 0x60) : 0;
    if (pg && !Readable(pg, 8)) pg = 0;
    sprintf_s(full, "%s!%s", pg ? WhoIs(pg) : "", pg ? GeomName(pg) : GeomName(g));
    u8* sc = *(u8**)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0x24);
    for (auto& n : NO)
        if (strstr(full, n.name) && (!n.level[0] || strstr((char*)sc + 2, n.level))) return false;
    return true;
}

static int Everybody(u8** out, int max) {
    u8* mgr = *(u8**)0x8B90C0;
    u32 top = *(u32*)(*(u8**)(mgr + 0xC) + 8);
    int n = 0;
    for (u32 k = 0; k < top && n < max; k++) {
        u8* b = ((u8 * (__fastcall*)(void*, void*, u32))0x462AD0)(mgr, 0, k + 1);
        if (!Readable(b, 0x64)) continue;
        u8* g = *(u8**)(b + 0x60);
        if (g && !((u32)g & 3) && Readable(g, 8) && *(u32*)g == 0x795334 && *(u8**)(g + 4) == b) out[n++] = g;
    }
    return n;
}

// is there a template with parts for this thing in the mission? (guide: weapon template, class test 0x9AFEF8 as in 0x518260,
// first part +0x3C; only asked for knives and tools: the templates of wire, syringe and bomb, which 47 brings along himself, have
// no parts in some missions and work all the same)
static bool HasModel(const char* tool, bool list = false) {
    u8* mgr = *(u8**)0x8B90C0;
    u32 top = *(u32*)(*(u8**)(mgr + 0xC) + 8);
    for (u32 k = 0; k < top; k++) {
        u8* b = ((u8 * (__fastcall*)(void*, void*, u32))0x462AD0)(mgr, 0, k + 1);
        if (!Readable(b, 0x70)) continue;
        const char* n = *(const char**)(b + 0x6C);
        if (!n || !Readable((void*)n, 4) || strcmp(n, tool)) continue;
        u8* g = *(u8**)(b + 0x60);
        if (!g || ((u32)g & 3) || !Readable(g, 0x40)) continue;
        bool is = (((u32(__fastcall*)(void*, void*))(*(void***)g)[0x34 / 4])(g, 0) & *(u32*)0x9AFEFC) == *(u32*)0x9AFEF8;
        u8* up = *(u8**)(b + 0x50);
        for (int d = 0; d < 4 && !is && up && Readable(up, 0x70); d++, up = *(u8**)(up + 0x50))
            if (const char* u = *(const char**)(up + 0x6C))
                is = Readable((void*)u, 4) &&
                     (!strcmp(u, "WeaponsGroup") || !strcmp(u, "ItemsGroup") || !strcmp(u, "EquipmentsGroup"));
        if (list) {
            char way[200] = "";
            u8* q = *(u8**)(b + 0x50);
            for (int d = 0; d < 5 && q && Readable(q, 0x70); d++, q = *(u8**)(q + 0x50))
                if (const char* u = *(const char**)(q + 0x6C))
                    if (Readable((void*)u, 4) && strlen(way) < 150)
                        sprintf_s(way + strlen(way), sizeof way - strlen(way), " < %.30s", u);
            const char* c = ClassName(g);
            Log("  there is a %s '%s'%s, parts %lx, counts as template %d", c ? c : "-", n, way, *(u32*)(g + 0x3C), is);
        }
        if (is && *(u32*)(g + 0x3C)) return true;
    }
    return false;
}

static bool GiveAll(int way) {  // everybody has to have what it takes; false: this level does not know such a thing
    if (!CWAY[way].tool[0]) return true;
    for (auto tool : CWAY[way].tool) {
        if (!tool) break;
        int type = ItemType(tool), have = 0;
        if (!type) continue;
        bool all = true;
        for (int i = 1; i <= g_n; i++) {
            int was = SwitchTo(i);
            all &= Carried(i, type) != 0;
            SwitchTo(was);
        }
        if (all) {
            Log("contract: everybody has %s already", tool);
            return true;
        }
        if ((way == CM_CLOSE || way == CM_THROWN) && !HasModel(tool)) {
            static int told;
            if (told++ < 12) {
                Log("contract: %s has no model in this mission", tool);
                HasModel(tool, true);
            }
            continue;
        }
        for (int i = 1; i <= g_n; i++) {
            int was = SwitchTo(i);
            if (!Carried(i, type))
                if (void* inv = InventoryOf(i)) {
                    ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, tool);
                    if (way == CM_BOMB) ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, "Equip_BombRemote_01");
                }
            have += Carried(i, type) != 0;
            SwitchTo(was);
        }
        Log("contract: %d of %d players have %s (type %d)", have, g_n, tool, type);
        if (have == g_n) return true;
    }
    return false;
}

// the ticks on the page, in the order of CM_...
static bool WayAllowed(int way) { return way == CM_ANY || Opt(O_WAY + way - 1); }

static bool NextTarget() {
    static u8* all[900];
    static u8* can[900];
    int n = Everybody(all, 900), m = 0;
    static bool listed;
    static bool seeded;
    if (!seeded) {
        seeded = true;
        srand(Ini("seed", 0) ? Ini("seed", 0) : GetTickCount());
    }
    for (int k = 0; k < n; k++) {
        u32 ref = RefOf(all[k]);
        int role = *(int*)(all[k] + 0x900);
        bool mine = false;
        for (u32 r : g_c.last) mine |= r == ref && Dead_(all[k]);  // alive again on a new map: only a target if drawn
        mine |= SomebodysGoal(ref);
        if ((role == 3 || role == 6) && !mine) {
            Role(ref, 2);
            if (g_c.stories < 8) g_c.story[g_c.stories++] = ref;
            Log("contract: '%s' of the mission is drawn like everybody else", WhoIs(all[k]));
        }
        if (!CanBeTarget(all[k], ref)) continue;
        bool before = SomebodysGoal(ref);
        for (u32 r : g_c.last) before |= r == ref;
        if (before) continue;
        float w[3], p[3];
        bool close = false;
        WorldPos(all[k], w);
        for (int i = 1; i <= g_n; i++) {
            WorldPos(P[i].geom, p);
            close |= sqrtf((w[0] - p[0]) * (w[0] - p[0]) + (w[1] - p[1]) * (w[1] - p[1]) + (w[2] - p[2]) * (w[2] - p[2])) < 1200;
        }
        if (!close) can[m++] = all[k];
    }
    {
        static struct {
            u32 ref;
            float w[3];
        } first[900];

        static int firsts;
        int dead = 0, moved = 0, known = 0;
        float w[3];
        for (int k = 0; k < n; k++) {
            dead += Dead_(all[k]);
            WorldPos(all[k], w);
            if (!firsts) continue;
            for (int q = 0; q < firsts; q++)
                if (first[q].ref == RefOf(all[k])) {
                    known++;
                    moved += fabsf(first[q].w[0] - w[0]) + fabsf(first[q].w[2] - w[2]) > 400;
                    break;
                }
        }
        if (!firsts)
            for (; firsts < n; firsts++) first[firsts].ref = RefOf(all[firsts]), WorldPos(all[firsts], first[firsts].w);
        else
            Log("contract: is the level new? %d of %d people are dead, %d of %d are more than 4 m from where they were at the first target",
                dead, n, moved, known);
    }
    Log("contract: %d people, %d can be the target", n, m);
    if (Ini("contractlist", 0) && !listed) {
        listed = true;
        for (int t = 1; t < 0x141; t++)
            if (const char* w = ItemName(t))
                if ((strstr(w, "CC_") || strstr(w, "Equip_Bomb")) && HasModel(w)) Log("  here with a model: %s (type %d)", w, t);
        for (int k = 0; k < m; k++) {
            char a[80], b[80];
            u8* c = GeomOf(*(u32*)(can[k] + 0x904));
            Person(WhoIs(can[k]), a, 80);
            Outfit(c ? GeomName(c) : "", b, 80);
            float w[3];
            WorldPos(can[k], w);
            u8* room = ((u8 * (__fastcall*)(void*, void*))0x432900)(*(u8**)(can[k] + 4), 0);
            char pl[64] = "-";
            Place(can[k], pl, 64);
            Log("  place: %s: %s", a, pl);
            Log("  '%s' in '%s': %s / %s, role %d, at %.0f %.0f %.0f in '%s', flags %lx", WhoIs(can[k]), c ? GeomName(c) : "-", a,
                b, *(int*)(can[k] + 0x900), w[0], w[1], w[2], room && Readable(room, 8) ? GeomName(room) : "-",
                *(u32*)(*(u8**)(can[k] + 4) + 0x3C));
        }
    }
    // the mission's targets can be drawn too (wish of the owner): one round in five, among 60 to 100 people they would hardly
    // ever come up
    if (!m) return false;
    u8* t = can[rand() % m];
    static int often = Ini("racestory", 20);
    if (g_c.stories && rand() % 100 < often) {
        u8* own[8];
        int o = 0;
        for (int j = 0; j < m; j++)
            for (int q = 0; q < g_c.stories; q++)
                if (g_c.story[q] == RefOf(can[j]) && o < 8) own[o++] = can[j];
        if (o) {
            t = own[rand() % o];
            Log("contract: one of the mission's own %d targets", o);
        }
    }
    // test racewho=a,b,c: the targets of the first rounds, parts of names
    {
        static char who[200];
        static bool read;
        if (!read) {
            read = true;
            char f[MAX_PATH];
            sprintf_s(f, "%s\\splitscreen.ini", g_dir);
            GetPrivateProfileStringA("test", "racewho", "", who, sizeof who, f);
        }
        char list[200], *ctx = 0;
        strcpy_s(list, who);
        int k = 0;
        for (char* w = strtok_s(list, ",", &ctx); w; w = strtok_s(0, ",", &ctx), k++)
            if (k == g_c.round)
                for (int j = 0; j < m; j++)
                    if (strstr(WhoIs(can[j]), w)) {
                        t = can[j];
                        break;
                    }
    }
    g_c.target = t;
    g_c.ref = RefOf(t);
    g_c.changed = false;
    memmove(g_c.last + 1, g_c.last, sizeof g_c.last - 4);
    g_c.last[0] = g_c.ref;
    u8* c = GeomOf(*(u32*)(t + 0x904));
    Person(WhoIs(t), g_c.name, 80);
    Outfit(c ? GeomName(c) : "", g_c.clothes, 80);
    Sighting(true);
    if (!Elusive()) Role(g_c.ref, 3);
    // way=367: one after the other
    static int ways = Ini("way", -1);
    int all_ = 0, tries = 0, want = ways;
    if (ways > 9) {
        char w[16];
        sprintf_s(w, "%d", ways);
        want = w[g_c.round % strlen(w)] - '0';
    }
    auto weight = [](int w) { return WayAllowed(w) && !Opt(O_ANYWAY) ? CWAY[w].weight : 0; };
    for (int w = 0; w < CM_N; w++) all_ += weight(w);
    do {
        int r = all_ ? rand() % all_ : 0;
        g_c.way = 0;
        while (g_c.way < CM_N - 1 && r >= weight(g_c.way)) r -= weight(g_c.way++);
        if (want >= 0) g_c.way = want;
        if (want < 0 && !all_) tries = 60;
    } while (tries < 60 && !GiveAll(g_c.way) && ++tries < 60);
    if (tries >= 60) {
        g_c.way = CM_ANY;
        if (!Opt(O_ANYWAY)) Log("contract: none of the allowed ways can be done here, any way counts");
    }
    memset(&g_cHit, 0, sizeof g_cHit);
    if (!Own()) g_deeds = 0;
    g_c.round++;
    g_goalAt = GetTickCount();
    float w[3];
    WorldPos(t, w);
    if (g_goalOf) Log("contract: the next one is for player %d alone", g_goalOf);
    Log("contract: round %d, target '%s' (%s, %s) at %.0f %.0f %.0f, %s", g_c.round, WhoIs(t), g_c.name, g_c.clothes, w[0], w[1],
        w[2], CWAY[g_c.way].text);
    return true;
}

// Whose accident was it? The game does not know: a falling lamp hurts in nobody's name (guide:
// ZCollisionDamage::SendDamageMessage). So it is noted who did what and where: 0 used something (the generic action of a level:
// sabotage, switches), 1 fired, 2 hurt somebody with an explosion.
// It is his who (a) was the last to hurt the target, at most 20 s ago (pushed over the edge); (b) had used something within 8 m
// of the place in this round; (c) fired or had an explosion in the last 6 s; (d) stands nearest, up to 15 m.
static void DeedBy(int who, int kind, u8* thing) {
    if (g_c.state != C_HUNT || who < 1 || who > g_n) return;
    Deed& d = g_deed[g_deeds++ & 63];
    d.who = who;
    d.kind = kind;
    d.at = GetTickCount();
    WorldPos(thing ? thing : P[who].geom, d.place);
    if (!kind) Log("contract: player %d uses '%s' at %.0f %.0f %.0f", who, GeomName(thing), d.place[0], d.place[1], d.place[2]);
}

static int WhoseAccident(u8* t) {
    DWORD now = GetTickCount();
    float w[3], p[3];
    WorldPos(t, w);
    auto away = [&](const float* q) {
        return sqrtf((q[0] - w[0]) * (q[0] - w[0]) + (q[1] - w[1]) * (q[1] - w[1]) + (q[2] - w[2]) * (q[2] - w[2]));
    };
    if (g_cHit.by && now - g_cHit.at < 20000) return g_cHit.by;
    for (int pass = 0; pass < 2; pass++)
        for (int k = g_deeds - 1; k >= 0 && k > g_deeds - 64; k--) {
            Deed& d = g_deed[k & 63];
            if (pass ? d.kind > 0 && now - d.at < 6000 : !d.kind && away(d.place) < 800) {
                Log("contract: the accident is player %d's, who %s", d.who, pass ? "fired just now" : "used something here");
                return d.who;
            }
        }
    int best = 0;
    float least = 1500;
    for (int i = 1; i <= g_n; i++) {
        if (Dead_(P[i].geom)) continue;
        WorldPos(P[i].geom, p);
        float d = away(p);
        if (d < least) least = d, best = i;
    }
    if (best) Log("contract: the accident goes to player %d, the nearest one", best);
    return best;
}

static int BombOf(u8* bomb);

static void ContractHit(u8* who, u32* d) {  // from hSend: the target is hurt
    // an explosion names the bomb as the owner of the weapon (guide: ZHM3ItemBomb::ProjectileHitEvent)
    // own targets on the same map: the others go on while "... scores" is shown
    if (g_c.state != C_HUNT && !(Own() && !g_c.loud && (g_c.state == C_SHOW || g_c.state == C_WAIT || g_c.state == C_FLEE)))
        return;
    if (!g_goalOf && Own()) {
        if (d[10] == 7) DeedBy(ByRef(d[7]), 2, who);
        for (int k = 1; k <= g_n; k++) {
            GoalOf o(k);
            if (who == g_c.target) ContractHit(who, d);
        }
        return;
    }
    if (d[10] == 7 && !g_goalOf) DeedBy(ByRef(d[7]), 2, who);
    if (who != g_c.target) return;
    int by = ByRef(d[7]);
    u8* w = d[12] ? GeomOf(d[12]) : 0;
    if (!by && d[10] == 7 && w) by = BombOf(w);
    g_cHit.by = by;
    g_cHit.kind = d[10];
    g_cHit.bone = d[9];
    g_cHit.at = GetTickCount();
    u8* actor = by ? 0 : GeomOf(d[7]);
    g_cHit.other = actor && Readable(actor, 8) && *(u32*)actor == 0x795334;
    strcpy_s(g_cHit.weapon, w && Readable(w, 8) ? GeomName(w) : "");
    g_cHit.thrown = by && w && InHand(by) != w && (strstr(g_cHit.weapon, "CC_") != 0 || d[10] != 1) && d[10] != 7 && d[10] != 4 &&
                    d[10] != 13;
    Log("contract: the target is hurt by player %d, kind %lu, bone %lu, %lu points, '%s'%s", by, d[10], d[9], d[6], g_cHit.weapon,
        g_cHit.thrown ? ", not in his hand" : "");
}

// fiber wire, syringes, explosions (guide: ZHM3LevelControl::WeaponUsed)
typedef void(__fastcall* Used_t)(void*, void*, u32, u32);
static Used_t oUsed;

static void __fastcall hUsed(void* t, void* e, u32 weapon, u32 victim) {
    int k = 0;
    if (Own())
        for (int i = 1; i <= g_n; i++)
            if (g_goal[i].ref == victim) k = i;
    {
        GoalOf o(k);
        if (g_c.state == C_HUNT && victim == g_c.ref) {
            u8* w = GeomOf(weapon);
            strcpy_s(g_cHit.weapon, w && Readable(w, 8) ? GeomName(w) : "");
            if (int i = IndexOf(Current().ptr))
                if (GetTickCount() - g_cHit.at > 1500)
                    g_cHit.by = i, g_cHit.at = GetTickCount(), g_cHit.kind = 0, g_cHit.thrown = g_cHit.other = false;
            Log("contract: '%s' was used on the target, current player %d", g_cHit.weapon, IndexOf(Current().ptr));
        }
    }
    oUsed(t, e, weapon, victim);
}

// a syringe kills with the same kind of damage as the wire (guide: ZHM3MovementKillTargetAnimLineup::SendDamageCommand,
// STRANGULATE), only the weapon tells them apart
static bool WayMet(int way, bool accident) {
    auto& h = g_cHit;
    bool needle = strstr(h.weapon, "Syringe") != 0,
         wire = !needle && (h.kind == 4 || h.kind == 16 || strstr(h.weapon, "FiberWire")),
         poison = h.kind == 13 || strstr(h.weapon, "Poison"), cc = strstr(h.weapon, "CC_") != 0,
         gun = h.kind == 1 && !cc && !h.thrown && h.weapon[0];
    switch (way) {
    case CM_ANY:
        return true;
    case CM_ACCIDENT:
        return accident;
    }
    if (accident) return false;
    switch (way) {
    case CM_GUN:
        return gun;
    case CM_HEAD:
        return gun && h.bone == 1;
    case CM_WIRE:
        return wire;
    case CM_POISON:
        return poison;
    case CM_CLOSE:
        return !h.thrown && !wire && !poison && (cc || h.kind == 5 || h.kind == 6 || h.kind == 8 || h.kind == 9 || h.kind == 10);
    case CM_THROWN:
        return h.thrown;
    case CM_BOMB:
        return h.kind == 7 || strstr(h.weapon, "Bomb");
    }
    return false;
}

static const char* HowItWas(bool accident) {
    for (int w : { CM_ACCIDENT, CM_HEAD, CM_GUN, CM_WIRE, CM_POISON, CM_THROWN, CM_BOMB, CM_CLOSE })
        if (WayMet(w, accident)) return CWAY[w].text;
    return "other";
}

static int PointsToWin() {
    static int n = Ini("points", 0);
    return n ? n : max(1, OptNum(O_POINTS));
}

static void LevelAgain() {
    u8* en = *(u8**)(*(u8**)0x81F820 + 0xB8);
    u8* sc = *(u8**)(en + 0x24);
    Log("level starts again: a player could not be made");
    *(int*)(en + 0xB8) = 2;
    sc[0] = 1;
}

static void MapAgain() {
    u8* en = *(u8**)(*(u8**)0x81F820 + 0xB8);
    u8* sc = *(u8**)(en + 0x24);
    Log("contract: the map starts again ('%.60s')", (char*)sc + 2);
    *(int*)(en + 0xB8) = 2;
    sc[0] = 1;
    g_c.state = C_LOAD;
    g_c.at = GetTickCount();
    g_c.target = 0;
}

// not in the training, the funeral and the hideout (guide: levels.lua leaves them out too)
static bool RaceLevel() {
    u8* en = *(u8**)(*(u8**)0x81F820 + 0xB8);
    u8* sc = en ? *(u8**)(en + 0x24) : 0;
    if (!sc) return false;
    const char* n = (char*)sc + 2;
    for (const char* no : { "M00", "M13", "Hideout", "hideout", "HIDEOUT" })
        if (strstr(n, no)) return false;
    return true;
}

static int g_downBy[MAXP + 1];
static DWORD g_downAt[MAXP + 1];  // which player hurt him last (fell.h, HurtNote)

// Option "Random starting places": each player somewhere else, beside somebody who stands or walks there (so it is a place people
// get to), with a floor, outside every security zone, away from the others and from the usual start.
static bool InZone(const float* w) {
    for (auto& z : g_zone) {
        if (!z.t || !Readable(z.t, 0x28) || *(u32*)z.t != 0x78844C) continue;
        u8* g = *(u8**)(z.t + 0x24);
        float p[3] = { w[0], w[1], w[2] };
        if (!g || !Readable(g, 8)) continue;
        ((void(__fastcall*)(void*, void*, float*))0x4E5E00)(g, 0, p);
        if (((bool(__fastcall*)(void*, void*, float*, float))(*(u32**)g)[0x170 / 4])(g, 0, p, -10.0f)) return true;
    }
    return false;
}

static void RandomPlaces() {
    static u8* all[900];
    int n = Everybody(all, 900);
    float at[MAXP + 1][3];
    WorldPos(P[1].geom, at[0]);
    srand(GetTickCount());
    for (int k = n - 1; k > 0; k--) {
        int j = rand() % (k + 1);
        u8* t = all[k];
        all[k] = all[j];
        all[j] = t;
    }
    int from = 0;
    for (int i = 1; i <= g_n; i++) {
        bool ok = false;
        for (float apart : { 2500.0f, 1200.0f, 500.0f }) {
            for (int k = 0; k < n && !ok; k++) {
                u8* g = all[(from + k) % n];
                if (Dead_(g) || *(int*)(g + 0x900) == 4 || NotHere(g) || !MapIcon(RefOf(g))) continue;
                float w[3], h;
                char room[64];
                WorldPos(g, w);
                bool close = false;
                for (int q = 0; q < i; q++) close |= Gap(at[q], w) < apart;
                if (close || !Place(g, room, sizeof room)) continue;
                for (int q = 0; q < 8 && !ok; q++) {
                    float x = cosf(q * 0.7854f), z = sinf(q * 0.7854f), up[3] = { w[0], w[1] + 90, w[2] },
                          to[3] = { w[0] + x * 90, w[1], w[2] + z * 90 };
                    if (Blocked(up, x * 125, 0, z * 125, 0x40, 0) || !FloorAt(to[0], to[1], to[2], &h) || fabsf(h - w[1]) > 40)
                        continue;
                    to[1] = h + 2;
                    if (InZone(to)) continue;
                    ok = true;
                    from += k + 1;
                    memcpy(at[i], to, 12);
                    MovePlayer(i, to);
                    Log("contract: player %d starts at %.0f %.0f %.0f (%s), beside '%s'", i, to[0], to[1], to[2], room, WhoIs(g));
                }
            }
            if (ok) break;
        }
        if (!ok) {
            WorldPos(P[i].geom, at[i]);
            Log("contract: no other place for player %d", i);
        }
    }
}

static const char* Points(int n) {
    static char t[24];
    sprintf_s(t, n == 1 || n == -1 ? "%d point" : "%d points", n);
    return t;
}

// The target is dead: whose work, and what does it bring? mine: the player whose own target it was (0: one target for all).
static void Settle(u8* t, int mine, DWORD now) {
    // a shot gas can names nobody: whoever hurt him last (hits.h, hBlast)
    bool accident = (t[0xA3F] & 8) != 0;
    int by = accident ? WhoseAccident(t) : g_cHit.by && now - g_cHit.at < 20000 ? g_cHit.by : 0;
    // a guard's shot that killed him is nobody's, even if a player had hurt him before
    if (!by && !(g_cHit.other && now - g_cHit.at < 3000)) by = HurtBy(t);
    bool given = WayMet(g_c.way, accident);
    int worth = given ? OptNum(O_GIVEN) : OptNum(O_OTHER) - 1;
    bool ok = by && (!mine || by == mine) && worth > 0;
    const char* how = HowItWas(accident);
    // his target is gone: he gets another one, the rest go on
    Log("contract: the target is dead, by player %d, %s ('%s', kind %d, bone %d, accident %d), wanted %s: %s", by, how,
        g_cHit.weapon, g_cHit.kind, g_cHit.bone, accident, CWAY[g_c.way].text, ok ? Points(worth) : "no point");
    // "Keep the map" (all types since 27 December, wish of the owner): the next target is drawn on the same map
    g_c.loud = Opt(O_SAMEMAP) ? 0 : 1;
    if (ok && Escape() && NearestExit(by, 0) >= 0) {
        if (mine) g_c.target = 0;  // done with, or it would count again on the same map
        g_c.marked = by;
        g_c.worth = worth;
        g_c.gone = false;
        g_c.state = C_FLEE;
        g_c.at = now;
        Log("contract: player %d is marked, %.0f from the way out, players can hurt each other now", by, NearestExit(by, 0));
        return;
    }
    if (mine && !ok) {
        if (by == mine && worth < 0 && g_c.points[by] > 0) {
            g_c.points[by]--;
            Log("contract: player %d loses a point", by);
            sprintf_s(g_goalNote, "Wrong method: %s\n-1 point", how);
        } else if (by == mine)
            sprintf_s(g_goalNote, "Wrong method: %s\nNo points", how);
        else if (by)
            sprintf_s(g_goalNote, "%s killed your target", Who(by));
        else
            strcpy_s(g_goalNote, "Target lost");
        Role(g_c.ref, 2);
        g_c.target = 0;
        g_goalNoteAt = now;
        g_goalNext = now + 5000;
        return;
    }
    if (ok) {
        g_c.points[by] += worth;
        RecAdd(by, R_POINTS, worth);
        sprintf_s(g_c.news, "%s scores\n%s%s", Who(by), Points(worth), given ? "" : ", other method");
        if (mine) g_c.target = 0;  // done with; the others' targets stay
    } else if (!by)
        strcpy_s(g_c.news, "Target lost. No points.");
    else if (worth < 0 && g_c.points[by] > 0) {
        g_c.points[by]--;
        Log("contract: player %d loses a point", by);
        sprintf_s(g_c.news, "%s: wrong method\n%s, -1 point", Who(by), how);
    } else
        sprintf_s(g_c.news, "%s: wrong method\n%s, no points", Who(by), how);
    g_c.state = C_SHOW;
    g_c.at = now;
    if (ok && g_c.points[by] >= PointsToWin()) {
        g_c.state = C_OVER;
        g_c.winner = by;
        RecRace(by);
        sprintf_s(g_c.news, "%s wins!", Who(by));
        Log("contract: player %d wins", by);
    }
}

static bool PlayerNear(u8* t) {
    float w[3], p[3];
    WorldPos(t, w);
    for (int i = 1; i <= g_n; i++) {
        WorldPos(P[i].geom, p);
        if (fabsf(p[0] - w[0]) + fabsf(p[1] - w[1]) + fabsf(p[2] - w[2]) < 1000) return true;
    }
    return false;
}

static void OwnHunt(int k, DWORD now) {  // player k's target, already put into g_c
    u8* t = g_c.target;
    if (!t) {
        if ((int)(now - g_goalNext) >= 0 && !NextTarget()) g_c.target = 0, g_goalNext = now + 10000;
        return;
    }
    if (!Readable(t, 8) || *(u32*)t != 0x795334) {
        Log("contract: the target of player %d is gone", k);
        g_c.target = 0;
        g_goalNext = now;
        return;
    }
    if (Dead_(t)) {
        Settle(t, k, now);
        return;
    }
    if (NotHere(t) && !PlayerNear(t)) {
        if (!g_goalGone)
            g_goalGone = now;
        else if (now - g_goalGone > 3000) {
            g_goalGone = 0;
            Log("contract: '%s' has left the map, somebody else is drawn for player %d", WhoIs(t), k);
            Role(g_c.ref, 2);
            g_c.target = 0;
            g_goalNext = now;
            return;
        }
    } else
        g_goalGone = 0;
    static DWORD at[MAXP + 1];
    if (now - at[k] > 1000) {
        at[k] = now;
        if (!Elusive() && *(int*)(t + 0x900) != 3) Role(g_c.ref, 3);
        Sighting(false);
    }
    if (!g_c.changed && now - g_goalAt > (DWORD)Ini("contracttime", OptNum(O_TIME) * 60) * 1000) {
        g_c.changed = true;
        g_c.way = CM_ANY;
        Log("contract: time is up for player %d, any way counts", k);
    }
}

// Four people are targets then, and the map shows every target as one: while a player's map is drawn only his own is marked.
static void GoalsOnMap(int side) {
    static bool hid;
    if (!Own() || g_c.state != C_HUNT || Elusive() || (!side && !hid)) return;
    if (side && !HasMap(side)) return;
    for (int k = 1; k <= g_n; k++) {
        GoalOf o(k);
        if (g_c.target && Readable(g_c.target, 8) && !Dead_(g_c.target)) Role(g_c.ref, !side || k == side ? 3 : 2);
    }
    hid = side != 0;
}

// "Own target" or "Elusive target" switched in the middle of a hunt: new targets for everybody, the old marks go. Points stay.
static void RulesChanged(DWORD now) {
    static int was = -1;
    int is = Own() | Elusive() << 1;
    if (is == was) return;
    bool hunt = was >= 0 && g_c.state == C_HUNT;
    was = is;
    if (!hunt) return;
    auto away = [](u8* t, u32 ref) {
        if (t && Readable(t, 8) && *(u32*)t == 0x795334 && !Dead_(t)) Role(ref, 2);
    };
    UseGoal(0);
    away(g_c.target, g_c.ref);
    for (int k = 1; k <= MAXP; k++) away(g_goal[k].target, g_goal[k].ref);
    NoGoals();
    g_c.state = C_WAIT;
    g_c.at = now;
    Log("contract: the rules were changed, new targets");
}

static void ContractFrame() {  // once a frame
    DWORD now = GetTickCount();
    static DWORD last;
    DWORD step = last ? now - last : 0;
    last = now;
    if (g_n > 1 && ContractOn() && g_c.state != C_LOAD && Paused()) {  // the clocks stand still
        g_c.at += step;
        g_goalAt += step;
        for (auto& o : g_goal) o.at += step;
    }
    if (!Opt(O_CONTRACT)) {
        if (g_c.state != C_OFF) {
            bool again = g_n > 1 && RaceLevel();
            Log("contract: switched off%s", again ? "" : ", no map to start again");
            memset(&g_c, 0, sizeof g_c);
            if (again) MapAgain();
            g_c.state = C_OFF;
        }
        return;
    }
    if (g_want < 2) {
        if (g_c.state != C_OFF) Log("contract: off, one player"), memset(&g_c, 0, sizeof g_c);
        return;
    }
    if (g_n >= 1 && !RaceLevel()) {
        if (g_c.state != C_OFF) {
            Log("contract: not on this map");
            memset(&g_c, 0, sizeof g_c);
        }
        return;
    }
    if (g_n < 2 || g_n < g_want || Paused()) {
        if (g_n < 1 && g_c.state != C_OFF && g_c.state != C_LOAD) {
            g_c.state = C_LOAD;
            g_c.target = 0;
        }
        return;
    }
    if (g_c.state == C_LOAD && now - g_c.at < 60000 && g_cChange == g_changes) return;  // still the old map
    if (g_c.state == C_OFF || g_c.state == C_LOAD) {
        if (g_c.state == C_OFF) memset(&g_c, 0, sizeof g_c);
        g_c.state = C_WAIT;
        g_c.at = now;
        g_cChange = g_changes;
        memset(g_c.out, 0, sizeof g_c.out);
        g_c.target = 0;
        g_c.stories = 0;
        NoGoals();
        g_deeds = 0;
        // left while "... wins!" was still up (Restart, main menu): that race is over
        bool over = false;
        for (int i = 1; i <= MAXP; i++) over |= g_c.points[i] >= PointsToWin();
        if (over) {
            memset(g_c.points, 0, sizeof g_c.points);
            memset(g_c.last, 0, sizeof g_c.last);
            g_c.round = 0;
        }
        if (Opt(O_PLACES)) RandomPlaces();
        for (int i = 1; i <= g_n; i++) WorldPos(P[i].geom, g_c.home[i]);
        Log("contract: %s, %d points to win", g_c.round ? "next round" : "a new race", PointsToWin());
    }
    RulesChanged(now);
    if (Opt(O_ANYWAY) && g_c.state == C_HUNT)  // also when it is switched on in the middle of a hunt
        for (int k = Own() ? 1 : 0; k <= (Own() ? g_n : 0); k++) {
            GoalOf o(k);
            g_c.way = CM_ANY;
        }
    // whoever stops him gets a point (owner, 24 December); if it was a guard nobody does
    for (int i = 1; i <= g_n; i++) {
        u8* g = P[i].geom;
        if (g_c.state == C_FLEE) {
            bool gone = (*(u32*)(g + 0x3D8) & 0x40000) != 0;
            if (i == g_c.marked && (gone || Dying(i))) {
                int by = g_downBy[i] != i && now - g_downAt[i] < 3000 ? g_downBy[i] : 0;
                Log("contract: marked player %d did not get away, stopped by player %d", i, by);
                g_c.state = C_SHOW;
                g_c.at = now;
                g_c.loud = Opt(O_SAMEMAP) && !gone ? 0 : 2;  // lying there: back at the start after five seconds, like everybody
                g_c.marked = 0;
                // cannot happen any more (hDie); he would sit out this round
                if (by) {
                    int won = OptNum(O_STOP);
                    g_c.points[by] += won;
                    RecAdd(by, R_POINTS, won);
                    sprintf_s(g_c.news, "%s stopped %s\n%s", Who(by), Who(i), won ? Points(won) : "No points");
                    if (g_c.points[by] >= PointsToWin()) {
                        g_c.state = C_OVER;
                        g_c.winner = by;
                        RecRace(by);
                        sprintf_s(g_c.news, "%s stopped %s\n%s wins!", Who(by), Who(i), Who(by));
                        Log("contract: player %d wins", by);
                    }
                } else
                    sprintf_s(g_c.news, "%s was stopped", Who(i));
                continue;
            }
            if (gone) continue;
        }
        if (*(u32*)(g + 0x3D8) & 0x40000) continue;
        if (!Dying(i) || ((g_c.state == C_SHOW || g_c.state == C_OVER) && g_c.loud)) {
            g_c.out[i] = 0;
            continue;
        }
        if (!g_c.out[i]) {
            g_c.out[i] = now;
            Log("contract: player %d is out for five seconds", i);
        }
        if (now - g_c.out[i] < 5000) continue;
        g_c.out[i] = 0;
        AsPlayer(i, [&] {
            ((void(__fastcall*)(void*, void*, float, bool))0x5FB880)(P[i].geom, 0, *(float*)(P[i].geom + 0xFA8), false);
        });
        *(int*)(P[i].geom + 0x140C) = 0;
        MovePlayer(i, g_c.home[i]);
        Log("contract: player %d is back at the start, health %.0f", i, Health(P[i].geom));
    }
    if (g_c.state == C_HUNT || g_c.state == C_WAIT || g_c.state == C_FLEE) {
        bool any = false;
        for (int i = 1; i <= g_n; i++) any |= Fit(i);
        if (!any) {
            strcpy_s(g_c.news, "Everyone is down");
            Log("contract: everybody is down at once");
            g_c.state = C_SHOW;
            g_c.at = now;
            g_c.loud = 2;
            g_c.marked = 0;
        }
    }
    switch (g_c.state) {
    case C_WAIT:
        if (now - g_c.at < 3000) return;
        if (Own()) {
            bool any = false;
            for (int k = 1; k <= g_n; k++) {
                GoalOf o(k);
                // dead by now: that counts, see OwnHunt
                if (g_c.target && Readable(g_c.target, 8) && *(u32*)g_c.target == 0x795334) {
                    any = true;
                    continue;
                }
                if (NextTarget())
                    any = true;
                else
                    g_c.target = 0, g_goalNext = now + 10000;
            }
            if (any) {
                g_c.state = C_HUNT;
                g_c.at = now;
                return;
            }
        }
        if (!Own() && NextTarget()) {
            g_c.state = C_HUNT;
            g_c.at = now;
        } else {
            strcpy_s(g_c.news, "No targets left");
            g_c.state = C_SHOW;
            g_c.at = now;
            g_c.loud = 2;
        }
        return;
    case C_HUNT: {
        if (Own()) {
            for (int k = 1; k <= g_n && g_c.state == C_HUNT; k++) {
                GoalOf o(k);
                OwnHunt(k, now);
            }
            return;
        }
        static DWORD roleAt;
        u8* t = g_c.target;
        if (!Readable(t, 8) || *(u32*)t != 0x795334) {
            Log("contract: the target is gone");
            g_c.state = C_WAIT;
            g_c.at = now - 2000;
            return;
        }
        {
            static DWORD gone;
            if (Dead_(t) || !NotHere(t) || PlayerNear(t))
                gone = 0;
            else if (!gone)
                gone = now;
            else if (now - gone > 3000) {
                gone = 0;
                Log("contract: '%s' has left the map, somebody else is drawn", WhoIs(t));
                g_c.state = C_WAIT;
                g_c.at = now - 2000;
                Role(g_c.ref, 2);
                return;
            }
        }
        if (now - roleAt > 1000) {
            roleAt = now;
            if (!Dead_(t) && !Elusive() && *(int*)(t + 0x900) != 3) Role(g_c.ref, 3);
            if (!Dead_(t)) Sighting(false);
        }
        if (!g_c.changed && now - g_c.at > (DWORD)Ini("contracttime", OptNum(O_TIME) * 60) * 1000) {
            g_c.changed = true;
            g_c.way = CM_ANY;
            Log("contract: time is up, any way counts");
        }
        if (!Dead_(t)) return;
        Settle(t, 0, now);
        return;
    }
    case C_FLEE: {
        int by = g_c.marked;
        if (!g_c.gone && NearestExit(by, 0) > EXIT_THERE) return;
        bool top;
        const char* rank = RankOf(by, &top, true);
        int won = g_c.worth + (top ? OptNum(O_TOP) : 0);
        g_c.points[by] += won;
        RecAdd(by, R_POINTS, won);
        Log("contract: player %d has escaped, %d point%s", by, won, won > 1 ? "s" : "");
        sprintf_s(g_c.news, "%s escaped\n%s%s%s", Who(by), rank, *rank ? ": " : "", Points(won));
        g_c.marked = 0;
        g_c.loud = Opt(O_SAMEMAP) ? 0 : 1;
        g_c.state = C_SHOW;
        g_c.at = now;
        if (g_c.points[by] >= PointsToWin()) {
            g_c.state = C_OVER;
            g_c.winner = by;
            RecRace(by);
            sprintf_s(g_c.news, "%s escaped\n%s wins!", Who(by), Who(by));
            Log("contract: player %d wins", by);
        }
        return;
    }
    case C_SHOW:
        if (now - g_c.at < 6000) return;
        if (g_c.loud)
            MapAgain();
        else {
            g_c.state = C_WAIT;
            g_c.at = now - 2000;
        }
        return;
    case C_OVER:
        if (now - g_c.at < 15000) return;
        memset(g_c.points, 0, sizeof g_c.points);
        memset(g_c.last, 0, sizeof g_c.last);
        g_c.round = 0;
        MapAgain();
        return;
    }
}

static u8* RaceTarget(int i) {
    GoalOf o(Own() ? i : 0);
    return g_c.state == C_HUNT ? g_c.target : g_c.state == C_FLEE && g_c.marked ? P[g_c.marked].geom : 0;
}

static bool InvOpen(int i);

static void ContractText(int W, int H) {
    if (!ContractOn() || g_n < 2 || Paused()) return;
    float s = OvScale(H);
    DWORD now = GetTickCount();
    for (int v = 1; v <= g_n; v++) {
        if (Watching(v) || (!HudTop(v) && !HasMap(v) && !g_c.out[v])) continue;
        GoalOf own(Own() && g_c.state == C_HUNT ? v : 0);
        RECT r = PartOf(v, W, H);
        float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top), x = (float)r.left, y = r.top + h * 0.035f;
        char t[300] = "";
        bool flee = g_c.state == C_FLEE && g_c.marked, me = flee && v == g_c.marked, map = HasMap(v);
        if (!map && !(g_c.state == C_HUNT && Elusive()) && ((g_c.state == C_HUNT && g_c.target) || flee)) {
            float p[3], a[3], way = 0;
            if (me)
                way = NearestExit(v, p), p[1] -= 60;
            else
                WorldPos(flee ? P[g_c.marked].geom : g_c.target, p);
            WorldPos(P[v].geom, a);
            float d[3], f, rt, up,
                *c = CamXf(v),
                far_ = sqrtf((p[0] - a[0]) * (p[0] - a[0]) + (p[1] - a[1]) * (p[1] - a[1]) + (p[2] - a[2]) * (p[2] - a[2])) / 100;
            for (int k = 0; k < 3; k++) d[k] = p[k] - c[9 + k] + (k == 1 ? 200 : 0);
            FromCamera(v, d, f, rt, up);
            float nx = rt > 0 ? 9.0f : -9.0f, ny = 0;
            if (f > 1) Spot(v, f, rt, up, w, h, nx, ny);
            // the mark: a red diamond over his head, seen through walls; beside or behind the player it becomes an arrow at the
            // edge of his view (wish of the owner: the target must be easy to make out)
            bool off = f <= 1 || fabsf(nx) > 0.92f || ny > 0.62f || ny < -0.8f;
            float mx = x + w / 2 + max(-0.45f, min(0.45f, nx / 2)) * w, my = r.top + h / 2 - max(-0.36f, min(0.29f, ny / 2)) * h,
                  q = 9 * s;
            auto shape = [&](float grow, D3DCOLOR col) {
                float z = q + grow;
                OvTex(0);
                auto tri = [&](float ax, float ay, float bx, float by, float cx, float cy) {
                    float pt[3][2] = { { ax, ay }, { bx, by }, { cx, cy } };
                    for (auto& o : pt) g_vert.push_back({ o[0] - 0.5f, o[1] - 0.5f, 0, 1, col, 0, 0 });
                };
                if (off) {
                    float side = f <= 1 ? (rt > 0 ? 1.0f : -1.0f) : fabsf(nx) > 0.92f ? (nx > 0 ? 1.0f : -1.0f) : 0;
                    if (side != 0)
                        tri(mx + side * z, my, mx - side * z * 0.7f, my - z, mx - side * z * 0.7f, my + z);
                    else {
                        float d = ny > 0 ? -1.0f : 1.0f;
                        tri(mx, my + d * z, mx - z, my - d * z * 0.7f, mx + z, my - d * z * 0.7f);
                    }
                } else {
                    tri(mx, my - z, mx + z * 0.75f, my, mx, my + z);
                    tri(mx, my - z, mx, my + z, mx - z * 0.75f, my);
                }
            };
            float beat = off ? 0.5f + 0.5f * sinf(now * 0.006f) : 1;
            shape(2.5f * s, 0xE0000000);
            shape(0, me ? D3DCOLOR_ARGB(255, (int)(60 + 60 * (1 - beat)), 210, (int)(80 + 60 * (1 - beat)))
                        : D3DCOLOR_ARGB(255, 225, (int)(40 + 60 * (1 - beat)), (int)(35 + 60 * (1 - beat))));
            char m[60];
            if (me)
                sprintf_s(m, "EXIT  %.0f m", way / 100);
            else if (flee && !off)
                sprintf_s(m, "%s  %.0f m", Who(g_c.marked), far_);
            else
                sprintf_s(m, far_ < 25 && !off ? "TARGET  %.0f m" : "%.0f m", far_);
            if (flee) _strupr_s(m);
            float mw = OvWidth(F_MENU, m, s);
            OvLine(F_MENU, max(x + 6 * s, min(x + w - mw - 6 * s, mx - mw / 2)), my + 12 * s, s, m, me ? 0xFF60E070 : 0xFFFF6050);
            // white walls: the words need something dark behind them
            OvBox(x + w * 0.29f, y - 4 * s, w * 0.42f, 54 * s, 0x78000000);
            if (flee) {
                if (me)
                    strcpy_s(t, "Reach the exit");
                else
                    sprintf_s(t, "Stop %s", Who(g_c.marked));
                y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s * 1.1f, 17 * s, t, me ? 0xFF60E070 : 0xFFFF5040, true);
                y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s, 16 * s, "Friendly fire on", C_WHITE, true);
            } else {
                sprintf_s(t, "%s%s%s%s", g_c.name, g_c.clothes[0] && _stricmp(g_c.name, g_c.clothes) ? " (" : "",
                          g_c.clothes[0] && _stricmp(g_c.name, g_c.clothes) ? g_c.clothes : "",
                          g_c.clothes[0] && _stricmp(g_c.name, g_c.clothes) ? ")" : "");
                y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s * 1.1f, 17 * s, t, 0xFFFF5040, true);
                y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s, 16 * s, CWAY[g_c.way].text, C_WHITE, true);
            }
        }
        if (!map && g_c.state == C_HUNT && Elusive() && g_c.target) {
            OvBox(x + w * 0.24f, y - 4 * s, w * 0.52f, (g_c.place[0] ? 70 : 54) * s, 0x78000000);
            bool worn = g_c.clothes[0] && _stricmp(g_c.name, g_c.clothes);
            sprintf_s(t, worn ? "%s (%s)" : "%s", g_c.name, g_c.clothes);
            y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s * 1.1f, 17 * s, t, 0xFFFF5040, true);
            if (g_c.place[0]) {
                sprintf_s(t, "Last seen: %s", g_c.place);
                y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s, 16 * s, t, C_WHITE, true);
            }
            y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s, 16 * s, CWAY[g_c.way].text, C_WHITE, true);
        }
        char k[200] = "";
        for (int i = 1; i <= g_n; i++)
            if (i != v && !*g_name[i])
                sprintf_s(k + strlen(k), sizeof k - strlen(k), "P%d %d   ", i, g_c.points[i]);
            else
                sprintf_s(k + strlen(k), sizeof k - strlen(k), "%s %d   ", i == v ? "You" : Who(i), g_c.points[i]);
        sprintf_s(k + strlen(k), sizeof k - strlen(k), "First to %d", PointsToWin());
        if (!map) OvLine(F_MENU, x + (w - OvWidth(F_MENU, k, s * 0.85f)) / 2, y, s * 0.85f, k, C_BLUE);
        RECT m = r;
        m.top += (LONG)(h * 0.3f);
        if (g_c.out[v]) {
            sprintf_s(t, "Respawn in %d", (int)(5 - min(4u, (now - g_c.out[v]) / 1000)));
            OvNotice(m, s * 1.2f, t, 0xFFFF6050);
        } else if (g_c.state == C_SHOW || g_c.state == C_OVER)
            OvNotice(m, s * (g_c.state == C_OVER ? 1.8f : 1.4f), g_c.news, 0xFFFFD060);
        else if (flee && now - g_c.at < 6000 && !InvOpen(v)) {
            if (me)
                strcpy_s(t, "You are marked\nReach the exit");
            else
                sprintf_s(t, "%s got the kill\nStop them", Who(g_c.marked));
            OvNotice(m, s * 1.4f, t, me ? 0xFF60E070 : 0xFFFFD060);
        } else if (g_goalOf && !g_c.target && g_goalNoteAt && now - g_goalNoteAt < 6000 && !InvOpen(v))
            OvNotice(m, s * 1.4f, g_goalNote, 0xFFFFD060);
        else if (g_c.state == C_HUNT && g_c.target && now - (g_goalOf ? g_goalAt : g_c.at) < 6000 && !InvOpen(v)) {
            if (Elusive())
                sprintf_s(t, "Elusive target\n%s%s%s\n%s", g_c.name, g_c.place[0] ? "\n" : "", g_c.place, CWAY[g_c.way].text);
            else
                sprintf_s(t, g_goalOf ? "Your target: %s\n%s" : "New target: %s\n%s", g_c.name, CWAY[g_c.way].text);
            OvNotice(m, s * 1.4f, t, 0xFFFFD060);
        }
    }
}

// The rank so far, above the health display of every player: his own work by the game's own rule; in a mission also the team's,
// because that is the one the results page gives.
// just above the health display, in a wide and in a tall view (seen in pictures)
static const float RANK_AT = 0.735f, RANK_TALL = 0.835f, SOLO_X = 0.04f, SOLO_Y = 0.83f;

static bool Solo() { return g_n < 2 && g_frame - g_solo <= 3; }

static bool RankOn() { return Opt(O_RANK) && (g_n > 1 || Solo()); }

// On a dark strip with a thin line in the player's colour, like the game's own windows. Quiet most of the time, bright for four
// seconds when it has changed.
static float RankPlate(float x, float y, float s, const char* rank, bool top, D3DCOLOR line, DWORD since) {
    char t[60];
    strcpy_s(t, rank);
    _strupr_s(t);
    float f = since < 4000 ? 1 : since < 5000 ? (5000 - since) / 1000.0f : 0, k = 0.62f + 0.38f * f;
    auto dim = [&](D3DCOLOR c) { return (c & 0xFFFFFF) | (DWORD)((c >> 24) * k) << 24; };
    float w = OvWidth(F_MENU, t, s);
    OvBox(x, y - 4.5f * s, w + 13 * s, 21 * s, dim(0xA0000000));
    OvBox(x, y - 4.5f * s, 2.5f * s, 21 * s, dim(line));
    if (f > 0) OvBox(x + 2.5f * s, y + 15.5f * s, (w + 10.5f * s) * f, s, dim(line));
    OvLine(F_MENU, x + 7.5f * s, y, s, t, dim(top ? 0xFF60E070 : C_WHITE));
    return w + 13 * s;
}

// where the plate of view v is; false: that view shows no display just now
static bool RankSpot(int v, int W, int H, float* x, float* y) {
    float f = HudScale() / FitScale(); /* the health display grows from its corner, the rank stays on top of it */
    if (g_n < 2) {
        *x = W * SOLO_X * f, *y = H * (1 - (1 - SOLO_Y) * f);
        return !g_mapOf && HudLow(0);
    }
    RECT r = PartOf(v, W, H);
    bool tall = r.bottom - r.top > r.right - r.left;
    *x = r.left + (r.right - r.left) * (tall ? 0.07f : 0.057f) * f;
    *y = r.bottom - (r.bottom - r.top) * (Stacked() ? 2 : 1) * (1 - (tall || Stacked() ? RANK_TALL : RANK_AT)) * f;
    return !Watching(v) && HudLow(v) && !HasMap(v) && !InvOpen(v);
}

static float g_rankWide[MAXP + 1];  // how wide the plate of this view is just now, 0: none (clock.h stands beside it)

static void RankText(int W, int H) {
    memset(g_rankWide, 0, sizeof g_rankWide);
    if (!RankOn() || Paused()) return;
    static const char* mine[MAXP + 1];
    static bool top[MAXP + 1];
    static DWORD at, when[MAXP + 1];
    static LONG of;
    DWORD now = GetTickCount();
    if (of != g_changes) of = g_changes, memset(mine, 0, sizeof mine);
    if (now - at > 500 || !mine[0] || !mine[g_n]) {
        at = now;
        for (int i = 0; i <= g_n; i++) {
            const char* was = mine[i];
            bool t = false;
            mine[i] = RankOf(i, &t);
            top[i] = t;
            if (was && strcmp(was, mine[i]))
                RankOf(i, 0, true), when[i] = now;
            else if (!was)
                when[i] = now;
        }
    }
    float s = OvScale(H) * 0.85f, x, y;
    if (g_n < 2) {
        if (RankSpot(0, W, H, &x, &y)) g_rankWide[0] = RankPlate(x, y, s * 0.8f, mine[0], top[0], 0xFFBED4D4, now - when[0]);
        return;
    }
    for (int v = 1; v <= g_n; v++) {
        if (!mine[v] || !RankSpot(v, W, H, &x, &y)) continue;
        g_rankWide[v] = RankPlate(x, y, s * 0.92f, mine[v], top[v], ColourOf(v), now - when[v]);
        if (!ContractOn() && strcmp(mine[0], mine[v])) {
            char t[80];
            sprintf_s(t, "TEAM RANK: %s", mine[0]);
            _strupr_s(t);
            OvLine(F_MENU, x, y - 19 * s, s * 0.85f, t, C_BLUE);
        }
    }
}

typedef void(__fastcall* Fail_t)(void*, void*, const char*);
static Fail_t oFail;
static Void1_t oDone, oDone2;
// 47 dies (guide: ZHitman3::Die, called through his table, slot 0x638: a deadly fall, the end of his last stand, an order). It
// switches off the display and menus of the whole team and starts the seven seconds until "Mission failed".
// In contracts nobody dies: he goes down instead (last stand, 0x5F9080) and ContractFrame brings him back. In a mission with "If
// everyone dies" he dies as always, but what he switched off is switched on again for the others (guide: AbortDeathSequence:
// menus 0x670CA0, event camera 0x5E8190, speed 0x443330 unlock, 0x4432F0 set; the first is a count, one for the death (0x5FCC71)
// and one for a last stand before it (0x5F90F8); the lock is a count too, one for everybody who is down) and the failure waits
// for the last one.
typedef bool(__fastcall* Die_t)(u8*, void*, u32, u32);
static Die_t oDie;

static void CarryOn(const char* when) {
    u8* gd = GameData();
    if (void* gui = *(void**)(gd + 0xA50)) ((void(__fastcall*)(void*, void*))0x670CA0)(gui, 0);
    if (u8* lc = *(u8**)(gd + 0xA48)) *(float*)(lc + 0x30) = 0;
    void* sys = *(void**)0x81F820;
    int down = 0;
    for (int i = 1; i <= g_n; i++) down += P[i].geom[0x13F4] && !Gone(i);
    if (((u8*)sys)[0xB2C] > down) ((void(__fastcall*)(void*, void*))0x443330)(sys, 0);
    ((float(__fastcall*)(void*, void*, float))0x4432F0)(sys, 0, 1.0f);
    Log("dead: the others carry on (%s)", when);
}

static bool __fastcall hDie(u8* p, void* e, u32 scene, u32 limp) {
    int i = g_n > 1 ? IndexOf(p) : 0;
    static bool shared;
    if (int fire = i && !shared ? InFire(i) : 0) {
        Log("fire show: player %d was to die, those in the fire: %x", i, fire);
        shared = true;
        for (int k = 1; k <= g_n; k++)
            if (k != i && fire >> k & 1) AsPlayer(k, [&] { hDie(P[k].geom, 0, scene, limp); });
        shared = false;
        if (!(fire >> i & 1)) return false;
    }
    if (i && ContractOn()) {
        if (!p[0x13F4]) {
            *(int*)(p + 0x140C) = 0;
            *(float*)(p + 0xFA4) = 0;
            Log("contract: player %d would have died, goes down instead", i);
            AsPlayer(i, [&] { ((void(__fastcall*)(void*, void*))0x5F9080)(p, 0); });
        }
        return false;
    }
    bool stand = p[0x13F4] != 0, r = oDie(p, e, scene, limp);
    if (i) {
        if (r) Fell(i);
        Log("player %d dies (%s)%s", i, r ? "yes" : "no", r && OthersLive(i) ? ", the mission goes on" : "");
        if (r && OthersLive(i)) {
            CarryOn("at once");
            ((void(__cdecl*)(u32*))0x4C3220)((u32*)(p + 0x141C));
            if (u8* pics = *(u8**)(GameData() + 0x6974)) {
                for (int k = stand ? 2 : 1; k; k--) ((void(__fastcall*)(void*, void*))0x5E8190)(pics, 0);
                Log("dead: event pictures allowed again (count %d)", *(int*)(pics + 0x694));
            }
        }
    }
    return r;
}

// The page "Mission failed" opens without a look at the map (guide: ZHM3LevelControl::MissionFailed): with one 47 there is none
// open then. With the live map, or somebody else reading his, the page came up empty, without words and buttons (report 83). So
// the map closes first and the page follows a few frames later. failwait=0: at once, as before.
static struct {
    void* t;
    LONG at, level, gone;
    bool shut;
    char why[120];
} g_failWait;

static void FailNow(void* t, const char* why) {
    g_failPage = 0;
    g_failNext = g_n > 1 && why && Readable(why, 8) && strstr(why, "HitmanDied");
    oFail(t, 0, why);
    g_failNext = false;
    if (g_n > 1) Log("mission failed: page %p", g_failPage);
}

// M02 and M11 have deaths of their own, as a scene (0x6B8231, 0x6C6C3F): the level is over then, whoever else is alive
static void __fastcall hFail(void* t, void* e, const char* why) {
    u32 from = (u32)_ReturnAddress();
    bool scene = from >= 0x6B0000 && from < 0x6E0000;
    if (!scene && g_n > 1 && OptNum(O_FAILS) && !ContractOn() && why && Readable(why, 8) && strstr(why, "HitmanDied")) {
        bool dead = false;
        for (int i = 1; i <= g_n; i++) dead |= Gone(i);
        if (dead && OthersLive(0)) {
            CarryOn("instead of 'mission failed'");
            return;
        }
    }
    if (ContractOn()) {
        Log("contract: the mission would have failed ('%s')", why && Readable(why, 1) ? why : "-");
        *(float*)((u8*)t + 0x30) = 0;
        return;
    }
    static int waits = Ini("failwait", 1);
    if (waits && g_n > 1 && g_mapOf && why && Readable(why, 1)) {
        if (g_failWait.t) return;
        g_failWait = { t, g_frame, g_changes };
        strncpy_s(g_failWait.why, why, _TRUNCATE);
        Log("mission failed: waits for the map to close");
        return;
    }
    FailNow(t, why);
}

static void FailTick() {  // once a frame
    auto& w = g_failWait;
    if (!w.t) return;
    if (w.level != g_changes) {
        w.t = 0;
        return;
    }
    g_laterAt = g_frame;  // the live map stays away
    if (g_mapOf && g_frame - w.at < 90) {
        if (!w.shut) MapClose();
        w.shut = true;
        w.gone = g_frame;
        return;
    }
    if (g_frame - w.gone < 2) return;
    void* t = w.t;
    w.t = 0;
    Log("mission failed: %d frames later, map of %d", (int)(g_frame - w.at), g_mapOf);
    FailNow(t, w.why);
}

static void __fastcall hDone(void* t, void* e) {
    if (ContractOn()) {
        Log("contract: the mission would have been completed");
        return;
    }
    oDone(t, e);
}

// What is carried out of a mission goes to the hideout (guide: ZHM3LevelControl::EmptyHMInventory, PC 0x6AE250, one call at
// 0x6AED1D): the game asked one 47 only, so weapons that players 2-4 carried out were lost. Now everybody who is alive brings his
// own; what a dead player carried stays behind. home=0: only player 1.
static void __fastcall hHome(void* lc, void* e) {
    static int on = Ini("home", 1);
    typedef void(__fastcall * Home_t)(void*, void*);
    if (!on || g_n < 2) {
        ((Home_t)0x6AE250)(lc, e);
        return;
    }
    int n = 0;
    for (int i = 1; i <= g_n; i++)
        if (!Dead_(P[i].geom)) {
            AsPlayer(i, [&] { ((Home_t)0x6AE250)(lc, 0); });
            n++;
        }
    Log("end of the mission: %d of %d players brought home what they carried", n, g_n);
}

static void __fastcall hDone2(void* t, void* e) {
    if (ContractOn()) {
        Log("contract: the mission's money is not counted");
        return;
    }
    oDone2(t, e);
}

static void ContractHooks() {
    static const u8 a[] = { 0xC7, 0x41, 0x30, 0, 0, 0, 0 }, b[] = { 0x51, 0xA1, 0x20, 0xF8, 0x81, 0 },
                    c[] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 }, d[] = { 0x8B, 0x54, 0x24, 0x08, 0x56, 0x57 };
    {
        static const u8 w[] = { 0x8B, 0x81, 0x74, 0x04, 0, 0, 0x56, 0x57 };
        if (!Detour(0x6AC280, w, sizeof w, hWitness, (void**)&oWitness)) Log("witnesses: the program looks different");
    }
    {
        void** v = (void**)(VT_HITMAN + 0x638);
        if (Readable(v, 4) && *(u32*)v > 0x5FCB00 && *(u32*)v < 0x5FCD53)
            oDie = (Die_t)PatchSlot(v, hDie);
        else {
            Log("dying: the program looks different (%lx)", *(u32*)v);
            g_opt[O_FAILS].on = 0;
        }
    }
    if (*(u32*)0x79F9B8 == 0x663390)
        oAddIcon = (AddIcon_t)PatchSlot((void**)0x79F9B8, hAddIcon);
    else
        Log("contract: icons of the map: the program looks different");
    if (!Detour(0x6ABF00, a, 7, hFail, (void**)&oFail) || !Detour(0x6ABA80, b, 6, hDone, (void**)&oDone) ||
        !Detour(0x6AEC80, c, 6, hDone2, (void**)&oDone2) || !Detour(0x6ADC00, d, 6, hUsed, (void**)&oUsed) ||
        !PatchCall(0x6AED1D, 0x6AE250, hHome) || !PatchCall(0x6A879D, 0x6AC650, hFound)) {
        Log("contracts: the program looks different, switched off");
        g_opt[O_CONTRACT].on = 0;
    }
}
