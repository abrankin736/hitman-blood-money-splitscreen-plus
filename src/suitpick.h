// The screen on which the colour of a suit is chosen (page "Suit colours"): all colours as little squares. Stick, D-pad or arrow
// keys move, A or Enter keeps, B or Esc leaves it as it was. The game gets no buttons meanwhile (g_naming = -4).
static const int SUIT_WIDE = 6, SUIT_ALL = sizeof SUITS / 3;
static_assert(sizeof SUITS / 3 == 24, "four rows of six");
static int g_suitOf, g_suitAt;

static void SuitStart(int i) {
    if (g_naming) return;
    g_suitOf = i;
    g_suitAt = SuitColour(i);
    g_naming = -4;
    g_nameEnds = false;
    g_nameKey = 1;
    Log("suits: colour of player %d is being chosen", i);
}

static void SuitFrame() {
    enum { UP = 1001, DOWN, LEFT, RIGHT, KEEP, LEAVE };

    int key = 0;
    DWORD now = GetTickCount();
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
        auto down = [](int k) { return (GetAsyncKeyState(k) & 0x8000) != 0; };
        if (down(VK_RETURN) || down(VK_SPACE))
            key = KEEP;
        else if (down(VK_ESCAPE))
            key = LEAVE;
        else if (down(VK_UP))
            key = UP;
        else if (down(VK_DOWN))
            key = DOWN;
        else if (down(VK_LEFT))
            key = LEFT;
        else if (down(VK_RIGHT))
            key = RIGHT;
        else if (down(VK_LBUTTON))
            key = 999;
    }
    // 1: what opened the screen is still held down
    if (g_nameKey == 1) {
        if (!key) g_nameKey = 0;
        return;
    }
    if (g_nameEnds) {
        if (!key) g_naming = 0, g_nameEnds = false;
        return;
    }
    if (key == g_nameKey) {
        if (key < UP || key > RIGHT || (int)(now - g_nameNext) < 0) return;
        g_nameNext = now + 130;
    } else
        g_nameKey = key, g_nameNext = now + 400;
    int x = g_suitAt % SUIT_WIDE, y = g_suitAt / SUIT_WIDE, tall = SUIT_ALL / SUIT_WIDE;
    if (key == LEFT) x = (x + SUIT_WIDE - 1) % SUIT_WIDE;
    if (key == RIGHT) x = (x + 1) % SUIT_WIDE;
    if (key == UP) y = (y + tall - 1) % tall;
    if (key == DOWN) y = (y + 1) % tall;
    g_suitAt = y * SUIT_WIDE + x;
    if (key == KEEP) {
        OptSet(O_SUIT + g_suitOf - 1, g_suitAt);
        g_btnShow = true;
    }
    if (key == KEEP || key == LEAVE) g_nameEnds = true;
}

static void SuitAsk(int W, int H) {
    if (g_nameEnds) return;
    float s = OvScale(H) * 1.2f, q = 40 * s, gap = 8 * s, wide = SUIT_WIDE * q + (SUIT_WIDE - 1) * gap, tall = 4 * q + 3 * gap,
          x0 = (W - wide) / 2, y0 = (H - tall) / 2;
    OvBox(0, 0, (float)W, (float)H, 0x90000000);
    OvBox(x0 - 24 * s, y0 - 46 * s, wide + 48 * s, tall + 118 * s, 0xD0000000);
    auto middle = [&](const char* t, float y, float z, D3DCOLOR c) {
        OvLine(F_MENU, (W - OvWidth(F_MENU, t, z)) / 2, y, z, t, c);
    };
    char t[80], w[40] = "";
    sprintf_s(t, "Colour of %s", Who(g_suitOf));
    middle(t, y0 - 32 * s, s * 1.2f, C_WHITE);
    for (int k = 0; k < SUIT_ALL; k++) {
        float x = x0 + k % SUIT_WIDE * (q + gap), y = y0 + k / SUIT_WIDE * (q + gap);
        if (k == g_suitAt) OvBox(x - 4 * s, y - 4 * s, q + 8 * s, q + 8 * s, 0xFFFFD060);
        OvBox(x - s, y - s, q + 2 * s, q + 2 * s, 0xFF606060);
        const u8* c = SUITS[k];
        OvBox(x, y, q, q, k ? D3DCOLOR_XRGB(c[0], c[1], c[2]) : D3DCOLOR_XRGB(20, 20, 22));
    }
    OptWord(g_opt[O_SUIT], g_suitAt, w, 40);
    middle(w, y0 + tall + 16 * s, s * 1.2f, 0xFFFFD060);
    middle("A or Enter: done   B or Esc: cancel", y0 + tall + 44 * s, s * 0.9f, C_WHITE);
}
