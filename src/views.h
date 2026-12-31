// What is kept per player, how the screen is divided, size of the display.

// ---- camera record (ZRenderEntryCameraD3D): flags +0x30 (0x100 = drawing), 3x3 camera-to-world +0x48, position +0x6C, y is up
// ---- g_turn: the ZCAMERA whose transform is changed during the second pass
static int g_ab;
static float g_yaw;
static void* g_turn;
static float g_portXf[12];  // portrait.h: where the camera of that picture stands

// about world Y (up)
static void Turn(float* m) {
    float k[9];
    memcpy(k, m, sizeof k);
    float c = cosf(g_yaw), q = sinf(g_yaw);
    for (int i = 0; i < 3; i++) {
        m[i] = c * k[i] + q * k[6 + i];
        m[6 + i] = c * k[6 + i] - q * k[i];
    }
}

// Everything the mod keeps per player. Player 1 is the game's own 47; the others are copies of him.
struct Link {
    u8 *a, *geom;
};

// his 47, the group that is moved when he walks, his object id
struct Player {
    float zoomTurn;
    u8 offNet;
    u8 *geom, *grp;
    u32 ref;
    // own: he has his own camera. Its matrix (forwards, up, right), position and contents while it is not in use
    bool own;
    float xf[12];
    u8 cam[0x1000];
    Link links[8];
    int nLinks;
    u32 seen[2];
    int updates, huds;
    bool first;
    u8 scope[0x2C];
    u32 scopeOn;
    float scopeXf[12];  // the enlarged picture in the middle of some scopes (ScopeCopy)
    // viewing angle and near distance of his camera, and his scope / binocular / keyhole mask (MaskCopy)
    float lens[2];
    u32 frame[6];
    u8 mask[0x70];
    u8 box[92];  // his weapon box and crosshair while it is not his turn (BoxCopy)
    // the pipe, ladder, ledge or fence he is on, and the one before; what his stick says for the camera (SwitchTo)
    u32 guide[4];
    float zoneAt[3];
};

static Player P[MAXP + 1];
static int g_n, g_want;  // [1..g_n] are in the level; g_want: how many there should be
static int g_side;  // whose view is being drawn (0 = none)
static int OptNum(int k);  // options.h
// Two players: side by side (each sees the middle half of the picture's width) or, option "Top and bottom", one above the other
// (the middle half of its height). So little height leaves no room for 47 from head to foot, so the usual angle of 1.5 is made
// wider there (ours: 1.3 times as much to be seen; what somebody looks through, a scope for instance, keeps its own).
static bool g_two;
static bool Stacked();

static float FovBy(int who);  // camera.h

// who: whose view it is
static float Wider(float angle, int who) {
    static float k = Ini("stackwide", 130) / 100.0f;
    float by = FovBy(who) * (Stacked() && angle > 1.2f && angle < 2 ? k : 1);
    return by == 1 ? angle : min(2.6f, 2 * atanf(tanf(angle / 2) * by));
}

static int g_views = 1, g_pass;  // how many views this frame shows, and which one is being drawn now (0 = none)

static int IndexOf(void* geom) {
    for (int i = 1; i <= g_n; i++)
        if (P[i].geom == geom) return i;
    return 0;
}

struct Cam {
    u8* geom;
    u8* entry;
};

// film.h
static bool IsFilmCam(u8* geom), Watching(int v);
static int FilmOf();
// a scene for everybody is running; the player whose body plays in it (0: none noted)
static bool FilmAll();
static int g_filmAs;
static void FilmTurn(int who), FilmView(int side), FilmForget(), FilmHook(), LaserForget(), LaserHook(), LaserTurn(int i),
    AimTurn(int i);

// same walk as the game: views -> cameras that are switched on -> their draw record
static Cam MainCamera(u8* draw, bool log) {
    Cam best = { 0, 0 };
    u32 n = *(u32*)(draw + 0x88);
    for (u32 i = 0; i < n && i < 32; i++) {
        u8* v = *(u8**)(draw + 0x8C + i * 4);
        u32 g = *(u32*)(v + 0x60);
        for (u32 j = 0; j < g && j < 16; j++) {
            u8* geom = *(u8**)(v + 0x64 + j * 4);
            typedef bool(__fastcall * On)(void*, void*);
            if (!(*(On**)geom)[0x220 / 4](geom, 0)) continue;
            u32 id = *(unsigned short*)(*(u8**)(geom + 4) + 0x58);
            u8* en = id ? *(u8**)(draw + 0x7F70 + id * 4) : 0;
            if (!en) continue;
            if (log) {
                float* q = (float*)(en + 0x6C);
                Log("  camera view %lu.%lu %p %s record %p pos %.0f %.0f %.0f fov %.2f flags %x", i, j, geom, ClassName(geom), en,
                    q[0], q[1], q[2], *(float*)(en + 0xA4), *(u32*)(en + 0x30));
            }
            if (!best.geom && !IsFilmCam(geom)) {
                best.geom = geom;
                best.entry = en;
            }
        }
    }
    return best;
}

// Size of the display. The game lays it out in dots, so at 2560x1440 it is tiny. Every piece is made bigger where it is handed to
// the draw buffer (hSprites). The menus are made for 1024x768 and only moved to the middle of a bigger screen; they go the same
// way.
// a mission's level is loaded, not the main menu
static void NotorFrame(), TimingFrame(), SleepFrame(), SleepForget();
static bool MenuUp(), HudLow(int v), HudTop(int v), Gone(int i), OthersLive(int but), PatchCall(u32 at, u32 want, void* to);
static int& FilmCount();
static bool g_mission;

// options: 0 the game's own size, 1 fits the screen, 2 and 3 larger still (wish of the players)
static float FitScale() {
    int* s = (int*)(Sys() + 0x84);
    return max(1.0f, min(s[0] / 1024.0f, s[1] / 768.0f));
}

static int SizeOf(bool hud);

// menus; display while playing
static float Larger(bool hud) {
    int k = SizeOf(hud);
    return k == 3 ? (hud ? 1.5f : 1.4f) : k == 2 ? (hud ? 1.25f : 1.2f) : 1;
}

static bool ResultsLarge();  // results.h: the pages after a mission
static float ResultsScale();
static bool BriefOn();  // brief.h: the briefing fills the screen
static float BriefScale();
static bool LoadoutOn();
static float LoadoutScale();

static char g_scene[80];  // the level, as the game names it: "M04\\M04_main"

// The same level comes with and without capitals ("HitmanBloodMoney", after our own saving "hitmanbloodmoney")
static bool SceneIs(const char* part) {
    const size_t n = strlen(part);
    for (const char* s = g_scene; *s; s++)
        if (!_strnicmp(s, part, n)) return true;
    return false;
}

static float UiScale() {
    // the newspaper: its line at the lower left edge would slide out of the picture (run res10)
    if (size_t n = strlen(g_scene))
        if (n > 5 && !_stricmp(g_scene + n - 5, "_News")) return 1;
    return BriefOn()        ? BriefScale()
           : LoadoutOn()    ? LoadoutScale()
           : ResultsLarge() ? ResultsScale()
           : SizeOf(false)  ? FitScale() * Larger(false)
                            : 1;
}

static float HudScale() { return SizeOf(true) ? FitScale() * Larger(true) : 1; }

// 0x4E5E70: camera->GetWorldTransform(float rot[9], float pos[3]); body is "ecx = [ecx+4]; jmp 0x4335B0"

// the game's own walk, which crashes (0x4B0267) on a camera that is on but has no draw record yet
static bool CamerasReady(u8* draw) {
    u32 n = *(u32*)(draw + 0x88);
    for (u32 i = 0; i < n && i < 32; i++) {
        u8* v = *(u8**)(draw + 0x8C + i * 4);
        u32 g = *(u32*)(v + 0x60);
        for (u32 j = 0; j < g && j < 16; j++) {
            u8* geom = *(u8**)(v + 0x64 + j * 4);
            typedef bool(__fastcall * On)(void*, void*);
            if (!(*(On**)geom)[0x220 / 4](geom, 0)) continue;
            u32 id = *(unsigned short*)(*(u8**)(geom + 4) + 0x58);
            if (!id || !*(u8**)(draw + 0x7F70 + id * 4)) return false;
        }
    }
    return true;
}

static void __fastcall hGetXf(void* geom, void* e, float* m, float* pos) {
    GetXf(geom, m, pos);
    if (g_portCam && geom == g_portCam) {
        const u32 by = (u32)_ReturnAddress();
        static u32 seen[16];
        static int n;
        static const u32 only = Ini("portby", 0);
        bool old = false;
        for (int k = 0; k < n; k++) old |= seen[k] == by;
        if (!old && n < 16) seen[n++] = by, Log("portrait: camera asked by %lx", by);
        if (!only || only == by) memcpy(m, g_portXf, 36), memcpy(pos, g_portXf + 9, 12);
        return;
    }
    if (geom == g_turn) {
        if (P[g_side].own) {
            memcpy(m, P[g_side].xf, 36);
            memcpy(pos, P[g_side].xf + 9, 12);
        } else
            Turn(m);
    }
}

static bool HookGetXf() {
    static const u8 want[] = { 0x8B, 0x49, 0x04, 0xE9 };
    u8* f = (u8*)0x4E5E70;
    if (memcmp(f, want, 4)) return false;
    DWORD o;
    VirtualProtect(f, 8, PAGE_EXECUTE_READWRITE, &o);
    f[0] = 0xE9;
    *(u32*)(f + 1) = (u32)hGetXf - (u32)f - 5;
    VirtualProtect(f, 8, o, &o);
    FlushInstructionCache(GetCurrentProcess(), f, 8);
    return true;
}
