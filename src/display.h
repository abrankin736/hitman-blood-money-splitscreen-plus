// Display per view: place, size, health, compass.

// ---- on-screen display ----
// Menus of the display (guide: ZOSD::DrawBufferViewUpdate draws pick-up, action, drop, container). Everybody sees his own
// (UiSwap); without that they are player 1's.
typedef void(__fastcall* Menu_t)(void*, void*, void*, void*, void*, void*);

template<u32 F> static void __fastcall hMenu(void* t, void* e, void* a, void* b, void* c, void* d) {
    if (g_side < 2 || g_uiOf == g_side) ((Menu_t)F)(t, e, a, b, c, d);
}

// Everything on the display ends in this one Draw(buffer, camera, matrix, position). Side by side only the middle half of the
// picture is kept, so what lies outside is moved in.
static Menu_t oDraw;
static bool g_inHud, g_inHudY;
static int g_drawDepth;
typedef void*(__fastcall* Sprites_t)(void*, void*, u32, void*, const float*, const float*, u32, u32, u32);
static Sprites_t oSprites;
static void* __fastcall hSprites(void*, void*, u32, void*, const float*, const float*, u32, u32, u32);

static void __fastcall hDraw(void* t, void* e, void* a, void* b, void* c, float* pos) {
    float q[3], w = 0;
    if (g_inHud && !g_drawDepth && pos) {
        w = (float)*(int*)(*(u8**)0x81F820 + 0x84);
        memcpy(q, pos, 12);
        if (q[0] < w / 4)
            q[0] += w / 4;
        else if (q[0] > w * 3 / 4)
            q[0] -= w / 4;
        pos = q;
    }
    if (g_inHudY && !g_drawDepth && pos) {
        w = (float)*(int*)(*(u8**)0x81F820 + 0x88);
        memcpy(q, pos, 12);
        if (q[1] < w / 4)
            q[1] += w / 4;
        else if (q[1] > w * 3 / 4)
            q[1] -= w / 4;
        pos = q;
    }
    g_drawDepth++;
    oDraw(t, e, a, b, c, pos);
    g_drawDepth--;
}

// It is laid out for the whole screen. Side by side each player sees only the middle half of his picture, so it is moved inwards
// while it is drawn; in the 2x2 grid nothing
// is cut off. Each player gets his own health and compass.
// ZWeaponDisplay::SetCurrentItem
typedef void(__fastcall* SetItem_t)(void*, void*, int, int);
static SetItem_t oSetItem;

static void __fastcall hSetItem(void* t, void* e, int type, int large) {
    g_boxType[g_player] = type;
    oSetItem(t, e, type, large);
}

// name and bullets of the current player's weapon, written into the shared text objects just before his box is drawn
static void BoxTexts(u8* o, int i) {
    // Setting a text frees its letters, and the draw buffer still points at them until the view is finished: so only at the first
    // call of a view.
    static u32 frame;
    static int pass;
    if (frame == g_frame && pass == g_pass) return;
    frame = g_frame;
    pass = g_pass;
    u8* wd = *(u8**)(o + 0x9C);
    static int told;
    if (told < 8) {
        told++;
        Log("weapon box of player %d in view %d: shown %d, bullets shown %d (%d/%d), kind %d", i, g_pass, wd ? wd[0xA0] : -1,
            wd ? wd[0xA1] : -1, wd ? *(int*)(wd + 0x98) : -1, wd ? *(int*)(wd + 0x9C) : -1, g_boxType[i]);
    }
    if (!wd || !wd[0xA0]) return;
    typedef void(__fastcall * Text_t)(void*, void*, const char*);
    typedef void(__fastcall * Alpha_t)(void*, void*, int);
    int a = i == 1 ? (int)(*(float*)(wd + 0x70) * 254) : 254;
    auto put = [&](int at, const char* s) {
        for (int k = 0; k < 2; k++)
            if (u8* x = *(u8**)(wd + at + k * 4)) {
                (*(Text_t**)x)[0x240 / 4](x, 0, s);
                (*(Alpha_t**)x)[0x214 / 4](x, 0, a);
            }
    };
    char path[256], n[32];
    sprintf_s(path, "AllLevels/Items/%s/Shortname", ((const char*(__cdecl*)(int))0x648CA0)(g_boxType[i]));
    void* res = *(void**)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0x98);
    typedef const char*(__fastcall * Res_t)(void*, void*, const char*, const char*);
    if (const char* name = (**(Res_t**)res)(res, 0, "", path)) put(0x30, name);
    if (wd[0xA1]) {
        sprintf_s(n, "%d/%d", *(int*)(wd + 0x98), *(int*)(wd + 0x9C));
        put(0x8C, n);
    }
}

// The keys beside "pick up", "do" and "drop" (OSD +0x1C0, +0x1E8, +0x1D4; guide: m_rButtonSymbolChar_PcOnly) are plain texts:
// +0x40, outline +0x44, +0x48 = needs the wide frame. The game writes the keyboard's names (0x66D9E0). Who plays with a
// controller
// sees the button of his own make there. Written at the start of a view, like the weapon's name, and only if the last view had
// other ones.
static void KeyLabels(u8* o, int i) {
    static u32 frame, at;
    static int pass, shown;
    static u8* last;
    if (frame == g_frame && pass == g_pass) return;
    frame = g_frame;
    pass = g_pass;
    static int pretend = Ini("make", -1);
    int dev = g_dev[i], make = pretend >= 0 ? (i + pretend) % 4 : dev >= 0 ? 1 + g_make[dev] : i > 1 || g_bot ? 1 : 0;
    // keyboard, Xbox, PlayStation, Nintendo
    if (last != o) {
        last = o;
        shown = 0;
        at = 0;
    }
    if (make == shown && (!make || g_frame - at < 30)) return;
    at = g_frame;
    static const char* N[4][3] = { {}, { "B", "A", "Y" }, { "O", "X", "TRI" }, { "A", "B", "X" } };
    static const int AT[3] = { 0x1C0, 0x1E8, 0x1D4 };
    if (make != shown) {
        static int said;
        if (said++ < 12)
            Log("prompts of player %d: %s", i, !make ? "keyboard" : make == 1 ? "Xbox" : make == 2 ? "PlayStation" : "Nintendo");
    }
    for (int k = 0; k < 3; k++) {
        u8* m = *(u8**)(o + AT[k]);
        if (!m || !*(u8**)(m + 0x40) || !*(u8**)(m + 0x44)) continue;
        if (!make) {
            ((Void1_t)0x66D9E0)(m, 0);
            continue;
        }
        typedef void(__fastcall * Text_t)(void*, void*, const char*);
        m[0x48] = N[make][k][1] != 0;
        for (int q : { 0x40, 0x44 }) {
            u8* x = *(u8**)(m + q);
            (*(Text_t**)x)[0x240 / 4](x, 0, N[make][k]);
        }
    }
    shown = make;
}

// In the 2x2 grid every picture is halved, letters are then 7 dots high at 1920x1080. Everything on the display goes through one
// function of the draw buffer (slot 4, guide: ZDrawBuffer::DrawSpriteArray) with a size matrix and a place in front of the
// camera;
// there it is made bigger (hud= in the ini, percent), each thing towards the edge or corner it belongs to. The picture's edges at
// depth +0x8C4: +0x8BC, +0x8C0 of the display.
static float g_zoom, g_edgeX = 1, g_edgeY = 1;
static float* g_edge;

static bool g_rain;  // rain.h

static u8* RainCopy(u8* list) {  // stays until the picture is drawn

    static struct {
        u8 list[0xA4], planes[0x64];
    } ring[512];

    static u32 n;
    auto& c = ring[n++ % 512];
    memcpy(c.list, list, 0xA4);
    for (int j = 0; j < 3; j++) {
        u8*& in = *(u8**)(c.list + j * 4);
        if (in >= list && in < list + 0xA4) in += c.list - list;
    }
    u8*& planes = *(u8**)(c.list + 0x14);
    if (planes && Readable(planes, 0x64)) planes = (u8*)memcpy(c.planes, planes, 0x64);
    return c.list;
}

static void* __fastcall hSprites(void* t, void* e, u32 prim, void* arr, const float* m, const float* p, u32 prio, u32 local,
                                 u32 mask) {
    if (g_rain) arr = RainCopy((u8*)arr);
    // a piece of a menu's window (guide: ZWINOBJ::Draw): around the middle of the screen, the mouse pointer too, so it still
    // points at what it stands on
    if (!g_zoom && (local & 0xFF) && m && p && MenuUp()) {
        if (u8* wide = BriefPiece(prim, (u8*)arr)) arr = wide;
        float k = UiScale();
        if (k > 1) {
            float q[3] = { p[0] * k, p[1] * k, p[2] }, b[9];
            static int test = Ini("hangtest", 0);
            float side = MenuHangs();
            if (test && side) {
                static int said;
                side = ((int)(GetTickCount() / 1000 % 9) - 4) / 4.0f;
                if (said++ < 400 && said % 5 == 1) {
                    const float* f = *(float**)((u8*)arr + 8);
                    if (Readable(f, 40))
                        Log("hang: side %.2f k %.2f prim %x prio %x local %x, %d at %.0f %.0f %.0f, first %.0f x %.0f around %.0f %.0f",
                            side, k, prim, prio, local, *(int*)arr, p[0], p[1], p[2], f[7], f[8], f[0], f[1]);
                }
            }
            q[1] += side * (k - 1) * *(int*)(*(u8**)0x81F820 + 0x88) / 2.0f;  // the edge stays where it is
            for (int j = 0; j < 9; j++) b[j] = m[j] * k;
            return oSprites(t, e, prim, arr, b, q, prio, local, mask);
        }
    }
    if (!g_zoom || (g_zoom <= 1 && g_edgeY == 1) || !(local & 0xFF) || !m || !p || !g_edge || !g_edge[2])
        return oSprites(t, e, prim, arr, m, p, prio, local, mask);
    // Health and alarm bar, compass line and crosshair have a size of their own (guide: SSpriteArrayElementRaw::fScale, +0x5C
    // behind the 12 bytes of the list) that the matrix does not change: so a bigger copy, one per view, because the picture is
    // only drawn later.
    // these three fill the picture of a security camera
    static const int OWN[] = { 0x314, 0x3AC, 0x43C, 0x63C };
    static u8 copy[MAXP + 1][4][0x80];
    u8* osd = (u8*)g_edge - 0x8BC;
    u32 at = (u32)((u8*)arr - osd);
    if (at >= 0x4BC && at < 0x63C) return oSprites(t, e, prim, arr, m, p, prio, local, mask);
    for (int k = 0; k < 4; k++)
        if (at == (u32)OWN[k] && g_pass >= 0 && g_pass <= MAXP) {
            u8* c = copy[g_pass][k];
            memcpy(c, arr, 0x80);
            for (int j = 0; j < 3; j++)
                if (*(u8**)(c + j * 4) == (u8*)arr + 12) *(u8**)(c + j * 4) = c + 12;
            *(float*)(c + 0x68) *= g_zoom;
            *(float*)(c + 0x6C) *= g_zoom;
            arr = c;
            break;
        }
    float q[3] = { p[0], p[1], p[2] }, b[9];
    for (int k = 0; k < 9; k++) b[k] = m[k] * g_zoom;
    for (int k = 0; k < 2; k++) {
        float edge = fabsf(g_edge[k] * p[2] / g_edge[2]) * (k ? 1 : g_edgeX), a = fabsf(p[k]) < .15f * edge ? 0
                                                                                  : p[k] < 0                ? -edge
                                                                                                            : edge;
        q[k] = a * (k ? g_edgeY : 1) + (p[k] - a) * g_zoom;
    }
    return oSprites(t, e, prim, arr, b, q, prio, local, mask);
}

// What the mod itself writes on the picture goes away with the game's own display (wish of the players). Guide:
// ZOSD::DrawBufferViewUpdate leaves out everything when the display is off (PC +0x12; death, briefing, fades) or a scene runs,
// and the bottom part (health, weapon) also while there are subtitles (+0x19).
static LONG g_hudLow[MAXP + 1], g_hudTop[MAXP + 1];

static bool HudLow(int v) { return g_frame - g_hudLow[v] <= 1; }

static bool HudTop(int v) { return g_frame - g_hudTop[v] <= 1; }

static void HudSeen(u8* o, int v) {
    if (!*(int*)0x8031D0 || !o[0x12] || FilmCount()) return;
    g_hudTop[v] = g_frame;
    if (o[0x19]) g_hudLow[v] = g_frame;
}

// Where the picture's edges lie the display works out once, at its first picture (guide: ZOSD::DrawBufferViewUpdate,
// m_bFirstDraw;
// PC +0x10, edges +0x8BC from 0x439D40), and keeps. The camera of a scene has another lens: made bigger from the wrong edges its
// subtitle could end up outside the picture (report 77), and so would the display with another field of view. So they are worked
// out again whenever the lens is another one. edges=0: as before.
static void FreshEdges(u8* o, void* cam) {
    static int said;
    if (!cam || o[0x10]) return;
    static const float half[2] = { -0.5f, -0.5f };
    float e[3] = { 0, 0, 10 }, *h = (float*)(o + 0x8BC);
    ((void(__fastcall*)(void*, void*, float*, const float*))0x439D40)(cam, 0, e, half);
    bool same = fabsf(e[0] - h[0]) <= 0.002f * fabsf(h[0]) && fabsf(e[1] - h[1]) <= 0.002f * fabsf(h[1]);
    if (o[0x13] && FilmCount() && said < 20) {
        said++;
        Log("subtitle in the view of player %d: edges %.2f %.2f, the display has %.2f %.2f, shown %d", g_side, e[0], e[1], h[0],
            h[1], o[0x12]);
    }
    if (!same) o[0x10] = 1;
}

// The game breaks a line by the letters' own widths, but draws them with the space between two letters on top (guide: FormatText,
// against ZCHAROBJ's drawing with ZFONT::GetKerning). On a whole screen nobody sees it; in a quarter the last word ran out of the
// picture. So the width to break at, for a line that may be drawn `want` wide. Text +0xA0, font +0x98.
static int BreakAt(u8* text, int want) {
    const char* t = *(const char**)(text + 0xA0);
    void** f = *(void***)(text + 0x98);
    if (!t || !f || !Readable(t, 1) || !*t) return want;
    typedef u8*(__fastcall * Letter_t)(void*, void*, u32);
    typedef int(__fastcall * Between_t)(void*, void*, u32, u32);
    int own = 0, all = 0;
    u32 last = 0;
    for (int k = 0; *t && k < 600; k++) {
        u32 c = ((u32(__cdecl*)(const char**))0x439110)(&t);
        u8* g = c == '\n' || c == '\r' ? 0 : (*(Letter_t**)f)[0x238 / 4](f, 0, c);
        if (!g) {
            last = 0;
            continue;
        }
        int step = *(signed char*)(g + 0x10);
        own += step;
        all += step - (last ? (*(Between_t**)f)[0x244 / 4](f, 0, last, c) : 0);
        last = c;
    }
    return own > 0 && all > own ? want * own / all : want;
}

typedef bool(__fastcall* Hud_t)(void*, void*, void*, void*);
static Hud_t oHud;  // ZOSD slot 0xE0 (DrawBufferViewUpdate)

static bool __fastcall hHud(void* t, void* e, void* buf, void* cam) {
    // It switches itself off for good when the 47 whose view it is has died (+0x12); it is one for all, so with "If everyone
    // dies" the living would lose theirs
    struct Stay {
        u8* o;
        u8 was;
        bool on;

        ~Stay() {
            if (on) o[0x12] = was;
        }
    } stay = { (u8*)t, ((u8*)t)[0x12], false };

    {
        int i = g_n > 1 ? IndexOf(Current().ptr) : 0;
        stay.on = i && Gone(i) && OthersLive(i);
    }
    u8* o = (u8*)t;
    P[g_side].huds++;
    int W = *(int*)(*(u8**)0x81F820 + 0x84);
    bool two = g_two && g_side, stack = two && Stacked(), crop = two && g_views == 2 && !stack;
    static float hud = Ini("hud", 160) / 100.0f;
    float big = HudScale() * (two && !crop && !stack ? hud : 1);
    bool grid = big > 1;
    int want = crop ? (int)((W / 2 - 96) / big) : grid ? (int)(W / big) - 64 : W - 48;
    // Subtitles: they start 48 from the left, made bigger as well, so the line has to end that much earlier. The game sets its
    // own
    // width again at times (guide: ZOSD::InitElementPositions), so the text itself is asked (ZLINEOBJ::m_iWidth, PC +0xA4).
    for (int k : { 0x54, 0x58 })
        if (u8* text = *(u8**)(o + k)) {
            typedef void(__fastcall * Width_t)(void*, void*, int);
            int had = *(int*)(text + 0xA4), at = two && o[0x13] ? BreakAt(text, want) : want;
            if (had == at) continue;
            (*(Width_t**)text)[0x25C / 4](text, 0, at);
            static int said;
            if (said++ < 12) Log("subtitles: %d wide, lines broken at %d, was %d", want, at, had);
        }
    if (g_n > 1) BoxTexts(o, g_player);
    if (g_n >= 1) KeyLabels(o, g_player >= 1 ? g_player : 1);
    auto zoom = [&] {
        g_edgeY = stack ? 0.5f : 1;
        if (!grid && !stack) return;
        void** v = *(void***)buf;
        if (!oSprites) oSprites = (Sprites_t)PatchSlot(v + 4, hSprites);
        if (v[4] == hSprites) {
            g_edge = (float*)(o + 0x8BC);
            g_edgeX = crop ? 0.5f : 1;
            g_zoom = max(big, 1.0f);
        } else {
            static bool said;
            if (!said) {
                said = true;
                Log("display: another draw buffer, not enlarged");
            }
        }
    };
    SubsKeep subs(o, two ? g_side : 0);
    if (!two) {
        zoom();
        FreshEdges(o, cam);
        bool r = oHud(t, e, buf, cam);
        g_zoom = 0;
        HudSeen(o, 0);
        return r;
    }
    if (g_side > 1) ((Void1_t)0x661140)(o, 0);  // compass: reads the camera, which is this player's during his view
    ((void(__fastcall*)(void*, void*, int))0x661860)(o, 0, (int)max(0.0f, Health(P[g_side].geom)));
    if (g_guardFix) ShowBar(o, g_side);
    static const int LEFT[] = { 0x40, 0x394, 0x3A0, 0x42C, 0x1B0, 0x1C4, 0x1D8, 0x1EC },
                     RIGHT[] = { 0x80, 0x8C, 0x10C, 0x118, 0x124, 0x130, 0x144, 0x150 };
    float keep[16];
    int n = 0, by = crop ? W / 4 : 0;
    for (int k : LEFT) {
        keep[n++] = *(float*)(o + k);
        *(float*)(o + k) += by;
    }
    for (int k : RIGHT) {
        keep[n++] = *(float*)(o + k);
        *(float*)(o + k) -= by;
    }
    if (g_uiMade[2]) {
        UiSwap(g_side);
        UiDraw(o);
    }
    zoom();
    g_inHud = crop;
    g_inHudY = stack && !g_zoom;
    FreshEdges(o, cam);
    bool r = oHud(t, e, buf, cam);
    g_inHud = g_inHudY = false;
    g_zoom = 0;
    HudSeen(o, g_side);
    UiSwap(g_base);
    n = 0;
    for (int k : LEFT) *(float*)(o + k) = keep[n++];
    for (int k : RIGHT) *(float*)(o + k) = keep[n++];
    return r;
}

// The mouse pointer (guide: ZWINDOWS::SetMousePos, PC slot 0x298): the game keeps it on the screen; with bigger menus only the
// middle of its plane is seen, so it is kept there.
typedef u32(__fastcall* Mouse_t)(void*, void*, float*);
static Mouse_t oMouse;

static u32 __fastcall hMouse(void* t, void* e, float* v) {
    float k = v && MenuUp() ? UiScale() : 1;
    if (k <= 1) return oMouse(t, e, v);
    int* s = (int*)(*(u8**)0x81F820 + 0x84);
    float q[2];
    for (int i = 0; i < 2; i++) {
        float m = s[i] / 2.0f, r = m / k;
        if (i) m += MenuHangs() * (m - r);  // that part of the plane is seen then
        q[i] = max(m - r, min(m + r - 2, v[i]));
    }
    return oMouse(t, e, q);
}
