// Every 47 is animated; test lines about hidden parts.

// Test hidelog=1: "is this part of him hidden in this view?" (0x5EAB30, table entry 0xE8; guide: ZHitman3::WantViewPrimHide),
// asked for player 1: who asks, in which view, how often yes and no.
typedef u32(__fastcall* Hide_t)(u8*, void*, u32, u32);
static Hide_t oHide;

static struct {
    void* from;
    int side, first, yes, no;
} g_hides[64];

static u32 __fastcall hHide(u8* geom, void* e, u32 lod, u32 first) {
    u32 r = oHide(geom, e, lod, first);
    if (IndexOf(geom) == 1)
        for (auto& h : g_hides) {
            if (!h.from) h.from = _ReturnAddress(), h.side = g_side, h.first = first & 255;
            if (h.from == _ReturnAddress() && h.side == g_side && h.first == (int)(first & 255)) {
                (r & 255 ? h.yes : h.no)++;
                break;
            }
        }
    return r;
}

typedef void(__fastcall* Parts_t)(u8*, void*, u32, u32, u32, u32, u32, u32);

static struct {
    int side;
    u32 level, mask, kind, layer, asks, flags;
    int n;
} g_parts[96];

static void __fastcall hParts(u8* rec, void* e, u32 out, u32 mask, u32 kind, u32 asks, u32 p6, u32 first) {
    if (rec == EntryOf(P[1].geom))
        for (auto& q : g_parts) {
            u32 f = *(unsigned short*)(rec + 0x30);
            if (!q.n) q = { g_side, rec[0x29], mask & 255, kind, rec[0x2D], asks & 255, f, 0 };
            if (q.side == g_side && q.level == rec[0x29] && q.mask == (mask & 255) && q.kind == kind && q.layer == rec[0x2D] &&
                q.asks == (asks & 255) && q.flags == f) {
                q.n++;
                break;
            }
        }
    ((Parts_t)0x476840)(rec, e, out, mask, kind, asks, p6, first);
}

// which detail level (s[7]: a bit) for the camera at s[1]: none at all when the camera is behind both of the planes at +0x94
typedef void(__fastcall* Level_t)(u8*, void*, float*);
static Level_t oLevel;

static void __fastcall hLevel(u8* rec, void* e, float* s) {
    oLevel(rec, e, s);
    static DWORD at;
    static int left;
    if (GetTickCount() - at > 1000) at = GetTickCount(), left = 6;
    if (rec != EntryOf(P[1].geom) || !g_side || left < 1) return;
    left--;
    float* c = CamXf(g_side);
    float* q = *(float**)(rec + 0x94);
    u8* cam = CamGeom();
    Log("  level p1 in view %d: %lx, asked from %.0f %.0f %.0f, camera of this view %.0f %.0f %.0f, planes %p: %.2f %.2f %.2f %.1f / %.2f %.2f %.2f %.1f; his place %.0f %.0f %.0f",
        g_side, *(u32*)(s + 7), s[1], s[2], s[3], c[9], c[10], c[11], q, q ? q[0] : 0, q ? q[1] : 0, q ? q[2] : 0, q ? q[3] : 0,
        q ? q[4] : 0, q ? q[5] : 0, q ? q[6] : 0, q ? q[7] : 0, *(float*)(rec + 0x6C), *(float*)(rec + 0x70),
        *(float*)(rec + 0x74));
    (void)cam;
}

static void HideLine() {
    static DWORD at;
    DWORD now = GetTickCount();
    if (!oHide || now - at < 1000) return;
    at = now;
    char b[900] = "";
    int k = 0;
    for (auto& h : g_hides)
        if (h.from && k < 850)
            k += sprintf_s(b + k, sizeof b - k, " %p view %d%s: hidden %d shown %d |", h.from, h.side, h.first ? " first" : "",
                           h.yes, h.no);
    memset(g_hides, 0, sizeof g_hides);
    Log("hide p1:%s", b);
    for (auto& q : g_parts)
        if (q.n)
            Log("  parts p1 view %d: level %lx of %lx, kind %lx, layer %lx of %lx, flags %lx, %d times", q.side, q.level, q.mask,
                q.kind, q.layer, q.asks, q.flags, q.n);
    memset(g_parts, 0, sizeof g_parts);
}

static void AnimLine() {
    char b[800];
    int k = 0;
    for (int i = 1; i <= g_n; i++) {
        k += sprintf_s(b + k, sizeof b - k,
                       " p%d: %d/%d/%d/%d/%d first %d bones flag %d switch %d reach %.0f stretched %d gone %d of %d |", i,
                       g_anim[i][0], g_anim[i][1], g_anim[i][2], g_anim[i][3], g_anim[i][4], g_animFirst[i], P[i].geom[0x104C],
                       *(int*)(g_bend[i] + 0x38), g_reach[i], g_stretched[i], g_gone[i], g_views2[i]);
        g_reach[i] = 0;
        memset(g_anim[i], 0, sizeof g_anim[i]);
    }
    Log("animated outside/in view 1/2/3/4:%s", b);
}

// Bodies in view are animated by 0x475F90: it looks for the first 47 in the list, animates him and stops looking; then come all
// the others that are no 47. A second 47 in the same
// view was never animated: he slid along or stood with his arms out. Here every 47 gets his turn. (0x99B354/58: type number and
// mask of the class.)
static void __fastcall hAnimate(void* t, void* e, u32* list) {
    typedef void(__fastcall * One_t)(void*, void*, u32***);
    typedef u32(__fastcall * Type_t)(void*, void*);
    typedef u8*(__fastcall * Base_t)(void*, void*);
    for (int pass = 0; pass < 2; pass++)
        for (u32 i = 1; i <= list[0]; i++) {
            u32** at = (u32**)(list + i);
            u8* base = (*(Base_t**)*at)[0x28 / 4](*at, 0);
            u8* geom = *(u8**)(base + 0x60);
            bool is47 = ((*(Type_t**)geom)[0x34 / 4](geom, 0) & *(u32*)0x99B358) == *(u32*)0x99B354;
            if (is47 == !pass) ((One_t)0x4752B0)(t, 0, &at);
        }
}

static bool KeepLight() {
    static int on = Ini("keeplight", 1);
    return on != 0;
}

// marks of a drawing record that are not put back before the next view
static unsigned short Stay() {
    static int holes = Ini("keepholes", 1);
    return (KeepLight() ? 0x30 : 0) | (holes && !(g_abOld & 4) ? 0x400 : 0);
}

static int MinViews() {
    static int n = Ini("views", 0);
    return n;
}
