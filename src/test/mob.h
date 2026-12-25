// Test mob=20: a big fight, wherever the players are. Everybody looks like an attacker from the moment the players are there, and
// people are put near them (the game's own function, 0x5A0D50) until that many are close: guards and
// police first, then anybody else, who panics. mobwait= milliseconds between two of them, mobtough=1: the players' health is
// filled up again and again until "kill" or until mobtill= seconds have passed. One line every three seconds says how big the
// fight is.
static void Mob() {
    static int want = Ini("mob", 0), wait = Ini("mobwait", 250), tough = Ini("mobtough", 1), till = Ini("mobtill", 9999);
    if (!want || g_n < g_want || g_n < 1) return;
    DWORD now = GetTickCount();
    if (now - g_botStart < 500) return;
    static u8* all[600];
    static DWORD brought[600];
    static int n, sum, turn, none;
    static DWORD listed, last, told;
    static LONG in = -1;
    if (in != g_changes) {
        in = g_changes;
        n = sum = none = 0;
    }
    if (!n || now - listed > 5000) {
        static u8* old[600];
        static DWORD was[600];
        int m = n;
        memcpy(old, all, sizeof old);
        memcpy(was, brought, sizeof was);
        listed = now;
        n = People(all, 600);
        for (int k = 0; k < n; k++) {
            brought[k] = 0;
            for (int j = 0; j < m; j++)
                if (old[j] == all[k]) brought[k] = was[j];
        }
    }
    static u8* down[MAXP + 1];
    int up[MAXP + 1], ups = 0;
    for (int i = 1; i <= g_n; i++) {
        u8* p = P[i].geom;
        if (Health(p) <= 0) continue;
        up[ups++] = i;
        g_pretend[i] = 0x1000800;
        if (tough && now - g_botStart < (DWORD)till * 1000) *(float*)(p + 0xFA4) = *(float*)(p + 0xFA8);
    }
    if (!ups) return;
    int near_ = 0, guards = 0, alive = 0;
    float w[3], a[MAXP + 1][3];
    for (int k = 0; k < ups; k++) WorldPos(P[up[k]].geom, a[k]);
    u8* pick = 0;
    int at = 0;
    bool armed = false;
    for (int k = 0; k < n; k++) {
        u8* g = all[k];
        if (Dead_(g)) continue;
        int type = *(int*)(g + 0x900);
        bool guard = type == 1 || type == 5;
        alive++;
        guards += guard;
        WorldPos(g, w);
        bool close = false;
        for (int j = 0; j < ups && !close; j++)
            close = fabsf(w[1] - a[j][1]) < 250 &&
                    (w[0] - a[j][0]) * (w[0] - a[j][0]) + (w[2] - a[j][2]) * (w[2] - a[j][2]) < 900 * 900;
        if (close) {
            near_++;
            continue;
        }
        if ((brought[k] && now - brought[k] < 5000) || (pick && (armed || !guard))) continue;
        pick = g;
        at = k;
        armed = guard;
    }
    if (now - told > 3000) {
        told = now;
        int after = 0;
        for (auto& g : g_guard) after += g.geom && g.grudge;
        Log("mob: %d people alive, %d of them guards; %d near the players, %d after somebody; %d brought so far, no room %d times; %d players alive",
            alive, guards, near_, after, sum, none, ups);
    }
    // from there to just before the player: a line that starts inside him always meets him
    if (!pick || near_ >= want || now - last < (DWORD)wait) return;
    last = now;
    int j = turn++ % ups;
    for (int s = 0; s < 12; s++) {
        float t = (s + turn) * .5236f, r = 260.0f + 70 * ((s + turn) % 4), x = cosf(t) * r, z = sinf(t) * r, h;
        if (!FloorAt(a[j][0] + x, a[j][1], a[j][2] + z, &h) || fabsf(h - a[j][1]) > 120) continue;
        float eye[3] = { a[j][0] + x, h + 142, a[j][2] + z };
        if (!Free(eye, -x * .8f, a[j][1] - h, -z * .8f)) continue;
        ((void(__cdecl*)(u32, float, float, float))0x5A0D50)(IdOf(*(u8**)(pick + 4)), a[j][0] + x, h + 2, a[j][2] + z);
        brought[at] = now;
        sum++;
        return;
    }
    none++;
}
