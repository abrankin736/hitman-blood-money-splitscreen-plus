// Buttons of one's own (wish of the owner): Options > Enhancements > Controller buttons. A row is chosen, then the new button is
// pressed on the controller; whatever had that button before gets the old one, so that nothing is ever left without a button.
// Only the buttons for playing (MAP in pads.h, up to "Map") change places. Menus, pause, briefing and the D-pad stay, or nobody
// would find the way back. Kept in options.ini as buttons1..buttons4, one digit for each action.
// by g_make: the letters of a Nintendo pad sit the other way round
static const char* const BTN_NAME[4][BTN_N] = { { "RT", "RB", "LT", "LB", "A", "B", "X", "Y", "Left stick", "Right stick" },
                                                { "R2", "R1", "L2", "L1", "Cross", "Circle", "Square", "Triangle", "L3", "R3" },
                                                { "ZR", "R", "ZL", "L", "B", "A", "Y", "X", "Left stick", "Right stick" },
                                                { "R2", "R1", "L2", "L1", "A", "B", "X", "Y", "L3", "R3" } };
static int g_btnRow;
static int MakeOf(int device);  // hud.h

static int BtnPlayer() { return max(1, min(MAXP, OptNum(O_BPLAYER))); }

static const char* BtnText(int k) {
    int p = BtnPlayer(), d = g_dev[p];
    return BTN_NAME[MakeOf(d) - 1][g_btn[p][k]];
}

static void BtnLoad() {
    char p[MAX_PATH], k[12], v[24];
    OptFile(p);
    for (int b = 0; b < BTN_N; b++) g_btn[0][b] = (u8)b;
    for (int i = 1; i <= MAXP; i++) {
        for (int b = 0; b < BTN_N; b++) g_btn[i][b] = (u8)b;
        sprintf_s(k, "buttons%d", i);
        GetPrivateProfileStringA("options", k, "", v, sizeof v, p);
        u32 all = 0;
        if (strlen(v) != BTN_N) continue;
        for (int b = 0; b < BTN_N; b++)
            if (v[b] >= '0' && v[b] <= '9') all |= 1u << (v[b] - '0');
        if (all != (1u << BTN_N) - 1) continue;
        for (int b = 0; b < BTN_N; b++) g_btn[i][b] = v[b] - '0';
        Log("buttons of player %d: %s", i, v);
    }
}

static void BtnSave(int i) {
    char p[MAX_PATH], k[12], v[24];
    bool own = false;
    for (int b = 0; b < BTN_N; b++) v[b] = '0' + g_btn[i][b], own |= g_btn[i][b] != b;
    v[BTN_N] = 0;
    OptFile(p);
    sprintf_s(k, "buttons%d", i);
    WritePrivateProfileStringA("options", k, own ? v : 0, p);
    Log("buttons of player %d: %s", i, own ? v : "standard");
}

static void BtnStart(int row) {
    if (g_naming) return;
    if (row >= BTN_N) {
        int i = BtnPlayer();
        for (int b = 0; b < BTN_N; b++) g_btn[i][b] = (u8)b;
        BtnSave(i);
        return;
    }
    g_btnRow = row;
    g_naming = -2;
    g_nameEnds = false;
    g_nameKey = 1;
    Log("buttons: player %d chooses one for '%s'", BtnPlayer(), g_opt[O_BTN + row].text);
}

// once a frame while a button is being chosen. His own controller counts, or anybody's if he has none or it is off
static void BtnFrame() {
    int i = BtnPlayer();
    bool own = g_bot || (g_dev[i] >= 0 && PadOf(i).on);
    u32 b = 0;
    for (int k = 1; k <= MAXP; k++)
        if (!own || k == i || (g_bot && k == 1)) {
            Pad& q = PadOf(k);
            if (q.on) b |= q.now;
        }
    bool esc = KeysHere() && (GetAsyncKeyState(VK_ESCAPE) & 0x8000),
         any = b || esc || (KeysHere() && ((GetAsyncKeyState(VK_RETURN) | GetAsyncKeyState(VK_LBUTTON)) & 0x8000));
    if (g_nameKey == 1) {
        if (!any) g_nameKey = 0;
        return;
    }
    if (g_nameEnds) {
        if (!any || OwnUp()) g_naming = 0, g_nameEnds = false;
        return;
    }
    if (esc || FootDown() || (b & (XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK))) {
        g_nameEnds = true;
        return;
    }
    for (int n = 0; n < BTN_N; n++)
        if (b & BTN[n]) {
            u8 *m = g_btn[i], old = m[g_btnRow];
            for (int k = 0; k < BTN_N; k++)
                if (m[k] == n) m[k] = old;
            m[g_btnRow] = (u8)n;
            BtnSave(i);
            g_nameEnds = true;
            return;
        }
}

static void BtnAsk(int W, int H) {
    if (g_nameEnds) return;
    const int i = BtnPlayer();
    const Pop p(W, H, 350, 150, g_opt[O_BTN + g_btnRow].text, Who(i), ColourOf(i));
    p.put(175, 75, "Press the new button", C_WHITE, 1, F_MENU, 320);
    FootWords(p, 138.5f, "Start or Esc: cancel", H);
}
