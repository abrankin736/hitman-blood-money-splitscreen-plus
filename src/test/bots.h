// The simple test bots: pretend controllers, a list of button presses. Read by ReadPad (pads.h).

// Test driver (bot=2): every player is driven through a pretend controller, all at the same time but each at a different step, so
// mixed-up controls show at once.
static const struct {
    float lx, ly, rx, ry;
    u32 b;
    const char* name;
} BOT[] = { { 0, 0, 0.6f, 0, 0, "turn right" }, { 0, .6f, 0, 0, 0, "walk" },
            { .6f, 0, 0, 0, 0, "step right" },  { 0, 0, 0, 0.6f, 0, "look up" },
            { 0, 1, 0, 0, 0, "run" },           { 0, 0, 0, -0.6f, 0, "look down" },
            { 0, .6f, 0, 0, B_LT, "sneak" },    { 0, 0, 0, 0, B_RT, "attack" },
            { 0, -.6f, 0, 0, 0, "walk back" },  { 0, 0, 0, 0, XINPUT_GAMEPAD_RIGHT_SHOULDER, "reload" },
            { 0, 0, 0, 0, 0, "nothing" } };

static const int BOTN = sizeof BOT / sizeof *BOT;
static const float BOTSTEP = 2;

// twice through the list, everybody starting at a different step
static int BotIndex(int player) {
    float t = (GetTickCount() - g_botStart) / 1000.0f;
    int s = (int)(t / BOTSTEP);
    return s < 2 * BOTN ? (s + 3 * (player - 1)) % BOTN : BOTN - 1;
}

// Random masher (bot=3): 2.5 s of a random button and direction, then 2.5 s of plain walking that must move him; three failures
// in a row = stuck.
static const struct {
    u32 b;
    const char* name;
} MASH[] = { { B_RT, "attack" },
             { XINPUT_GAMEPAD_DPAD_LEFT, "attack 2" },
             { XINPUT_GAMEPAD_RIGHT_SHOULDER, "reload" },
             { XINPUT_GAMEPAD_A, "use" },
             { XINPUT_GAMEPAD_Y, "drop" },
             { XINPUT_GAMEPAD_B, "pick up" },
             { B_LT, "sneak" },
             { XINPUT_GAMEPAD_RIGHT_THUMB, "camera" },
             { XINPUT_GAMEPAD_LEFT_THUMB, "throw" },
             { XINPUT_GAMEPAD_X, "holster" },
             { XINPUT_GAMEPAD_X, "inventory" },
             { XINPUT_GAMEPAD_LEFT_SHOULDER, "map" },
             { XINPUT_GAMEPAD_START, "pause menu" },
             { XINPUT_GAMEPAD_BACK, "briefing" } };

static struct {
    int phase, pick, fails, stuck, tries;
    float hold, dx, dy, from[3];
} g_mash[5];

static void MashPos(int player, float* pos);
static int MashState(int player);
static bool MapMine(int player);
static bool Offered(int player, char* what);
static u32 ErrandPad(int player);
static void HuntPad(Pad& p, int player, u32& b), FightPad(Pad& p, int player, u32& b), PlayPad(Pad& p, int player, u32& b);

static void Mash(Pad& p, int player, float t, u32& b) {
    auto& m = g_mash[player];
    static u32 seed = Ini("seed", 1) * 7919 + 1;
    auto rnd = [&]() {
        seed = seed * 1103515245 + 12345;
        return (seed >> 16) & 0x7FFF;
    };
    int phase = (int)(t / 2.5f);
    float in = t - phase * 2.5f;
    if (phase != m.phase) {
        bool was = m.phase & 1;
        m.phase = phase;
        float now[3];
        MashPos(player, now);
        if (was) {
            float d = 0;
            for (int k = 0; k < 3; k++) d += (now[k] - m.from[k]) * (now[k] - m.from[k]);
            d = sqrtf(d);  // height too: on a pipe he gets nowhere along the ground
            m.tries++;
            m.fails = d < 20 && MashState(player) != 19 && !Paused() ? m.fails + 1 : 0;
            Log("mash p%d %-10s %.1fs then walked %.0f, state %d%s", player, MASH[m.pick].name, m.hold, d, MashState(player),
                m.fails >= 3 ? " STUCK" : "");
            if (m.fails == 3) m.stuck++;
        }
        if (phase & 1)
            memcpy(m.from, now, 12);
        else {
            m.pick = rnd() % (sizeof MASH / sizeof *MASH);
            m.hold = 0.1f + rnd() % 15 * 0.1f;
            if (m.fails && (m.dx || m.dy))  // he got nowhere: the other way round, or a wall looks like somebody who is stuck
                m.dx = -m.dx, m.dy = -m.dy;
            else
                do m.dx = rnd() % 3 - 1.0f, m.dy = rnd() % 3 - 1.0f;
                while (!m.dx && !m.dy);
        }
    }
    // grab=1: whatever he can do he does at once ("use"), at most every five seconds
    static int grab = Ini("grab", 0);

    static struct {
        float at;
        bool told;
        char what[120];
    } g[5];

    auto& q = g[player];
    if (grab) {
        char w[120];
        if (t - q.at > 5 && Offered(player, w)) {
            q.at = t;
            q.told = false;
            strcpy_s(q.what, w);
            Log("grab p%d: %s", player, w);
        }
        if (q.at && t - q.at < 1.6f) {
            p.lx = p.ly = p.rx = 0;
            b = t - q.at < 0.1f ? XINPUT_GAMEPAD_A : 0;
            if (t - q.at > 1.5f && !q.told) {
                q.told = true;
                if (!Offered(player, w)) strcpy_s(w, "nothing");
                Log("grab p%d: after %s: state %d, now %s", player, q.what, MashState(player), w);
            }
            return;
        }
    }
    if ((phase & 1) && in > 0.2f && in < 0.3f && MapMine(player)) b = XINPUT_GAMEPAD_B;  // still reading the map: put it away
    if (phase & 1) {
        p.rx = in < 0.5f ? 0.8f : 0;
        p.ly = in < 0.5f ? 0 : 0.6f;
    } else {
        p.lx = m.dx;
        p.ly = m.dy;
        if (in > 0.3f && in < 0.3f + m.hold) b = MASH[m.pick].b;
        // some items further on, then taken
        const char* w = MASH[m.pick].name;
        if (!strcmp(w, "inventory")) {
            b = in > 0.3f && in < 1.9f ? XINPUT_GAMEPAD_X : 0;
            int k = (int)(m.hold * 10) % 6;
            for (int j = 0; j < k; j++)
                if (in > 0.8f + j * .2f && in < 0.88f + j * .2f) b |= XINPUT_GAMEPAD_DPAD_RIGHT;
        }
        // opened and closed again
        if (MASH[m.pick].b & (XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK))
            b = (in > 0.3f && in < 0.4f) || (in > 1.6f && in < 1.7f) ? MASH[m.pick].b : 0;
    }
}

// bot=11: a list of button presses for player 1 (keys= in the ini), also in the main menu. U D L R A B X Y, S = start, K = back,
// a digit = wait that many seconds, * = wait until all players are in a level, / = wait for the next level change, ! = press A
// every three seconds until the level changes, P = pack a weapon (pack=). Q = player leaver= takes the way out of the level
// (play.h: leave). After the last one play= goes on, if there is one. b, c or d before a button: player 2, 3 or 4 presses it.
// With mousetest=1: @03800196 moves the mouse to 380, 196, # clicks
static volatile LONG g_changes;

static LONG LevelNo() { return g_changes; }

static bool g_keysDone, g_leaveKey;
static void Packed();

static int g_keyOf = 1;

static struct {  // test steps "mouse" and "click": the way a real one takes (guide: ZWinInput::Update, ZWINDOWS::UpdateMouse)
    bool on, down;
    float to[2];
    u32 keys;  // of our map (ownmap.h): 1 up, 2 down, 4 L, 8 space, 16 right button, 32 Esc
} g_mouseTest;

static u32 KeyList() {
    static char k[200];
    static int at = -1, seen;
    static DWORD next, down;
    static u32 b;
    DWORD t = GetTickCount();
    if (at < 0) {
        char f[MAX_PATH];
        sprintf_s(f, "%s\\splitscreen.ini", g_dir);
        GetPrivateProfileStringA("test", "keys", "", k, sizeof k, f);
        at = 0;
        next = t + 2000;
    }
    static DWORD click;
    if (click && t - click > 120) click = 0, g_mouseTest.down = false;
    if ((int)(down - t) > 0) return b;
    if ((int)(next - t) > 0) return 0;
    if (!k[at]) {
        g_keysDone = true;
        return 0;
    }
    char c = k[at];
    if (c == '@' && strlen(k + at) > 8) {
        int xy = 0;
        sscanf_s(k + at + 1, "%8d", &xy);
        g_mouseTest.on = true, g_mouseTest.to[0] = (float)(xy / 10000), g_mouseTest.to[1] = (float)(xy % 10000);
        at += 9, next = t + 900;
        return 0;
    }
    if (c == '#') {
        g_mouseTest.down = true, click = t;
        at++, next = t + 900;
        return 0;
    }
    if (c == 'P') {
        Packed();
        at++;
        return 0;
    }
    if (c == 'Q') {
        g_leaveKey = true;
        at++;
        Log("keys: 'Q'");
        return 0;
    }
    if (c == '*' && g_n < g_want) return 0;
    if (c == '/') {
        if (g_changes == seen) return 0;
    }
    if (c == '!' && g_changes == seen) {
        b = XINPUT_GAMEPAD_A;
        down = t + 100;
        next = t + 3000;
        return b;
    }
    seen = g_changes;
    at++;
    g_keyOf = 1;
    if (c >= 'b' && c <= 'd' && k[at]) g_keyOf = c - 'a' + 1, c = k[at++];

    static const struct {
        char c;
        u32 b;
    } K[] = { { 'U', XINPUT_GAMEPAD_DPAD_UP },    { 'D', XINPUT_GAMEPAD_DPAD_DOWN }, { 'L', XINPUT_GAMEPAD_DPAD_LEFT },
              { 'R', XINPUT_GAMEPAD_DPAD_RIGHT }, { 'A', XINPUT_GAMEPAD_A },         { 'B', XINPUT_GAMEPAD_B },
              { 'X', XINPUT_GAMEPAD_X },          { 'Y', XINPUT_GAMEPAD_Y },         { 'S', XINPUT_GAMEPAD_START },
              { 'K', XINPUT_GAMEPAD_BACK } };

    b = 0;
    for (auto& q : K)
        if (q.c == c) b = q.b;
    next = t + (c >= '0' && c <= '9' ? (c - '0') * 1000 : 900);
    if (b) down = t + 100;
    Log("keys: '%c' of p%d (%d of %d)%s", c, g_keyOf, at, (int)strlen(k), k[at] ? "" : ", that was the last");
    return b;
}
