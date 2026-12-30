// Lights on walls and furniture. PC 0x47FF10 collects the lights that reach an object: the first 12 switched-on ones of the
// object's list (base +0x54, low 24 bits; manager *(*(0x81F820)+0xB8)+0x52C4, table entry 2 gives the list), the rest is dropped.
// In the last mission at most 11 were used: this was not why walls turned black (see Stay).
// lightlog=1: says once a second how full these lists are, and for the first objects at the limit which lights were taken and
// which left out.
typedef u32(__cdecl* Lights_t)(void*, u8*, u8*);
static u8* g_lightBase;
static u32 g_lit[3];  // objects whose lights were looked up, the lights on them, and how many had none (report 172, draw.h)

// Report 172: the whole level black, only the sky is seen. The game looks up the lights of a thing once, when it is drawn for the
// first time. If they are not there in that moment it stays dark for good. So when most things of a new level found none, all are
// looked up again. litagain=0: not; darkstart=20 (test): the first 20 pictures of a level find no lights.
static struct {
    LONG level, from, last;
    u32 asked, none;
    int tries;
} g_litStart;

static void LitCount(u32& n) {
    auto& q = g_litStart;
    if (q.level != g_changes) memset(&q, 0, sizeof q), q.level = g_changes, q.from = q.last = g_frame;
    static const int dark = Ini("darkstart", 0);
    if (g_frame - q.from < dark) n = 0;
    q.asked++, q.none += !n;
}

static bool LitAgain() {
    static const bool on = Ini("litagain", 1) != 0;
    auto& q = g_litStart;
    if (!on || q.level != g_changes || q.tries == 3 || g_frame - q.last < 40 || q.asked < 100) return false;
    const bool dark = q.none * 2 > q.asked;
    if (dark) Log("lights: %lu of %lu things found none, all are looked up again (%d)", q.none, q.asked, q.tries + 1), q.tries++;
    q.asked = q.none = 0, q.last = g_frame;
    return dark;
}

// tielog=1: from where a tie is drawn
static bool IsTie(u8* base);

static void TieSeen(void* top, u8* base) {
    static int n;
    if (n++ < 6) {
        Log("tie: lit in view %d, base %p, list place %p", g_pass, base, *(void**)0x90C730);
        LogStack(top);
    }
}

static u32 __cdecl hLights(void* out, u8* base, u8* extra) {
    g_lightBase = base;
    static int tie = Ini("tielog", 0);
    if (tie && g_n > 1 && IsTie(base)) TieSeen(_AddressOfReturnAddress(), base);
    u32 n = ((Lights_t)0x47FF10)(out, base, extra);
    LitCount(n);
    g_lit[0]++, g_lit[1] += n, g_lit[2] += !n;
    static int log = Ini("lightlog", 0);
    if (!log) return n;
    static DWORD told;
    static int asked, most, full, said;
    asked++;
    if ((int)n > most) most = n;
    if (n >= 12) full++;
    DWORD now = GetTickCount();
    if (n >= 12 && said < 12) {
        static u8* seen[12];
        bool old = false;
        for (int k = 0; k < said; k++) old |= seen[k] == base;
        if (!old) {
            seen[said++] = base;
            u32 id = *(u32*)(base + 0x54) & 0xFFFFFF, c = 0;
            void* m = *(void**)(Engine() + 0x52C4);
            u8** l = m && id ? (*(u8 * *(__fastcall***)(void*, void*, u32*, u32)) m)[2](m, 0, &c, id) : 0;
            char b[1500] = "";
            int on = 0;
            for (u32 k = 0; l && k < c && k < 60 && strlen(b) < 1350; k++) {
                u8* q = l[k];
                if (*(u32*)(q + 0x3C) & 0x2400) continue;
                on++;
                const char* w = *(const char**)(q + 0x6C);
                sprintf_s(b + strlen(b), sizeof b - strlen(b), "%s%s", on == 13 ? " || LEFT OUT: " : " ",
                          w && Readable((void*)w, 4) ? w : "-");
            }
            const char* w = *(const char**)(base + 0x6C);
            Log("lights: '%s' is at the limit in view %d, list of %lu:%s", w && Readable((void*)w, 4) ? w : "-", g_side, c, b);
        }
    }
    if (now - told > 1000) {
        told = now;
        Log("lights: asked %d times, most %d, at the limit %d times", asked, most, full);
        asked = most = full = 0;
    }
    return n;
}

// shadowlog=1: on frames that are photographed, every shadow of every view: who casts it, how wide its picture is (tangents), how
// near and far it reaches. Call at 0x4B4EB3; esi = the caster's object.
static u8* g_caster;

static void __cdecl ShadowSize(void* out, float l, float r, float b, float t, float nr, float fr) {
    if (!g_shot || !g_pass || !g_caster) return;
    float w[3] = {};
    __try {
        WorldPos(g_caster, w);
        u8* base = *(u8**)(g_caster + 4);
        const char* n = GeomName(g_caster);
        Log("shadow view %d: %.40s %p (player %d) at %.0f %.0f %.0f, sides %.2f %.2f %.2f %.2f, from %.1f to %.1f", g_pass,
            n ? n : "-", base, IndexOf(g_caster), w[0], w[1], w[2], l, r, b, t, nr, fr);
    } __except (1) { Log("shadow view %d: unreadable caster %p", g_pass, g_caster); }
}

static void __cdecl ShadowCam2(void*, float, float, float, float, float, float, float, float, float, float);

static __declspec(naked) void hShadowCam() {
    __asm { mov g_caster, esi
    jmp ShadowCam2 }
}

static void __cdecl ShadowCam2(void* out, float l, float r, float b, float t, float nr, float fr, float x, float y, float w,
                               float h) {
    ShadowSize(out, l, r, b, t, nr, fr);
    ((void(__cdecl*)(void*, float, float, float, float, float, float, float, float, float, float))0x4880A0)(out, l, r, b, t, nr,
                                                                                                            fr, x, y, w, h);
}

// selflog=1: on photographed frames, for every body with a shadow on itself: is it asked for (0x4B5343), is it drawn (0x4B53F6),
// and which light is left out of the ordinary lighting because of it (0x4B898A). List of pairs body/light: drawer +0x587A0.
typedef bool(__fastcall* Pair_t)(void*, void*, u32, u32);

static u32 IdOf(int i) { return ((u32(__fastcall*)(void*, void*, void*))0x4628A0)(*(u8**)0x8B90C0, 0, *(u8**)(P[i].geom + 4)); }

static int WhoIs(u32 id) {
    for (int i = 1; i <= g_n; i++)
        if (IdOf(i) == id) return i;
    return 0;
}

static bool __fastcall hPairShadow(void* t, void* e, u32 a, u32 b) {
    bool r = ((Pair_t)0x4AF030)(t, e, a, b);
    if (g_shot && (WhoIs(a) || WhoIs(b)))
        Log("  self shadow view %d: asked for p%d, pair %lx %lx, already done %d", g_pass, WhoIs(a) + WhoIs(b), a, b, r);
    return r;
}

// A body that throws a shadow on itself gets that lamp from the shadow step and not from the ordinary lighting. A 47's tie loses
// the lamp too but gets nothing from the shadow step: in the shade it turned black, also in the untouched game with one player
// (observed, report 40). A tie in a player's colour keeps its lamp, or nobody could see the colour there (owner, 24 December);
// the red one of a single player is left as the original has it. tielight=0: never, 1: always.
static bool TiesDyed();

static bool IsTie(u8* base) {
    for (int i = 1; base && i <= max(g_n, 1); i++) {
        u8* t = P[i].geom ? *(u8**)(P[i].geom + 0xFD8) : 0;
        if (t && Readable(t, 8) && *(u8**)(t + 4) == base) return true;
    }
    return false;
}

static bool __fastcall hPairLight(void* t, void* e, u32 a, u32 b) {
    static int keep = Ini("tielight", 2), log = Ini("selflog", 0);
    bool r = ((Pair_t)0x4AF030)(t, e, a, b), tie = r && keep && IsTie(g_lightBase) && (keep == 1 || TiesDyed());
    if (r && log && g_shot)
        Log("  self shadow view %d: light %s the ordinary lighting of p%d%s, pair %lx %lx", g_pass,
            tie ? "stays in" : "left out of", WhoIs(a) + WhoIs(b), tie ? "'s tie" : "", a, b);
    return r && !tie;
}

static void __cdecl hSelfDraw(void* a, void* b, u8** list, u32 n, void* c, float d, int kind, int mask, int x) {
    if (g_shot) {
        char t[300] = "";
        for (u32 k = 0; k < n && k < 12; k++)
            sprintf_s(t + strlen(t), sizeof t - strlen(t), " %p/%x/%x", list[k], list[k][0x2D],
                      *(unsigned short*)(list[k] + 0x30));
        int who = 0;
        for (int i = 1; i <= g_n; i++)
            if (n && EntryOf(P[i].geom) == list[0]) who = i;
        Log("  self shadow view %d: drawn for p%d, %lu parts:%s", g_pass, who, n, t);
    }
    ((void(__cdecl*)(void*, void*, u8**, u32, void*, float, int, int, int))0x4B1950)(a, b, list, n, c, d, kind, mask, x);
}

static void SelfHook() {
    if (Ini("selflog", 0) && (!PatchCall(0x4B5343, 0x4AF030, hPairShadow) || !PatchCall(0x4B53F6, 0x4B1950, hSelfDraw)))
        Log("self shadow code differs");
}

static void LightsHook() {
    SelfHook();
    if (!PatchCall(0x4B898A, 0x4AF030, hPairLight)) Log("self shadow light differs");
    if (Ini("shadowlog", 0) && !PatchCall(0x4B4EB3, 0x4880A0, hShadowCam)) Log("shadow camera call differs");
    if (!PatchCall(0x4B88E8, 0x47FF10, hLights) || !PatchCall(0x4B1FC8, 0x47FF10, hLights)) Log("light list code differs");
}

// Test: poke=90C858:1,... writes these numbers into the game's own debug switches before every frame (0x90C850 no lighting at
// all, 0x90C854 and 0x90C860 shadows are not drawn, 0x90C858 shadows are not applied).
static void Poke() {
    static char s[200];
    static bool read;
    if (!read) {
        read = true;
        char f[MAX_PATH];
        sprintf_s(f, "%s\\splitscreen.ini", g_dir);
        GetPrivateProfileStringA("test", "poke", "", s, sizeof s, f);
        if (*s) Log("poke %s", s);
    }
    for (char* p = s; *p;) {
        u32 a = strtoul(p, &p, 16);
        if (*p == ':') *(u32*)a = strtoul(p + 1, &p, 16);
        if (*p) p++;
    }
}

// Test: relight=1 has the lights of every object worked out again in every view (entry +0x30: 0x10 has lights to work out, 0x20
// also for materials that are not marked as changed), 2: only for the further views, 3: only for the first.
static void Relight(u8* draw, int view) {
    static int on = Ini("relight", 0);
    if (!(view == 1 && LitAgain()) && (!on || (on == 2 && view == 1) || (on == 3 && view > 1))) return;
    u32 m = *(u32*)(draw + 0x27F84);
    if (m > 8192) return;
    for (u32 i = 0; i < m; i++) *(unsigned short*)(*(u32*)(draw + 0x27F88 + i * 4) + 0x30) |= 0x30;
}

// Shadows of a body on itself (folds in the clothes) take a quarter of the drawing time in crowded places. selfshadow=1: always
// drawn, as in the original (the owner wants no savings that can be seen). 2: with three or four views they are
// left out from the moment the game falls below 50 frames per second for two seconds, until the next level (the game's own switch
// 0x90C854); everybody gets a little darker then. 0: never with several views.
static double Ms();
static bool g_slim;

static void Slim(bool several, int views) {
    static int test = Ini("selfshadow", -1);
    int mode = test >= 0 ? test : Opt(O_SLIM) ? 2 : 1;
    if (mode == 1) {
        if (g_slim) g_slim = false, *(int*)0x90C854 = 0;
        return;
    }
    static double last;
    static float slow;
    double now = Ms();
    float ms = (float)(now - last);
    last = now;
    int& off = *(int*)0x90C854;
    if (!several || views < 3) {
        slow = 0;
        if (off) off = 0;
        return;
    }
    if (ms < 200) slow = ms > 20.5f ? slow + ms : max(0.0f, slow - 2 * ms);
    if (!g_slim && (mode == 0 || slow > 2000)) {
        g_slim = true;
        Log("too slow: bodies no longer cast shadows on themselves");
    }
    off = g_slim;
}

static void LightsForget() { g_slim = false; }
