// "Listen to music" on the Music page (wish of the owner, 29 December): the players' own tracks and the unused pieces of the game
// in one list, to hear one without playing for it. The game's music and ours are silent meanwhile and then go on where they were.
// Works with every setting of "Music", in the main menu and in the pause menu. Up and down choose, left and right turn a page,
// A or Enter plays and stops, X or Space switches the track on or off (off: it is never chosen, the file stays), RB or E all on,
// LB or Q all off, B or Esc goes back; with the mouse a click on a line or its box, the wheel, and the signs below.
static const int LISTEN_ROWS = 13;

static struct Hearing {
    short row[TUNES];  // the tracks in the order they are shown
    int n, at, top;
    int plays;  // the track, -1: none
    DWORD wait;
} g_listen = { {}, 0, 0, 0, -1, 0 };

static struct {  // for the mouse: lines (the row), their boxes (BOX + the row), signs (the keys below)
    float x0, y0, x1, y1;
    int what;
} g_listenHit[2 * LISTEN_ROWS + 5];

static int g_listenHits;

enum { L_UP = 1001, L_DOWN, L_LEFT, L_RIGHT, L_KEEP, L_LEAVE, L_CLICK, L_SWITCH, L_ALLON, L_ALLOFF, L_BOX = 2000 };

static bool Listening() { return g_naming == LISTEN || g_listen.plays >= 0; }

static const char* ListenGroup(const Tune& t) {
    return t.unused > UN_TITLE ? "Title"
           : t.raw             ? "Unused"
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

static void ListenSwitch(int from, int to, bool on) {
    auto& l = g_listen;
    for (int k = from; k < to; k++) TuneSwitch(l.row[k], on);
    TunesOffSave();
    g_mine.menu = 0;  // the menu chooses again
    MenuSound(5);
    if (to - from == 1)
        Log("listen: %s is %s", TuneName(l.row[from]), on ? "on" : "off");
    else
        Log("listen: all %d are %s", to - from, on ? "on" : "off");
}

static void ListenSound() {  // from MineFrame, once a frame
    auto& l = g_listen;
    if (g_naming != LISTEN || g_nameEnds || (l.plays >= 0 && DeckOver(T_LISTEN))) l.plays = -1;
    DeckTo(T_LISTEN, l.plays >= 0 ? 1.0f : 0.0f, 0.3f);
    if (l.plays >= 0) g_mineDuck = 1;
}

static void ListenFrame() {
    auto& l = g_listen;
    ListenList();
    int key = 0;
    const DWORD now = GetTickCount();
    for (int i = 1; i <= MAXP && !key; i++) {
        Pad& q = PadOf(i);
        if (!q.on) continue;
        if (q.now & XINPUT_GAMEPAD_A)
            key = L_KEEP;
        else if (q.now & XINPUT_GAMEPAD_X)
            key = L_SWITCH;
        else if (q.now & XINPUT_GAMEPAD_RIGHT_SHOULDER)
            key = L_ALLON;
        else if (q.now & XINPUT_GAMEPAD_LEFT_SHOULDER)
            key = L_ALLOFF;
        else if (q.now & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START))
            key = L_LEAVE;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_UP) || q.ly > 0.6f)
            key = L_UP;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_DOWN) || q.ly < -0.6f)
            key = L_DOWN;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_RIGHT) || q.lx > 0.6f)
            key = L_RIGHT;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_LEFT) || q.lx < -0.6f)
            key = L_LEFT;
    }
    if (!key && KeysHere()) {
        static const int KEY[][2] = { { VK_RETURN, L_KEEP },  { VK_SPACE, L_SWITCH }, { 'E', L_ALLON },     { 'Q', L_ALLOFF },
                                      { VK_ESCAPE, L_LEAVE }, { VK_UP, L_UP },        { VK_DOWN, L_DOWN },  { VK_PRIOR, L_LEFT },
                                      { VK_NEXT, L_RIGHT },   { VK_LEFT, L_LEFT },    { VK_RIGHT, L_RIGHT } };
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
        if (!key && g_windows[0x1DD]) key = L_CLICK;
    }
    if (g_nameKey == 1) {  // what opened the page is still held down
        if (!key) g_nameKey = 0;
        return;
    }
    if (g_nameEnds) {
        if (!key || OwnUp()) g_naming = 0, g_nameEnds = false;
        return;
    }
    if (g_wheel) {
        l.top = max(0, min(l.n - LISTEN_ROWS, l.top - 3 * g_wheel));
        l.at = max(l.top, min(l.top + LISTEN_ROWS - 1, l.at));
        g_wheel = 0;
    }
    if (key == g_nameKey) {
        if (key < L_UP || key > L_RIGHT || (int)(now - l.wait) < 0) return;
        l.wait = now + 90;
    } else
        g_nameKey = key, l.wait = now + 400;
    if (key == L_CLICK) {
        if (under < 0) return;
        const bool box = under >= L_BOX;
        if (box || under < 1000) l.at = box ? under - L_BOX : under;
        key = box ? L_SWITCH : under >= 1000 ? under : L_KEEP;
    }
    if (key == L_LEAVE) {
        MenuSound(13);
        g_nameEnds = true;
        return;
    }
    if (!l.n || !key) return;
    if (key == L_KEEP) {
        ListenPlay(l.row[l.at]);
        return;
    }
    if (key == L_SWITCH) {
        ListenSwitch(l.at, l.at + 1, g_tune[l.row[l.at]].off);
        return;
    }
    if (key == L_ALLON || key == L_ALLOFF) {
        ListenSwitch(0, l.n, key == L_ALLON);
        return;
    }
    if (key == L_UP) l.at = (l.at + l.n - 1) % l.n;
    if (key == L_DOWN) l.at = (l.at + 1) % l.n;
    if (key == L_LEFT) l.at = max(0, l.at - LISTEN_ROWS);
    if (key == L_RIGHT) l.at = min(l.n - 1, l.at + LISTEN_ROWS);
    l.top = max(l.at - LISTEN_ROWS + 1, min(l.top, l.at));
    if (g_listen.plays < 0) MenuSound(4);
}

static void ListenText(int W, int H) {
    if (g_nameEnds) return;
    auto& l = g_listen;
    g_listenHits = 0;
    auto hit = [](float x0_, float y0_, float x1_, float y1_, int what) {
        if (g_listenHits < (int)(sizeof g_listenHit / sizeof *g_listenHit))
            g_listenHit[g_listenHits++] = { x0_, y0_, x1_, y1_, what };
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
        hit(x0 + 12 * s, y - 4 * s, x0 + 36 * s, y - 4 * s + row, L_BOX + k);
        hit(x0 - 6 * s, y - 4 * s, x0 + wide - 6 * s, y - 4 * s + row, k);
        if (on) OvBox(x0 - 6 * s, y - 3 * s, wide, row - 2 * s, WIN_ROW);
        const D3DCOLOR c = plays ? LIT : on ? C_WHITE : u.off ? 0xFF566060 : DIM;
        if (plays) OvArrow(x0, y + 3 * s, 8 * s, 11 * s, LIT);
        OvTex(0);
        OwnBox(x0 + 16 * s, y, 15 * s, s, !u.off, on ? C_WHITE : DIM);
        strcpy_s(t, u.name);
        if (char* dot = u.raw ? 0 : strrchr(t, '.')) *dot = 0;
        float z = s * 0.95f, w = OvWidth(F_MENU, t, z);
        if (w > 418 * s) z *= 418 * s / w;
        OvLine(F_MENU, x0 + 40 * s, y, z, t, c);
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
    // why a track that is on is not heard
    const char* why = 0;
    if (l.n && g_tune[l.row[l.at]].raw)
        why = !Opt(O_UNHEARD)        ? "Counts only while \"Unused music\" is on"
              : g_tune[l.row[0]].raw ? "Tracks of your own go into the folder \"music\", in the game's folder"
                                     : 0;
    else if (l.n && !OptNum(O_MUSIC))
        why = "Only heard in the game while \"Music\" is on \"Mixed\" or \"Mine only\"";
    if (why) OvLine(F_MENU, x0, y0 + 43 * s + min(l.n, LISTEN_ROWS) * row, s * 0.85f, why, DIM);
    const Pop p(x0, y0, s);
    const float mid = tall / s + 2;
    float at = 0;
    const bool off = l.n && g_tune[l.row[l.at]].off;

    const struct {
        int button, key;
        const char *name, *text;
    } SIGN[] = { { 4, L_KEEP, "ENTER", l.plays >= 0 && l.n && l.row[l.at] == l.plays ? "Stop" : "Play" },
                 { 6, L_SWITCH, "SPACE", off ? "Switch on" : "Switch off" },
                 { 1, L_ALLON, "E", "All on" },
                 { 3, L_ALLOFF, "Q", "All off" },
                 { 5, L_LEAVE, "ESC", "Back" } };

    for (auto& k : SIGN) {
        if (!l.n && k.key != L_LEAVE) continue;
        const float from = at;
        at += FootSign(p, at, mid, k.button, k.name);
        at += p.put(at, mid, k.text, C_WHITE);
        hit(p.X(from - 4), p.Y(mid - 13), p.X(at + 4), p.Y(mid + 13), k.key);
        at += 20;
    }
    MouseDraw(H, HandOf(1) == 0);
}
