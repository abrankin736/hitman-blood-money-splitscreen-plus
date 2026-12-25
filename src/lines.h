// Lines in the log: where everybody is.

static void MashPos(int player, float* pos) { WorldPos(P[player].geom, pos); }

static bool MapMine(int player) { return HasMap(player); }

static int MashState(int player) { return State(P[player].geom); }

static void PlayerLines() {  // once a second: where everybody and his camera is, and whether they belong together
    char l[600];
    int k = 0;
    float pos[MAXP + 1][3];
    DWORD fp = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &fp);
    auto dist = [](float* p, float* q) {
        float x = p[0] - q[0], y = p[1] - q[1], z = p[2] - q[2];
        return sqrtf(x * x + y * y + z * z);
    };
    static int odd[MAXP + 1];
    for (int i = 1; i <= g_n; i++) WorldPos(P[i].geom, pos[i]);
    for (int i = 1; i <= g_n; i++) {
        float* x = CamXf(i);
        float d = dist(x + 9, pos[i]);
        if (!g_cam) d = 0;
        bool bad = P[i].own && d > 600;
        for (int j = 1; j < i; j++) bad |= P[i].own && dist(pos[i], pos[j]) > 100 && dist(x + 9, CamXf(j) + 9) < 20;
        // twice in a row: two cameras can meet by chance (lv_M02b); in a cut scene (nobody is updated) there are no players'
        // cameras (fin5)
        k += sprintf_s(l + k, sizeof l - k, "%sp%d %.0f %.0f %.0f state %d cam %.0f away mode %d upd %d%s", i > 1 ? " | " : "", i,
                       pos[i][0], pos[i][1], pos[i][2], State(P[i].geom), d,
                       !g_cam         ? -1
                       : i == g_camOf ? *(int*)(g_cam + 0xD0)
                                      : *(int*)(P[i].cam + 0xD0 - CAM_FROM),
                       P[i].updates, (odd[i] = bad && P[i].updates ? odd[i] + 1 : 0) > 1 ? " WRONG TARGET" : "");
        P[i].updates = 0;
    }
    Log("%s%s", l, fp == GetCurrentProcessId() ? "" : " | NOT IN FOCUS");
    if (Current().ptr != P[g_base].geom || Current().ref != P[g_base].ref)
        Log("WRONG TARGET: current 47 is %p with id %lx, player %d is %p %lx", Current().ptr, Current().ref, g_base,
            P[g_base].geom, P[g_base].ref);
}

// Bot steps, measured: how far he went to the right / forwards on his own screen, and how his camera turned (right, up). Camera
// matrix rows: forwards, up, right.
static void BotMeasure() {
    if (!g_cam) return;
    static int last[MAXP + 1] = { -1, -1, -1, -1, -1 };
    static float at[MAXP + 1][3], cam[MAXP + 1][12];
    for (int p = 1; p <= g_n; p++) {
        int s = BotIndex(p);
        if (s == last[p]) continue;
        float now[3], c[12];
        WorldPos(P[p].geom, now);
        memcpy(c, CamXf(p), 48);
        if (last[p] >= 0) {
            float* m = cam[p];
            float d[3] = { now[0] - at[p][0], now[1] - at[p][1], now[2] - at[p][2] };
            auto dot = [](float* a, float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
            Log("bot p%d %-12s went right %.0f forward %.0f, camera turned right %.0f up %.0f", p, BOT[last[p]].name,
                dot(d, m + 6), dot(d, m), 57.3f * asinf(max(-1.0f, min(1.0f, dot(c, m + 6)))),
                57.3f * (asinf(c[1]) - asinf(m[1])));
        }
        last[p] = s;
        memcpy(at[p], now, 12);
        memcpy(cam[p], c, 48);
    }
}
