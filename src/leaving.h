// The level ends: letting go of everybody.

// ---- the level ends: let go of every 47 before the game deletes them ----
// menus per player: who has his own copy, and whose is in the game's objects now
extern int g_uiOf;
static bool g_uiMade[MAXP + 1];
static bool Paused();  // this frame shows several views
static void ClothForget(), BundlesForget(), FilmEnd();
static void *g_inHand[MAXP + 1], *g_hadLast[MAXP + 1];  // what each has in his hand, and had last
static DWORD g_handAt[MAXP + 1];  // since when
static void ContractFrame(), ContractHit(u8* who, u32* d);
static bool ContractOn(), PlayersHurt();
static void MapClose();
static void ZonesForget(), LiftsForget();
static void BombsForget(), OldRefsForget();  // the second: saves.h
static void BloodForget();
static void GoalsOnMap(int side);
static void SharpFrame();
static void EarsForget();
static void LightsForget();
static void MeshForget();
static void UiSwap(int who);
static void RecKeep();
static void ForgetAll();
static void PoolLine(const char* when);
static void PoolFirst();
static void LeftBefore(), LeftCopy(), LeftAfter();

// The inside of a 47 where an ordinary person keeps his last hit is a list of 61 texts (+0x854, 12 bytes each, the first word is
// memory that is given back when he goes: PC 0x6005B5, 0x4635C0). Whatever takes a 47 for an ordinary person and writes there
// ends the game only when the level does (report 133). So the list is looked at once a second and before he goes: an entry that
// is no memory is written down, with what lies there, and emptied. A few bytes stay behind, nothing falls over. bodycheck=0:
// off.
static void BodyCheck(const char* when) {
    static int on = Ini("bodycheck", 1);
    static DWORD at;
    if (!on || (!when && GetTickCount() - at < 1000)) return;
    at = GetTickCount();
    for (int i = 1; i <= g_n; i++) {
        u8* g = P[i].geom;
        if (!g || !Readable(g + 0x854, 61 * 12)) continue;
        for (int k = 0; k < 61; k++) {
            u32* t = (u32*)(g + 0x854 + k * 12);
            if (!*t || (!(*t & 3) && *t > 0x10000 && Readable((u8*)*t - 8, 12))) continue;
            static int said;
            if (said++ < 40)
                Log("BODY: something wrote into player %d at +%x: %08lx %08lx %08lx (%.1f %.1f %.1f), found %s; taken out", i,
                    0x854 + k * 12, t[0], t[1], t[2], *(float*)t, *(float*)(t + 1), *(float*)(t + 2),
                    when ? when : "during play");
            t[0] = t[1] = t[2] = 0;
        }
    }
}

static void PurseLeave();  // purse.h

static void LetGo(const char* why) {
    BodyCheck("when the level ends");
    FilmEnd();
    LeftBefore();
    PoolLine("when the level is left");
    PoolFirst();
    Log("%s: letting go of %d players", why, g_n);
    PurseLeave();
    if (g_n) CountFor(0, 0);
    RecKeep();
    if (g_uiOf != 1) UiSwap(1);
    if (g_player != 1) SwitchTo(1);
    g_base = 1;
    g_invOpen = false;
    MapClose();
    ZonesForget();
    LiftsForget();
    BombsForget();
    OldRefsForget();
    BloodForget();
    EarsForget();
    LightsForget();
    MeshForget();
    ClothForget();
    BundlesForget();
    memset(g_inHand, 0, sizeof g_inHand);
    memset(g_hadLast, 0, sizeof g_hadLast);
    memset(P, 0, sizeof P);
    for (auto& p : P) p.seen[0] = p.seen[1] = 99;
    g_n = 0;
    g_new = g_cam = 0;
    g_camOf = 1;
    g_two = false;
    g_turn = 0;
    g_nLinks = 0;
    g_side = 0;
    FilmForget();
    LaserForget();
    g_alive = 0;
    memset(g_uiMade, 0, sizeof g_uiMade);
    g_uiMade[1] = true;
    g_uiOf = 1;
    ForgetAll();
    LeftCopy();
    g_spawnAt = SpawnAfter();
}

// ZEngineDataBase slot 0x98 (ControlSceneChange), every frame; +0x24 = scene: [0] change wanted, [1] loaded, [2..] name
typedef void(__fastcall* Void1_t)(void*, void*);
static Void1_t oSceneChange;

// the page can change the number at any time; it counts from the next start of a level
static void PlayersWant() {
    int n = max(1, min(MAXP, OptNum(O_PLAYERS)));
    if (n != g_want) {
        Log("players wanted: %d instead of %d", n, g_want);
        g_want = n;
    }
    PadsWant();
}

// test (instead=M04): the first mission chosen in the menu is that one, so that the whole way through results, newspaper and the
// next mission can be tried with it
static void InsteadOf(char* name) {
    static char to[8];
    static int state;
    if (!state) {
        state = 1;
        char f[MAX_PATH];
        sprintf_s(f, "%s\\splitscreen.ini", g_dir);
        GetPrivateProfileStringA("test", "instead", "", to, sizeof to, f);
        if (to[0] != 'M' || strlen(to) != 3) state = 2;
    }
    if (state == 1 && !_strnicmp(name, "M01\\M01_MAIN", 12)) {
        state = 2;
        memcpy(name, to, 3);
        memcpy(name + 4, to, 3);
        Log("test: %s instead of mission 1", to);
    }
}

static void PremissionAhead(const char* scene);  // brief.h
static void RandScene(char* name);  // randomiser.h

// briefing and weapons before a mission, results and newspaper after it are menus
static void __fastcall hSceneChange(void* t, void* e) {
    u8* sc = *(u8**)((u8*)t + 0x24);
    if (sc && sc[0]) {
        InsteadOf((char*)sc + 2);
        RandScene((char*)sc + 2);
        g_scene[0] = g_scene[1] = 1;
        strncpy_s(g_scene + 2, sizeof g_scene - 2, (char*)sc + 2, _TRUNCATE);
        const char* at = strstr((char*)sc + 2, "\\M");
        g_mission = at && at[2] >= '0' && at[2] <= '9';
        if (g_mission)
            for (const char* k = at; *k; k++)
                if (!_strnicmp(k, "premission", 10) || !_strnicmp(k, "postmission", 11) || !_strnicmp(k, "_News", 5))
                    g_mission = false;
        g_loading = true;
        g_changes++;
        PremissionAhead((char*)sc + 2);
        Log("level change: loaded %d, next '%.60s'", sc[1], (char*)sc + 2);
        if (sc[1]) MemLine("before the level is left");
        g_memDue = true;
        CrashAgain();
        LetGo("level change");
        PlayersWant();
    }
    oSceneChange(t, e);
}
