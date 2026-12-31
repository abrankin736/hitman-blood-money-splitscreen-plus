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

// The signs beside "pick up", "use" and "drop" are drawn by us (hud.h): here is noted where the game would have put them, as a
// part of the view, and how bright (guide: ZActionMenuBase::Draw, ZDropDisplay::Draw; PC: small frame +0x38, wide one +0x3C,
// letters +0x40 and +0x44 of the list; a thing's colour +0x10). The letters are the key's name.
struct HudBtn {
    LONG at;
    float x0, y0, x1, y1;
    int who;
    u8 a;
    char key[20];
};

static HudBtn g_hudBtn[MAXP + 1][3];
static u8* g_hudOsd;  // while a display with signs of ours is drawn
static int g_buttonsWait;  // frames with a sign of the game left out since ours were last drawn
static float g_zoom, g_edgeX = 1, g_edgeY = 1;

static float HudPlace(float p, float size, float edge, float shown, float mid) {  // as hSprites does it; result 0 to 1
    const float u = p / size * 2 - 1, m = mid / size * 2 - 1, a = fabsf(m) < .15f * edge ? 0 : m < 0 ? -1.0f : 1.0f;
    const float q = !g_zoom || (g_zoom <= 1 && g_edgeY == 1) ? u : a * shown + (u - a * edge) * g_zoom;
    return (q / shown + 1) / 2;
}

static bool HudButton(u8* t, const float* pos) {
    static const int AT[3] = { 0x1C0, 0x1E8, 0x1D4 };
    for (int k = 0; k < 3; k++) {
        u8* m = *(u8**)(g_hudOsd + AT[k]);
        if (!m) continue;
        if (t == *(u8**)(m + 0x40) || t == *(u8**)(m + 0x44)) return true;
        if (t != *(u8**)(m + 0x38) && t != *(u8**)(m + 0x3C)) continue;
        const float W = (float)ScreenW(), H = (float)ScreenH();
        const bool stack = g_two && g_side && Stacked();
        const float ex = g_inHud ? .5f : 1, ey = stack ? .5f : 1;
        HudBtn& b = g_hudBtn[g_side ? g_side : 1][k];
        static LONG counted;
        if (counted != g_frame && ++g_buttonsWait == 301) Log("buttons: ours were not drawn, the game's own are back");
        counted = g_frame;
        b.at = g_frame, b.who = g_player >= 1 ? g_player : 1, b.a = t[0x13];
        b.x0 = HudPlace(pos[0], W, ex, ex, pos[0]), b.x1 = HudPlace(pos[0] + 18, W, ex, ex, pos[0]);
        b.y0 = HudPlace(pos[1], H, 1, ey, pos[1]), b.y1 = HudPlace(pos[1] + 18, H, 1, ey, pos[1]);
        const u8* text = *(u8**)(m + 0x40);
        const char* name = text ? *(const char**)(text + 0x90) : 0;  // letters from +12 on
        strncpy_s(b.key, name && Readable(name, 32) ? name + 12 : "", _TRUNCATE);
        static int said;
        if (said < 12) {
            said++;
            Log("button %d of player %d: at %.0f %.0f, in the view %.3f %.3f to %.3f %.3f, bright %d, key \"%s\", zoom %.2f", k,
                b.who, pos[0], pos[1], b.x0, b.y0, b.x1, b.y1, b.a, b.key, g_zoom);
        }
        return true;
    }
    return false;
}

static void __fastcall hDraw(void* t, void* e, void* a, void* b, void* c, float* pos) {
    float q[3], w = 0;
    if (g_inHud && !g_drawDepth && pos) {
        w = (float)ScreenW();
        memcpy(q, pos, 12);
        if (q[0] < w / 4)
            q[0] += w / 4;
        else if (q[0] > w * 3 / 4)
            q[0] -= w / 4;
        pos = q;
    }
    if (g_inHudY && !g_drawDepth && pos) {
        w = (float)ScreenH();
        memcpy(q, pos, 12);
        if (q[1] < w / 4)
            q[1] += w / 4;
        else if (q[1] > w * 3 / 4)
            q[1] -= w / 4;
        pos = q;
    }
    if (g_hudOsd && !g_drawDepth && pos && HudButton((u8*)t, pos)) return;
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
    sprintf_s(path, "AllLevels/Items/%s/Shortname", ItemName(g_boxType[i]));
    void* res = *(void**)(Engine() + 0x98);
    typedef const char*(__fastcall * Res_t)(void*, void*, const char*, const char*);
    if (const char* name = (**(Res_t**)res)(res, 0, "", path)) put(0x30, name);
    if (wd[0xA1]) {
        sprintf_s(n, "%d/%d", *(int*)(wd + 0x98), *(int*)(wd + 0x9C));
        put(0x8C, n);
    }
}

// The keys beside "pick up", "do" and "drop" (OSD +0x1C0, +0x1E8, +0x1D4; guide: m_rButtonSymbolChar_PcOnly) are plain texts:
// +0x40, outline +0x44, +0x48 = needs the wide frame. The game writes the keyboard's names (0x66D9E0). Who plays with a
// controller sees the button of his own make there. Written at the start of a view, like the weapon's name, and only if the
// last view had other ones.
static int HandOf(int i);  // hud.h: 0 keyboard, 1 Xbox, 2 PlayStation, 3 Nintendo

static void KeyLabels(u8* o, int i) {
    static u32 frame, at;
    static int pass, shown;
    static u8* last;
    if (frame == g_frame && pass == g_pass) return;
    frame = g_frame;
    pass = g_pass;
    const int make = HandOf(i);
    static const int AT[3] = { 0x1C0, 0x1E8, 0x1D4 }, ROW[3] = { 5, 4, 7 };  // pick up, use, drop in g_btn (buttons.h)
    const int now = make ? make << 12 | g_btn[i][5] << 8 | g_btn[i][4] << 4 | g_btn[i][7] : 0;
    if (last != o) {
        last = o;
        shown = 0;
        at = 0;
    }
    if (now == shown && (!make || g_frame - at < 30)) return;
    at = g_frame;
    static const char* N[5][BTN_N] = { {},
                                       { "RT", "RB", "LT", "LB", "A", "B", "X", "Y", "LS", "RS" },
                                       { "R2", "R1", "L2", "L1", "X", "O", "SQ", "TRI", "L3", "R3" },
                                       { "ZR", "R", "ZL", "L", "B", "A", "Y", "X", "LS", "RS" },
                                       { "R2", "R1", "L2", "L1", "A", "B", "X", "Y", "L3", "R3" } };
    if (now != shown) {
        static int said;
        if (said++ < 12)
            Log("prompts of player %d: %s", i,
                !make       ? "keyboard"
                : make == 1 ? "Xbox"
                : make == 2 ? "PlayStation"
                : make == 3 ? "Nintendo"
                            : "Steam Deck");
    }
    for (int k = 0; k < 3; k++) {
        u8* m = *(u8**)(o + AT[k]);
        if (!m || !*(u8**)(m + 0x40) || !*(u8**)(m + 0x44)) continue;
        if (!make) {
            ((Void1_t)0x66D9E0)(m, 0);
            continue;
        }
        typedef void(__fastcall * Text_t)(void*, void*, const char*);
        const char* name = N[make][g_btn[i][ROW[k]] % BTN_N];
        m[0x48] = name[1] != 0;
        for (int q : { 0x40, 0x44 }) {
            u8* x = *(u8**)(m + q);
            (*(Text_t**)x)[0x240 / 4](x, 0, name);
        }
    }
    shown = now;
}

// In the 2x2 grid every picture is halved, letters are then 7 dots high at 1920x1080. Everything on the display goes through one
// function of the draw buffer (slot 4, guide: ZDrawBuffer::DrawSpriteArray) with a size matrix and a place in front of the
// camera; there it is made bigger (hud= in the ini, percent), each thing towards the edge or corner it belongs to. The
// picture's edges at depth +0x8C4: +0x8BC, +0x8C0 of the display.
static float* g_edge;

static bool InvOurs(), PauseOurs();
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
    if (g_portCam && m && (local & 0xFF)) {  // no display and no windows in that picture
        static const float none[9] = {};
        return oSprites(t, e, prim, arr, none, p, prio, local, mask);
    }
    // a piece of a menu's window (guide: ZWINOBJ::Draw): around the middle of the screen, the mouse pointer too, so it still
    // points at what it stands on
    if (!g_zoom && (local & 0xFF) && m && p && MenuUp()) {
        // the windows of inventory and pause: we draw them (inv.h, pause.h), so the game's shrink to nothing
        if (InvOurs() || PauseOurs()) {
            static const float none[9] = {};
            return oSprites(t, e, prim, arr, none, p, prio, local, mask);
        }
        if (u8* wide = BriefPiece(prim, (u8*)arr)) arr = wide;
        if (u8* wide = FacePiece(prim, (u8*)arr, m, p)) arr = wide;
        float k = UiScale();
        if (k > 1) {
            float q[3] = { p[0] * k, p[1] * k, p[2] }, b[9];
            if (const int side = MenuHangs()) {
                // the edge stays where it is; the inventory lies in the little scene with the turning things, so half the
                // height of the screen is measured in the piece's own units
                const float unit = sqrtf(m[3] * m[3] + m[4] * m[4] + m[5] * m[5]);
                q[1] += side * (k - 1) * unit * ScreenH() / 2.0f;
                static int said;
                if (said++ < 3)
                    Log("window at the edge: piece at %.3f %.3f goes to %.3f %.3f, unit %.5f", p[0], p[1], q[0], q[1], unit);
            }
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
// m_bFirstDraw; PC +0x10, edges +0x8BC from 0x439D40), and keeps. The camera of a scene has another lens: made bigger from the
// wrong edges its subtitle could end up outside the picture (report 77), and so would the display with another field of view.
// So they are worked out again whenever the lens is another one. edges=0: as before.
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

// If ours do not come (no letters, no picture, a fault), the game draws its own again, at the latest until the next level.
// Counted in frames in which a sign of the game was left out (HudButton): in menus and scenes there is none, and ours are not
// drawn
static const int BUTTONS_WAIT = 300;

static bool HudButtonsMine() {
    static LONG level = -1;
    if (level != g_changes) level = g_changes, g_buttonsWait = 0;
    return HudNew() && g_buttonsWait <= BUTTONS_WAIT;
}

// how many dots of the screen one of the display's gets; by the number of players, not by what is shown just now
static float HudDots() {
    static float hud = Ini("hud", 160) / 100.0f;
    return HudScale() * (g_want > 2 ? hud / 2 : 1);
}

// The compass turns in steps of a 64th of half a circle (guide: ZOSD::UpdateCompass, both numbers are cut off). The same once
// more with the steps as small as a dot of the screen: which part of the picture is seen (+0x454, +0x45C, +0x464, +0x46C), the
// four letters (+0xEC, their shadows +0xFC, places +0x10C, the first one's +0x13C) and how bright they are.
static Void1_t oCompass;

static void __fastcall hCompass(void* t, void* e) {
    oCompass(t, e);
    u8* o = (u8*)t;
    void* cam = *(void**)(o + 0x3C);
    if (!HudNew() || !cam) return;
    float m[9], pos[3];
    ((GetXf_t)0x4E5E70)(cam, 0, m, pos);
    const float x = -m[6], z = -m[8], l = sqrtf(x * x + z * z);
    if (l < 1e-5f) return;
    const float turn = acosf(max(-1.0f, min(1.0f, x / l))) / 3.14159265f, step = max(1.0f, HudDots());
    const float part = floorf((z > 0 ? 1 - turn : turn) * 64 * step) / step, all = part + (z > 0 ? 64 : 0);
    *(float*)(o + 0x454) = *(float*)(o + 0x46C) = part / 64;
    *(float*)(o + 0x45C) = *(float*)(o + 0x464) = part / 64 + 1 + 1 / 64.0f;
    const float first = *(float*)(o + 0x13C);
    for (int i = 0; i < 4; i++) {
        void* text[2] = { *(void**)(o + 0xEC + i * 4), *(void**)(o + 0xFC + i * 4) };
        if (!text[0]) continue;
        float at = i * 32 - all;
        if (at < -64)
            at += 128;
        else if (at > 64)
            at -= 128;
        const float v = fabsf(at) <= 32 ? 1 : max(0.0f, (64 - fabsf(at)) / 32);
        *(float*)(o + 0x10C + i * 12) = first + (at + 32) * 64 / 65 - 32;  // 65 dots of the picture lie on 64
        typedef void(__fastcall * Alpha_t)(void*, void*, int);
        for (void* q : text)
            if (q) (*(Alpha_t**)q)[0x214 / 4](q, 0, (int)(254 * v));
    }
}

// The game's sign for its messages ("!" and the tick): in the middle, 25 to 52 dots from the top (guide: ZOSD::m_pInfoPos, found
// by its value because the PC has it elsewhere). In a contract the header stands there, so it goes below that
static float g_headEnd[MAXP + 1];  // dots of the display from the top of the view
static LONG g_headAt[MAXP + 1];

static float SignTop(int v) { return HudNew() && g_frame - g_headAt[v] <= 2 && g_headAt[v] ? max(25.0f, g_headEnd[v] + 3) : 25; }

static void SignPlace(u8* o, int v, int W) {
    static int at = -1;
    static float base, set = -1;
    if (at < 0) {
        at = 0;
        for (int k = 0x60; k < 0x200 && !at; k += 4)
            if (fabsf(*(float*)(o + k) - (W * .5f - 17)) < .6f && *(float*)(o + k + 4) > 0 && *(float*)(o + k + 4) < 60) at = k;
        Log("display: the place of the message sign is +%X, %.1f %.1f", at, *(float*)(o + at), *(float*)(o + at + 4));
    }
    if (!at) return;
    float& y = *(float*)(o + at + 4);
    if (y != set) base = y;
    y = set = base + SignTop(v) - 25;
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
    int W = ScreenW();
    SignPlace(o, g_two ? g_side : 0, W);
    bool two = g_two && g_side, stack = two && Stacked(), crop = two && g_views == 2 && !stack;
    static float hud = Ini("hud", 160) / 100.0f;
    float big = HudScale() * (two && !crop && !stack ? hud : 1);
    bool grid = big > 1;
    int want = crop ? (int)((W / 2 - 96) / big) : grid ? (int)(W / big) - 64 : W - 48;
    // Subtitles: they start 48 from the left, made bigger as well, so the line has to end that much earlier. The game sets its
    // own width again at times (guide: ZOSD::InitElementPositions), so the text itself is asked (ZLINEOBJ::m_iWidth, PC +0xA4).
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
        g_hudOsd = HudButtonsMine() ? o : 0;
        bool r = oHud(t, e, buf, cam);
        g_hudOsd = 0;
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
    g_hudOsd = HudButtonsMine() ? o : 0;
    bool r = oHud(t, e, buf, cam);
    g_hudOsd = 0;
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

static bool MouseOurs(void* t, const float* v, u32 by);  // mouse.h

static float g_mouseWay;  // how far the hand has moved it, in dots (mouse.h)

static u32 __fastcall hMouse(void* t, void* e, float* v) {
    if (MouseOurs(t, v, (u32)_ReturnAddress())) return 0;
    float k = v && MenuUp() ? UiScale() : 1;
    if (k <= 1) return oMouse(t, e, v);
    int* s = (int*)(Sys() + 0x84);
    float q[2];
    for (int i = 0; i < 2; i++) {
        float m = s[i] / 2.0f, r = m / k;
        if (i) m += MenuHangs() * (m - r);  // that part of the plane is seen then
        q[i] = max(m - r, min(m + r - 2, v[i]));
    }
    return oMouse(t, e, q);
}
