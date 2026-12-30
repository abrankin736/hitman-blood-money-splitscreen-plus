// Randomiser, "Who people are" (wish of the owner, 30 December, report 197; approved "sounds good").
// How somebody behaves is his script (guide: ZScriptC, scripts of the level in Scriptcs/_gamerelease/Mxx.dll, table "Scripts").
// Every level has the plain civilian and the plain guard, and a guard is a civilian with more to him: the same data in the same
// place, then his own (guide: ALLLEVELS_GUARD_VARIABLES, and Alllevels_Guard_Imports reads what a civilian reads first). So where
// the game makes somebody's script (0x54CCE0 calls 0x548ED0 with the one the level names) the other one is made, and the level's
// data
// are read into it as before. Only people with the PLAIN script: the others have a part of their own to play.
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
    ScriptThread *newGuard[32], *guards[64];  // civilians made guards; the level's own plain guards
    int news, olds;
    bool armed, listed;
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

// A new guard gets the gun, the aim, the radio and the quarters of one of the level's own. Without quarters a guard has no gun
// and
// nothing to do, he only stands there (guide: Alllevels_Guard_root_enter; run kd3).
static void KindsArm() {
    if (g_kinds.armed || !g_kinds.news) return;
    for (int k = 0; k < g_kinds.olds; k++) {
        const ScriptThread* t = g_kinds.guards[k];
        const u32 gun = *(u32*)(t->vars + GUARD_GUN);
        if (!gun || !*(u32*)(t->vars + GUARD_QUARTERS)) continue;
        for (int n = 0; n < g_kinds.news; n++) {
            u8* v = g_kinds.newGuard[n]->vars;
            for (int at : { GUARD_OPTIONS, GUARD_RADIO, GUARD_QUARTERS, GUARD_GUN, GUARD_AIM })
                *(u32*)(v + at) = *(u32*)(t->vars + at);
        }
        Log("kinds: %d new guards get the gun '%s' of '%s'", g_kinds.news, GeomName(GeomOf(gun)), WhoIs(GeomOf(t->ref)));
        g_kinds.armed = true;
        return;
    }
}

static ScriptThread** __fastcall hScriptMake(u8* s, void* e, const Creator* c) {
    const ScriptMake_t make = (ScriptMake_t)0x548ED0;
    if (g_kinds.level != g_changes) {
        memset(&g_kinds, 0, sizeof g_kinds);
        g_kinds.level = g_changes;
    }
    const bool civil = !strcmp(c->name, KIND_CIVIL), guard = !strcmp(c->name, KIND_GUARD);
    (civil ? g_kinds.civil : guard ? g_kinds.guard : g_kinds.other)++;
    static const int log = Ini("kindlog", 0);
    static char test[40];
    static int read = -1;
    if (read < 0) {
        char p[MAX_PATH];
        sprintf_s(p, "%s\\splitscreen.ini", g_dir);
        read = GetPrivateProfileStringA("test", "kindtest", "", test, sizeof test, p);
    }
    ScriptThread** r = 0;
    KindsArm();  // the last one's data are read by now, before anybody has his first turn
    if (civil && read > 0 && g_kinds.news < 32) {
        const u32 ref = ((u32(__fastcall*)(void*, void*))0x4E50F0)(*(void**)(s + 0x24), 0);
        const char* who = WhoIs(GeomOf(ref));
        const Creator* g = strstr(who, test) ? KindNamed(c, KIND_GUARD) : 0;
        if (g && (g->size != GUARD_SIZE || c->size != CIVIL_SIZE)) {
            Log("kinds: the scripts have other sizes here (%x, %x)", c->size, g->size);
            g = 0;
        }
        if (g && (r = make(s, e, g)) != 0) {
            g_kinds.newGuard[g_kinds.news++] = *r;
            Log("kinds: '%s' is a guard from now on", who);
            return r;
        }
    }
    r = make(s, e, c);
    if (r && guard && g_kinds.olds < 64 && c->size == GUARD_SIZE) g_kinds.guards[g_kinds.olds++] = *r;
    if (r && log && (civil || guard)) Log("kinds: %s '%s'", c->name, WhoIs(GeomOf((*r)->ref)));
    return r;
}

static void KindsFrame() {
    if (g_kinds.listed || g_kinds.level != g_changes || !g_mission) return;
    g_kinds.listed = true;
    Log("kinds: %d plain civilians, %d plain guards, %d others with a part of their own", g_kinds.civil, g_kinds.guard,
        g_kinds.other);
    KindsArm();
    for (int k = 0; k < g_kinds.news; k++) Role(g_kinds.newGuard[k]->ref, 1);
}

static void KindsHook() {
    if (!PatchCall(0x54CCE0, 0x548ED0, hScriptMake)) Log("kinds: scripts are made in another way");
}
