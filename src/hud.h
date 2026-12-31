// The signs of the buttons beside "pick up", "use" and "drop", drawn by us (pictures: art/hud.py). The game decides where they
// are and how bright (HudButton, display.h); which sign it is comes from the controller the player holds and from his own
// buttons.
static const int BUTTONS_PIC = 412, CELL = 128, BUTTONS_W = 16 * CELL, BUTTONS_H = 5 * CELL;

// Does player 1 use keyboard and mouse rather than his controller? The signs jumped to and fro (report 147): a stick that rests a
// little off the middle counted as used, because lx, ly are only its direction, and Steam can send keys and mouse for what is
// pressed on a controller. So a stick has to be half way out, and keys and mouse only count while the controller is quiet.
static bool HandKeys() {
    static LONG at;
    static bool keys, down;
    static DWORD padAt, keyAt;
    static float seen, way;
    if (at == g_frame || g_bot) return keys;
    at = g_frame;
    const DWORD now = GetTickCount();
    const Pad& p = PadOf(1);
    const bool was = keys;
    // of about the last third of a second: a nudge at the desk is not enough
    way = way * .9f + g_mouseWay - seen, seen = g_mouseWay;
    if (p.now || p.push > .5f || fabsf(p.rx) + fabsf(p.ry) > .5f)
        padAt = now, keyAt = 0, keys = false;
    else if (KeysHere()) {
        bool any = false;
        for (int k = 1; k < 0xC0 && !any; k++) any = (GetAsyncKeyState(k) & 0x8000) != 0;
        if (!keys && !keyAt && now - padAt > 500 && ((any && !down) || way > 60)) keyAt = now;
        down = any;
    }
    if (keyAt && now - keyAt > 100) keys = true, keyAt = 0;
    static int said;
    if (keys != was && said++ < 40) Log("signs: player 1 uses %s", keys ? "keyboard and mouse" : "the controller");
    return keys;
}

// The Steam Deck's own controls reach the game as an Xbox controller, like everything there. Its programs find "SteamDeck=1"
// among the environment, and Wine hands that on. Option "Button signs": chosen by hand, if it is something else.
static bool OnDeck() {
    static const bool is = [] {
        char v[8] = "";
        const bool on = Ini("deck", 0) || (GetEnvironmentVariableA("SteamDeck", v, sizeof v) && *v == '1');
        Log("signs: %s", on ? "this is a Steam Deck" : "no Steam Deck");
        return on;
    }();
    return is;
}

// by g_make and the option: 1 Xbox, 2 PlayStation, 3 Nintendo, 4 Steam Deck
static int MakeOf(int device) {
    if (const int chosen = OptNum(O_SIGNS)) return chosen;
    const int make = device < 0 ? 1 : 1 + min(2, (int)g_make[device]);
    return make == 1 && OnDeck() ? 4 : make;
}

// 0 keyboard, else MakeOf. Player 1 may use both: what he touched last counts
static int HandOf(int i) {
    static int pretend = Ini("make", -1);
    if (pretend >= 0) return (i + pretend) % 5;
    if (g_dev[i] < 0) return i > 1 || g_bot ? MakeOf(-1) : 0;
    return i == 1 && HandKeys() ? 0 : MakeOf(g_dev[i]);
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
    const float d = OvShade(u / 17);
    const int row = make == 4 ? 4 : max(1, min(3, make)) - 1;
    if (d) ButtonCell(at, row, cx - u / 2 + d, cy - u / 2 + d, cx + u / 2 + d, cy + u / 2 + d, c & 0xFF000000);
    ButtonCell(at, row, cx - u / 2, cy - u / 2, cx + u / 2, cy + u / 2, c);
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
        const float d = OvShade(u / 17);
        if (d) ButtonCell(k, 3, x + d, cy - u / 2 + d, x + u + d, cy + u / 2 + d, c & 0xFF000000);
        ButtonCell(k, 3, x, cy - u / 2, x + u, cy + u / 2, c);
        return u;
    }
    const float w = KeyWidth(name, u), e = u * .3f, y0 = cy - u / 2, y1 = cy + u / 2, s = u / 19;
    auto key = [&](float d, D3DCOLOR k) {
        ButtonCell(0, 3, x + d, y0 + d, x + e + d, y1 + d, k, 0, .3f);
        ButtonCell(0, 3, x + e + d, y0 + d, x + w - e + d, y1 + d, k, .3f, .7f);
        ButtonCell(0, 3, x + w - e + d, y0 + d, x + w + d, y1 + d, k, .7f, 1);
    };
    if (const float d = OvShade(u / 17)) key(d, c & 0xFF000000);
    key(0, c);
    const float tx = x + (w - OvWidth(F_MENU, name, s)) / 2, ty = cy - 6 * s;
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
