// People who are put to sleep (report 67: in A House of Cards everybody on the ground floor froze when one player went up). Three
// levels save work that way (guide: M02, M10 and M11 Levelcontrol, "pausescript" / "unpausescript"): a trigger stops everybody
// in a box (Actorcommunication__Sendeventtoactorsinbox2, PC 0x6A9B80 -> 0x654AA0) and wakes them later. M10:
// 'CasinoPauseTrigger' around the upper floors stops 'CasinoPause' when Hitman ENTERS it. For one player nobody is left to see
// it. A trigger counts the team as inside from the first
// who enters until the last has left (zones.h), so one player upstairs was enough. Now such a box sleeps only while every living
// player is inside that trigger, which is the original's rule asked of each. Boxes that are stopped when somebody LEAVES (M02,
// M11) were right already (nobody of the team is inside any more); there only a player who stands in the box himself keeps them
// awake. M11 also stops the crowd of "Hell" when somebody enters "Heaven" (0x6AB570 -> 0x6C5FC0): only while Hell itself is
// asleep. sleepers=0: as the original.
static const u32 MSG_SLEEP = 0x812, MSG_WAKE = 0x813;  // seen in M10
typedef void(__cdecl* BoxEvent_t)(u32, u32, void*);
static BoxEvent_t oBoxEvent = (BoxEvent_t)0x654AA0;
typedef void(__fastcall* Crowd_t)(void*, void*, u32);
static Crowd_t oCrowd = (Crowd_t)0x6C5FC0;

// trig: the trigger (its object) all players have to be in
static struct SleepBox {
    u32 ref, trig;
    bool want, is;
    char name[60];
} g_sleep[8], g_sleepKept[8][8];

static u32 g_woken;

static struct {
    bool want, is;
    u32 up;
} g_crowdOff, g_crowdKept[8];

static bool InBox(u8* g, int i, float more) {
    float p[3] = {};
    ((void(__fastcall*)(void*, void*, float*))0x4E5340)(P[i].geom, 0, p);
    ((void(__fastcall*)(void*, void*, float*))0x4E5DC0)(P[i].geom, 0, p);
    ((void(__fastcall*)(void*, void*, float*))0x4E5E00)(g, 0, p);
    return ((bool(__fastcall*)(void*, void*, float*, float))(*(u32**)g)[0x170 / 4])(g, 0, p, -more);
}

static u8* TriggerOf(u32 ref) {
    for (auto& z : g_zone)
        if (z.t && Readable(z.t, 0x28)) {
            u8* g = *(u8**)(z.t + 0x24);
            if (g && RefOf(g) == ref) return z.t;
        }
    return 0;
}

static bool SleepOn() { return g_n > 1; }

static void SleepForget() {
    memset(g_sleep, 0, sizeof g_sleep);
    g_woken = 0;
    memset(&g_crowdOff, 0, sizeof g_crowdOff);
}

static void SleepKeep(int slot) {
    memcpy(g_sleepKept[slot], g_sleep, sizeof g_sleep);
    g_crowdKept[slot] = g_crowdOff;
}

static void SleepStart(int slot) {
    if (slot < 0 || slot > 7) return;
    for (int k = 0; k < 8; k++) {
        auto& b = g_sleepKept[slot][k];
        u8* g = GeomOf(b.ref);
        if (!g || strcmp(GeomName(g), b.name)) continue;
        g_sleep[k] = b;
        Log("sleepers '%s': in the save %s", b.name, b.is ? "stopped" : "awake");
    }
    const auto& c = g_crowdKept[slot];
    void* lc = c.want || c.is ? *(void**)(GameData() + 0xA48) : 0;
    if (!lc || !GeomOf(c.up)) return;
    g_crowdOff = c;
    oCrowd(lc, 0, c.is);  // saying it once more does no harm (guide: ZGEOM::DisableClassCall)
    Log("sleepers: the crowd is %s in the save", c.is ? "stopped" : "moving");
}

static void SleepNow(SleepBox& b) {
    u8* g = GeomOf(b.ref);
    if (!g) {
        b.ref = 0;
        return;
    }
    int by = 0;
    if (b.want) {
        u8* t = b.trig ? TriggerOf(b.trig) : 0;
        for (int i = 1; i <= g_n && !by; i++)
            if (!Gone(i) && (t ? !InZone(t, P[i].geom) : InBox(g, i, 0))) by = i;
    }
    bool now = b.want && !by;
    if (now == b.is) return;
    b.is = now;
    Log("sleepers '%s': %s%s%c", b.name, now ? "stopped, no player is there" : "awake", by ? " for player " : "",
        by ? '0' + by : ' ');
    oBoxEvent(b.ref, now ? MSG_SLEEP : MSG_WAKE, 0);
}

static void CrowdNow() {
    bool off = g_crowdOff.want;
    for (auto& b : g_sleep)
        if (b.ref && b.ref != g_crowdOff.up && !b.is) off = false;
    if (off == g_crowdOff.is) return;
    g_crowdOff.is = off;
    Log("sleepers: the crowd %s", off ? "stops" : "moves");
    if (void* lc = *(void**)(GameData() + 0xA48)) oCrowd(lc, 0, off);
}

static void __cdecl hBoxEvent(u32 ref, u32 msg, void* data) {
    u8* g = GeomOf(ref);
    {
        static int said;
        if (said++ < 60)
            Log("sleepers: message %lx for '%s'%s%s", msg, g ? GeomName(g) : "-",
                g_trigNow ? g_trigIn ? ", somebody came into " : ", the last one left " : "",
                g_trigNow ? ZoneName(g_trigNow) : "");
    }
    if (msg == MSG_WAKE) g_woken = ref;
    if (!g || (msg != MSG_SLEEP && msg != MSG_WAKE)) {
        oBoxEvent(ref, msg, data);
        return;
    }
    SleepBox* b = 0;
    for (auto& x : g_sleep)
        if (x.ref == ref) b = &x;
    if (!b)
        for (auto& x : g_sleep)
            if (!x.ref) {
                b = &x;
                memset(b, 0, sizeof *b);
                b->ref = ref;
                strncpy_s(b->name, GeomName(g), _TRUNCATE);
                break;
            }
    if (!b) {
        oBoxEvent(ref, msg, data);
        return;
    }
    // the level's own messages at its start come before players 2-4 are there
    b->want = msg == MSG_SLEEP;
    if (b->want) b->trig = g_trigNow && g_trigIn ? RefOf(*(u8**)(g_trigNow + 0x24)) : 0;
    if (g_n < 2) {
        b->is = b->want;
        oBoxEvent(ref, msg, data);
        return;
    }
    if (!b->want && !b->is) oBoxEvent(ref, msg, data);
    SleepNow(*b);
    if (b->want && !b->is) Log("sleepers '%s': not everybody is away, they stay awake", b->name);
}

static void __fastcall hCrowd(void* lc, void* e, u32 off) {
    g_crowdOff.want = (off & 0xFF) != 0;
    if (!SleepOn()) {
        g_crowdOff.is = g_crowdOff.want, g_crowdOff.up = g_woken;
        oCrowd(lc, 0, off);
        return;
    }
    if (g_crowdOff.want)
        g_crowdOff.up = g_woken;
    else if (!g_crowdOff.is)
        oCrowd(lc, 0, 0);
    CrowdNow();
}

static void SleepFrame() {
    static DWORD at;
    DWORD now = GetTickCount();
    if (!SleepOn() || now - at < 200) return;
    at = now;
    for (auto& b : g_sleep)
        if (b.ref) SleepNow(b);
    if (g_crowdOff.want || g_crowdOff.is) CrowdNow();
}

static void SleepHook() {
    if (!PatchCall(0x6A9BB9, 0x654AA0, (void*)hBoxEvent)) Log("sleepers: the program looks different");
    if (!PatchCall(0x6AB589, 0x6C5FC0, (void*)hCrowd)) Log("sleepers, crowd: the program looks different");
}
