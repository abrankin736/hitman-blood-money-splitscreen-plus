// Randomiser (wish of the owner, 29 December): an entry at the top of the list of missions starts one drawn by lot, never the
// same
// twice in a row and every mission once before one comes again. In it other people are the targets, the players start somewhere
// else and have other weapons; each of that is a box on the page "Randomiser".
// Everything is drawn from the number of the run, so the same number gives the same run again, also after "Restart" and after
// loading. The mission is the number's remainder by 13.
// The rule is always the same: kill the drawn targets, then get to one of the mission's own ways out. The story of the mission
// has
// no end of its own meanwhile (failing.h, exits.h), so neither progress nor money nor the collection of weapons changes. What the
// list notes in the profile when a mission is chosen (the mission, what comes next) is put back in the main menu.
// It has no display of its own (owner, 29 December: "leave out that new UI"): the targets are the red marks of the game's map,
// their
// names stand on the briefing's page of infos, and the end is the game's own fade.
// Guide: gui/menu/elements/levellist.cpp (Setup, GetText, Click), levelcontrol/levellinking.cpp.
enum { RA_OFF, RA_LOAD, RA_START, RA_HUNT, RA_ESCAPE, RA_DONE };

enum { RA_LEVELS = 13, RA_TARGETS = 8, LK_NAME = 0 };

static struct {
    int state, level, n, tries;
    u32 number, seed;
    DWORD at, begun, checked, told;
    LONG from;  // the start of a level in which it was chosen
    LONG again;  // the start of a level it was drawn anew for
    LONG places;
    bool fresh;  // begun anew, not loaded
    bool named;  // the targets have been told
    bool drawn, left;  // left: the next scene is on its way

    struct {
        u32 ref;
        bool dead, story;
        char name[80], clothes[80];
        DWORD gone;
    } t[RA_TARGETS];

    int people, want;  // want 0: the mission's own targets
    int keep[3];  // of the profile: last mission, mission, what comes next
    bool kept;
} g_ra;

static u8 g_objStory;  // what the mission itself has ticked off (objectives.h)
static void ObjFrame(), ArmsFound();

static bool g_raWas;  // the last mission was drawn by lot

static void MenuSound(int k);

static u32 g_raAll[900];  // everybody of the mission

static bool RandOn() { return g_ra.state != RA_OFF; }

static bool g_raShows;  // the results of a run are on the screen

static bool RandDone() { return g_ra.state == RA_DONE; }

static bool RandBox(int k) { return RandOn() && Opt(k); }

static u32 RandRun() { return g_ra.number; }

// The game's own message, as for "Map updated": its exclamation mark for ten seconds, the words on the briefing's page of infos
// (guide: ZInfoDisplay::Add; PC 0x6605E0, as in disarm.h)
static void RaSay(const char* what) {
    u8* osd = *(u8**)(GameData() + 0xA4C);
    if (osd) ((void(__fastcall*)(void*, void*, const char*, int))0x6605E0)(osd, 0, what, 1);
    Log("randomiser: says '%s'", what);
}

static u32 RaRand(u32 below) {
    g_ra.seed = g_ra.seed * 1664525 + 1013904223;
    return (g_ra.seed >> 16) % below;
}

static const char* RaLevelKey(int i) { return ((const char*(__fastcall*)(void*, void*, int))0x6AF630)(GameData() + 0xA58, 0, i); }

static u8* RaHead() {
    u8* link = GameData() + 0xA58;
    return link + 8 + *(u32*)(link + 0x5C0C) * 0x16F0;
}

// guide: ZLevelLinking::WriteGlobals, as in SetCurrentLevel (PC 0x6AFEDC)
static void RaWrite() {
    u8* link = GameData() + 0xA58;
    void* com = ((void*(__fastcall*)(void*, void*))0x45AE00)(Engine(), 0);
    ((void(__fastcall*)(void*, void*, const char*, void*, u32, u32))(*(void***)com)[0x2C / 4])(com, 0, (const char*)0x7ABD3C,
                                                                                               link + 8, 0x5E90, 1);
}

static bool RaStoryLevel(int i) { return i == 0 || i == 12; }  // Death of a Showman and Requiem

// a new number for the same mission
static u32 RaNumber(int level) {
    const u32 n = 10000 + RaRand(65000) + RaRand(24980);
    return n + (level + RA_LEVELS - n % RA_LEVELS) % RA_LEVELS;
}

static void RaKeepNumber() {
    char p[MAX_PATH], t[16];
    OptFile(p);
    sprintf_s(t, "%lu", g_ra.number);
    WritePrivateProfileStringA("randomiser", "run", t, p);
}

// every mission once, in any order, and never the last one again
static u32 RaDraw() {
    char p[MAX_PATH], t[20];
    OptFile(p);
    int done = GetPrivateProfileIntA("randomiser", "done", 0, p), last = GetPrivateProfileIntA("randomiser", "last", -1, p);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    g_ra.seed = c.LowPart ^ GetTickCount();
    for (int k = 0; k < 5; k++) RaRand(2);
    std::vector<int> can;
    for (int pass = 0; pass < 2 && can.empty(); pass++) {
        if (pass) done = 0;
        for (int i = 0; i < RA_LEVELS; i++)
            if (i != last && !(done >> i & 1) && (Opt(O_RSTORY) || !RaStoryLevel(i))) can.push_back(i);
    }
    const int level = can[RaRand((u32)can.size())];
    sprintf_s(t, "%d", done | 1 << level);
    WritePrivateProfileStringA("randomiser", "done", t, p);
    sprintf_s(t, "%d", level);
    WritePrivateProfileStringA("randomiser", "last", t, p);
    return RaNumber(level);
}

static void RaLoad(const char* scene, bool unload) {
    void* db = *(void**)(*(u8**)0x81F820 + 0xB8);
    if (unload) ((void(__fastcall*)(void*, void*))(*(void***)db)[0x9C / 4])(db, 0);
    ((void(__fastcall*)(void*, void*, const char*))(*(void***)db)[0xA0 / 4])(db, 0, scene);
}

// number 0: by lot. level: chosen from the list, -1: the number's
static void RandStart(u32 number, int level) {
    int keep[3];
    const bool kept = g_ra.kept, inside = g_mission;
    memcpy(keep, g_ra.keep, sizeof keep);
    if (!number) number = level < 0 ? RaDraw() : 0;
    if (!number) {
        g_ra.seed = GetTickCount();
        for (int k = 0; k < 5; k++) RaRand(2);
        number = RaNumber(level);
    }
    memset(&g_ra, 0, sizeof g_ra);
    g_ra.level = number % RA_LEVELS;
    g_ra.number = number;
    g_ra.state = RA_LOAD;
    g_raWas = true;
    g_ra.at = GetTickCount();
    g_ra.from = g_changes;
    u8* h = RaHead();
    if (kept)
        memcpy(g_ra.keep, keep, sizeof keep);
    else
        memcpy(g_ra.keep, h + 0x60, 8), g_ra.keep[2] = *(int*)(h + 0x7C);
    g_ra.kept = true;
    RaKeepNumber();
    void* link = GameData() + 0xA58;
    if (!inside) OpenMissionList();
    ((int(__fastcall*)(void*, void*, int))0x6AFE90)(link, 0, g_ra.level);
    ((bool(__fastcall*)(void*, void*, bool))0x6B03B0)(link, 0, true);
    char scene[80];
    const char* key = RaLevelKey(g_ra.level);
    // our own weapons are chosen on the weapons page, so the way there is the game's own; otherwise straight into the mission,
    // as the game does it itself with its setting "NoBriefing" (guide: IncNextSceneType)
    if (Opt(O_RKIT) || RaStoryLevel(g_ra.level)) {
        *(int*)(RaHead() + 0x7C) = LK_NAME;
        RaWrite();
        sprintf_s(scene, "%s/%s_MAIN", key, key);
    } else
        // as after a click in the list: the pages before the mission, and what comes next is LK_BRIEFING (guide:
        // GetNextSceneName)
        sprintf_s(scene, "%s/%s_Premission", key, key), *(int*)(RaHead() + 0x7C) = 3, RaWrite();
    Log("randomiser: run %lu, mission %d (%s), loads '%s'", g_ra.number, g_ra.level, key, scene);
    RaLoad(scene, inside);
}

static void RandEnd(const char* why) {
    if (!RandOn()) return;
    if (g_ra.kept && GameData()) {
        u8* h = RaHead();
        memcpy(h + 0x60, g_ra.keep, 8), *(int*)(h + 0x7C) = g_ra.keep[2];
        RaWrite();
    }
    Log("randomiser: run %lu is over (%s), the profile stands at mission %d again", g_ra.number, why, g_ra.keep[1]);
    memset(&g_ra, 0, sizeof g_ra);
}

static void RandNext() {
    if (g_ra.left) return;
    g_ra.left = true;
    if (OptNum(O_RNEXT)) return RandStart(0, -1);
    Log("randomiser: back to the list of missions");
    OpenMissionList();
    RaLoad("HitmanBloodMoney", true);
}

// The results (owner, 30 December: they were left out). The game counts as after any mission and opens its page; money, story,
// weapons and best results are in the profile's block, which is copied before and put back as soon as that page is left. The game
// saves only after the newspaper, so nothing of it is ever written. randresults=0: straight on, as before.
static u8 g_raProfile[0x5E90];

static bool RandShows() { return g_raShows; }

static bool RandResults(void* level, void (*done)(void*)) {
    static const int on = Ini("randresults", 1);
    if (!on || g_ra.left) return false;
    memcpy(g_raProfile, GameData() + 0xA60, sizeof g_raProfile);
    g_raShows = true;
    const int had = Account();
    done(level);
    Log("randomiser: the results are shown; the account says %d for now, %d is kept", Account(), had);
    return true;
}

static void RandScene(char* name) {  // a level is asked for; name: which
    if (!g_raShows || strstr(name, "postmission")) return;
    g_raShows = false;
    memcpy(GameData() + 0xA60, g_raProfile, sizeof g_raProfile);
    RaWrite();
    Log("randomiser: the results are left, %d in the account", Account());
    char own[8];
    sprintf_s(own, "\\%s_", RaLevelKey(g_ra.level));
    if (strstr(name, own) && !strstr(name, "_News")) {  // "Restart" on the page
        Log("randomiser: the profile is as before, the same mission again");
        return;
    }
    if (OptNum(O_RNEXT)) {
        Log("randomiser: the profile is as before, another mission");
        return RandStart(0, -1);
    }
    Log("randomiser: the profile is as before, back to the list of missions");
    OpenMissionList();
    strcpy_s(name, 60, "HitmanBloodMoney");
}

// "On restart: drawn anew" (owner, 29 December): the mission stays, all the rest gets a new number. It has to happen before the
// weapons of the players are drawn, so kit.h asks for it when the mission loads.
static void RandAgain() {
    if (!g_ra.tries || g_load >= 0 || g_ra.again == g_changes || !OptNum(O_RAGAIN)) return;
    if (g_ra.state == RA_OFF || g_ra.state == RA_LOAD) return;
    const u32 was = g_ra.number;
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    g_ra.seed = c.LowPart ^ GetTickCount();
    for (int k = 0; k < 5; k++) RaRand(2);
    do g_ra.number = RaNumber(g_ra.level);
    while (g_ra.number == was);
    g_ra.again = g_changes;
    g_ra.drawn = false;
    g_ra.n = 0;
    RaKeepNumber();
    Log("randomiser: started again, run %lu becomes run %lu", was, g_ra.number);
}

static u8* RaBody(u32 ref) {
    u8* g = ref ? GeomOf(ref) : 0;
    return g && Readable(g, 0x908) && WordAt(g) == 0x795334 ? g : 0;
}

// ---- looks: everybody's are shuffled among everybody, the mission's own targets as well (owner, 29 December), so every outfit
// still exists. A person's look is the figure of the body (base +0x68), its variant (+0x4C; the next one is the same without
// clothes), how many variants the figure has (+0xB4C, measured in run bo1) and the clothes 47 gets from him (+0x904). All go
// together: "you get what you see". Guide: ZHM3Actor::OnChangeNude, ZLNKOBJ::CopyGeometryFrom(prim) (PC table slot 0x28C, then
// 0x2C4 as in 0x50BE90), m_rHitmanAs.
struct RaLook {
    u32 ref, figure;
    int variant, variants;
    u32 clothes;
};

static RaLook g_raLook[900];
static int g_raLooks;
static short g_raFrom[900];  // whose look he gets

static RaLook RaLookOf(u8* g) {
    return { RefOf(g), *(u32*)(*(u8**)(g + 4) + 0x68), *(int*)(g + 0x4C), *(int*)(g + 0xB4C), *(u32*)(g + 0x904) };
}

static void RaWear(u8* g, const RaLook& l) {
    ((void(__fastcall*)(void*, void*, u32))(*(void***)g)[0x28C / 4])(g, 0, l.figure);
    ((void(__fastcall*)(void*, void*, int))(*(void***)g)[0x2C4 / 4])(g, 0, 1);
    *(int*)(g + 0x4C) = l.variant;
    *(int*)(g + 0xB4C) = l.variants;
    *(u32*)(g + 0x904) = l.clothes;
    u8* draw = ((u8 * (__cdecl*)())0x4682D0)();
    ((void(__fastcall*)(void*, void*, void*, int))(*(void***)draw)[0x68 / 4])(draw, 0, *(void**)(g + 4), 1);
}

static void RaLooks(bool fresh) {
    static u8* all[900];
    if (fresh) {
        const int n = Everybody(all, 900);
        g_raLooks = 0;
        for (int k = 0; k < n; k++)
            if (*(int*)(all[k] + 0x900) != 4 && !Dead_(all[k])) g_raLook[g_raLooks++] = RaLookOf(all[k]);
        g_ra.seed = g_ra.number * 31337 + 7;
        for (int k = 0; k < 5; k++) RaRand(2);
        for (int k = 0; k < g_raLooks; k++) g_raFrom[k] = (short)k;
        for (int k = g_raLooks - 1; k > 0; k--) {
            const int o = RaRand(k + 1);
            const short t = g_raFrom[k];
            g_raFrom[k] = g_raFrom[o], g_raFrom[o] = t;
        }
    }
    int done = 0, as = 0, gone = 0, clothes = 0;
    for (int k = 0; k < g_raLooks; k++) {
        const RaLook &was = g_raLook[k], &to = g_raLook[g_raFrom[k]];
        u8* g = RaBody(was.ref);
        if (!g) {
            gone++;
            continue;
        }
        const RaLook is = RaLookOf(g);
        if (!fresh) {
            as += is.figure == to.figure, clothes += is.clothes == to.clothes;
            continue;
        }
        RaWear(g, to), done++;
        if (k < 8) Log("randomiser: '%s' looks like '%s'", WhoIs(g), WhoIs(GeomOf(to.ref)));
    }
    if (fresh)
        Log("randomiser: %d people have got another look", done);
    else
        Log("randomiser: after loading %d of %d have the look they had, %d the clothes, %d are not there", as, g_raLooks, clothes,
            gone);
}

static void RaLike(bool fresh), RaLikeFrame();  // likeness.h

// ---- ways of moving (wish of the owner, 30 December). Everybody has a collection of movements ("anmcol:...#M03_Tourist", figure
// +0x70): a table (+0x74) and a list of places in it, one for each of the game's about 600 movements (+0x78); -1: he has not got
// that one (guide: ZLNKOBJ::SetAnimCollectionProperty, ZAnimVariationBuffer; PC 0x430E70, asked by everything that starts a
// movement). Women walk by "Female_Reg" or "Female_Fat", men by "Male_Reg". Here he gets a list of our own that leads to
// somebody else's table, and to his own for what the other one lacks: at most 22 special acts, measured in M01 and M03. First the
// way of walking is drawn, then one of the collections that have it, else hardly any would be a woman's. His place in the level
// and the number of the run decide, so a loaded save gives him the same again.
struct RaKind {
    const char* name;  // of the collection
    const char* walk;  // of the movement for walking
    u8* table;
    int* list;
};

// Women have several to choose from, and not all of them have a name of their own ("extra"): asked with more than one draw.
static const char* RaWalk(u8* g) {
    u8* set = *(u8**)0x97A6EC;  // the ordinary set of movements; +0xC: which of them is walking
    if (!set) return 0;
    const int walk = *(unsigned short*)(set + *(int*)(set + 0xC) * 36 + 0x34);
    for (float draw : { 0.1f, 0.35f, 0.6f, 0.85f, 0.98f }) {
        u8* h = ((u8 * (__fastcall*)(void*, void*, int, int, float))0x517A00)(g, 0, walk, 0, draw);
        const char* n = h && Readable(h, 0x40) ? *(const char**)(h + 0x3C) : 0;
        if (n && Readable((void*)n, 16) && (!strncmp(n, "anim:Male", 9) || !strncmp(n, "anim:Female", 11))) return n;
    }
    return 0;
}

static void RaMoves() {
    static u8* all[900];
    static std::vector<std::pair<int*, int*>> ours;  // list of our own, the one it stands for
    static LONG of;
    if (of != g_changes) {
        for (auto& o : ours) free(o.first);
        ours.clear();
        of = g_changes;
    }
    const int n = Everybody(all, 900);
    std::vector<RaKind> kinds;
    std::vector<const char*> walks;
    std::vector<u8*> who;
    for (int k = 0; k < n; k++) {
        u8* g = all[k];
        int*& list = *(int**)(g + 0x78);
        for (auto& o : ours)
            if (list == o.first) list = o.second;
        const char* name = *(const char**)(g + 0x70);
        if (*(int*)(g + 0x900) == 4 || Dead_(g) || !list || !*(u8**)(g + 0x74) || !name || !Readable((void*)name, 24)) continue;
        name += 12;
        bool had = false;
        for (auto& q : kinds) had |= q.list == list;
        const char* walk = RaWalk(g);
        if (!walk) {  // rats and dogs
            if (!had) Log("randomiser: movements '%s' are left alone (%s)", name, WhoIs(g));
            continue;
        }
        who.push_back(g);
        if (had) continue;
        kinds.push_back({ name, walk, *(u8**)(g + 0x74), list });
        had = false;
        for (auto w : walks) had |= !strcmp(w, walk);
        if (!had) walks.push_back(walk);
    }
    std::sort(kinds.begin(), kinds.end(), [](const RaKind& a, const RaKind& b) { return strcmp(a.name, b.name) < 0; });
    std::sort(walks.begin(), walks.end(), [](const char* a, const char* b) { return strcmp(a, b) < 0; });
    for (auto& q : kinds) Log("randomiser: movements '%s', walks like '%s'", q.name, q.walk);
    int done = 0, other = 0;
    for (u8* g : who) {
        g_ra.seed = g_ra.number * 6151 + RefOf(g) * 131;
        for (int k = 0; k < 5; k++) RaRand(2);
        const char *walk = walks[RaRand((int)walks.size())], *was = RaWalk(g);
        std::vector<const RaKind*> may;
        for (auto& q : kinds)
            if (!strcmp(q.walk, walk)) may.push_back(&q);
        const RaKind& to = *may[RaRand((int)may.size())];
        int* own = *(int**)(g + 0x78);
        u8* table = *(u8**)(g + 0x74);
        if (to.list != own) {
            int* list = (int*)malloc((max(own[0], to.list[0]) + 1) * sizeof(int));
            if (!list) return;
            list[0] = max(own[0], to.list[0]);
            for (int e = 1; e <= list[0]; e++) {
                const int his = e <= own[0] ? own[e] : -1, new_ = e <= to.list[0] ? to.list[e] : -1;
                list[e] = new_ == -1 ? his : (int)(to.table + new_ - table);
            }
            ours.push_back({ list, own });
            *(int**)(g + 0x78) = list;
            done++;
        }
        other += strcmp(was, walk) != 0;
        // How fast he walks was measured on his old movements when the set began, so it begins anew (guide: ZActor::SetMoveSet;
        // PC 0x505460; set +0x480, its state +0x481). A special walk goes on; the next one is of the new kind.
        const int set = (signed char)g[0x480], state = (signed char)g[0x481];
        if (set != 0 && set != 1) continue;
        g[0x480] = 0xFF;
        ((void(__fastcall*)(void*, void*, int, int, int))0x505460)(g, 0, set, state, 1);
    }
    Log("randomiser: %d of %d people move by another collection, %d walk in another way", done, (int)who.size(), other);
}

// ---- weapons of people: whoever carries a gun gets any gun this mission has loaded, whatever it is (owner, 29 December). People
// can shoot pistols, revolvers, submachine guns, machine guns, rifles, pump guns and shotguns (types 0 to 6; guide:
// ZHM3Actor::GetAimAnim); a knife or a club stays what it is. He has a pattern (+0x90C) from which his weapon (+0x908) is made
// when he first needs it (ZHM3Actor::CreateWeapon, 0x638A80). Not in: the empty Mauser, the tranquilizer
// rifle, and the five weapons of the agency: all of a kind share one pattern with the player's own upgrades in it, and the game
// counts each one in the level as left behind by 47. Whoever has one in the original keeps it.
static int RaGunType(u8* t) {
    if (!t || !Fires(t) || !strncmp(GeomName(t), "Custom_", 7)) return -1;
    const int type = ((int(__fastcall*)(void*, void*))(*(void***)t)[0x2B4 / 4])(t, 0);
    return type >= 0 && type <= 6 ? type : -1;
}

// Is its model loaded? Then the template has a part "Ground01", the gun as it is seen. Without one it would be an invisible gun.
static bool RaPart(u8* t, const char* part) {
    Table* all = Geoms();
    for (u32 k = 0; all && k < all->n; k++) {
        u8* const b = all->data + k * 112;
        const char* n = all->id[k] < 0 || *(u8**)(b + 0x50) != *(u8**)(t + 4) ? 0 : *(const char**)(b + 0x6C);
        if (n && !strncmp(n, part, strlen(part))) return true;
    }
    return false;
}

static bool RaSeen(u8* t) { return RaPart(t, "Ground01"); }

// every gun of this mission that may be handed out
static std::vector<u32> RaGuns(u8** all, int n) {
    std::vector<u32> guns;
    auto add = [&](u8* t) {
        if (RaGunType(t) < 0) return;
        const u32 ref = RefOf(t);
        for (u32 have : guns)
            if (have == ref) return;
        if (RaSeen(t)) guns.push_back(ref);
    };
    for (int type = 1; type < 60; type++) {
        const char* name = ItemName(type);
        if (type != 15 && type != 22 && name && HasModel(name, false)) add(TemplateOf(type));
    }
    for (int k = 0; k < n; k++) add(GeomOf(*(u32*)(all[k] + 0x90C)));
    return guns;
}

// Curtains Down: the real Mauser is exchanged for the one of the stage; both stay what and where they are
static bool RaKeepGun(u8* t) { return RaGunType(t) < 0 || strstr(GeomName(t), "Mauser"); }

// ZItemWeapon, asked as at 0x638ACB: only then its pattern is one of a weapon
static bool RaWeapon(u8* o) {
    return (((u32(__fastcall*)(void*, void*))(*(void***)o)[0x34 / 4])(o, 0) & *(u32*)0x99A95C) == *(u32*)0x99A958;
}

// Guns lying around: another one in the very same place. Not: what somebody owns (that is in his belongings).
// The gun that was there before stays in the mission, hidden and nobody's: scripts have noted it at the start and still ask for
// it. A
// guest of M09 shoots into the air with his, and with the gun destroyed the game fell over (run nm09).
static std::vector<std::pair<u32, u32>> g_raNow;  // that gun, and the one instead of it

static void RaAside(u8* old, u32 now) {
    ((void(__fastcall*)(void*, void*, int, int))(*(void***)old)[0x25C / 4])(old, 0, 2, 0);  // SetState: hidden
    if (now) g_raNow.push_back({ RefOf(old), now });
}

typedef void(__cdecl* AirShot_t)(u32, u32);
static AirShot_t oAirShot;

static void __cdecl hAirShot(u32 who, u32 gun) {  // a script lets a gun be heard (guide: Zhm3Actor__Playfireweaponsound)
    for (auto& q : g_raNow)
        if (q.first == gun && GeomOf(q.second)) {
            gun = q.second;
            break;
        }
    if (gun && !GeomOf(gun)) return;
    oAirShot(who, gun);
}

// Things for close range (owner, 30 December): the clean ones this mission has a pattern, a model and all movements of.
// M09 has patterns of 17 kinds and the movements of one, the shovel.
static std::vector<u32> RaBlades() {
    std::vector<u32> has;
    for (int type : ALL_CLOSE) {
        const char* name = ItemName(type);
        u8* t = name ? TemplateOf(type) : 0;
        if (!t) continue;
        const bool moves = CanStrike(type), model = HasModel(name, false), seen = RaPart(t, "Ground");  // "Ground_Hammer_01_00"
        if (moves && model && seen)
            has.push_back(RefOf(t));
        else {
            Log("  not %s:%s%s%s", name, moves ? "" : " movements missing", model ? "" : " no model",
                seen ? "" : " not to be seen");
            if (moves) continue;
            for (auto m : BlowOf(type)->move)
                if (m && !HasMove(m)) Log("    without %s", m);
        }
    }
    return has;
}

// melee: guns stay as they are, and the other way round
static void RaLying(const std::vector<u32>& guns, bool melee) {
    Table* g = Geoms();
    if (!g || g->step != 112) return;
    std::vector<u32> lie;
    for (u32 k = 0; k < g->n; k++) {
        if (g->id[k] < 0) continue;
        u8* o = *(u8**)(g->data + k * 112 + 0x60);
        if (!IsItem(o) || !RaWeapon(o) || *(u32*)(o + 0x58)) continue;
        if (melee ? BlowOf(TypeOf(o)) != 0 : !RaKeepGun(GeomOf(*(u32*)(o + 0x50)))) lie.push_back(RefOf(o));
    }
    g_ra.seed = g_ra.number * (melee ? 5167 : 6271) + 5;
    for (int k = 0; k < 5; k++) RaRand(2);
    int done = 0;
    for (u32 ref : lie) {
        u8* const o = GeomOf(ref);
        u32 k = RaRand((u32)guns.size());
        // few kinds: another one, not the same again
        if (melee && o && guns.size() > 1 && GeomOf(guns[k]) && TypeOf(o) == *(int*)(GeomOf(guns[k]) + 0x160))
            k = (k + 1 + RaRand((u32)guns.size() - 1)) % guns.size();
        u8* const to = GeomOf(guns[k]);
        if (!o || !to) continue;
        const int state = *(int*)(o + 0x4C);
        float m[9], p[3];
        ((void(__fastcall*)(void*, void*, float*, float*))(*(void***)o)[0x250 / 4])(o, 0, m, p);  // GetItemRootTM
        Log("randomiser: at %.0f %.0f %.0f lies '%s' instead of '%s' (state %d, in '%s')", p[0], p[1], p[2], GeomName(to),
            GeomName(o), state, WhoIs(o));
        if (state != 1) continue;  // hidden: in a case or a box, the mission may ask for it
        u8* now =
            (*(u8 * (__fastcall***)(void*, void*, void*, u32, int, int)) to)[0x24C / 4](to, 0, RootGroup(), 0x4954454D, 0, 0);
        if (!now) continue;
        ((void(__fastcall*)(void*, void*, int, int))(*(void***)now)[0x25C / 4])(now, 0, 1, 0);  // lies there
        ((void(__fastcall*)(void*, void*, const float*, const float*))(*(void***)now)[0x260 / 4])(now, 0, m, p);  // Place
        if (!melee)  // loaded
            *(int*)(now + 0x94) = ((int(__fastcall*)(void*, void*))(*(void***)now)[0x2F8 / 4])(now, 0), now[0x98] = 1;
        RaAside(o, RefOf(now));
        done++;
    }
    Log("randomiser: %d of %d %s lying around are others", done, (int)lie.size(), melee ? "melee weapons" : "guns");
}

static void RaArms() {
    static u8* all[900];
    const int n = Everybody(all, 900);
    const std::vector<u32> guns = RaGuns(all, n);
    Log("randomiser: %d kinds of guns are loaded", (int)guns.size());
    if (guns.size() < 2) return;
    if (Opt(O_RLYING)) RaLying(guns, false);
    if (!Opt(O_RARMS)) return;
    g_ra.seed = g_ra.number * 7919 + 11;
    for (int k = 0; k < 5; k++) RaRand(2);
    int armed = 0, made = 0, hand = 0, again = 0, lost = 0;
    for (int k = 0; k < n; k++) {
        u8* g = all[k];
        u8* was = GeomOf(*(u32*)(g + 0x90C));
        if (RaKeepGun(was) || Dead_(g)) continue;
        const u32 to = guns[RaRand((u32)guns.size())];
        u8* old = GeomOf(*(u32*)(g + 0x908));
        const bool holds = old && ((u8 * (__fastcall*)(void*, void*))(*(void***)g)[0x4C4 / 4])(g, 0) == old;
        armed++, made += old != 0, hand += holds;
        if (armed <= 6)
            Log("randomiser: '%s' has '%s' instead of '%s'%s", WhoIs(g), GeomName(GeomOf(to)), GeomName(was),
                holds ? ", it was in his hand"
                : old ? ", it was made already"
                      : "");
        if (old) {  // out of his hand and his belongings
            if (holds) ((void(__fastcall*)(void*, void*, void*, int))(*(void***)g)[0x510 / 4])(g, 0, 0, 1);  // 1: at once
            if (void* inv = ((void*(__fastcall*)(void*, void*, void*))(*(u32**)g)[0x100 / 4])(g, 0, (void*)0x78945C))
                ((void(__fastcall*)(void*, void*, u32))0x5C4F80)(inv, 0, RefOf(old));
            *(u32*)(g + 0x908) = 0;
            g[0xA3D] &= ~4;  // "made" (ResetWeapon)
        }
        ((void(__fastcall*)(void*, void*, u32))(*(void***)g)[0x670 / 4])(g, 0, to);
        if (!old) continue;
        // CreateWeapon for who had it in his hand, else CreateAndHideWeapon
        ((void(__fastcall*)(void*, void*))(holds ? 0x638A80 : 0x639520))(g, 0);
        u8* now = GeomOf(*(u32*)(g + 0x908));
        if (!now) lost++;
        RaAside(old, *(u32*)(g + 0x908));
        if (!now || !holds) continue;
        // ForceRHandItem: takes it and shows it. Without the 1 a hand that is not empty yet only lets go (guide: zlnkwhands.cpp)
        ((void(__fastcall*)(void*, void*, void*, int))(*(void***)g)[0x510 / 4])(g, 0, now, 1);
        again += ((u8 * (__fastcall*)(void*, void*))(*(void***)g)[0x4C4 / 4])(g, 0) == now && *(int*)(now + 0x4C) == 1;
    }
    Log("randomiser: %d people armed out of %d guns, %d had theirs made, %d in the hand and %d again, %d came out without", armed,
        (int)guns.size(), made, hand, again, lost);
}

// Each save keeps the run it was made in: after a restart that was drawn anew it would meet other targets.
static struct RaKept {
    decltype(g_ra) run;
    u32 all[900];
    RaLook look[900];
    int looks;
    short from[900];
    u32 dressed;  // who began in other clothes: his suit is not left behind
} g_raKept[8];

static void RandKeep(int slot) {
    RaKept& k = g_raKept[slot];
    k.run = g_ra;
    memcpy(k.all, g_raAll, sizeof k.all), memcpy(k.look, g_raLook, sizeof k.look), memcpy(k.from, g_raFrom, sizeof k.from);
    k.looks = g_raLooks;
    k.dressed = g_dressedOf == g_changes ? g_dressed : 0;
    if (RandOn()) Log("randomiser: save %d keeps run %lu", slot, g_ra.number);
}

static void RandBack(int slot) {
    const RaKept& k = g_raKept[slot];
    if (k.run.state == RA_OFF || k.run.level != g_ra.level) return;
    const auto now = g_ra;
    g_ra = k.run;
    memcpy(g_raAll, k.all, sizeof k.all), memcpy(g_raLook, k.look, sizeof k.look), memcpy(g_raFrom, k.from, sizeof k.from);
    g_raLooks = k.looks;
    if (k.dressed) g_dressed = k.dressed, g_dressedOf = g_changes;
    g_ra.kept = now.kept, memcpy(g_ra.keep, now.keep, sizeof now.keep);
    g_ra.tries = now.tries, g_ra.begun = now.begun, g_ra.left = false;
    if (now.number != g_ra.number)
        Log("randomiser: the save belongs to run %lu, not to %lu", g_ra.number, now.number), RaKeepNumber();
}

// the players are in the mission. from: the save it was loaded from, else it began anew
static void RandLevel(int from) {
    const bool fresh = from < 0 || from >= 8;
    static int test = Ini("rand", 0);  // test: a mission started directly is a run with this number
    if (test && !RandOn()) {
        g_ra.number = test, g_ra.state = RA_LOAD, g_ra.from = -1;
        Log("randomiser: test, run %d", test);
    }
    if (!RandOn()) return g_raNow.clear();  // of an earlier run
    if (fresh)
        RandAgain();
    else
        RandBack(from);
    g_ra.state = RA_START;
    g_ra.at = GetTickCount();
    g_ra.fresh = fresh;
    if (!g_ra.begun || fresh) g_ra.begun = g_ra.at;
    g_ra.tries += fresh;
    if (fresh) g_raNow.clear(), g_objStory = 0;
    if (fresh && (Opt(O_RARMS) || Opt(O_RLYING))) RaArms();
    if (fresh && Opt(O_RMELEE)) {
        const std::vector<u32> has = RaBlades();
        Log("randomiser: %d kinds of melee weapons can be used here", (int)has.size());
        for (u32 t : has) Log("  %s", GeomName(GeomOf(t)));
        if (has.size() > 1) RaLying(has, true);
    }
    g_ra.places = fresh && Opt(O_RPLACE) ? g_frame + 10 : 0;
    Log("randomiser: run %lu, %s, try %d", g_ra.number, fresh ? "from the start" : "from a save", g_ra.tries);
}

static bool RaChosen(u32 ref) {
    for (int k = 0; k < g_ra.n; k++)
        if (g_ra.t[k].ref == ref) return true;
    return false;
}

static bool RaTake(int k, std::vector<u8*>& can) {
    u8* g = 0;
    // whoever stands beside a player is passed over; that comes after the draw, so the same number gives the same people for one
    // player and for four
    while (!can.empty() && !g) {
        const size_t at = RaRand((u32)can.size());
        g = can[at];
        can.erase(can.begin() + at);
        float w[3], p[3];
        WorldPos(g, w);
        for (int i = 1; i <= g_n && g && !can.empty(); i++) {
            WorldPos(P[i].geom, p);
            if (Gap(p, w) < 1200) g = 0;
        }
    }
    if (!g) return false;
    auto& t = g_ra.t[k];
    const char* seen = WhoIs(g);  // called after what he looks like
    if (Opt(O_RLOOKS))
        for (int q = 0; q < g_raLooks; q++)
            if (g_raLook[q].ref == RefOf(g))
                if (u8* as = RaBody(g_raLook[g_raFrom[q]].ref)) seen = WhoIs(as);
    memset(&t, 0, sizeof t);
    t.ref = RefOf(g);
    u8* c = GeomOf(*(u32*)(g + 0x904));
    Person(seen, t.name, sizeof t.name);
    Outfit(c ? GeomName(c) : "", t.clothes, sizeof t.clothes);
    if (!_stricmp(t.name, t.clothes)) *t.clothes = 0;
    if (!strncmp(t.name, "Target", 6)) strcpy_s(t.name, "Target of the mission");  // M04 calls them only that
    float w[3];
    WorldPos(g, w);
    Log("randomiser: target %d: '%s' (%s, %s) at %.0f %.0f %.0f", k + 1, WhoIs(g), t.name, t.clothes, w[0], w[1], w[2]);
    return true;
}

static std::vector<u8*> RaPeople() {
    static u8* all[900];
    const int n = Everybody(all, 900);
    std::vector<u8*> can;
    for (int k = 0; k < n; k++) {
        if (CanBeTarget(all[k], RefOf(all[k])) && !RaChosen(RefOf(all[k]))) can.push_back(all[k]);
    }
    return can;
}

static void RaTakeRandom(int n) {
    std::vector<u8*> can = RaPeople();
    Log("randomiser: %d people, %d can be a target, %d are wanted", g_ra.people, (int)can.size(), n);
    for (int k = 0; k < n; k++)
        if (RaTake(g_ra.n, can)) g_ra.n++;
}

static void RaDrawTargets() {
    static u8* all[900];
    g_ra.people = Everybody(all, 900);
    for (int k = 0; k < g_ra.people; k++) g_raAll[k] = RefOf(all[k]);
    g_ra.drawn = true;
    g_ra.seed = g_ra.number * 104729 + 3;
    for (int k = 0; k < 5; k++) RaRand(2);
    g_ra.want = OptNum(O_RTARGETS) == 4 ? 1 + RaRand(3) : OptNum(O_RTARGETS);
    g_ra.n = 0;
    if (g_ra.want) RaTakeRandom(g_ra.want);
}

static int RaLeft() {
    int n = 0;
    for (int k = 0; k < g_ra.n; k++) n += !g_ra.t[k].dead;
    return n;
}

// Once a second: the drawn ones are targets, on the map as well, and the mission's own are ordinary people unless drawn. Some
// missions only name them after a while (M04, run ra1: none at the start), so everybody is looked at each time.
static void RaRoles() {
    for (int k = 0; k < g_ra.people; k++) {
        const u32 ref = g_raAll[k];
        u8* g = RaBody(ref);
        if (!g || Dead_(g)) continue;
        const int role = *(int*)(g + 0x900);
        if (RaChosen(ref)) {
            if (role != 3) Role(ref, 3);
        } else if (role == 3 && !g_ra.want && g_ra.n < RA_TARGETS) {
            std::vector<u8*> one = { g };
            if (RaTake(g_ra.n, one)) g_ra.t[g_ra.n++].story = true;
        } else if ((role == 3 || role == 6) && g_ra.want) {
            NoTarget(ref);
            Icon* const i = (Icon*)MapIcon(ref);  // kind of person 0 civilian, 1 guard, 2 VIP; sign on the map 23: VIP
            Log("randomiser: '%s' of the mission is like everybody else (kind %d, was %d, sign %d)", WhoIs(g), *(int*)(g + 0x900),
                role, i ? (int)i->kind : -1);
        }
    }
}

static void RaHunt(DWORD now) {
    if (now - g_ra.checked > 1000) g_ra.checked = now, RaRoles();
    for (int k = 0; k < g_ra.n; k++) {
        auto& t = g_ra.t[k];
        if (t.dead) continue;
        u8* g = RaBody(t.ref);
        if (g && Dead_(g)) {
            t.dead = true, t.gone = now;
            Log("randomiser: target %d is dead, %d left", k + 1, RaLeft());
            g_ra.at = now;
            continue;
        }
        if (g && (!NotHere(g) || PlayerNear(g) || t.story)) {
            t.gone = 0;
            continue;
        }
        if (!t.gone) t.gone = now;
        if (now - t.gone < 3000) continue;
        Log("randomiser: '%s' has left the map, somebody else is drawn", g ? WhoIs(g) : "?");
        if (g) NoTarget(t.ref);
        std::vector<u8*> can = RaPeople();
        if (!RaTake(k, can)) t.dead = true;
        RaRoles();
    }
    if (!g_ra.named && g_ra.n && now - g_ra.at > 1500) {
        g_ra.named = true;
        char t[400];
        sprintf_s(t, "Randomiser, run %lu. %s: ", g_ra.number, RaLeft() == 1 ? "Target" : "Targets");
        for (int k = 0, m = 0; k < g_ra.n; k++) {
            const auto& o = g_ra.t[k];
            if (o.dead) continue;
            const size_t at = strlen(t);
            sprintf_s(t + at, sizeof t - at, *o.clothes ? "%s%s (%s)" : "%s%s", m++ ? ", " : "", o.name, o.clothes);
        }
        RaSay(t);
    }
    if (!g_ra.n && now - g_ra.at > 15000) RaTakeRandom(1);  // the mission names nobody
    if (RaLeft() || !g_ra.n) return;
    g_ra.state = RA_ESCAPE;
    g_ra.at = now;
    float to[3];
    Log("randomiser: all targets are dead, %.0f to the way out", NearestExit(1, to));
    RaSay(g_ra.n > 1 ? "All targets are dead. Reach the exit" : "The target is dead. Reach the exit");
}

// the game's own end: the picture fades, then it wants to count and save, and there we go on (failing.h, hDone2)
static void RaFinish(DWORD now, int who) {
    g_ra.state = RA_DONE;
    g_ra.at = now;
    const DWORD t = (now - g_ra.begun) / 1000;
    Log("randomiser: run %lu is done by player %d, %lu:%02lu", g_ra.number, who, t / 60, t % 60);
    oDone(*(void**)(GameData() + 0xA48), 0);
}

static void RaEscape(DWORD now) {
    bool known = false, alive = false;
    for (int i = 1; i <= g_n; i++) {
        if (Gone(i) || Dying(i)) continue;
        alive = true;
        const float far_ = NearestExit(i, 0);
        known |= far_ >= 0;
        if (far_ < 0 || far_ > EXIT_THERE) continue;
        const u32 m = g_n > 1 && Opt(O_EXIT) ? NotThere(i) : 0;
        if (!m) return RaFinish(now, i);
        g_exit = { i, m, now };
    }
    if (alive && !known) RaFinish(now, 0);  // a mission without a way out that is known
}

// "Escape" is pressed at a way out: the mission's own end does not come
static bool RandLeaves(int i) {
    if (!RandOn()) return false;
    Log("randomiser: player %d at a way out, %d targets left", i, RaLeft());
    if (RaLeft() && GetTickCount() - g_ra.told > 10000) {
        char t[60];
        sprintf_s(t, RaLeft() == 1 ? "1 target left" : "%d targets left", RaLeft());
        g_ra.told = GetTickCount(), RaSay(t);
    }
    return true;
}

// the mission fails: only a death counts. true: it does not
static bool RandFails(const char* why) {
    if (!RandOn()) return false;
    const bool died = why && Readable(why, 8) && strstr(why, "HitmanDied");
    if (g_ra.state == RA_DONE || !died) {
        Log("randomiser: the mission would have failed ('%s')", why && Readable(why, 1) ? why : "-");
        return true;
    }
    if (OptNum(O_RDEATH) != 1) return false;
    Log("randomiser: everybody is dead, another mission");
    RandStart(0, -1);
    return true;
}

// Everything drawn is put in place only when the players are there, about a second after the mission has begun; it was seen
// happening (report 171). So the picture is black from the first moment on and comes up when all is done. randcover=0: as before.
static bool RandCovers() {
    static const int on = Ini("randcover", 1);
    return on != 0;
}

static float RandDark() {  // 1 black, 0 nothing
    static DWORD from, last;
    static const int test = Ini("rand", 0);  // a mission of the tests becomes a run only when the players are there
    if (!RandCovers() || !(RandOn() || test)) return 0;
    const DWORD now = GetTickCount();
    const bool begins = !g_n && g_spawnAt && g_alive > 0 && !InMainMenu() && !SceneIs("remission");
    if (begins || g_ra.state == RA_START) {
        if (now - last > 1000) from = now;
        last = now;
        return now - from < 8000 ? 1.0f : 0.0f;  // never for good
    }
    return last && now - last < 500 && now - from < 8500 ? 1 - (now - last) / 500.0f : 0;
}

static bool RandHides() { return g_raShows || RandDark() > 0; }

static void RandCover(int W, int H) {
    if (g_raShows && SceneIs("postmission")) {
        char t[100];
        sprintf_s(t, "Randomiser, run %lu. Money, bribes and notoriety are not kept.", g_ra.number);
        const float s = OvScale(H) * 1.1f;
        OvLine(F_MENU, (W - OvWidth(F_MENU, t, s)) / 2, H - 30 * s, s, t, 0xE0D4D4D4);
    }
    const float k = RandDark();
    if (k > 0) OvBox(0, 0, (float)W, (float)H, (D3DCOLOR)(k * 255) << 24);
}

static void VoicesTest();  // voices.h

static void RandFrame() {  // once a frame, in the menus as well
    ObjFrame();
    if (!RandOn()) return;
    const DWORD now = GetTickCount();
    if (InMainMenu() && g_changes != g_ra.from) return RandEnd("main menu");
    if (g_ra.state == RA_LOAD) {
        if (InMainMenu() && now - g_ra.at > 60000) RandEnd("nothing was loaded");
        return;
    }
    if (g_n < 1 || g_n < g_want || Paused()) return;
    if (g_ra.places && g_frame >= g_ra.places) {
        g_ra.places = 0;
        RandomPlaces(2);  // in disguise: restricted places too, in clothes that belong there
        g_ra.at = now;
    }
    PlacesCheck();
    ArmsFound();
    static const bool talk = Ini("voicetest", 0) != 0;
    if (talk) VoicesTest();
    if (g_ra.state != RA_START) RaLikeFrame();
    switch (g_ra.state) {
    case RA_START:
        if (g_ra.places || now - g_ra.at < (DWORD)(RandCovers() ? 200 : 1500)) return;
        if (Opt(O_RLOOKS)) RaLooks(g_ra.fresh);
        RaLike(g_ra.fresh);
        if (Opt(O_RMOVES)) RaMoves();
        if (!g_ra.drawn) RaDrawTargets();
        RaRoles();
        for (int k = 0; k < g_ra.n; k++) {  // a mission started again: alive again
            u8* g = RaBody(g_ra.t[k].ref);
            g_ra.t[k].dead = g && Dead_(g);
            g_ra.t[k].gone = 0;
        }
        g_ra.state = RA_HUNT;
        g_ra.at = now;
        g_ra.named = false;
        break;
    case RA_HUNT:
        RaHunt(now);
        break;
    case RA_ESCAPE:
        RaEscape(now);
        break;
    case RA_DONE:
        if (now - g_ra.at > 12000) RandNext();  // the fade did not end in the usual way
        break;
    }
}

// ---- the list of missions

typedef void(__fastcall* ListSetup_t)(u8*, void*);
typedef void(__fastcall* ListText_t)(void*, void*, int, int, void*);
typedef void(__fastcall* ListClick_t)(void*, void*, int);
static ListSetup_t oListSetup;
static ListText_t oListText;
static ListClick_t oListClick;
static DWORD g_listAt;  // when the main menu opened it by itself
static bool g_raRow;  // the list has our entry; asked when it is filled

static void __fastcall hListSetup(u8* t, void* e) {
    oListSetup(t, e);
    g_raRow = Opt(O_RAND);
    if (g_raRow) ++*(int*)(t + 4);
    static LONG of = -1;  // the first time since the main menu was loaded
    g_listAt = of != g_changes ? GetTickCount() : 0;
    of = g_changes;
}

// The list opened with its first row chosen, and that is the hideout: after leaving a mission one more press of a button, by any
// of the players, and everybody stood there (report 160). The list asks which row to begin with and always got 0 (guide:
// ZGUIList::SetFocus, ZListDataInterface::GetFocus; PC table 0x7A4894). Now it is the mission just left, or after a finished one
// the next (guide: CompleteCurrentLevel; PC +0x64 of the profile's head). Our own first row after a run by lot. In the first
// second after the main menu has opened the list by itself a press does not count. listrow=0: as before.
typedef int(__fastcall* ListRow_t)(u8*, void*);

static int __fastcall hListRow(u8* t, void*) {
    static const int on = Ini("listrow", 1);
    if (!on || (g_raRow && g_raWas)) return 0;
    const int rows = *(int*)(t + 4), at = *(int*)(RaHead() + 0x64) + 1 + g_raRow;
    const int row = max(0, min(rows - 1, at));
    Log("list of missions: begins with row %d of %d", row, rows);
    return row;
}

static bool ListTooSoon() {
    static const int on = Ini("listrow", 1);
    return on && g_listAt && GetTickCount() - g_listAt < 1000;
}

static void __fastcall hListText(void* t, void* e, int row, int part, void* to) {
    if (!g_raRow) return oListText(t, e, row, part, to);
    if (row) return oListText(t, e, row - 1, part, to);
    char* s[3] = {};  // the game's string: begin, end, end of the room
    ((void*(__fastcall*)(void*, void*, const char*))0x5A42D0)(s, 0, "RANDOMISER");
    ((void*(__fastcall*)(void*, void*, void*))0x5A43D0)(to, 0, s);
    if (*s) ((void(__cdecl*)(void*))0x4465E0)(*s);
}

static void __fastcall hListClick(void* t, void* e, int row) {
    if (ListTooSoon()) {
        Log("list of missions: row %d pressed as it opened, does not count", row);
        return;
    }
    g_raWas = false;
    RandEnd("another mission is chosen");
    if (!g_raRow) return oListClick(t, e, row);
    if (row > 1 && Opt(O_RCHOSEN)) return RandStart(0, row - 2);
    if (row) return oListClick(t, e, row - 1);
    const int typed = Ini("randrun", 0) ? Ini("randrun", 0) : atoi(g_name[MAXP + 1]);  // randrun: test
    if (typed > 0) {  // counts once
        char p[MAX_PATH];
        OptFile(p);
        WritePrivateProfileStringA("options", "randnumber", 0, p);
        *g_name[MAXP + 1] = 0;
    }
    RandStart(typed > 0 ? typed : 0, -1);
}

static void RandLast(char (&t)[40]) {  // on the page: the number of the last run, to pass on
    char p[MAX_PATH];
    OptFile(p);
    if (const int run = GetPrivateProfileIntA("randomiser", "run", 0, p)) sprintf_s(t, "by lot (last %d)", run);
}

// "All boxes on or off": what is drawn by lot. Not the targets: they went to the original ones with it, and stayed there when the
// boxes were switched on again one by one (report 194).
static const int RA_ALL[] = { O_RPLACE, O_RKIT,   O_RPLUS,  O_RPLUSALL, O_RGEAR,  O_RLOOKS,  O_RMOVES,
                              O_RARMS,  O_RLYING, O_RMELEE, O_RMUSIC,   O_RSHOTS, O_RVOICES, O_RNOISE };

static void RandAll() {
    bool all = true;
    for (int k : RA_ALL) all &= Opt(k);
    for (int k : RA_ALL) OptSet(k, !all);
    MenuSound(4);
}

static void RandHook() {
    static const u8 sound[] = { 0x8B, 0x44, 0x24, 0x08, 0x85, 0xC0 };
    if (!Detour(0x6A5FF0, sound, 6, (void*)hAirShot, (void**)&oAirShot)) Log("randomiser: code differs");
    void **setup = (void**)0x7A4880, **text = (void**)0x7A4868, **click = (void**)0x7A4870, **focus = (void**)0x7A4894;
    if ((u32)*setup != 0x68AC20 || (u32)*text != 0x68AC70 || (u32)*click != 0x68AD10 || (u32)*focus != 0x6F7400) {
        Log("randomiser: the list of missions looks different");
        return;
    }
    oListSetup = (ListSetup_t)PatchSlot(setup, (void*)hListSetup);
    oListText = (ListText_t)PatchSlot(text, (void*)hListText);
    oListClick = (ListClick_t)PatchSlot(click, (void*)hListClick);
    PatchSlot(focus, (void*)hListRow);
}
