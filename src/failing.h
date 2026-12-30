// A mission fails, is completed, somebody dies: what of it is let through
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
    void* sys = Sys();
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
    if (RandFails(why)) {
        *(float*)((u8*)t + 0x30) = 0;
        return;
    }
    FallenNew();
    g_failPage = 0;
    g_failDead = why && Readable(why, 8) && strstr(why, "HitmanDied");
    g_failNext = g_n > 1 && g_failDead;
    g_failOpens = true;  // also for one player and for other reasons: the page has to be known (FailedUp)
    oFail(t, 0, why);
    g_failNext = g_failOpens = false;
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
    if (g_n > 1 && g_mapOf && why && Readable(why, 1)) {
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
    if (RandOn()) {
        Log("randomiser: the mission would have been completed");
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
    if (RandOn()) {
        Log("randomiser: the mission's money is not counted");
        if (RandDone() && !RandResults(t, [](void* level) { oDone2(level, 0); })) RandNext();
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
