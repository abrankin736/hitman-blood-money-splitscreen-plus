// Wacky upgrade "X-ray scope" (wish of the owner, 27 December): whoever aims through a scope sees the bones of everybody, through
// walls as well. Drawn over the picture from the places of the bones (guide: ZLNKOBJ::GetBoneNrFromId, GetIKBoneMatPos; the
// numbers here are those of Animation::EBoneID, BoneAt turns them into eBoneID, which the question wants), so nobody behind a
// wall has to be drawn himself. Armed people are orange, the others pale blue.
static bool ThroughScope(int v) {
    u8* const g = (u8*)P[v].geom;
    if (!g || CamMode(v) != 3) return false;
    // while he raises it and puts it away he still sees with his own eyes
    u8* const c = ScopeCam();
    if (c && (v == g_camOf || SoloCam() ? *(u32*)(c + 0x2C) & 0x20 : P[v].scopeOn)) return true;
    const float lens = LensOf(v);
    return lens > 0.001f && lens < 0.8f;
}

static bool BoneAt(u8* g, int id, float* p) {
    // pelvis, spine, neck, head; left leg, right leg; left arm, right arm (PC 0x50B560 to 0x50B5C0: head 7, pelvis 2, hands 20,
    // 25)
    static const u8 ID[24] = { 0, 2, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 0, 0, 22, 23, 24, 25 };
    void** t = *(void***)g;
    const int nr = id > 0 && id < 24 && ID[id] ? ((int(__fastcall*)(void*, void*, int))t[0x274 / 4])(g, 0, ID[id]) : -1;
    float m[9];
    return nr >= 0 && ((bool(__fastcall*)(void*, void*, int, float*, float*))t[0x330 / 4])(g, 0, nr, m, p);
}

// Far away or out of sight nobody has usable bones (few of them, arms spread, or left behind where he was). He is drawn standing
// then, facing as he does. In cm: to the side, up, forward; the left half is the mirror image.
static void Standing(u8* g, bool armed, float (*p)[3], bool* has) {
    static const float AT[24][3] = { {},
                                     { 0, 95, 0 },
                                     { 0, 108, 0 },
                                     { 0, 126, 0 },
                                     { 0, 148, 0 },
                                     { 0, 167, 2 },
                                     { 9, 92, 0 },
                                     { 11, 50, 3 },
                                     { 12, 9, -2 },
                                     { 14, 3, 13 },
                                     { -9, 92, 0 },
                                     { -11, 50, 3 },
                                     { -12, 9, -2 },
                                     { -14, 3, 13 },
                                     {},
                                     { 19, 143, 0 },
                                     { 25, 116, -3 },
                                     { 26, 92, 6 },
                                     {},
                                     {},
                                     {},
                                     { -19, 143, 0 },
                                     { -25, 116, -3 },
                                     { -26, 92, 6 } },
                       GUN[2][3] = { { 22, 122, 14 }, { 8, 128, 40 } };
    float m[9], o[3];
    GetXf(g, m, o);  // slot 0x550 is another function for a 47
    float x = m[0], z = m[2], l = sqrtf(x * x + z * z);
    if (l < 0.01f) x = 1, z = 0, l = 1;
    x /= l, z /= l;
    for (int k = 1; k < 24; k++) {
        const float* a = armed && (k == 16 || k == 17) ? GUN[k - 16] : AT[k];
        has[k] = a[1] != 0;
        p[k][0] = o[0] + x * a[0] - z * a[2], p[k][1] = o[1] + a[1], p[k][2] = o[2] + z * a[0] + x * a[2];
    }
}

static void Skeleton(int v, u8* g, const RECT& r, D3DCOLOR col, float s, bool armed) {
    static const u8 FROM[][2] = { { 1, 2 },   { 2, 3 },  { 3, 4 },   { 4, 5 },   { 4, 15 },  { 15, 16 },
                                  { 16, 17 }, { 4, 21 }, { 21, 22 }, { 22, 23 }, { 1, 6 },   { 6, 7 },
                                  { 7, 8 },   { 8, 9 },  { 1, 10 },  { 10, 11 }, { 11, 12 }, { 12, 13 } };
    const float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top), *c = CamXf(v);
    float at[3], p[24][3], q[24][2], shift[3] = {};
    bool has[24] = {};
    WorldPos(g, at);
    for (int k = 1; k < 24; k++) has[k] = BoneAt(g, k, p[k]);
    if (!has[1]) return;
    for (int k = 2; k < 24; k++) {  // a 47 who is not drawn himself has bones in all sorts of places
        const float x = p[k][0] - p[1][0], y = p[k][1] - p[1][1], z = p[k][2] - p[1][2];
        if (!(x * x + y * y + z * z < 140 * 140.0f)) has[k] = false;
    }
    // whole: legs to the ankles and a head, nothing longer than a limb, and where he is
    bool whole = has[5] && has[8] && has[12] && fabsf(p[1][0] - at[0]) + fabsf(p[1][2] - at[2]) <= 120;
    for (auto& b : FROM)
        if (has[b[0]] && has[b[1]]) {
            const float x = p[b[0]][0] - p[b[1]][0], y = p[b[0]][1] - p[b[1]][1], z = p[b[0]][2] - p[b[1]][2];
            whole &= x * x + y * y + z * z < 75 * 75.0f;
        }
    // whoever lies keeps the bones there are
    const bool lies = Dead_(g) || (has[3] && fabsf(p[3][1] - p[1][1]) < 12 && fabsf(p[1][1] - at[1]) < 50);
    if (!whole && !lies) Standing(g, armed, p, has);
    // people far away have fewer bones: no head, no hands, no feet. Those are put where they would be.
    auto on = [&](int to, int from, int before, float times) {
        if (has[to] || !has[from] || !has[before]) return;
        for (int a = 0; a < 3; a++) p[to][a] = p[from][a] + (p[from][a] - p[before][a]) * times;
        has[to] = true;
    };
    on(4, 3, 2, 1), on(5, 4, 1, 0.3f), on(16, 15, 4, 1), on(17, 16, 15, 0.9f), on(22, 21, 4, 1), on(23, 22, 21, 0.9f);
    on(7, 6, 1, 1), on(8, 7, 6, 1), on(11, 10, 1, 1), on(12, 11, 10, 1);
    // out of sight nobody is animated: his bones may still be where he was seen last
    if (fabsf(p[1][0] - at[0]) + fabsf(p[1][2] - at[2]) > 120)
        shift[0] = at[0] - p[1][0], shift[1] = at[1] + 95 - p[1][1], shift[2] = at[2] - p[1][2];
    float size = 0;
    for (int k = 1; k < 24; k++) {
        if (!has[k]) continue;
        float d[3], f, rt, up, nx, ny;
        for (int a = 0; a < 3; a++) d[a] = p[k][a] + shift[a] - c[9 + a];
        FromCamera(v, d, f, rt, up);
        if (f < 50) return;
        Spot(v, f, rt, up, w, h, nx, ny);
        if (!(fabsf(nx) < 1 && fabsf(ny) < 1)) {
            has[k] = false;
            continue;
        }
        q[k][0] = r.left + w / 2 + nx * w / 2, q[k][1] = r.top + h / 2 - ny * h / 2;
    }
    if (has[1] && has[4]) size = sqrtf((q[4][0] - q[1][0]) * (q[4][0] - q[1][0]) + (q[4][1] - q[1][1]) * (q[4][1] - q[1][1]));
    const float thick = max(1.0f * s, min(7 * s, size * 0.045f));
    auto quad = [&](float ax, float ay, float bx, float by, float z, D3DCOLOR col) {
        const float x = bx - ax, y = by - ay, l = sqrtf(x * x + y * y);
        if (l < 0.5f) return;
        const float ox = -y / l * z, oy = x / l * z,
                    e[4][2] = { { ax + ox, ay + oy }, { bx + ox, by + oy }, { ax - ox, ay - oy }, { bx - ox, by - oy } };
        for (int k : { 0, 1, 2, 2, 1, 3 }) g_vert.push_back({ e[k][0] - 0.5f, e[k][1] - 0.5f, 0, 1, col, 0, 0 });
    };
    OvTex(0);
    for (int pass = 0; pass < 2; pass++) {  // a dark edge, then the bone
        const float z = pass ? thick : thick + 1.2f * s;
        const D3DCOLOR of = pass ? col : 0x90000814;
        for (auto& b : FROM)
            if (has[b[0]] && has[b[1]]) quad(q[b[0]][0], q[b[0]][1], q[b[1]][0], q[b[1]][1], z, of);
        if (has[5] && size > 2) {  // the skull
            const float o = max(size * 0.22f, 2.2f * s) + (pass ? 0 : 1.2f * s);
            for (int k = 0; k < 10; k++) {
                const float a = k * 0.6283f, e = a + 0.6283f;
                const float t[3][2] = { { q[5][0], q[5][1] },
                                        { q[5][0] + cosf(a) * o * 0.8f, q[5][1] + sinf(a) * o },
                                        { q[5][0] + cosf(e) * o * 0.8f, q[5][1] + sinf(e) * o } };
                for (auto& y : t) g_vert.push_back({ y[0] - 0.5f, y[1] - 0.5f, 0, 1, of, 0, 0 });
            }
        }
        if (has[3] && has[2] && size > 30 * s)  // some ribs, once he is large enough
            for (int k = 0; k < 3; k++) {
                const float t = k / 2.0f, x = q[2][0] + (q[3][0] - q[2][0]) * t, y = q[2][1] + (q[3][1] - q[2][1]) * t,
                            o = size * (0.16f + 0.05f * k);
                quad(x - o, y, x + o, y, z * 0.6f, of);
            }
    }
}

static int HandStep(int i, int k);  // ammo.h
static bool KitSays(int v);

// Is there something of these to draw on the picture? (menu.h)
static bool WackySeen() {
    if (!g_mission || Covered()) return false;
    static LONG level;
    static DWORD from;
    if (level != g_changes) level = g_changes, from = GetTickCount();
    if (GetTickCount() - from < 14000) return true;  // GearText (ammo.h)
    if (Opt(O_WSURPRISE) && GetTickCount() - g_botStart <= 10000) return true;
    for (int v = 1; v <= g_n; v++)
        if (KitSays(v)) return true;
    for (int v = 1; v <= g_n; v++)
        if (!Gone(v) && (HandStep(v, PLUS_NIGHT) || HandStep(v, PLUS_SCOPE) || WackyHas(v, W_XRAY)) && ThroughScope(v))
            return true;
    return false;
}

static void XrayText(int W, int H) {
    if (!g_mission || Covered()) return;
    for (int v = 1; v <= g_n; v++) {
        if (!WackyHas(v, W_XRAY) || Gone(v) || Watching(v) || HasMap(v)) continue;
        const bool on = ThroughScope(v);
        static bool was[MAXP + 1];
        if (on != was[v]) Log("wacky: player %d %s the x-ray scope, angle %.2f", v, on ? "looks through" : "leaves", LensOf(v));
        was[v] = on;
        if (!on) continue;
        const RECT r = PartOf(v, W, H);
        const float s = OvScale(H);
        float a[3], p[3];
        WorldPos(P[v].geom, a);
        auto show = [&](u8* g, bool armed) {
            WorldPos(g, p);
            const float x = p[0] - a[0], y = p[1] - a[1], z = p[2] - a[2];
            if (x * x + y * y + z * z < 15000 * 15000.0f) Skeleton(v, g, r, armed ? 0xE0FFA040 : 0xD0C8E8FF, s, armed);
        };
        for (auto& g : g_guard)
            if (g.geom && Human(g.geom) && !NotHere(g.geom))
                show(g.geom, ((u32(__fastcall*)(void*, void*))(*(void***)g.geom)[0x674 / 4])(g.geom, 0) != 0);
        for (int i = 1; i <= g_n; i++)
            if (i != v && !Gone(i)) show((u8*)P[i].geom, false);
    }
}
