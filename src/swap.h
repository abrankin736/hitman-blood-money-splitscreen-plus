// Controllers change hands at any time (wish of the owner). Plugging in and out is done by sdl.h and ClaimPads (pads.h); here is
// the rest: View and Menu held for a second on any controller, F8, or Options > Enhancements > Controllers > "Assign controllers"
// ask for everybody's controller anew, in the order of the players. And whoever has none, or has lost his, is told so in his own
// view.
static const int ASKPADS = -3;  // g_naming: this screen is open. The game gets no buttons meanwhile
static int g_askOld[MAXP + 1], g_askAt, g_askN;
static DWORD g_askLast;
static bool g_askDown[DEVS], g_askKey;

static bool PadTaken(int d) {
    for (int p = 1; p <= MAXP; p++)
        if (g_dev[p] == d) return true;
    return false;
}

// while the screen is open nobody has one; whoever is not asked any more gets his old one back (SwapEnd)
static bool PadKept(int d) {
    if (g_naming != ASKPADS) return false;
    for (int p = 1; p <= MAXP; p++)
        if (g_askOld[p] == d) return true;
    return false;
}

static const char* PadKind(int d) {
    return g_make[d] == 1 ? "PlayStation controller" : g_make[d] == 2 ? "Nintendo controller" : "Xbox type controller";
}

static bool NewsOn();  // news.h

static void SwapStart() {
    if (g_naming || g_want < 2) return;
    if (ExtraOff(X_PANEL) || NewsOn()) return;  // it could not be seen, and everybody would wait
    g_naming = ASKPADS;
    g_nameEnds = false;
    g_askAt = 1;
    g_askN = g_n > 1 ? g_n : g_want;
    g_askLast = 0;
    g_askKey = true;
    for (int p = 1; p <= MAXP; p++) {
        g_askOld[p] = g_dev[p];
        g_dev[p] = -1;
        memset(&g_pad[p], 0, sizeof g_pad[p]);
    }
    for (bool& d : g_askDown) d = true;
    for (DWORD& c : g_claimed) c = 0;
    Log("controllers: they are given out anew (were %d %d %d %d)", g_askOld[1], g_askOld[2], g_askOld[3], g_askOld[4]);
}

static void SwapEnd() {  // whoever was not asked any more keeps what he had, unless somebody else took it
    for (int p = g_askAt; p <= MAXP; p++) {
        int d = g_askOld[p];
        g_dev[p] = d >= 0 && !PadTaken(d) ? d : -1;
    }
    if (g_askAt > 1 && Opt(O_PAD1) != (g_dev[1] >= 0)) OptSet(O_PAD1, g_dev[1] >= 0);
    DWORD t = GetTickCount();
    for (int p = 1; p <= MAXP; p++)
        if (g_dev[p] >= 0) g_claimed[g_dev[p]] = t - 1000;
    g_nameEnds = true;
    g_askLast = t;
    Log("controllers: player 1 has %d, player 2 %d, player 3 %d, player 4 %d (-1: none)", g_dev[1], g_dev[2], g_dev[3], g_dev[4]);
}

static void SwapGive(int d) {
    DWORD t = GetTickCount();
    g_dev[g_askAt] = d;
    if (d >= 0) g_claimed[d] = t;
    g_askLast = t;
    Log("controllers: player %d gets %d", g_askAt, d);
    if (d >= 0) Shake(g_askAt, SH_LAND, true);
    if (++g_askAt > g_askN) SwapEnd();
}

static void SwapFrame() {  // once a frame while the screen is open
    ClaimPads();
    DWORD t = GetTickCount();
    bool any = false, stop = false;
    auto down = [](int k) { return (GetAsyncKeyState(k) & 0x8000) != 0; };
    const bool click = KeysHere() && down(VK_LBUTTON), foot = FootOver();
    bool esc = (KeysHere() && down(VK_ESCAPE)) || FootDown(),
         key = KeysHere() && (down(VK_RETURN) || down(VK_SPACE) || (click && !foot));
    for (int i = 0; i < DEVS; i++) {
        Raw r = RawOf(i);
        if (!r.ok || !r.b) {
            g_askDown[i] = false;
            continue;
        }
        any = true;
        if (g_askDown[i] || g_nameEnds) continue;
        // Back ends it. So does Start, but only on a controller that has its player: "press any button" is Start for many, and on
        // 28 December player 3's Start closed the screen before he and player 4 had one
        if ((r.b & XINPUT_GAMEPAD_BACK) || ((r.b & XINPUT_GAMEPAD_START) && PadTaken(i))) {
            g_askDown[i] = stop = true;
            continue;
        }
        // two at once: a copy of the same pad, or somebody who has to press again
        if (g_twin[i] >= 0 || PadTaken(i)) continue;
        if (g_askLast && t - g_askLast < 250) {
            g_askDown[i] = true;
            if (g_askAt > 1 && g_dev[g_askAt - 1] >= 0) g_twin[i] = g_dev[g_askAt - 1];
            continue;
        }
        g_askDown[i] = true;
        SwapGive(i);
    }
    if (g_nameEnds) {
        if ((!any && !esc && !key) || t - g_askLast > 1500) g_naming = 0, g_nameEnds = false;
        return;
    }
    if (g_askKey) {
        if (!esc && !key && !click) g_askKey = false;
    } else if (esc)
        stop = true;
    else if (key && g_askAt == 1) {
        g_askKey = true;
        SwapGive(-1);
    }
    if (stop && !g_nameEnds) SwapEnd();
}

static void SwapAsk(int W, int H) {
    const float row = 30, high = 23 + 20 + row * g_askN + 26 + 23;
    const Pop p(W, H, 560, high, "Assign controllers");
    for (int i = 1; i <= g_askN; i++) {
        const float mid = 23 + 28 + (i - 1) * row;
        const bool now = i == g_askAt;
        if (now) OvBox(p.X(3), p.Y(mid - 13), (p.w / p.s - 3) * p.s, 26 * p.s, WIN_ROW);
        p.put(25, mid, Who(i), ColourOf(i), 0, F_MENU, 170);
        const char* w = i < g_askAt ? g_dev[i] >= 0 ? PadKind(g_dev[i]) : "Keyboard and mouse" : now ? "Press any button" : "";
        if (*w) p.put(215, mid, w, i < g_askAt ? C_BLUE : C_WHITE, 0, F_MENU, 330);
    }
    if (g_askAt == 1) p.put(215, high - 36, "Enter: keyboard and mouse", WIN_DIM, 0, F_MENU);
    FootWords(p, high - 11.5f, "Back or Esc: done", H);
}

static void SwapWatch() {  // once a frame
    const u32 BOTH = XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK;
    static DWORD since[DEVS];
    static bool done[DEVS];
    DWORD t = GetTickCount();
    for (int i = 0; i < DEVS; i++) {
        Raw r = RawOf(i);
        if (!r.ok || (r.b & BOTH) != BOTH) {
            since[i] = 0;
            done[i] = false;
        } else if (!since[i])
            since[i] = t;
        else if (t - since[i] > 1000 && !done[i]) {
            done[i] = true;
            if (g_twin[i] < 0) SwapStart();
        }
    }
    static bool was;
    bool is = KeysHere() && (GetAsyncKeyState(VK_F8) & 0x8000);
    if (is && !was) SwapStart();
    was = is;
}

// 1: he has none yet, 2: his is gone. Player 1 can always use the keyboard, he is only told when his is gone
static int PadMissing(int p) {
    static DWORD gone[MAXP + 1];
    if (g_bot || !g_wants[p] || g_naming) {
        gone[p] = 0;
        return 0;
    }
    int d = g_dev[p];
    if (d < 0) return p > 1;
    if (RawOf(d).ok) {
        gone[p] = 0;
        return 0;
    }
    DWORD t = GetTickCount();
    if (!gone[p]) gone[p] = t;
    return t - gone[p] > 500 ? 2 : 0;
}

// The same screen by itself at the start of a mission (wish of the players: nobody should have to hold buttons for it), if
// somebody has no controller yet and one is free. Once a mission: not again after a restart.
static void SwapAtStart() {
    static char done[80];
    static DWORD since;
    DWORD t = GetTickCount();
    if (!Opt(O_SWAPSTART) || g_want < 2 || g_n < g_want || g_naming || Paused() || (g_bot && !Ini("sdltest", 0))) {
        since = 0;
        return;
    }
    if (!strcmp(done, g_scene)) return;
    if (!since) since = t;
    if (t - since < 700) return;
    strcpy_s(done, g_scene);
    int miss = 0, spare = 0;
    for (int p = 2; p <= g_n; p++) miss += g_dev[p] < 0 || !RawOf(g_dev[p]).ok;
    for (int i = 0; i < DEVS; i++) spare += RawOf(i).ok && g_twin[i] < 0 && !PadTaken(i);
    Log("controllers at the start of '%s': %d players without one, %d free", g_scene + 2, miss, spare);
    if (miss && spare) SwapStart();
}

static bool PadsAsk() {
    if (g_n < 2 || Paused()) return false;
    for (int p = 1; p <= g_n; p++)
        if (PadMissing(p)) return true;
    return false;
}

static void PadsText(int W, int H) {
    if (!PadsAsk() || !g_two) return;
    bool spare = false;
    for (int i = 0; i < DEVS; i++) spare |= RawOf(i).ok && g_twin[i] < 0 && !PadTaken(i);
    for (int p = 1; p <= g_n; p++) {
        int m = PadMissing(p);
        if (!m) continue;
        static int said[MAXP + 1];
        int now = m * 2 + spare;
        if (said[p] != now) {
            said[p] = now;
            Log("player %d is told: %s, %s", p, m == 2 ? "his controller is gone" : "he has no controller",
                spare ? "there is a free one" : "no free one is there");
        }
        char t[200];
        sprintf_s(t, "%s%s", m == 2 ? "Controller disconnected\n" : "",
                  spare    ? "Press any button to join"
                  : m == 2 ? "Reconnect it or use another"
                           : "No controller found\nConnect one or turn off Steam Input");
        RECT r = PartOf(p, W, H);
        r.top += (r.bottom - r.top) * 40 / 100;
        OvNotice(r, OvScale(H), t, 0xFFFFD060);
    }
}
