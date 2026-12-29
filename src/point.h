// Pointing (wish of the owner): the right stick held in (until 29 December the map button, now for leaning), or F or the middle
// mouse button for player 1, marks who or what a player looks at, for everybody and for eight
// seconds. A person is followed, a place stays. Nothing in the game knows about it.
// Nearest person to the crosshair whom no wall hides, otherwise the first thing the view meets (Blocked, mask 0x20: what stops
// sight). The mark is drawn like the one of the contracts, in the colour of the one who points.
static const DWORD POINT_LASTS = 8000;

static struct {
    u8* who;
    u32 ref;
    float at[3];
    DWORD since;
} g_point[MAXP + 1];

static void PointAt(int i) {
    if (g_n < 2 || Paused() || InvOpen(i) || HasMap(i) || !Fit(i)) return;
    float* c = CamXf(i);
    float from[3] = { c[9], c[10], c[11] }, dir[3] = { c[0], c[1], c[2] }, hit[3];
    bool wall = Blocked(from, dir[0] * 10000, dir[1] * 10000, dir[2] * 10000, 0x20, hit);
    float reach = wall ? sqrtf((hit[0] - from[0]) * (hit[0] - from[0]) + (hit[1] - from[1]) * (hit[1] - from[1]) +
                               (hit[2] - from[2]) * (hit[2] - from[2]))
                       : 10000;
    static u8* all[600];
    int n = Everybody(all, 600);
    u8* best = 0;
    float least = 1;
    for (int k = 0; k < n; k++) {
        if (NotHere(all[k])) continue;
        float p[3], d[3];
        WorldPos(all[k], p);
        p[1] += Dead_(all[k]) ? 20 : 100;
        float f = 0;
        for (int j = 0; j < 3; j++) d[j] = p[j] - from[j], f += d[j] * dir[j];
        if (f < 80 || f > reach + 60) continue;
        float side = sqrtf(powf(d[0] - dir[0] * f, 2) + powf(d[2] - dir[2] * f, 2)) / (45 + f * .02f),
              up = fabsf(d[1] - dir[1] * f) / (110 + f * .02f), off = max(side, up);
        if (off < least) least = off, best = all[k];
    }
    if (!best && !wall) return;
    auto& q = g_point[i];
    q.who = best;
    q.ref = best ? IdOf(*(u8**)(best + 4)) : 0;
    memcpy(q.at, hit, 12);
    q.since = GetTickCount();
    static int said;
    if (said++ < 100) Log("point: player %d shows %s, %.0f away", i, best ? WhoIs(best) : "a place", best ? 0 : reach);
}

static void PointFrame() {  // once a frame
    if (g_n < 2) {
        memset(g_point, 0, sizeof g_point);
        return;
    }
    DWORD now = GetTickCount();
    for (int i = 1; i <= g_n; i++) {
        auto& q = g_point[i];
        if (q.since && (now - q.since > POINT_LASTS || (q.who && ((u8 * (__cdecl*)(u32))0x4E5110)(q.ref) != q.who))) q.since = 0;
        Pad& p = PadOf(i);
        if (p.on && !g_naming && (p.held & Mine(p, P_RS))) PointAt(i);
    }
    static bool was;
    bool is = KeysHere() && !g_naming && ((GetAsyncKeyState(VK_MBUTTON) | GetAsyncKeyState('F')) & 0x8000);
    if (is && !was) PointAt(1);
    was = is;
}

static void PointText(int W, int H) {
    if (g_n < 2 || Paused() || !g_two) return;
    float s = OvScale(H) * 0.85f;
    DWORD now = GetTickCount();
    for (int v = 1; v <= g_n; v++) {
        if (InvOpen(v) || HasMap(v) || Watching(v)) continue;
        RECT r = PartOf(v, W, H);
        float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top), *c = CamXf(v);
        for (int i = 1; i <= g_n; i++) {
            auto& o = g_point[i];
            if (!o.since) continue;
            float p[3], a[3], d[3], f, rt, up;
            if (o.who)
                WorldPos(o.who, p), p[1] += 200;
            else
                memcpy(p, o.at, 12);
            WorldPos(P[v].geom, a);
            float far_ =
                sqrtf((p[0] - a[0]) * (p[0] - a[0]) + (p[1] - a[1]) * (p[1] - a[1]) + (p[2] - a[2]) * (p[2] - a[2])) / 100;
            for (int k = 0; k < 3; k++) d[k] = p[k] - c[9 + k];
            FromCamera(v, d, f, rt, up);
            float nx = rt > 0 ? 9.0f : -9.0f, ny = 0;
            if (f > 1) Spot(v, f, rt, up, w, h, nx, ny);
            bool off = f <= 1 || fabsf(nx) > .92f || fabsf(ny) > .8f;
            float x = r.left + w / 2 + max(-.46f, min(.46f, nx / 2)) * w, y = r.top + h / 2 - max(-.36f, min(.4f, ny / 2)) * h,
                  left = (POINT_LASTS - min(POINT_LASTS, now - o.since)) / 1000.0f;
            DWORD al = (DWORD)(255 * min(1.0f, left)), col = (ColourOf(i) & 0xFFFFFF) | al << 24;
            auto shape = [&](float z, D3DCOLOR q) {
                OvTex(0);
                auto tri = [&](float ax, float ay, float bx, float by, float cx, float cy) {
                    float pt[3][2] = { { ax, ay }, { bx, by }, { cx, cy } };
                    for (auto& t : pt) g_vert.push_back({ t[0] - .5f, t[1] - .5f, 0, 1, q, 0, 0 });
                };
                float side = f <= 1 || fabsf(nx) > .92f ? (nx > 0 ? 1.0f : -1.0f) : 0;
                if (off && side != 0)
                    tri(x + side * z, y, x - side * z * .7f, y - z, x - side * z * .7f, y + z);
                else if (off) {
                    float u = ny > 0 ? -1.0f : 1.0f;
                    tri(x, y + u * z, x - z, y - u * z * .7f, x + z, y - u * z * .7f);
                } else {
                    tri(x, y - z, x + z * .75f, y, x, y + z);
                    tri(x, y - z, x, y + z, x - z * .75f, y);
                }
            };
            shape(10 * s, (al * 7 / 8) << 24);
            shape(7.5f * s, col);
            char t[60];
            if (i == v)
                sprintf_s(t, "%.0f m", far_);
            else
                sprintf_s(t, "%s: %.0f m", Who(i), far_);
            float tw = OvWidth(F_MENU, t, s), tx = max(r.left + 6 * s, min(r.right - tw - 6 * s, x - tw / 2));
            OvLine(F_MENU, tx + s, y + 13 * s, s, t, (al * 3 / 4) << 24);
            OvLine(F_MENU, tx, y + 12 * s, s, t, col);
        }
    }
}
