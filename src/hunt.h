// Test driver bot=12: every player (or only those in hunters=, a bit each) draws the gun give=1 has given him, is put in front of
// the nearest living person nobody else has, aims with the stick and shoots until that one is dead; then the next.
// throw=1 (with give=3): they throw what they hold. duel= player: they shoot at that player instead. rounds= how many each,
// apart= how far away he stands. Tests shooting, the statistics and what the guards do about it.
// guide: ZActor::GetActorState
static float Health(u8* p);

static bool Dead_(u8* g) {
    if (int i = IndexOf(g)) return Health(P[i].geom) <= 0;
    return ((int(__fastcall*)(void*, void*))0x501EC0)(g, 0) == 0;
}

static struct {
    u8* goal;
    int step, done, shots;
    int lost;
    DWORD at, shot, look;
    float rx, ry;
    u32 btn;
} g_hunt[MAXP + 1];

// step "fight" of play.h: everybody hunts guards until the level is left
static LONG g_fight = -1;
static bool g_huntNew;

static bool Fighting() { return g_fight == g_changes; }

static float g_huntTo[MAXP + 1][3];
static bool ContractOn();
static u8* RaceTarget(int i);
static float NearestExit(int i, float* to);

static int People(u8** o, int max) {
    u8* mgr = *(u8**)0x8B90C0;
    u32 top = *(u32*)(*(u8**)(mgr + 0xC) + 8);
    int n = 0;
    for (u32 k = 0; k < top && n < max; k++) {
        u8* b = ((u8 * (__fastcall*)(void*, void*, u32))0x462AD0)(mgr, 0, k + 1);
        if (!Readable(b, 0x64)) continue;
        u8* g = *(u8**)(b + 0x60);
        if (g && !((u32)g & 3) && Readable(g, 8) && *(u32*)g == 0x795334 && *(int*)(g + 0x900) >= 0 && *(int*)(g + 0x900) <= 6)
            o[n++] = g;
    }
    return n;
}

// nothing stops sight, the hero or a bullet (guide: COLIMASK_Background | COLIMASK_Shot = 6)
static bool Free(const float* a, float x, float y, float z) {
    for (u32 m : { 0x20u, 0x40u, 0x06u })
        if (Blocked(a, x, y, z, m, 0)) return false;
    return true;
}

static void Hunt() {
    static int aim = Ini("aim", 125), bot = Ini("bot", 0), who = Ini("hunters", 15), rounds = Ini("rounds", 3),
               apart = Ini("apart", 250);
    if ((bot != 12 && !Fighting()) || g_n < g_want || g_n < 1) return;
    if (!g_cam && g_want == 1) g_cam = *(u8**)(P[1].geom + 0xB50);
    if (!g_cam) return;
    DWORD now = GetTickCount();
    if (now - g_botStart < 4000) return;
    static u8* all[600];
    static int n;
    static DWORD listed;
    static LONG in = -1;
    if (in != g_changes) {
        in = g_changes;
        n = 0;
        if (!Fighting()) memset(g_hunt, 0, sizeof g_hunt);
    }
    if (!n || g_huntNew || now - listed > 5000) {
        g_huntNew = false;
        listed = now;
        n = People(all, 600);
    }
    for (int i = 1; i <= g_n; i++) {
        auto& q = g_hunt[i];
        q.rx = q.ry = 0;
        q.btn = 0;
        if (!(who >> (i - 1) & 1) || State(P[i].geom) > 7) continue;
        float a[3];
        WorldPos(P[i].geom, a);
        // draw
        if (q.step == 0) {
            if (!q.at) q.at = now + i * 300;
            if ((int)(now - q.at) < 0) continue;
            if (now - q.at < 120) {
                q.btn = XINPUT_GAMEPAD_X;
                continue;
            }
            if (now - q.at < 2500) continue;
            q.step = 1;
        }
        if (q.step == 1) {
            if (q.done >= rounds && !Fighting()) {
                q.step = 9;
                continue;
            }
            u8* best = 0;
            float most = 1e9f, w[3];
            static int duel = Ini("duel", 0);
            bool race = ContractOn() && !duel;
            u8* prey = race ? RaceTarget(i) : 0;
            if (race && !prey) continue;
            if (race && prey == P[i].geom) {
                if (now - q.at > (DWORD)Ini("fleeafter", 8) * 1000) {
                    float to[3];
                    if (NearestExit(i, to) >= 0) MovePlayer(i, to);
                    q.at = now;
                }
                continue;
            }
            for (int k = 0; k < (duel || race ? 1 : n); k++) {
                u8* g = race ? prey : duel ? P[duel].geom : all[k];
                if (duel == i) break;
                if (Dead_(g)) continue;
                if (Fighting()) {
                    int type = *(int*)(g + 0x900);
                    if (type != 1 && type != 5) continue;
                }
                bool taken = false;
                for (int j = 1; j <= g_n; j++) taken |= !race && j != i && g_hunt[j].goal == g;
                if (taken) continue;
                WorldPos(g, w);
                float d = (w[0] - a[0]) * (w[0] - a[0]) + 4 * (w[1] - a[1]) * (w[1] - a[1]) + (w[2] - a[2]) * (w[2] - a[2]);
                if (d < most) {
                    float h, to[3];
                    bool ok = false;
                    for (int s = 0; s < 8 && !ok; s++) {
                        float x = cosf(s * .785f) * apart, z = sinf(s * .785f) * apart;
                        if (!FloorAt(w[0] + x, w[1], w[2] + z, &h)) continue;
                        to[0] = w[0] + x;
                        to[1] = h + 2;
                        to[2] = w[2] + z;
                        float eye[3] = { to[0], to[1] + 140, to[2] };
                        ok = Free(eye, -x * .8f, w[1] - to[1] - 20, -z * .8f) && Free(eye, x * .5f, 20, z * .5f);
                        for (int j = 1; j <= g_n && ok; j++)
                            if (j != i) {
                                float b[3];
                                WorldPos(P[j].geom, b);
                                ok = (b[0] - to[0]) * (b[0] - to[0]) + (b[2] - to[2]) * (b[2] - to[2]) > 200 * 200 ||
                                     fabsf(b[1] - to[1]) > 250;
                            }
                    }
                    if (ok) {
                        most = d;
                        best = g;
                        memcpy(g_huntTo[i], to, 12);
                    }
                }
            }
            if (!best && race) {
                q.at = now;
                continue;
            }
            if (!best && Fighting()) {
                q.at = now;
                q.step = 0;
                continue;
            }
            if (!best) {
                q.step = 9;
                Log("hunt p%d: nobody left", i);
                continue;
            }
            q.goal = best;
            MovePlayer(i, g_huntTo[i]);
            q.step = 2;
            q.at = now;
            q.shots = 0;
            Log("hunt p%d: goes to %p, type %d, health %.0f", i, best, IndexOf(best) ? -1 : *(int*)(best + 0x900),
                Health(P[i].geom));
            continue;
        }
        if (q.step == 2 && ContractOn() && !Ini("duel", 0) && q.goal != RaceTarget(i)) {
            q.goal = 0;
            q.step = 1;
            q.at = now;
            continue;
        }
        if (q.step == 2) {
            if (Dead_(q.goal)) {
                q.done++;
                Log("hunt p%d: %p is dead after %d shots, %.1f s", i, q.goal, q.shots, (now - q.at) / 1000.0f);
                q.goal = 0;
                q.step = 1;
                q.at = now;
                continue;
            }
            if (now - q.at > 12000) {
                Log("hunt p%d: gives up on %p after %d shots", i, q.goal, q.shots);
                q.goal = 0;
                q.step = 1;
                q.done++;
                continue;
            }
            float* c = CamXf(i);
            float w[3];
            WorldPos(q.goal, w);
            if (now - q.look > 700) {
                q.look = now;
                float dx = w[0] - a[0], dz = w[2] - a[2], len = sqrtf(dx * dx + dz * dz) + 1, s = 50 / len,
                      eye[3] = { a[0] + dx * s, a[1] + 140, a[2] + dz * s };
                if (len < 110 || Free(eye, dx * (1 - 2 * s), w[1] - a[1] - 20, dz * (1 - 2 * s)))
                    q.lost = 0;
                else if (++q.lost >= 3) {
                    Log("hunt p%d: something is in between, again", i);
                    q.lost = 0;
                    q.goal = 0;
                    q.step = 1;
                    continue;
                }
            }
            float d[3] = { w[0] - c[9], w[1] + aim - c[10], w[2] - c[11] }, f, r, u;
            FromCamera(i, d, f, r, u);
            float ex = atan2f(r, f), ey = atan2f(u, sqrtf(f * f + r * r));
            auto stick = [](float e) {
                float m = sqrtf(min(1.0f, fabsf(e) * 1.2f));
                return fabsf(e) < .008f ? 0 : e < 0 ? -m : m;
            };
            q.rx = stick(ex);
            q.ry = stick(ey);
            static DWORD told[MAXP + 1];
            if (now - told[i] > 1500) {
                told[i] = now;
                void* h = InHand(i);
                Log("axes p%d: cam %.0f %.0f %.0f | %.2f %.2f %.2f | %.2f %.2f %.2f | %.2f %.2f %.2f | me %.0f %.0f %.0f | goal %.0f %.0f %.0f",
                    i, c[9], c[10], c[11], c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[8], a[0], a[1], a[2], w[0], w[1],
                    w[2]);
                Log("hunt p%d: aim off by %.2f right, %.2f up, %.0f away, state %d, in his hand '%s'", i, ex, ey, f,
                    State(P[i].geom), h ? GeomName((u8*)h) : "nothing");
            }
            if (now - q.at > 700 && fabsf(ex) < .04f && fabsf(ey) < .05f && now - q.shot > 900) {
                q.shot = now;
                q.shots++;
            }
            static int throw_ = Ini("throw", 0);
            if (now - q.shot < (throw_ ? 800u : 120u)) q.btn = throw_ ? XINPUT_GAMEPAD_LEFT_THUMB : B_RT;
        }
    }
}

static void HuntPad(Pad& p, int player, u32& b) {
    auto& q = g_hunt[player];
    p.rx = q.rx;
    p.ry = q.ry;
    b = q.btn;
}

// Test bot=13: all players are put in view of the same guard, d1= to d4= away from him (in a fan of 24 degrees each), four
// seconds after the start. With looksbad= and looksbad2= (split.cpp) one or two of them behave badly.
// stageguard= part of the guard's name (otherwise the nearest one with room in front of him). flee= player, fleeat= second: he is
// suddenly gone, fleeto= units away from where the guard is. Shows whom the guards go for.
// acts= "3 1 attack; 8 1 calm; 12 1 out; 40 1 in 350": what happens when (seconds, player, what): attack, arm, trespass, run,
// sneak, calm, die, wear NAME (clothes lying in the level), own (his first suit again), out (far away from everybody), in N
// (before the guard's eyes, N away). One line a half second says whom the guard is after,
// what his own script thinks (whom he fights: "script", how alarmed he is, in which state). Works with one player as well: that
// is how the game itself does it.
static bool BeforeHim(u8* g, float dist, float* to) {  // a free place in front of the guard, as he stands now
    float w[3], x[12], *c = CamXf(1);
    WorldPos(g, w);
    GetXf(g, x);
    static float sign;
    if (!sign) {
        float y[12];
        GetXf(P[1].geom, y);
        sign = y[0] * c[0] + y[2] * c[2] < 0 ? -1.0f : 1.0f;
    }
    float a0 = atan2f(x[0] * sign, x[2] * sign);
    for (int k = 0; k < 13; k++) {
        float a = a0 + (k & 1 ? 1 : -1) * ((k + 1) / 2) * .16f, dx = sinf(a) * dist, dz = cosf(a) * dist, y;
        if (!FloorAt(w[0] + dx, w[1], w[2] + dz, &y) || fabsf(y - w[1]) > 80) continue;
        float eye[3] = { w[0] + dx, y + 142, w[2] + dz };
        if (!Free(eye, -dx * .85f, w[1] - y, -dz * .85f)) continue;
        to[0] = w[0] + dx;
        to[1] = y + 2;
        to[2] = w[2] + dz;
        return true;
    }
    return false;
}

static bool ActWear(int who, const char* name);  // play.h

static void Acts(u8* g, int t) {
    static char s[400];
    static char* at;
    static bool read;
    if (!read) {
        read = true;
        char f[MAX_PATH];
        sprintf_s(f, "%s\\splitscreen.ini", g_dir);
        GetPrivateProfileStringA("test", "acts", "", s, sizeof s, f);
        at = s;
    }
    if (!at || !*at) return;
    float when = 0;
    int who = 0, n = 0;
    char what[20] = "";
    float num = 350;
    if (sscanf_s(at, " %f %d %19s%n", &when, &who, what, (unsigned)sizeof what, &n) < 3 || who < 1 || who > g_n) {
        if (*at) Log("acts: cannot read '%s'", at);
        at = 0;
        return;
    }
    if (t < when * 1000) return;
    char* end = strchr(at, ';');
    sscanf_s(at + n, " %f", &num);
    char name[80] = "";
    sscanf_s(at + n, " %79[^;]", name, (unsigned)sizeof name);
    at = end ? end + 1 : 0;
    if (char* c = strchr(what, ';')) *c = 0;
    static float home[3];
    static bool have;
    bool ok = true;
    float to[3];
    if (!strcmp(what, "attack"))
        g_pretend[who] = 0x1000800;
    else if (!strcmp(what, "arm"))
        g_pretend[who] = 0x800;
    else if (!strcmp(what, "trespass"))
        g_pretend[who] = 0x8000000;
    else if (!strcmp(what, "run"))
        g_pretend[who] = 0x20000;
    else if (!strcmp(what, "sneak"))
        g_pretend[who] = 0x800000;
    else if (!strcmp(what, "calm"))
        g_pretend[who] = 0;
    else if (!strcmp(what, "die"))
        AsPlayer(who, [&] { ((void(__fastcall*)(void*, void*, float))0x5FB950)(P[who].geom, 0, 5000); });
    else if (!strcmp(what, "in")) {
        ok = BeforeHim(g, num, to);
        if (ok) MovePlayer(who, to);
    } else if (!strcmp(what, "out")) {
        static u8* all[600];
        int k = People(all, 600);
        float far_ = 0, w[3], h;
        WorldPos(g, w);
        ok = false;
        for (int j = 0; j < k; j++) {
            float b[3];
            if (Dead_(all[j])) continue;
            WorldPos(all[j], b);
            float d = sqrtf((b[0] - w[0]) * (b[0] - w[0]) + (b[2] - w[2]) * (b[2] - w[2]));
            int type = *(int*)(all[j] + 0x900);
            if (d > far_ && type != 1 && type != 2 && FloorAt(b[0] + 90, b[1], b[2], &h))
                far_ = d, to[0] = b[0] + 90, to[1] = h + 2, to[2] = b[2], ok = true;
        }
        if (ok) MovePlayer(who, to);
        num = far_;
    } else if (!strcmp(what, "wear"))
        ok = ActWear(who, name);
    else if (!strcmp(what, "own"))
        ok = ActWear(who, 0);
    else
        Log("acts: '%s'?", what);
    Log("acts: %.1f s: player %d %s %.0f%s", t / 1000.0f, who, what, num, ok ? "" : " - NO PLACE");
    (void)home;
    (void)have;
}

static void Stage() {
    static int bot = Ini("bot", 0), flee = Ini("flee", 0), at = Ini("fleeat", 12), far_ = Ini("fleeto", 6000);
    if (bot != 13 || g_n < g_want || (g_n > 1 && !g_cam) || g_n < 1) return;
    if (!P[1].ref) P[1].ref = RefOf(P[1].geom);
    DWORD now = GetTickCount();
    int t = now - g_botStart;
    if (t < 4000) return;
    static u8* g;
    static bool tried;
    static float home[3];
    // a body looks along its first axis, backwards (observed)
    if (!tried) {
        tried = true;
        static char only[60];
        {
            char f[MAX_PATH];
            sprintf_s(f, "%s\\splitscreen.ini", g_dir);
            GetPrivateProfileStringA("test", "stageguard", "", only, sizeof only, f);
        }
        static u8* all[600];
        int n = People(all, 600);
        WorldPos(P[1].geom, home);
        float x[12], *c = CamXf(1);
        GetXf(P[1].geom, x);
        float sign = x[0] * c[0] + x[2] * c[2] < 0 ? -1.0f : 1.0f;
        float best = 1e12f, to[MAXP + 1][3];
        for (int k = 0; k < n; k++) {
            u8* o = all[k];
            int type = *(int*)(o + 0x900);
            if (Dead_(o) || type < 1 || type > 2 || (*only && !strstr(GeomName(o), only))) continue;
            float w[3], q[MAXP + 1][3];
            WorldPos(o, w);
            GetXf(o, x);
            float a0 = atan2f(x[0] * sign, x[2] * sign);
            bool ok = true;
            for (int i = 1; i <= g_n && ok; i++) {
                char key[8];
                sprintf_s(key, "d%d", i);
                float d = (float)Ini(key, 350), a = a0 + (i - (g_n + 1) * .5f) * .42f, dx = sinf(a) * d, dz = cosf(a) * d, y;
                ok = FloorAt(w[0] + dx, w[1], w[2] + dz, &y);
                if (!ok) break;
                float eye[3] = { w[0] + dx, y + 142, w[2] + dz };
                ok = Free(eye, -dx * .85f, w[1] - y, -dz * .85f);
                q[i][0] = w[0] + dx;
                q[i][1] = y + 2;
                q[i][2] = w[2] + dz;
            }
            float e = (w[0] - home[0]) * (w[0] - home[0]) + (w[2] - home[2]) * (w[2] - home[2]);
            if (ok && e < best) best = e, g = o, memcpy(to, q, sizeof q);
        }
        if (!g) {
            Log("stage: no guard with room in front of him");
            return;
        }
        for (int i = 1; i <= g_n; i++) MovePlayer(i, to[i]);
        Log("stage: all in front of guard %p '%s', type %d", g, GeomName(g), *(int*)(g + 0x900));
    }
    if (!g) return;
    Acts(g, t);
    static bool gone;
    if (flee && !gone && t > at * 1000) {
        gone = true;
        float w[3], h, to[3];
        WorldPos(g, w);
        float have = far_ < 3000 ? 0 : 1e30f;
        bool ok = false;
        static u8* all[600];
        int n = People(all, 600);
        for (int k = 0; k < n; k++) {
            float b[3];
            WorldPos(all[k], b);
            float d = fabsf(sqrtf((b[0] - w[0]) * (b[0] - w[0]) + (b[2] - w[2]) * (b[2] - w[2])) - far_);
            if (d < have && FloorAt(b[0] + 90, b[1], b[2], &h))
                have = d, to[0] = b[0] + 90, to[1] = h + 2, to[2] = b[2], ok = true;
        }
        if (ok) MovePlayer(flee, to);
        Log("stage: player %d %s", flee, ok ? "is gone" : "cannot go");
    }
    static DWORD told;
    if (now - told < 500) return;
    told = now;
    Guard* q = GuardOf(g);
    if (!q) return;
    char b[260] = "";
    for (int i = 1; i <= g_n; i++)
        sprintf_s(b + strlen(b), sizeof b - strlen(b), " | %d: %s bad %d, %.0f away", i, q->sees >> i & 1 ? "seen," : "",
                  Bad(i, q), Away(q, i));
    {
        char c[300] = "";
        for (int i = 1; i <= g_n; i++) {
            void* h = InHand(i);
            sprintf_s(c + strlen(c), sizeof c - strlen(c), " | %s: %d%d%d%d", h ? GeomName((u8*)h) : "nothing", Armed(i, q, 400),
                      Armed(i, q, 800), Armed(i, q, 1400), Armed(i, q, 2900));
        }
        static char was[300];
        if (strcmp(was, c)) strcpy_s(was, c), Log("stage: noticed at 4, 8, 14, 29 m%s", c);
    }
    u32* v = q->var && Readable(q->var, 0x50) ? q->var : 0;
    Log("stage: %.1f s: %s guard is after %d (worst %d), alarm %.0f; script: fights %d, level %lu, why %lu%s", t / 1000.0f,
        Dead_(g) ? "DEAD" : "the", q->who, q->grudge, g[0x930] ? 0 : *(float*)(g + 0x92C), v ? ByRef(v[0x13]) : -1,
        v ? v[0xE] : 0, v ? v[0x12] : 0, b);
}

// Test farcheck=1: people who are in plain sight of a player (in front of his camera, less than 2500 away, nothing between) must
// carry the game's mark "is drawn" (base +0x3C, 0x1000; guide: BASEGEOM_InDrawList). Without it their code runs only now and then
// and they slide.
static void FarCheck() {
    static int on = Ini("farcheck", 0);
    static DWORD at, told;
    static int sum[MAXP + 1][2], all;
    DWORD now = GetTickCount();
    if (!on || g_n < 1 || now - at < 250) return;
    at = now;
    static u8* o[300];
    int n = People(o, 300);
    all = n;
    // the ray may end on himself
    for (int i = 1; i <= g_n; i++) {
        float* c = CamXf(i);
        if (!c) continue;
        for (int k = 0; k < n; k++) {
            if (IndexOf(o[k])) continue;
            float w[3];
            WorldPos(o[k], w);
            w[1] += 130;
            float d[3] = { w[0] - c[9], w[1] - c[10], w[2] - c[11] }, l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            if (l < 150 || l > 2500 || (d[0] * c[0] + d[1] * c[1] + d[2] * c[2]) / l < 0.85f) continue;
            float hit[3];
            if (Blocked(c + 9, d[0], d[1], d[2], 0x20, hit) &&
                fabsf(hit[0] - w[0]) + fabsf(hit[1] - w[1]) + fabsf(hit[2] - w[2]) > 150)
                continue;

            sum[i][0]++;
            if (*(u32*)(*(u8**)(o[k] + 4) + 0x3C) & 0x1000) sum[i][1]++;
        }
    }
    if (now - told < 5000) return;
    told = now;
    char b[300] = "";
    for (int i = 1; i <= g_n; i++) {
        float a[3], q[3];
        WorldPos(P[i].geom, a);
        WorldPos(P[1].geom, q);
        sprintf_s(b + strlen(b), sizeof b - strlen(b), " | player %d (%.0f from player 1): %d in sight, %d of them drawn", i,
                  sqrtf((a[0] - q[0]) * (a[0] - q[0]) + (a[2] - q[2]) * (a[2] - q[2])), sum[i][0], sum[i][1]);
    }
    Log("farcheck, %d people%s", all, b);
}

// Test sweep=ms: everybody is put on a grid of places, that long on each (gx, gz: first place; gsx, gsz: steps; gnx, gnz: how
// many; gy: height), and it is noted who was missing from his own view there.
extern int g_views2[MAXP + 1], g_gone[MAXP + 1];

// Which rooms is he in? (guide: ZBaseGeom::AutoAssignToRooms) A moving group is in the rooms round its centre, or, if there are
// none, in those its box touches; from there its parts get into the rooms' draw lists.
static void Rooms(u8* geom, char* t, int size) {
    typedef void*(__fastcall * Up_t)(void*, void*);
    u8* g = (u8*)((Up_t)0x4326B0)(*(void**)(geom + 4), 0);
    if (!g) return;
    u8* b = *(u8**)(g + 4);
    float *c = (float*)(b + 0x30), *s = (float*)(b + 0x40);
    u32 nr = *(unsigned short*)(b + 0x5A);
    u8* all = *(u8**)(*(u8**)0x8B90C0 + 0x2C);
    sprintf_s(t, size, "group flags %lx, centre %.0f %.0f %.0f, size %.0f %.0f %.0f, radius %.0f, 47 flags %lx, list %lu:",
              *(u32*)(b + 0x3C), c[0], c[1], c[2], s[0], s[1], s[2], s[3], *(u32*)(*(u8**)(geom + 4) + 0x3C), nr);
    if (nr && Readable(all + (nr - 1) * 0x1C, 0x1C)) {
        u8* l = all + (nr - 1) * 0x1C;
        for (int k = 0; k < l[0x18] && k < 6; k++) {
            u8* r = *(u8**)(l + k * 4);
            sprintf_s(t + strlen(t), size - strlen(t), " %.20s", r && Readable(r, 8) ? GeomName(r) : "?");
        }
    }
}

static void Sweep() {
    static int ms = Ini("sweep", 0), x0 = Ini("gx", 0), z0 = Ini("gz", 0), sx = Ini("gsx", 200), sz = Ini("gsz", 200),
               nx = Ini("gnx", 5), nz = Ini("gnz", 5), y0 = Ini("gy", 0), k = -1;
    if (!ms || g_n < g_want || g_n < 1) return;
    if (!g_cam && g_want == 1) g_cam = *(u8**)(P[1].geom + 0xB50);
    static DWORD at;
    static int v[MAXP + 1], g[MAXP + 1];
    DWORD now = GetTickCount();
    if (now - g_botStart < 4000 || k >= nx * nz) return;
    static float to[3];
    if (k < 0 || now - at > (DWORD)ms) {
        if (k >= 0) {
            char t[300] = "";
            for (int i = 1; i <= g_n; i++)
                sprintf_s(t + strlen(t), sizeof t - strlen(t), " p%d missing %d of %d (health %.0f)", i, g_gone[i] - g[i],
                          g_views2[i] - v[i], Health(P[i].geom));
            Log("sweep %.0f %.0f %.0f:%s", to[0], to[1], to[2], t);
            for (int i = 1; i <= g_n; i++) {
                char r[300] = "";
                Rooms(P[i].geom, r, sizeof r);
                Log("  rooms of p%d: %s", i, r);
            }
        }
        if (++k >= nx * nz) {
            Log("DONE");
            return;
        }
        at = now;
        to[0] = (float)(x0 + k % nx * sx);
        to[2] = (float)(z0 + k / nx * sz);
        float h;
        to[1] = FloorAt(to[0], (float)y0, to[2], &h) ? h + 2 : (float)y0;
        for (int i = 1; i <= g_n; i++) {
            v[i] = g_views2[i];
            g[i] = g_gone[i];
            float p[3] = { to[0] + (i - 1) % 2 * 60, to[1], to[2] + (i - 1) / 2 * 60 };
            MovePlayer(i, p);
        }
    }
}

// Test shield=1 (with bot=10, give=1): one player after the other draws, is put behind somebody who looks the same way as he
// does, takes him as a human shield and lets him go.
static void Shield() {
    static int on = Ini("shield", 0), bot = Ini("bot", 0);
    if (!on || bot != 10 || g_n < g_want || g_n < 1) return;
    if (!g_cam && g_want == 1) g_cam = *(u8**)(P[1].geom + 0xB50);
    if (!g_cam) return;
    auto& q = g_errand;
    DWORD now = GetTickCount(), t = now - q.at;
    q.btn = 0;
    static u8* o[600];
    static bool used[600];
    static int n, tries, k;
    if (!q.who) {
        if (now - g_botStart < 4000) return;
        q.who = Ini("first", 1);
        q.step = 0;
        q.at = now;
        t = 0;
    }
    int i = q.who;
    if (i > g_n) return;
    char w[160];
    bool pk;
    if (q.step == 0) {
        if (t < 120) q.btn = XINPUT_GAMEPAD_X;
        if (t > 2500) {
            void* h = InHand(i);
            Log("shield p%d: in his hand '%s'", i, h ? GeomName((u8*)h) : "nothing");
            WorldPos(P[i].geom, q.home);
            n = People(o, 600);
            memset(used, 0, sizeof used);
            tries = 0;
            q.step = 1;
            q.at = 0;
        }
        return;
    }
    if (q.step == 1) {
        if (q.at && OffersHere(i, w, pk) && strstr(w, "shield")) {
            Log("shield p%d: offered %s", i, w);
            q.step = 2;
            q.at = now;
            return;
        }
        if (q.at && t < 700) return;
        int best = -1;
        float most = 1e12f, a[3], to[3];
        WorldPos(P[i].geom, a);
        for (int j = 0; j < n; j++) {
            if (used[j] || Dead_(o[j])) continue;
            float m[9], x[3], v[3], f, r, u;
            ((GetXf_t)0x4335B0)(*(void**)(o[j] + 4), 0, m, x);
            WorldPos(o[j], v);
            float d[3] = { -m[6], 0, -m[8] };
            FromCamera(i, d, f, r, u);
            if (f < .75f) continue;
            float e = (v[0] - a[0]) * (v[0] - a[0]) + (v[2] - a[2]) * (v[2] - a[2]) + 9 * (v[1] - a[1]) * (v[1] - a[1]);
            if (e < most) most = e, best = j, to[0] = v[0] - d[0] * 65, to[1] = v[1] + 2, to[2] = v[2] - d[2] * 65;
        }
        if (best < 0 && tries < 40) {
            memset(used, 0, sizeof used);
            tries++;
            return;
        }
        if (best < 0 || ++tries > 40) {
            Log("shield p%d: never offered (%d tries)", i, tries);
            q.step = 4;
            q.at = now;
            return;
        }
        used[best] = true;
        k = best;
        MovePlayer(i, to);
        q.at = now;
        return;
    }
    if (q.step == 2) {
        if (t < 120) q.btn = XINPUT_GAMEPAD_A;
        if (t > 1200 && State(P[i].geom) != 9 && tries < 40) {
            q.step = 1;
            q.at = 0;
            return;
        }
        if (t > 3500) {
            if (!OffersHere(i, w, pk)) strcpy_s(w, "nothing");
            Log("shield p%d: state %d (9 = holds a human shield), now offered %s", i, State(P[i].geom), w);
            q.step = 3;
            q.at = now;
        }
        return;
    }
    if (q.step == 3) {
        if (t < 120) q.btn = XINPUT_GAMEPAD_A;
        if (t > 3500) {
            Log("shield p%d: let go, state %d, the other one is %s", i, State(P[i].geom),
                Dead_(o[k]) ? "dead" : "alive or knocked out");
            q.step = 4;
            q.at = now;
        }
        return;
    }
    MovePlayer(i, q.home);
    q.who++;
    q.step = 0;
    q.at = now;
    if (q.who > g_n) Log("DONE");
}
