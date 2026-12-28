// The signs of the buttons beside "pick up", "use" and "drop", drawn by us (pictures: art/hud.py). The game decides where they
// are
// and how bright (HudButton, display.h); which sign it is comes from the controller the player holds and from his own buttons.
static const int BUTTONS_PIC = 412, CELL = 128, BUTTONS_W = 16 * CELL, BUTTONS_H = 4 * CELL;

// 0 keyboard, 1 Xbox, 2 PlayStation, 3 Nintendo. Player 1 may use both: what he touched last counts
static int HandOf(int i) {
    static int pretend = Ini("make", -1);
    if (pretend >= 0) return (i + pretend) % 4;
    if (g_dev[i] < 0) return i > 1 || g_bot ? 1 : 0;
    static LONG at;
    static bool keys;
    if (i == 1 && at != g_frame && !g_bot) {
        at = g_frame;
        const Pad& p = PadOf(1);
        if (p.now || fabsf(p.lx) + fabsf(p.ly) + fabsf(p.rx) + fabsf(p.ry) > .3f)
            keys = false;
        else if (KeysHere())
            for (int k = 1; k < 0xC0 && !keys; k++) keys = (GetAsyncKeyState(k) & 0x8000) != 0;
    }
    return i == 1 && keys ? 0 : 1 + min(2, (int)g_make[g_dev[i]]);
}

static bool ButtonsReady() {
    static LONG tried = -999;
    if (g_buttons && g_ovDev) return true;
    if (g_frame - tried < 300) return false;
    tried = g_frame;
    g_buttons = Sign(BUTTONS_PIC);
    return g_buttons != 0;
}

// a cell of the sheet, or part of its width
static void ButtonCell(int col, int row, float x0, float y0, float x1, float y1, D3DCOLOR c, float a = 0, float b = 1) {
    const float in = .5f;
    OvTex(g_buttons);
    OvQuad(x0, y0, x1, y1, ((col + a) * CELL + (a ? 0 : in)) / BUTTONS_W, (row * CELL + in) / BUTTONS_H,
           ((col + b) * CELL - (b < 1 ? 0 : in)) / BUTTONS_W, ((row + 1) * CELL - in) / BUTTONS_H, c);
}

// A button around (cx, cy), `u` high; `at`: its place in BTN_NAME, after them cross 10, menu 11, view 12. How wide it became
static float ButtonAt(int make, int at, float cx, float cy, float u, D3DCOLOR c) {
    ButtonCell(at, max(1, min(3, make)) - 1, cx - u / 2, cy - u / 2, cx + u / 2, cy + u / 2, c);
    return u;
}

static float KeyWidth(const char* name, float u) { return max(u, OvWidth(F_MENU, name, u / 19) + u * .5f); }

// a key with its name; x: its left edge
static float KeyAt(const char* name, float x, float cy, float u, D3DCOLOR c) {
    const bool mouse = strstr(name, "MOUSE") || strstr(name, "Mouse");
    if (mouse) {
        const int k = strstr(name, "R") && strstr(name, "RIGHT")    ? 2
                      : strstr(name, "MIDDLE") || strstr(name, "3") ? 3
                      : strstr(name, "2")                           ? 2
                                                                    : 1;
        ButtonCell(k, 3, x, cy - u / 2, x + u, cy + u / 2, c);
        return u;
    }
    const float w = KeyWidth(name, u), e = u * .3f, y0 = cy - u / 2, y1 = cy + u / 2, s = u / 19;
    ButtonCell(0, 3, x, y0, x + e, y1, c, 0, .3f);
    ButtonCell(0, 3, x + e, y0, x + w - e, y1, c, .3f, .7f);
    ButtonCell(0, 3, x + w - e, y0, x + w, y1, c, .7f, 1);
    const float tx = x + (w - OvWidth(F_MENU, name, s)) / 2, ty = cy - 6 * s;
    OvLine(F_MENU, tx + s * .8f, ty + s * .8f, s, name, (c >> 24) * 3 / 4 << 24);
    OvLine(F_MENU, tx, ty, s, name, c);
    return w;
}

static float FootSign(const Pop& p, float at, float mid, int button, const char* key) {
    const int make = HandOf(1);
    if (!ButtonsReady() || (!make && !key)) return 0;
    if (!make) return KeyAt(key, p.X(at), p.Y(mid), 15 * p.s, 0xFFFFFFFF) / p.s + 5;
    ButtonAt(make, button, p.X(at + 8), p.Y(mid), 17 * p.s, 0xFFFFFFFF);
    return 21;
}

static bool ButtonsOn() {
    if (!HudNew()) return false;
    for (int v = 1; v <= MAXP; v++)
        for (auto& b : g_hudBtn[v])
            if (g_frame - b.at <= 1) return true;
    return false;
}

static void ButtonsText(int W, int H) {
    static const int ROW[3] = { 5, 4, 7 };  // pick up, use, drop: their lines in "Controller buttons"
    if (!HudNew() || !ButtonsReady()) return;
    g_buttonsWait = 0;
    for (int v = 1; v <= MAXP; v++)
        for (int k = 0; k < 3; k++) {
            const HudBtn& b = g_hudBtn[v][k];
            if (g_frame - b.at > 1 || !b.a) continue;
            const RECT r = PartOf(v, W, H);
            const float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top), u = (b.y1 - b.y0) * h * 20 / 18,
                        cy = r.top + (b.y0 + b.y1) / 2 * h, cx = r.left + b.x0 * w + u * .45f;
            // the original: 140 of 254 when there is nothing to do, and less while another list is open
            const float f = b.a >= 140 ? min(1.0f, (b.a - 140) / 114.0f) : 0, a = (.75f + .25f * f) * min(1.0f, b.a / 140.0f);
            const u32 l = (u32)(255 * (.88f + .12f * f)), c = (u32)(255 * a) << 24 | l << 16 | l << 8 | l;
            const int hand = HandOf(b.who);
            if (hand)
                ButtonAt(hand, g_btn[b.who][ROW[k]], cx, cy, u, c);
            else
                KeyAt(b.key, cx - u / 2, cy, u, c);
        }
}
