// Arms, bending and the question "is he in first person?".

static u8 g_bend[MAXP + 1][0x3C];
static bool g_bendInit;

static void Bend(int i, int v) {
    int& set = *(int*)(g_bend[i] + 0x38);
    if (g_shot && (set != -1 || g_body[i].bones)) Log("  bend p%d: %d -> %d (in view %d)", i, set, v, g_side);
    if (set == -1 || set == v) return;
    u8*& slot0 = *(u8**)(GameData() + 0xA20);
    u8* was = slot0;
    slot0 = P[i].geom;
    memcpy((void*)0x8EAE18, g_bend[i], 0x3C);
    ((void(__cdecl*)(int))0x46E0B0)(v);
    memcpy(g_bend[i], (void*)0x8EAE18, 0x3C);
    slot0 = was;
    *(int*)0x8EAE50 = -1;
}

// Every view animates the bodies in it anew: his own view the first-person arms, everybody else's the normal body. What was drawn
// last stayed, and the game measures from it where his gun points: the laser, and with it the shot, of somebody in first person
// went off to the side as soon as
// another view (or a scene's camera) after his own had him in the picture (report 69; run lq1: 24 degrees too high). With one
// player the pose of his own view stays. So it is noted at the end of his view and put back after the last one. fparms=0: the old
// fault.
static struct Arms {
    float b[256 * 12];
    u8 bend[0x3C];
    u8* geom;
    int n;
    LONG frame;
} g_arms[MAXP + 1];

static float* BonesOf(u8* geom, int& n) {
    u8* model = Readable(geom + 0x6C, 4) ? *(u8**)(geom + 0x6C) : 0;
    if (!model || !Readable(model + 0x1FC, 0x9C)) return 0;
    n = *(int*)(model + 0x1FC);
    float* b = *(float**)(model + 0x294);
    return b && n >= 2 && n <= 256 ? b : 0;
}

static void ArmsNote(int i) {
    if (i < 1 || i > g_n || !g_body[i].bones) return;
    Arms& a = g_arms[i];
    int n;
    float* b = BonesOf(P[i].geom, n);
    if (!b) return;
    memcpy(a.b, b, n * 48);
    memcpy(a.bend, g_bend[i], 0x3C);
    a.n = n;
    a.geom = P[i].geom;
    a.frame = g_frame;
}

static void ArmsBack() {
    for (int i = 1; i <= g_n; i++) {
        Arms& a = g_arms[i];
        int n;
        if (a.frame != g_frame || a.geom != P[i].geom || !a.n) continue;
        float* b = BonesOf(P[i].geom, n);
        if (b && n == a.n) {
            static int said;
            if (said < 4 && memcmp(b, a.b, n * 48))
                said++, Log("player %d: his first-person arms are back after the other views", i);
            memcpy(b, a.b, n * 48);
            memcpy(g_bend[i], a.bend, 0x3C);
        }
        a.n = 0;
    }
}

static void __cdecl hBend(int v) {
    if (g_n < 2) {
        ((void(__cdecl*)(int))0x46E0B0)(v);
        return;
    }
    int who = Viewer() ? Viewer() : g_player;
    for (int i = 1; i <= g_n; i++) Bend(i, i == who ? v : 0);
}

// "Is he in first person?" (0x5F1030, table entry 0x540; guide: ZHitman3::IsFirstPersonCamera) is answered from the camera, which
// all 47s share. In a first person view every 47 in sight
// therefore had his head and shoulders put to that camera: long shreds of somebody standing far away. Only the player whose view
// or turn it is asks the camera; others in a view look
// ordinary, and outside the views each one's own flag (+0x104C) answers.
typedef bool(__fastcall* First_t)(void*, void*);
static First_t oFirst;
static bool g_askAll;  // test (askall=1): the old fault back, to see that the check below notices it

static bool __fastcall hFirst(u8* geom, void* e) {
    int i = g_n < 2 || g_askAll ? 0 : IndexOf(geom);
    if (!i || i == (Viewer() ? Viewer() : g_player)) return oFirst(geom, e);
    return Viewer() ? false : geom[0x104C] != 0;
}

// Check: how far the furthest bone of a freshly animated 47 is from his middle (bones: 0x30 bytes each, place at +0x24, relative
// to him). More than 300 = stretched.
static float g_reach[MAXP + 1];
static int g_stretched[MAXP + 1];

// A bone can also sit in its place and still be drawn out itself (rows of its matrix longer than 1): the skin on it then goes far
// away. And two tables are shared by all 47s: the resting pose (model +4, 0x1C a bone) and the bone definitions (table entry
// 0x288, 0x40 a bone).
// Reported: a line from the mouth of every 47 at once.
static void Bones2(u8* geom, int i) {
    u8* model = *(u8**)(geom + 0x6C);
    float* b = *(float**)(model + 0x294);
    int n = *(int*)(model + 0x1FC);
    if (!b || n < 2 || n > 256) return;
    static int said, bent[256];
    for (int k = 1; k < n; k++)
        for (int r = 0; r < 3; r++) {
            float *v = b + k * 12 + r * 3, l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            if (!(l < 1.3f) && bent[k]++ < 3 && said++ < 60)
                Log("BONE DRAWN OUT p%d in view %d: bone %d of %d, row %d is %.2f long; %.2f %.2f %.2f / %.2f %.2f %.2f / %.2f %.2f %.2f at %.1f %.1f %.1f",
                    i, g_side, k, n, r, l, b[k * 12], b[k * 12 + 1], b[k * 12 + 2], b[k * 12 + 3], b[k * 12 + 4], b[k * 12 + 5],
                    b[k * 12 + 6], b[k * 12 + 7], b[k * 12 + 8], b[k * 12 + 9], b[k * 12 + 10], b[k * 12 + 11]);
        }

    static struct Copy {
        u8 *of[2], *was[2];
        int n;
    } copy[MAXP + 1];

    static DWORD at[MAXP + 1];
    DWORD now = GetTickCount();
    if (now - at[i] < 1000) return;
    at[i] = now;
    Copy& c = copy[i];
    u8* cur[2] = { *(u8**)(model + 4), ((u8 * (__fastcall*)(void*, void*))(*(u32**)geom)[0x288 / 4])(geom, 0) };
    const int size[2] = { 0x1C, 0x40 };
    for (int j = 0; j < 2; j++) {
        u32 len = n * size[j];
        if (!cur[j] || !Readable(cur[j], len)) continue;
        if (c.of[j] != cur[j] || c.n != n || !c.was[j]) {
            free(c.was[j]);
            c.was[j] = (u8*)malloc(len);
            memcpy(c.was[j], cur[j], len);
            c.of[j] = cur[j];
            static int first;
            if (first++ < 12) Log("bones: p%d %s at %p, %d bones", i, j ? "definitions" : "resting pose", cur[j], n);
            continue;
        }
        if (memcmp(c.was[j], cur[j], len)) {
            for (u32 k = 0; k < len; k += 4)
                if (*(u32*)(c.was[j] + k) != *(u32*)(cur[j] + k) && said++ < 60)
                    Log("BONE TABLE CHANGED p%d: %s, bone %lu +%lx: %f -> %f (%lx)", i, j ? "definitions" : "resting pose",
                        k / size[j], k % size[j], *(float*)(c.was[j] + k), *(float*)(cur[j] + k), *(u32*)(cur[j] + k));
            memcpy(c.was[j], cur[j], len);
        }
    }
    c.n = n;
}

static void Reach(u8* geom, int i) {
    u8* model = *(u8**)(geom + 0x6C);
    float* b = *(float**)(model + 0x294);
    int n = *(int*)(model + 0x1FC);
    if (!b || n < 2 || n > 256) return;
    float far2 = 0;
    for (int k = 2; k < n; k++) {
        float x = b[k * 12 + 9] - b[12 + 9], y = b[k * 12 + 10] - b[12 + 10], z = b[k * 12 + 11] - b[12 + 11],
              d = x * x + y * y + z * z;
        if (!(d <= far2)) far2 = d;
    }
    float r = sqrtf(far2);
    if (!(r <= g_reach[i])) g_reach[i] = r;
    if (!(r <= 300)) {
        g_stretched[i]++;
        static int said;
        if (said++ < 10) Log("STRETCHED p%d in view %d: a bone %.0f from his middle", i, g_side, r);
    }
}

// how often each body was animated, per view (0 = outside the views)
static int g_anim[MAXP + 1][MAXP + 1], g_animFirst[MAXP + 1];

static void BigHead(u8* geom);  // wacky.h

static void __cdecl AnimDone(u8* geom) {
    if (!g_bendInit || g_n < 2) {
        for (auto& b : g_bend) *(int*)(b + 0x38) = -1;
        g_bendInit = true;
    }
    if (g_n < 2) {
        BigHead(geom);
        ((void(__cdecl*)())0x46EEB0)();
        return;
    }
    int i = IndexOf(geom);
    if (i) {
        Reach(geom, i);
        Bones2(geom, i);
    }
    BigHead(geom);
    g_anim[i][g_side]++;
    g_animFirst[i] = Viewer() ? g_body[i].bones : geom[0x104C];
    if (!i) return;
    *(int*)(g_bend[i] + 0x38) = -1;
    if (Viewer() ? i == Viewer() && g_body[i].bones : geom[0x104C]) {
        *(int*)(g_bend[i] + 0x38) = 1;
        Bend(i, 0);
    }
}

// esi = the body that has just been animated
static __declspec(naked) void hAnimDone() {
    __asm { push esi }
    __asm { call AnimDone }
    __asm { add esp, 4 }
    __asm { ret }
}

static void Seen() {
    int i = Viewer();
    if (!i || !g_cam || *(int*)(g_cam + 0xD0) != 1 || g_body[i].bones) return;
    u8* e = EntryOf(P[i].geom);
    g_views2[i]++;
    static int gap[MAXP + 1];
    if (e && (*(unsigned short*)(e + 0x30) & 1)) {
        gap[i] = 0;
        return;
    }
    // his view shows the map; he falls (test bots are sometimes put down below the floor)
    if (HasMap(i) || Watching(i) || State(P[i].geom) == 7 || (g_filmAt && GetTickCount() - g_filmAt < 500)) return;
    g_gone[i]++;
    static int said;
    if (++gap[i] > 30 && said++ < 12) {
        float* c = CamXf(i);
        float w[3];
        WorldPos(P[i].geom, w);
        float d[3] = { w[0] - c[9], w[1] - c[10], w[2] - c[11] }, front, right, up;
        FromCamera(i, d, front, right, up);
        Log("GONE p%d is not in his own view: record %p flags %x, base flags %lx, %.0f in front, %.0f right, %.0f up of the camera, camera room %lx",
            i, e, e ? *(unsigned short*)(e + 0x30) : 0, *(u32*)(*(u8**)(P[i].geom + 4) + 0x3C), front, right, up,
            *(u32*)(CamGeom() + 0x15C));
    }
}
