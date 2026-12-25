// The characters' turns. The game runs the scripts of all people one after the other, by priority, until a fixed number of
// processor cycles is used up in this frame; whoever is left waits (guide: ZScheduledUpdate::ScheduleEvents, m_lMaxCyclesToRun;
// PC 0x466610, value at 0x7F4DD0 = 1,000,000: 0.28 ms at 3.6 GHz).
// Owner's session of 23 December (M03, four players): people stood still in the middle of an alarm and fell over seconds after
// the shot. Measured (turn4): 50 turns a second instead of 65,000, somebody waited 20 s. The reason was a leftover test
// line in this mod that read the ini file after every turn (0.25 ms each, ValsLine). Without it 10,000 turns and 0.2 to 0.6 s
// (turn4b); one player alone: at most 0.2 s (turn1). So each player brings the game's own amount along.
// 16 queues, one for each priority. In one round the first queue that is not empty gets 256 shares, the next one 128 and so on,
// in whole numbers (guide: DoesPriorityRun; PC 0x466610, share at scheduler +0x68, saved up in +0x44, 256 = one turn). So from
// the
// TENTH queue on that is not empty the share is 0, and whoever is in there waits until a queue above him is empty. With one
// player that is seldom and short (again1p: 1.3 to 3.3 s), with four players the people are spread over up to 12 queues: 12 to 16
// s
// (again0, cway). With several players each of these queues therefore gets one turn in every frame. One player alone: untouched.
// Entry: +0x14 priority (low 4 bits), +0x18 next run (0 = as soon as possible).
// processor cycles in a millisecond
static u32& TurnCycles() { return *(u32*)0x7F4DD0; }

static Update_t oTurn;
static double g_perMs;
static int g_fed;

static void TurnFeed() {  // tail=0: as the original
    static int on = Ini("tail", 1);
    u8* q = *(u8**)0x8BD12C;
    if (!on || g_n < 2 || !q) return;
    int busy = 0;
    for (int p = 0; p < 16; p++)
        if (((u32*)q)[p] && ++busy > 9) {
            unsigned short& saved = ((unsigned short*)(q + 0x44))[p];
            if (saved < 0x100) saved = 0x100, g_fed++;
        }
}

// every frame: the game's own amount once for every player. turnms= hundredths of a millisecond a frame instead, turnms=-1: the
// game's own for all together
static void TurnSet() {
    static int ms = Ini("turnms", 0);
    TurnCycles() = ms > 0 && g_perMs > 0 ? (u32)(ms / 100.0f * g_perMs) : ms < 0 ? 1000000 : 1000000 * max(1, g_n);
    TurnFeed();
}

static void __fastcall hTurn(void* s, void* e) {  // measuring only (turnlog=1)

    static struct {
        void* s;
        DWORD at;
        bool ready;
        u32 had;
    } T[1024];

    static u32 ran[16];
    static DWORD from;
    static int turns, late;
    static u32 most;
    static unsigned __int64 used, start;
    static void* mostWho;
    static int prio[16];
    DWORD now = GetTickCount();
    static DWORD swept;
    if (now - swept >= 60) {
        swept = now;
        static bool in[1024];
        memset(in, 0, sizeof in);
        if (u32* q = *(u32**)0x8BD12C)
            for (int i = 0; i < 16; i++)
                if (u8* last = (u8*)q[i]) {
                    u8* x = last;
                    int n = 0;
                    do {
                        u32 h = (u32)x / 8 % 1024;
                        for (int k = 0; k < 1024 && T[h].s && T[h].s != x; k++) h = (h + 1) % 1024;
                        if (T[h].s == x) {
                            in[h] = true;
                            if (!T[h].ready) T[h].ready = true, T[h].at = now, T[h].had = ran[x[0x14] & 15];
                        }
                        x = *(u8**)(x + 8);
                    } while (x && x != last && ++n < 2000);
                }
        // who is really in one of the 16 queues (scheduler *0x8BD12C, last entry of each; +8: the next). Asleep, stopped or gone
        // is not waiting; the memory of one that is gone is used again for another
        for (int k = 0; k < 1024; k++)
            if (T[k].s && !in[k]) T[k].ready = false;
    }
    if (!from) {
        from = now;
        start = __rdtsc();
    }
    u32 h = (u32)s / 8 % 1024;
    for (int k = 0; k < 1024 && T[h].s && T[h].s != s; k++) h = (h + 1) % 1024;
    auto& t = T[h];
    if (t.s == s && t.ready) {
        u32 w = now - t.at;
        if (w > most) most = w, mostWho = s;
        if (w > 300) late++;
        static int said;
        if (w > 1000 && said++ < 60) {
            u8* o = *(u8**)((u8*)s + 0x24);
            Log("turns: '%s' waited %lu ms at priority %d, which had %lu turns meanwhile; next run %d, marks %02x %02x",
                o && Readable(o, 8) ? GeomName(o) : "-", w, ((u8*)s)[0x14] & 15, ran[((u8*)s)[0x14] & 15] - t.had,
                *(int*)((u8*)s + 0x18), ((u8*)s)[0x14], ((u8*)s)[0x15]);
        }
    }
    t.s = s;
    prio[((u8*)s)[0x14] & 15]++;
    ran[((u8*)s)[0x14] & 15]++;
    unsigned __int64 a = __rdtsc();
    g_doing = 1;
    oTurn(s, e);
    g_doing = 0;
    used += __rdtsc() - a;
    turns++;
    t.at = now;
    t.ready = *(int*)((u8*)s + 0x18) == 0;
    t.had = ran[((u8*)s)[0x14] & 15];
    if (now - from >= 1000) {
        unsigned __int64 all = __rdtsc() - start;
        int people = 0, ready = 0;
        for (auto& x : T)
            if (x.s && now - x.at < 5000) {
                people++;
                ready += x.ready;
            }
        double perMs = (double)all / (now - from);
        char p[200] = "";
        for (int k = 0; k < 16; k++)
            if (prio[k]) sprintf_s(p + strlen(p), sizeof p - strlen(p), " %d:%d", k, prio[k]);
        Log("turns: %d a second for %d scripts (%d ready), %.1f us each, %.1f ms a second; longest wait %d ms (by %p), over 0.3 s %d times; budget %.2f ms a frame; low queues helped %d times; by priority%s",
            turns, people, ready, used / perMs * 1000 / turns, used / perMs, most, mostWho, late, TurnCycles() / perMs, g_fed, p);
        g_fed = 0;
        from = now;
        start = __rdtsc();
        turns = late = 0;
        most = 0;
        used = 0;
        memset(prio, 0, sizeof prio);
        for (auto& x : T)
            if (x.s && now - x.at > 20000) x.ready = false;
    }
}

static void TurnHook() {
    if (TurnCycles() != 1000000 || *(u32*)0x760300 < 0x465000 || *(u32*)0x760300 > 0x467000) {
        Log("turns of the characters: code differs");
        return;
    }
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    unsigned __int64 c = __rdtsc();
    Sleep(20);
    QueryPerformanceCounter(&b);
    g_perMs = (double)(__rdtsc() - c) / ((b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart);
    if (Ini("turnlog", 0)) oTurn = (Update_t)PatchSlot((void**)0x760300, hTurn);
    Log("turns of the characters: %.2f ms a frame (the game's own: %.2f)", TurnCycles() / g_perMs, 1000000 / g_perMs);
}
