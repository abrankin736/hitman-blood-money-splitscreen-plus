// "Listen to music" on the Music page (wish of the owner, 29 December): the players' own tracks and the unused pieces of the game
// in one list, to hear one without playing for it. The game's music and ours are silent meanwhile and then go on where they were.
// Works with every setting of "Music", in the main menu and in the pause menu. Up and down choose, left and right turn a page,
// A or Enter plays and stops, B or Esc goes back; with the mouse a click on a line, the wheel, and the signs below.
static const int LISTEN_ROWS = 13;

static struct Hearing {
    short row[TUNES];  // the tracks in the order they are shown
    int n, at, top;
    int plays;  // the track, -1: none
    DWORD wait;
} g_listen = { {}, 0, 0, 0, -1, 0 };

static struct {  // for the mouse: lines (the row), signs (1005, 1006)
    float x0, y0, x1, y1;
    int what;
} g_listenHit[LISTEN_ROWS + 2];

static int g_listenHits;

static bool Listening() { return g_naming == LISTEN || g_listen.plays >= 0; }

static const char* ListenGroup(const Tune& t) {
    return t.raw               ? "Unused"
           : t.piece           ? "One piece"
           : t.mood == T_CALM  ? "Calm"
           : t.mood == T_ALARM ? "Alarm"
           : t.mood == T_EVENT ? "Event"
                               : "Menu";
}

static void ListenStart() {
    if (g_naming) return;
    g_naming = LISTEN;
    g_nameEnds = false;
    g_nameKey = 1;
    g_wheel = 0;
    auto& l = g_listen;
    l.n = l.at = l.top = 0;
    l.plays = -1;
    Log("listen: the page opens");
}

static void ListenList() {
    auto& l = g_listen;
    if (l.n || !PlayerOn()) return;
    auto rank = [](const Tune& t) { return t.raw ? 5 : t.piece ? 4 : t.mood; };
    for (int r = 0; r < 6; r++)
        for (int i = 0; i < g_tunes; i++)
            if (rank(g_tune[i]) == r) l.row[l.n++] = (short)i;
    Log("listen: %d tracks", l.n);
}

static void ListenPlay(int tune) {
    auto& l = g_listen;
    l.plays = tune == l.plays ? -1 : tune;
    if (l.plays >= 0) DeckPlay(T_LISTEN, l.plays);
    Log("listen: %s", l.plays >= 0 ? TuneName(l.plays) : "stopped");
}

static void ListenSound() {  // from MineFrame, once a frame
    auto& l = g_listen;
    if (g_naming != LISTEN || g_nameEnds || (l.plays >= 0 && DeckOver(T_LISTEN))) l.plays = -1;
    DeckTo(T_LISTEN, l.plays >= 0 ? 1.0f : 0.0f, 0.3f);
    if (l.plays >= 0) g_mineDuck = 1;
}

static void ListenFrame() {
    enum { UP = 1001, DOWN, LEFT, RIGHT, KEEP, LEAVE, CLICK };

    auto& l = g_listen;
    ListenList();
    int key = 0;
    const DWORD now = GetTickCount();
    for (int i = 1; i <= MAXP && !key; i++) {
        Pad& q = PadOf(i);
        if (!q.on) continue;
        if (q.now & XINPUT_GAMEPAD_A)
            key = KEEP;
        else if (q.now & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START))
            key = LEAVE;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_UP) || q.ly > 0.6f)
            key = UP;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_DOWN) || q.ly < -0.6f)
            key = DOWN;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_RIGHT) || q.lx > 0.6f)
            key = RIGHT;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_LEFT) || q.lx < -0.6f)
            key = LEFT;
    }
    if (!key && KeysHere()) {
        static const int KEY[][2] = { { VK_RETURN, KEEP }, { VK_SPACE, KEEP }, { VK_ESCAPE, LEAVE },
                                      { VK_UP, UP },       { VK_DOWN, DOWN },  { VK_PRIOR, LEFT },
                                      { VK_NEXT, RIGHT },  { VK_LEFT, LEFT },  { VK_RIGHT, RIGHT } };
        for (auto& k : KEY)
            if (!key && (GetAsyncKeyState(k[0]) & 0x8000)) key = k[1];
    }
    int under = -1;
    if (MouseHere() && !g_nameEnds) {
        float m[2];
        MouseAt(m);
        static u32 steps;
        const bool moved = MouseStep(steps);
        for (int k = 0; k < g_listenHits && under < 0; k++) {
            const auto& h = g_listenHit[k];
            if (m[0] >= h.x0 && m[0] < h.x1 && m[1] >= h.y0 && m[1] < h.y1) under = h.what;
        }
        if (moved && !key && under >= 0 && under < 1000) l.at = under;
        if (!key && g_windows[0x1DD]) key = CLICK;
    }
    if (g_nameKey == 1) {  // what opened the page is still held down
        if (!key) g_nameKey = 0;
        return;
    }
    if (g_nameEnds) {
        if (!key) g_naming = 0, g_nameEnds = false;
        return;
    }
    if (g_wheel) {
        l.top = max(0, min(l.n - LISTEN_ROWS, l.top - 3 * g_wheel));
        l.at = max(l.top, min(l.top + LISTEN_ROWS - 1, l.at));
        g_wheel = 0;
    }
    if (key == g_nameKey) {
        if (key < UP || key > RIGHT || (int)(now - l.wait) < 0) return;
        l.wait = now + 90;
    } else
        g_nameKey = key, l.wait = now + 400;
    if (key == CLICK) {
        if (under < 0) return;
        if (under < 1000) l.at = under;
        key = under >= 1000 ? under : KEEP;
    }
    if (key == LEAVE) {
        MenuSound(13);
        g_nameEnds = true;
        return;
    }
    if (!l.n || !key) return;
    if (key == KEEP) {
        ListenPlay(l.row[l.at]);
        return;
    }
    if (key == UP) l.at = (l.at + l.n - 1) % l.n;
    if (key == DOWN) l.at = (l.at + 1) % l.n;
    if (key == LEFT) l.at = max(0, l.at - LISTEN_ROWS);
    if (key == RIGHT) l.at = min(l.n - 1, l.at + LISTEN_ROWS);
    l.top = max(l.at - LISTEN_ROWS + 1, min(l.top, l.at));
    if (g_listen.plays < 0) MenuSound(4);
}

static void ListenText(int W, int H) {
    if (g_nameEnds) return;
    auto& l = g_listen;
    g_listenHits = 0;
    auto hit = [](float x0_, float y0_, float x1_, float y1_, int what) {
        if (g_listenHits < LISTEN_ROWS + 2) g_listenHit[g_listenHits++] = { x0_, y0_, x1_, y1_, what };
    };
    const float s = OvScale(H) * 1.1f, wide = 620 * s, tall = 392 * s, x0 = (W - wide) / 2, y0 = (H - tall) / 2, row = 25 * s;
    const D3DCOLOR LIT = 0xFFFFD060, DIM = 0xFF8C9A9A;
    OvBox(0, 0, (float)W, (float)H, 0x70000000);
    OvFrame(x0 - 20 * s, y0 - 16 * s, wide + 40 * s, tall + 32 * s, s, 28, 28);
    OvLine(F_HEADER, x0 + 4 * s, y0 - 9.2f * s, s, "LISTEN TO MUSIC", C_WHITE);
    if (!l.n)
        OvLine(F_MENU, x0, y0 + 38 * s, s,
               g_mineFault   ? "This Windows cannot open music files"
               : g_tunes < 0 ? "Reading the music folder..."
                             : "No music found",
               DIM);
    char t[100];
    for (int k = l.top; k < min(l.n, l.top + LISTEN_ROWS); k++) {
        const Tune& u = g_tune[l.row[k]];
        const float y = y0 + 38 * s + (k - l.top) * row;
        const bool on = k == l.at, plays = l.row[k] == l.plays;
        hit(x0 - 6 * s, y - 4 * s, x0 + wide - 6 * s, y - 4 * s + row, k);
        if (on) OvBox(x0 - 6 * s, y - 3 * s, wide, row - 2 * s, WIN_ROW);
        const D3DCOLOR c = plays ? LIT : on ? C_WHITE : DIM;
        if (plays) OvArrow(x0, y + 3 * s, 8 * s, 11 * s, LIT);
        strcpy_s(t, u.name);
        if (char* dot = u.raw ? 0 : strrchr(t, '.')) *dot = 0;
        float z = s * 0.95f, w = OvWidth(F_MENU, t, z);
        if (w > 440 * s) z *= 440 * s / w;
        OvLine(F_MENU, x0 + 16 * s, y, z, t, c);
        if (plays) {
            const int sec = g_deck[T_LISTEN].got == g_deck[T_LISTEN].ask ? (int)(g_deck[T_LISTEN].out / HZ) : 0;
            sprintf_s(t, "%d:%02d", sec / 60, sec % 60);
            OvLine(F_MENU, x0 + 470 * s, y, s * 0.95f, t, LIT);
        }
        OvLine(F_MENU, x0 + 530 * s, y, s * 0.85f, ListenGroup(u), c);
    }
    if (l.n > LISTEN_ROWS) {  // how far down the list one is
        const float top = y0 + 34 * s, high = LISTEN_ROWS * row, part = high * LISTEN_ROWS / l.n;
        OvBox(x0 + wide + 2 * s, top, 4 * s, high, 0x40FFFFFF);
        OvBox(x0 + wide + 2 * s, top + (high - part) * l.top / (l.n - LISTEN_ROWS), 4 * s, part, 0xC0FFFFFF);
    }
    if (l.n && g_tune[l.row[0]].raw)  // nothing of their own yet
        OvLine(F_MENU, x0, y0 + 46 * s + min(l.n, LISTEN_ROWS) * row, s * 0.85f,
               "Tracks of your own go into the folder \"music\", in the game's folder", DIM);
    const Pop p(x0, y0, s);
    const float mid = tall / s + 2;
    float at = 0;
    for (int k = l.n ? 0 : 1; k < 2; k++) {
        const float from = at;
        at += FootSign(p, at, mid, k ? 5 : 4, k ? "ESC" : "ENTER");
        at += p.put(at, mid, k ? "Back" : l.plays >= 0 && l.row[l.at] == l.plays ? "Stop" : "Play", C_WHITE);
        hit(p.X(from - 4), p.Y(mid - 13), p.X(at + 4), p.Y(mid + 13), k ? 1006 : 1005);
        at += 22;
    }
    MouseDraw(H, HandOf(1) == 0);
}
