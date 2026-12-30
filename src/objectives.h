// Randomiser: the game's own list of objectives (pause menu, briefing, results) names the drawn targets (report 194; before, it
// still said the original ones, and the mission's scripts ticked those off). The list is texts by name, "/M05/MissionObjectives/
// 2/Objective" and so on, and one bit each for hidden and done (guide: ZHM3BriefingControl; here at GameData()+0x68F8, +0x71 and
// +0x72). So for the mission of a run our texts are given instead, and the scripts' ticks go into a mask of their own, which the
// scripts get back when they ask: for them nothing changes.
static bool g_objOurs;  // the tick is from us
static char g_objPicture[24] = "%sPicture";  // the photograph on the page of details

static bool ObjOn() { return RandOn() && g_ra.state != RA_DONE && (g_ra.drawn ? g_ra.want : OptNum(O_RTARGETS)) > 0; }

static int ObjCount() { return (g_ra.drawn && g_ra.n ? g_ra.n : 1) + 1; }  // the last one: the way out

static const char* ObjField(const char* path, int* n) {  // "Objective", "Type", ... of an objective of this mission, else 0
    if (!path || !ObjOn()) return 0;
    if (*path == '/') path++;
    const char* key = ((const char*(__fastcall*)(void*, void*))0x6AF6B0)(GameData() + 0xA58, 0);  // the mission the profile is in
    if (!key || !*key) return 0;
    const size_t l = strlen(key);
    if (_strnicmp(path, key, l) || _strnicmp(path + l, "/MissionObjectives/", 19)) return 0;
    path += l + 19;
    if (!_strnicmp(path, "Hints", 5)) return 0;
    *n = atoi(path);  // 0: one with a name, M04
    const char* f = strchr(path, '/');
    return f ? f + 1 : 0;
}

static bool ObjText(const char* path, const char** to) {  // false: not one of these; *to 0: there is none
    static char t[8][300];
    static int at;
    int n;
    const char* f = ObjField(path, &n);
    if (!f) return false;
    *to = 0;
    if (n < 1 || n > ObjCount()) return true;
    char(&o)[300] = t[at = (at + 1) % 8];
    const bool out = n == ObjCount(), known = g_ra.drawn && g_ra.n;
    const auto& who = g_ra.t[out || !known ? 0 : n - 1];
    *o = 0;
    if (!_stricmp(f, "Type"))
        strcpy_s(o, out ? "E" : "T");
    else if (!_stricmp(f, "Objective"))
        out ? strcpy_s(o, "Escape") : known ? sprintf_s(o, "Kill %s", who.name) : strcpy_s(o, "Kill the drawn targets");
    else if (!_stricmp(f, "WhoOrWhat"))
        strcpy_s(o, out ? "Reach the exit" : known ? who.name : "Drawn targets");
    else if (!_stricmp(f, "ObjectiveDetail")) {
        if (out)
            strcpy_s(o, "When all targets are dead, reach an exit of the mission.");
        else if (!known)
            strcpy_s(o, "Drawn by lot when the mission begins.");
        else
            sprintf_s(o, *who.clothes ? "Drawn by lot, run %lu. Clothes: %s." : "Drawn by lot, run %lu.", g_ra.number,
                      who.clothes);
    } else
        return true;
    *to = o;
    return true;
}

typedef bool(__fastcall* HasText_t)(void*, void*, const char*);
typedef const char*(__fastcall* GetText_t)(void*, void*, const char*, const char*);
static HasText_t oHasText;
static GetText_t oGetText;

static bool __fastcall hHasText(void* t, void* e, const char* path) {
    const char* to;
    return ObjText(path, &to) ? to != 0 : oHasText(t, 0, path);
}

static const char* __fastcall hGetText(void* t, void* e, const char* dir, const char* name) {
    const char* to;
    if ((!dir || !*dir) && ObjText(name, &to)) return to ? to : "";
    return oGetText(t, 0, dir, name);
}

typedef void(__fastcall* ObjTick_t)(u8*, void*, int, bool);
typedef void(__fastcall* ObjSet_t)(u8*, void*, int);
static ObjTick_t oObjTick;
static ObjSet_t oObjBack, oObjHide, oObjShow;

static void __fastcall hObjTick(u8* t, void* e, int n, bool mark) {
    if (!ObjOn() || g_objOurs) return oObjTick(t, 0, n, mark);
    g_objStory |= 1 << (n - 1);
    Log("randomiser: the mission ticks off its objective %d, that does not count here", n);
}

static void __fastcall hObjBack(u8* t, void* e, int n) {
    if (!ObjOn()) return oObjBack(t, 0, n);
    g_objStory &= ~(1 << (n - 1));
}

static void __fastcall hObjHide(u8* t, void* e, int n) {
    if (!ObjOn()) oObjHide(t, 0, n);
}

static void __fastcall hObjShow(u8* t, void* e, int n) {
    if (!ObjOn()) oObjShow(t, 0, n);
}

static bool __fastcall hObjDone(u8* t, void* e, int n) {  // a script asks (0x6ABC2C)
    if (ObjOn()) return n >= 1 && n <= 8 && g_objStory >> (n - 1) & 1;
    return ((bool(__fastcall*)(u8*, void*, int))0x6CE7A0)(t, 0, n);
}

static void ObjFrame() {  // RandFrame: the ticks go with the dead
    u8* c = GameData() ? GameData() + 0x68F8 : 0;
    if (!oGetText && oObjTick && RandOn() && Engine() && Locale())  // the texts are there only after the start
        oGetText = (GetText_t)PatchSlot(*(void***)Locale(), (void*)hGetText);
    strcpy_s(g_objPicture, ObjOn() ? "%sNoPicture" : "%sPicture");
    // not in the main menu after leaving a run: there the tick has no mission to go to (report 265, fault at 0x6608A0)
    if (!c || !g_mission || !ObjOn() || !g_ra.drawn || (g_ra.state != RA_HUNT && g_ra.state != RA_ESCAPE)) return;
    u8 want = 0;
    for (int k = 0; k < g_ra.n; k++) want |= g_ra.t[k].dead << k;
    c[0x71] = 0;
    if (c[0x72] == want) return;
    c[0x72] &= want;
    g_objOurs = true;
    for (int k = 0; k < g_ra.n; k++)
        if ((want & ~c[0x72]) >> k & 1) oObjTick(c, 0, k + 1, true);
    g_objOurs = false;
    c[0x72] = want;
    Log("randomiser: objectives done now: %x of %x", want, (1 << g_ra.n) - 1);
}

static void ObjHook() {
    static const int on = Ini("ownobjectives", 1);
    if (!on) return;
    static const u8 has[] = { 0x8B, 0x41, 0x04, 0x85, 0xC0 }, set[] = { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C };
    bool ok = Detour(0x465140, has, 5, (void*)hHasText, (void**)&oHasText);
    ok = ok && Detour(0x6CE7F0, set, 6, (void*)hObjTick, (void**)&oObjTick) &&
         Detour(0x6CE850, set, 6, (void*)hObjBack, (void**)&oObjBack) &&
         Detour(0x6CE8A0, set, 6, (void*)hObjHide, (void**)&oObjHide) &&
         Detour(0x6CE8E0, set, 6, (void*)hObjShow, (void**)&oObjShow);
    DWORD o;
    if (*(u8*)0x6ABC2C == 0xE9) {  // a jump, not a call
        VirtualProtect((void*)0x6ABC2C, 5, PAGE_EXECUTE_READWRITE, &o);
        *(int*)0x6ABC2D = (int)hObjDone - 0x6ABC31;
        VirtualProtect((void*)0x6ABC2C, 5, o, &o);
    } else
        ok = false;
    if (*(u32*)0x686E40 == 0x7A350C) {
        VirtualProtect((void*)0x686E40, 4, PAGE_EXECUTE_READWRITE, &o);
        *(u32*)0x686E40 = (u32)g_objPicture;
        VirtualProtect((void*)0x686E40, 4, o, &o);
    } else
        ok = false;
    Log("randomiser: list of objectives: %s", ok ? "ready" : "code differs");
}
