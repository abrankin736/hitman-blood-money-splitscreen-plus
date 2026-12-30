// Dying (guide: ZHitman3::ActivateDeathSequence 0x5F9080, UpdateDeathSequence 0x5F9380, AbortDeathSequence 0x5F9250). At 0 health
// 47 has a last stand: the whole game runs at a fifth of its speed, he has 2 s of that time (10 s for us), and three head shots
// save him.
// With several players that slowed everybody down (option O_SLOW). And here a partner can save him (O_REVIVE): press the action
// button beside him and stay there for three seconds. What saves him is the game's own GiveHealth (0x5FB880), which ends a last
// stand, as the painkillers do.
// 47: +0x13F4 last stand runs, +0x13F8 since (game time, 1024 = 1 s), +0x1404 speed 0.2, +0x1408 time 2.0, +0x140C head shots,
// +0x1410 needed 3. Ours, not the game's: 20 s to be saved, 3 s beside him, 150 away, 30 % health.
static void Fell(int i), StandsAgain(int i);
static u8* g_failPage;
static bool g_failNext;  // fell.h
static bool g_failOpens, g_failDead;  // "Mission failed" is about to open, whatever the reason; the reason is a dead 47
static void FallenNew();
static const float SAVE_WITHIN = 20, SAVE_TAKES = 3, SAVE_NEAR = 150, SAVE_HEALTH = 0.3f;
// how often each player can be saved in one mission (wish of the owner); starts anew with the map
static const int REVIVES[] = { 0, 1000, 1, 2, 3, 5 };
static bool GearHas(int i, int bit);  // gear.h
static int g_revived[MAXP + 1];

static int RevivesLeft(int i) { return max(0, REVIVES[max(0, min(5, OptNum(O_REVIVE)))] - g_revived[i]); }

static struct {
    u8* geom;
    float speed, time;
} g_stand[MAXP + 1];

static struct {
    int by;
    float done;
} g_save[MAXP + 1];

static bool Dying(int i) { return P[i].geom[0x13F4] && !(*(u32*)(P[i].geom + 0x3D8) & 0x40000); }  // 0x40000: dead already

static float DyingLeft(int i) {
    u8* g = P[i].geom;
    float speed = *(float*)(g + 0x1404);
    return (*(int*)(g + 0x13F8) / 1024.0f + *(float*)(g + 0x1408) - GameMs() / 1024.0f) / (speed > 0 ? speed : 1);
}

static bool Fit(int i) { return Health(P[i].geom) > 0 && !P[i].geom[0x13F4] && !(*(u32*)(P[i].geom + 0x3D8) & 0x40000); }

// option "Mission fails": they carry on without him
static bool OthersLive(int but) {
    if (!OptNum(O_FAILS) || ContractOn()) return false;
    for (int i = 1; i <= g_n; i++)
        if (i != but && !Gone(i)) return true;
    return false;
}

// Dead while the others carry on: after his own death picture he sees the view of somebody who is still alive (A: the next one),
// and his own is no longer worked out. g_watch: whose, 0 = his own.
static int g_watch[MAXP + 1];

static bool WatchNext(int v) {
    for (int k = 1; k <= g_n; k++) {
        int j = ((g_watch[v] ? g_watch[v] : v) - 1 + k) % g_n + 1;
        if (j != v && !Gone(j)) {
            bool other = j != g_watch[v];
            g_watch[v] = j;
            return other;
        }
    }
    return false;
}

static void WatchFrame() {
    static DWORD since[MAXP + 1];
    static bool down[MAXP + 1];
    for (int v = 1; v <= MAXP; v++) {
        if (v > g_n || g_n < 2 || !Gone(v) || !OthersLive(v)) {
            since[v] = 0;
            g_watch[v] = 0;
            continue;
        }
        DWORD t = GetTickCount();
        if (!since[v]) since[v] = t;
        if (t - since[v] < 3500) continue;
        Pad& q = PadOf(v);
        bool a = q.on && PadButton(q, "UseAction"), press = a && !down[v];
        down[v] = a;
        if (!g_watch[v] || Gone(g_watch[v]) || press)
            if (WatchNext(v)) Log("player %d is dead and sees the view of player %d", v, g_watch[v]);
    }
}

static int Living() {
    int n = 0;
    for (int i = 1; i <= g_n; i++) n += !Gone(i);
    return n;
}

static float Between(int a, int b) {
    float p[3], q[3];
    WorldPos(P[a].geom, p);
    WorldPos(P[b].geom, q);
    return sqrtf((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2]));
}

// The red picture darkens in step with the last stand; its event is made for one last stand of 2 s and never goes back to its
// start (guide: ActivateAnim leaves the frame numbers alone, Seek 0x537B00 sets them). So: as slow as our time is longer, and
// placed at how long the first of the dying has been at it.
static void RedFrame() {
    static u8* ev;
    static float fps;
    static u32 was;
    u8* a = *(u8**)(P[1].geom + 0x1414);
    if (!a) return;
    float& rate = *(float*)(a + 0xB8);
    if (a != ev) {
        ev = a;
        fps = rate;
        was = 0;
    }
    u32 on = 0;
    int first = 0;
    for (int i = 1; i <= g_n; i++)
        if (Dying(i) && P[i].geom[0x1418]) {
            on |= 1 << i;
            if (!first || *(int*)(P[i].geom + 0x13F8) < *(int*)(P[first].geom + 0x13F8)) first = i;
        }
    if (on)
        rate = fps * g_stand[first].time / *(float*)(P[first].geom + 0x1408) * (g_save[first].by ? 0.02f : 1);
    else if (was)
        rate = fps;
    if (on != was && on) {
        float since = (GameMs() - *(int*)(P[first].geom + 0x13F8)) / 1024.0f - 0.5f;
        ((void(__fastcall*)(void*, void*, float))0x537B00)(a, 0, max(0.0f, since));
        Log("red picture: player %d, %.1f s in, speed %.1f of %.1f", first, since, rate, fps);
    }
    was = on;
}

// The last stand cannot be cut short in the original, and alone it takes 10 s before the death scene even begins (report 182).
// Start or Esc ends it as soon as nobody is there who could help; who does not press keeps his chance of three head shots.
static void GiveUp() {
    static DWORD since;
    static bool esc;
    const bool key = KeysHere() && (GetAsyncKeyState(VK_ESCAPE) & 0x8000), press = key && !esc;
    esc = key;
    int down = 0;
    bool pad = false;
    for (int i = 1; i <= g_n; i++) {
        if (Fit(i)) down = -99;
        if (!Dying(i)) continue;
        down++;
        pad |= PadOf(i).on && (PadOf(i).tap & XINPUT_GAMEPAD_START);
    }
    if (down <= 0 || Paused()) {
        since = 0;
        return;
    }
    const DWORD now = GetTickCount();
    if (!since) since = now | 1;
    if (now - since < 700 || !(press || pad)) return;
    for (int i = 1; i <= g_n; i++)
        if (Dying(i)) *(int*)(P[i].geom + 0x13F8) -= 60 * 1024;
    Log("last stand: cut short");
}

static void DyingFrame() {  // once a frame
    static DWORD last;
    DWORD now = GetTickCount();
    float dt = min(0.1f, (now - last) / 1000.0f);
    last = now;
    static int clock;
    int tick = GameMs(), passed = tick - clock;
    clock = tick;
    if (passed < 0 || passed > 1024) passed = 0;
    WatchFrame();
    if (g_n) GiveUp();
    if (g_n < 2) return;
    for (int i = 1; i <= g_n; i++) {
        u8* g = P[i].geom;
        float &speed = *(float*)(g + 0x1404), &time = *(float*)(g + 0x1408);
        auto& own = g_stand[i];
        if (own.geom != g) {
            own = { g, speed, time };
            g_save[i] = { 0, 0 };
            g_revived[i] = 0;
            if (i > 1) *(u8**)(g + 0x1414) = *(u8**)(P[1].geom + 0x1414);
            if (i == 1 || speed != 0.2f || time != 2) Log("last stand of player %d: speed %.2f, %.1f s", i, speed, time);
        }
        // the red picture was stopped for all: his last stand starts it again
        static bool was[MAXP + 1];
        bool is = Dying(i);
        if (is != was[i]) {
            was[i] = is;
            g_save[i] = { 0, 0 };
            if (!is)
                for (int j = 1; j <= g_n; j++)
                    if (Dying(j)) P[j].geom[0x1418] = 0;
            if (is)
                Fell(i);
            else if (Fit(i))
                StandsAgain(i);
            Log("player %d %s (game speed %.2f)", i, is ? "is dying" : Fit(i) ? "lives on" : "is dead", *(float*)(Sys() + 0xB28));
        }
        if (!g[0x13F4]) {
            bool slow = Opt(O_SLOW);
            speed = slow ? own.speed : 1;
            time = (RevivesLeft(i) || ContractOn() ? SAVE_WITHIN : own.speed > 0 ? own.time / own.speed : own.time) * speed;
            continue;
        }
        // all are down: the game's own time (10 s), nobody has to wait for the rest of the 20
        {
            bool help = false;
            for (int j = 1; j <= g_n; j++) help |= Fit(j);
            float most = (own.speed > 0 ? own.time / own.speed : own.time) * speed;
            if (!help && time > most) {
                time = most;
                Log("player %d: nobody is left to help, %.1f s remain", i, DyingLeft(i));
            }
        }
        if (!is || !RevivesLeft(i) || Paused()) continue;
        auto& s = g_save[i];
        if (s.by && (!Fit(s.by) || Between(i, s.by) > SAVE_NEAR * 1.3f)) {
            Log("player %d stops saving player %d", s.by, i);
            s = { 0, 0 };
        }
        for (int j = 1; j <= g_n && !s.by; j++)
            if (j != i && now - g_acted[j] < 300 && Fit(j) && Between(i, j) < SAVE_NEAR) {
                s = { j, 0 };
                Log("player %d begins to save player %d, who has %.1f s left", j, i, DyingLeft(i));
            }
        // while somebody is at him his time stands still (wish of the owner, 24 December)
        if (s.by) *(int*)(g + 0x13F8) += passed;
        // with head shots counted the next time would be death at once
        if (s.by && (s.done += GearHas(s.by, 18) ? 2 * dt : dt) >= SAVE_TAKES) {  // the first-aid kit (OG_AID, packs.h)
            int by = s.by;
            Log("player %d still had %.1f s", i, DyingLeft(i));
            s = { 0, 0 };
            g_revived[i]++;
            AsPlayer(i, [&] {
                ((void(__fastcall*)(void*, void*, float, bool))0x5FB880)(P[i].geom, 0, *(float*)(P[i].geom + 0xFA8) * SAVE_HEALTH,
                                                                         false);
            });
            *(int*)(P[i].geom + 0x140C) = 0;
            Log("player %d has saved player %d (%d left): health %.0f, game speed %.2f", by, i, RevivesLeft(i), Health(P[i].geom),
                *(float*)(Sys() + 0xB28));
        }
    }
    RedFrame();
}

static void DyingText(int W, int H) {
    if (g_n < 2 || !(Opt(O_REVIVE) || OptNum(O_FAILS)) || Paused() || ContractOn()) return;
    float s = OvScale(H) * 1.2f;
    for (int v = 1; v <= g_n; v++) {  // in every view: his own state, or one line for each who is dying
        RECT r = PartOf(v, W, H);
        char t[600] = "";
        int k = 0;
        if (Dying(v)) {
            int by = g_save[v].by;
            r.top += (r.bottom - r.top) * 30 / 100;
            if (by)
                sprintf_s(t, "%s is reviving you   %d", Who(by), (int)ceilf(SAVE_TAKES - g_save[v].done));
            else
                sprintf_s(t, Opt(O_REVIVE) && !RevivesLeft(v) ? "Down   %d\nNo revives left" : "Down   %d",
                          (int)ceilf(max(0.0f, DyingLeft(v))));
            OvNotice(r, s, t, 0xFFFF6050);
            continue;
        }
        if (Gone(v)) {
            if (OthersLive(v)) {
                r.top += (r.bottom - r.top) * (g_watch[v] ? 5 : 30) / 100;
                if (g_watch[v])
                    sprintf_s(t, "Watching %s%s", Who(g_watch[v]), Living() > 1 ? "\nUse: next player" : "");
                else
                    strcpy_s(t, "You died");
                OvNotice(r, g_watch[v] ? s * 0.8f : s, t, 0xFFFF6050);
            }
            continue;
        }
        if (!Fit(v)) continue;
        bool call = false;
        for (int i = 1; i <= g_n; i++)
            if (Dying(i)) {
                int by = g_save[i].by;
                if (by == v)
                    k += sprintf_s(t + k, sizeof t - k, "Reviving %s   %d\n", Who(i), (int)ceilf(SAVE_TAKES - g_save[i].done));
                else if (by)
                    k += sprintf_s(t + k, sizeof t - k, "%s is being revived\n", Who(i));
                else {
                    bool can = RevivesLeft(i) > 0;
                    call |= can;
                    k += sprintf_s(t + k, sizeof t - k,
                                   Opt(O_REVIVE) && !can ? "%s is down   %d   No revives left\n" : "%s is down   %d\n", Who(i),
                                   (int)ceilf(max(0.0f, DyingLeft(i))));
                }
            }
        if (call) k += sprintf_s(t + k, sizeof t - k, "Press Use beside them to revive");
        r.top += (r.bottom - r.top) * 14 / 100;
        if (k && t[k - 1] == '\n') t[k - 1] = 0;
        if (k) OvNotice(r, s, t, 0xFFFFD060);
    }
}
