// Randomiser, "Who people are" (wish of the owner, 30 December, report 197; approved "sounds good").
// How somebody behaves is his script (guide: ZScriptC, scripts of the level in Scriptcs/_gamerelease/Mxx.dll, table "Scripts").
// Every level has the plain civilian and the plain guard, and a guard is a civilian with more to him: the same data in the same
// place, then his own (guide: ALLLEVELS_GUARD_VARIABLES, and Alllevels_Guard_Imports reads what a civilian reads first). So where
// the game makes somebody's script (0x54CCE0 calls 0x548ED0 with the one the level names) the other one is made, and the level's
// data are read into it as before. Only people with the PLAIN script: the others have a part of their own to play.
static const char KIND_CIVIL[] = "Alllevels_Civilian", KIND_GUARD[] = "Alllevels_Guard";

struct Creator {  // guide: SCRIPTCREATOR
    const char* name;
    int size, stateSize;
    void* state;
    Creator* parent;
};

struct ScriptThread {  // guide: ScriptState, its first fields
    u8* vars;
    const Creator* kind;
    u32 ref;
};

// a guard's own data, after 0x290 of a civilian's; the sizes are compared before anything is touched
enum {
    GUARD_SIZE = 0x2DC, CIVIL_SIZE = 0x290, GUARD_OPTIONS = 0x290, GUARD_RADIO = 0x294, GUARD_QUARTERS = 0x2B8, GUARD_GUN = 0x2BC,
    GUARD_AIM = 0x2D8
};

typedef ScriptThread**(__fastcall* ScriptMake_t)(u8*, void*, const Creator*);

static struct {
    LONG level;
    int civil, guard, other;
    ScriptThread *newGuard[64], *newCivil[64], *guards[96];  // civilians made guards, guards made civilians, guards that stay
    int news, civils, olds;
    bool listed;
} g_kinds;

static const Creator* KindNamed(const Creator* one, const char* name) {  // in the same level's scripts as this one
    HMODULE m = 0;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)one,
                            &m) ||
        !m)
        return 0;
    const Creator* const* all = (const Creator* const*)GetProcAddress(m, "Scripts");
    for (int k = 1; all && k < 400 && Readable(all + k, 4) && all[k]; k++)
        if (Readable(all[k], 0x38) && !_stricmp(all[k]->name, name)) return all[k];
    return 0;
}

// A new guard gets the gun, the aim, the radio and the quarters of the level's own guard who is nearest. Without quarters a guard
// has no gun and nothing to do, he only stands there (guide: Alllevels_Guard_root_enter; run kd3).
// It has to be there before his first turn; the first frame is too late (kd5). So it is done with every script that is made after
// him, always anew, because a nearer guard may still come.
static void KindsArm(bool last) {
    int armed = 0;
    for (int n = 0; n < g_kinds.news; n++) {
        ScriptThread* t = g_kinds.newGuard[n];
        const ScriptThread* from = 0;
        float at[3], p[3], best = 1e12f;
        WorldPos(GeomOf(t->ref), at);
        for (int k = 0; k < g_kinds.olds; k++) {
            const ScriptThread* o = g_kinds.guards[k];
            if (!*(u32*)(o->vars + GUARD_GUN) || !*(u32*)(o->vars + GUARD_QUARTERS)) continue;
            WorldPos(GeomOf(o->ref), p);
            // the height counts more: the same floor first
            const float d =
                (p[0] - at[0]) * (p[0] - at[0]) + 9 * (p[1] - at[1]) * (p[1] - at[1]) + (p[2] - at[2]) * (p[2] - at[2]);
            if (d < best) best = d, from = o;
        }
        if (!from) continue;
        if (!last) {  // later he works with them himself
            memset(t->vars + CIVIL_SIZE, 0, GUARD_SIZE - CIVIL_SIZE);  // may hold data of the script he had
            for (int k : { GUARD_OPTIONS, GUARD_RADIO, GUARD_QUARTERS, GUARD_GUN, GUARD_AIM })
                *(u32*)(t->vars + k) = *(u32*)(from->vars + k);
        }
        armed++;
        if (!last) continue;
        if (n < 12)
            Log("kinds: '%s' gets the gun '%s' and the quarters of '%s'", WhoIs(GeomOf(t->ref)),
                GeomName(GeomOf(*(u32*)(from->vars + GUARD_GUN))), WhoIs(GeomOf(from->ref)));
        const int role = *(int*)(GeomOf(from->ref) + 0x900);
        Role(t->ref, role == 5 ? 5 : 1);
    }
    if (last && g_kinds.news) Log("kinds: %d of %d new guards are armed", armed, g_kinds.news);
}

// Missions with crowds of their own: scripts that many simple people share (counted in runs kcM03 to kcM12). Everybody else
// with a script of the mission has a part to play and stays.
static const char* const CROWD[] = { "M03_M03_Baseworker", "M03_M03_Operatourist", "M06_M06_Socializingtourist",
                                     "M09_M09_Civilian",   "M11_M11_Baseguest",    "M12_M12_Officebase" };
static const char* const WATCH[] = { "M05_M05_Guard", "M06_M06_Policeman", "M09_M09_Guard", "M12_M12_Guardbase",
                                     "M12_M12_Marinebase" };

static int KindOf(const Creator* c) {  // 0 a part of his own, 1 civilian, 2 guard, 3 a guard with a part of his own
    if (!strcmp(c->name, KIND_CIVIL)) return 1;
    if (!strcmp(c->name, KIND_GUARD)) return 2;
    for (const char* n : CROWD)
        if (!strcmp(c->name, n)) return 1;
    for (const char* n : WATCH)
        if (!strcmp(c->name, n)) return 2;
    for (const Creator* p = c->parent; p; p = p->parent)
        if (!strcmp(p->name, KIND_GUARD)) return 3;
    return 0;
}

static bool KindStays(const char* who) {  // searches people, opens a gate, watches a detector: the mission needs him as he is
    static const char* const NEEDED[] = { "Frisk", "Detector", "Checkpoint", "Gate", "Entry", "Entrance", "Reception" };
    for (const char* n : NEEDED)
        if (strstr(who, n)) return true;
    return false;
}

// Every fifth civilian but eight at most, every fourth guard: by the number of the run and his own, so it is the same people
// however often it is asked
static bool KindSwaps(u32 ref, const char* who, bool guard) {
    static char test[40];
    static int read = -1;
    if (read < 0) {
        char p[MAX_PATH];
        sprintf_s(p, "%s\\splitscreen.ini", g_dir);
        read = GetPrivateProfileStringA("test", "kindtest", "", test, sizeof test, p);
    }
    if (read > 0) return strstr(who, test) != 0;
    if (!RandBox(O_RKINDS) || KindStays(who)) return false;
    const u32 h = (RandRun() * 31337 + ref) * 2654435761u >> 16;
    return h % (guard ? 4 : 5) == 0 && (guard || g_kinds.news < 8);
}

static ScriptThread** __fastcall hScriptMake(u8* s, void* e, const Creator* c) {
    const ScriptMake_t make = (ScriptMake_t)0x548ED0;
    if (g_kinds.level != g_changes) {
        memset(&g_kinds, 0, sizeof g_kinds);
        g_kinds.level = g_changes;
    }
    static const int log = Ini("kindlog", 0);
    if (g_kinds.news) KindsArm(false);
    const int kind = KindOf(c);
    const bool civil = kind == 1, guard = kind == 2;
    (civil ? g_kinds.civil : guard ? g_kinds.guard : g_kinds.other)++;
    const u32 ref = kind ? RefOf(*(void**)(s + 0x24)) : 0;
    const char* who = kind ? WhoIs(GeomOf(ref)) : "";
    if (log && kind) Log("kinds: %s '%s'", c->name, who);
    if ((civil && g_kinds.news < 64) || (guard && g_kinds.civils < 64)) {
        const Creator* to = KindSwaps(ref, who, guard) ? KindNamed(c, civil ? KIND_GUARD : KIND_CIVIL) : 0;
        if (to && to->size != (civil ? GUARD_SIZE : CIVIL_SIZE)) {
            Log("kinds: the script has another size here (%x)", to->size);
            to = 0;
        }
        if (to) {
            // the level's data are read with the script it names, so there has to be room for those too
            u32 roomy[0x38 / 4];
            memcpy(roomy, to, sizeof roomy);
            ((Creator*)roomy)->size = max(c->size, (int)GUARD_SIZE);
            if (ScriptThread** r = make(s, e, (const Creator*)roomy)) {
                (*r)->kind = to;
                if (civil)
                    g_kinds.newGuard[g_kinds.news++] = *r;
                else
                    g_kinds.newCivil[g_kinds.civils++] = *r;
                Log("kinds: '%s' (%s) is a %s from now on", who, c->name, civil ? "guard" : "civilian");
                return r;
            }
        }
    }
    ScriptThread** r = make(s, e, c);
    if (r && kind >= 2 && g_kinds.olds < 96 && c->size >= GUARD_SIZE) g_kinds.guards[g_kinds.olds++] = *r;
    return r;
}

static void KindsFrame() {
    if (g_kinds.listed || g_kinds.level != g_changes || !g_mission) return;
    g_kinds.listed = true;
    Log("kinds: %d civilians, %d guards, %d others with a part of their own; %d are guards now, %d civilians", g_kinds.civil,
        g_kinds.guard, g_kinds.other, g_kinds.news, g_kinds.civils);
    KindsArm(true);
    for (int k = 0; k < g_kinds.civils; k++) Role(g_kinds.newCivil[k]->ref, 0);
}

static void KindsHook() {
    if (!PatchCall(0x54CCE0, 0x548ED0, hScriptMake)) Log("kinds: scripts are made in another way");
}
