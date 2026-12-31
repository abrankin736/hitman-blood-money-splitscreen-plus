// Once a frame: makes the players, then gives every small part its turn.

static void KindsFrame();  // kinds.h
static void AnyFrame();  // anysound.h
static void FxFrame();  // effects.h
static void GateLate();  // near.h
static void BodyCheck(const char* when);  // leaving.h
static void LeftAfter();
static void RecStart();
static void SwapWatch(), SwapAtStart(), NameFrame(), MouseFrame(), AnimLine(), PointFrame(), CutFrame(), CutHook();

struct SubsKeep {
    u8* o;
    u8 was;
    SubsKeep(u8* osd, int v);

    ~SubsKeep() {
        if (o) o[0x13] = was;
    }
};

static void FindSaved(), LoadOver(), SaveBack(), MinesBack(int slot), TestDiffer(), Finish(), Hunt(), Mob(), Stage(), Tour(),
    FarCheck(), PipTest(), Sweep(), Shield(), Play(), ExitsShow(), EarsLine(), StatsStart(int players);
static void WornFrame(), CheatFrame(), KitTools(), ZombieFrame(), BriefFrame(), MainFrame(), SheetFrame(int, int),
    WindowsFrame(int, int), BribesFrame(int, int), GearItems(), GearFrame(), SmithFrame();
static bool g_cheated;  // a cheat was on in this mission: it does not replace the best result (cheats.h, fixes.h)
static void RandLevel(int from), RandFrame();  // randomiser.h
static void GuardLine(), HitchFrame(), WackyStart(), WackyFrame();
static void WarnLine();
static void NotPaused();  // bodies.h
static void PoolLine(const char* when);

static void PeopleFine();  // lod.h

// Requiem: on the table 47 loses half a hundredth of his life in every frame (guide: ZHM3LevelControlM13::FrameUpdate; PC
// 0x6C960F,
// "fmul [0x7AF714]"), so at 60 frames a second twice as much as at the 30 of the consoles, and with 144 no hand is fast enough
// (run rq2: four shakes a second end at 130 of 190). Now it is as much as with 30, however many there are. tabledrain=0: as
// before
static int GameRate();  // timing.h

static void TableDrain() {
    static float keeps = 0.995f;
    static int state;
    static LARGE_INTEGER last;
    LARGE_INTEGER q, f;
    QueryPerformanceCounter(&q), QueryPerformanceFrequency(&f);
    const float dt = min(0.1f, (float)((double)(q.QuadPart - last.QuadPart) / f.QuadPart));
    last = q;
    if (!state) {
        state = -1;
        u32* at = (u32*)0x6C9611;
        DWORD old;
        if (Ini("tabledrain", 1) && *(unsigned short*)0x6C960F == 0x0DD8 && *at == 0x7AF714 &&
            VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) {
            *at = (u32)&keeps;
            VirtualProtect(at, 4, old, &old);
            FlushInstructionCache(GetCurrentProcess(), at, 4);
            state = 1;
        }
        Log("requiem: life drains by time %s", state > 0 ? "ready" : "not possible or switched off");
    }
    // Part of "Game timing" (Bug fixes): "Original" loses it by frames again. With "Like 60 fps" as with 30 too: at 60 the bar
    // cannot be filled with a stick
    if (state > 0) keeps = GameRate() ? powf(0.995f, dt * 30) : 0.995f;
}

// Requiem: who plays alone is set up while he still lies. Without that his controller and the colours of his suit did nothing
// (report 296)
static bool LayAlone() {
    static const bool on = Ini("layalone", 1) != 0;
    return on && g_want == 1;
}

static void __fastcall hRenderFrame(void* t, void* e) {
    PeopleFine();
    TableDrain();
    // Counted in frames alone, a PC with 144 frames a second would make the others after 0.4 s instead of 1 s; everything was
    // tested with 1 s. So the time has to have passed as well.
    if (g_spawnAt && g_alive >= g_spawnAt && GetTickCount() - g_aliveAt >= (DWORD)g_spawnAt * 1000 / 60) {
        u8* g = GameData();
        u8* now = g ? *(u8**)(g + 0xA40) : 0;
        static bool lay;
        bool lies = now && Readable(now, 4) && WordAt(now) == VT_HITMAN && State(now) == 24;
        if (lies != lay) {
            lay = lies;
            Log(lies ? "player 1 lies on the table, the others wait" : "player 1 is up");
        }
        if ((!lies || Waking(now) || LayAlone()) && now && Readable(now, 4) && WordAt(now) == VT_HITMAN) {
            g_spawnAt = 0;
            P[1].geom = now;
            // also when he plays alone: whose gun it is, who fired, are asked by that number (report 158)
            P[1].ref = IdOf(*(u8**)(now + 4));
            g_n = 1;
            MissionItems();
            LeftAfter();
            if (Ini("survey", 0)) Survey();
            if (int far_ = Ini("by", 0) ? 1 : Ini("me", 0)) MoveFirst(far_);
            for (int i = 2; i <= g_want && TrySpawn(i); i++) {}
            for (int i = 2; i <= g_n; i++) WakeStart(i);
            NotPaused();
            g_botStart = GetTickCount() - Ini("botskip", 0) * 1000;
            Log("%d of %d players in the level", g_n, g_want);
            PoolLine("with all players there");
            StatsStart(g_n);
            FindSaved();
            LoadOver();
            const int from = g_load;
            bool fresh = from < 0 || from >= 8;
            SaveBack();
            if (!fresh) MinesBack(from);
            if (fresh) __try {
                    KitTools();
                    GearItems();
                    WackyStart();
                } __except (1) { Log("random loadout: failed"); }
            RecStart();
            RandLevel(from);
        }
    }
    CheatFrame();
    GearFrame();
    WackyFrame();
    SmithFrame();
    ZombieFrame();
    BriefFrame();
    MainFrame();
    Extra(X_WINDOWS, WindowsFrame);
    Extra(X_RESULTS, BribesFrame);
    WornFrame();
    Extra(X_SHEETS, SheetFrame);
    HitchFrame();
    MemFrame();
    FxFrame();
    KindsFrame();
    AnyFrame();
    BundlesFrame();
    LeapFrame();
    StoodFrame();
    FallBack();
    GateLate();
    BodyCheck(0);
    NotorFrame();
    TimingFrame();
    SleepFrame();
    SwapWatch();
    SwapAtStart();
    NameFrame();
    MouseFrame();
    TestArm();
    TestGive();
    TestDiffer();
    Finish();
    Errand();
    Hunt();
    Mob();
    Stage();
    Tour();
    FarCheck();
    PipTest();
    Sweep();
    Shield();
    Play();
    ExitsShow();
    EarsLine();
    Gather();
    DyingFrame();
    CutFrame();
    ContractFrame();
    Extra(X_CONTRACT, [](int, int) { RandFrame(); });
    InvFrame();
    Extra(X_POINT, [](int, int) { PointFrame(); });
    TestOrders();
    for (int i = 2; i <= g_n; i++) Attachments(i);
    if (g_n > 1 && g_bot == 2) BotMeasure();
    static DWORD lt;
    if (g_n > 1 && GetTickCount() - lt > 1000) {
        lt = GetTickCount();
        PlayerLines();
        AnimLine();
        GuardLine();
        WarnLine();
    }
    oRenderFrame(t, e);
}
