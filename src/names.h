// The players' names and colours: chosen on the page "Names and colours", kept in options.ini, shown over the partners' heads and
// in all our own lines.
// A name is typed on the keyboard, or put together with any controller as on an old arcade machine: up and down change the last
// letter, right adds one, left takes it away, A keeps the name, B leaves it as it was.
static const u32 NAME_LEN = 10;
static char g_name[MAXP + 2][NAME_LEN + 1], g_nameNew[NAME_LEN + 1];
static bool g_nameEnds;
static bool OwnUp();  // ownmenu.h: one of our pages lies under this one
static int g_nameKey;
static DWORD g_nameNext;
// One colour for each player (wish of the owner, 24 December): what is chosen for the suit is also the colour of his name and of
// all that is written about him. Dark cloth is lifted until it can be read. Whoever keeps the black suit has one of the four
// colours the players had from the beginning, one that nobody has chosen.
static const u8 COLOURS[][3] = { { 0x6A, 0xAA, 0xF5 }, { 0x74, 0xD2, 0x74 }, { 0xF2, 0xD2, 0x4C }, { 0xF2, 0x9A, 0x48 },
                                 { 0xB9, 0x8A, 0xF0 }, { 0xF0, 0x8C, 0xC0 }, { 0xEC, 0xEC, 0xEC }, { 0xE8, 0x64, 0x5C } };

static D3DCOLOR Readably(const u8* c) {
    float v[3] = { (float)c[0], (float)c[1], (float)c[2] }, top = max(v[0], max(v[1], v[2])), up = 235 / max(top, 1.0f);
    for (float& x : v) x *= up;
    float light = .3f * v[0] + .59f * v[1] + .11f * v[2];
    if (light < 135) {
        float t = (135 - light) / (255 - light);
        for (float& x : v) x += (255 - x) * t;
    }
    return D3DCOLOR_XRGB((int)v[0], (int)v[1], (int)v[2]);
}

static bool Alike(D3DCOLOR a, D3DCOLOR b) {
    int d = 0;
    for (int k = 0; k < 24; k += 8) d += abs((int)(a >> k & 255) - (int)(b >> k & 255));
    return d < 110;
}

static D3DCOLOR ColourOf(int i) {
    static u32 was[MAXP + 1] = { 1 };
    static D3DCOLOR now[MAXP + 1];
    bool same = was[0] == 0;
    for (int k = 1; k <= MAXP; k++) same &= was[k] == LookMain(k);
    if (!same) {
        was[0] = 0;
        auto light = [](u32 c) {
            const u8 b[] = { (u8)(c >> 16), (u8)(c >> 8), (u8)c };
            return Readably(b);
        };
        for (int k = 1; k <= MAXP; k++) {
            was[k] = LookMain(k);
            now[k] = was[k] ? light(was[k]) : 0;
            // two with the same theme: the second is written in another colour of it
            auto free_ = [&](D3DCOLOR d) {
                for (int j = 1; j < k; j++) {
                    int far_ = 0;
                    for (int b = 0; b < 24; b += 8) far_ += abs((int)(now[j] >> b & 255) - (int)(d >> b & 255));
                    if (now[j] && far_ < 60) return false;
                }
                return true;
            };
            if (now[k] && !free_(now[k]))
                for (int n = 0; n < 6; n++)
                    if (u32 o = LookOther(k, n))
                        if (free_(light(o))) {
                            now[k] = light(o);
                            break;
                        }
        }
        for (int k = 1; k <= MAXP; k++)
            if (!now[k])
                for (int q = 0; q < 8 && !now[k]; q++) {
                    const u8* c = COLOURS[(k - 1 + q) % 8];
                    D3DCOLOR d = D3DCOLOR_XRGB(c[0], c[1], c[2]);
                    bool taken = false;
                    for (int j = 1; j <= MAXP; j++) taken |= now[j] && Alike(now[j], d);
                    if (!taken || q == 7) now[k] = d;
                }
    }
    return now[max(1, min(MAXP, i))];
}

static const char* Who(int i) {
    static char b[8][24];
    static int k;
    char* o = b[k++ & 7];
    if (i >= 1 && i <= MAXP && *g_name[i])
        strcpy_s(o, 24, g_name[i]);
    else
        sprintf_s(o, 24, "Player %d", i);
    return o;
}

static void ShortName(int i, char* n) {
    if (*g_name[i]) {
        strncpy_s(n, 8, g_name[i], 7);
    } else
        sprintf_s(n, 8, "P%d", i);
}

static void NamesLoad() {
    char p[MAX_PATH], k[8];
    LooksLoad();
    OptFile(p);
    for (int i = 1; i <= MAXP; i++) {
        sprintf_s(k, "name%d", i);
        GetPrivateProfileStringA("options", k, "", g_name[i], sizeof g_name[i], p);
        if (*g_name[i]) Log("player %d is called %s", i, g_name[i]);
    }
    // the last: a run (randomiser.h)
    GetPrivateProfileStringA("options", "randnumber", "", g_name[MAXP + 1], sizeof g_name[0], p);
    if (const int test = Ini("randnumber", 0)) sprintf_s(g_name[MAXP + 1], sizeof g_name[0], "%d", test);
}

static void NameStart(int i) {
    if (g_naming) return;
    g_naming = i;
    g_nameEnds = false;
    g_nameKey = 1;
    strcpy_s(g_nameNew, g_name[i]);
    Log("name of player %d is being changed", i);
}

static void ListenFrame(), ListenText(int W, int H);  // listen.h
static void SuitFrame(), SuitAsk(int W, int H), SwapFrame(), SwapAsk(int W, int H), BtnFrame(), BtnAsk(int W, int H);
static void OwnFrame(), OwnText(int W, int H), LoadFrame(), LoadText(int W, int H);
static bool OwnAgain(), PauseAgain();
static void PauseFrame();

static void NameEnd(bool keep) {
    int i = g_naming;
    g_nameEnds = true;
    if (keep) {
        size_t n = strlen(g_nameNew);
        while (n && g_nameNew[n - 1] == ' ') g_nameNew[--n] = 0;
        strcpy_s(g_name[i], g_nameNew);
        char p[MAX_PATH], k[8];
        OptFile(p);
        sprintf_s(k, "name%d", i);
        WritePrivateProfileStringA("options", i > MAXP ? "randnumber" : k, *g_name[i] ? g_name[i] : 0, p);
    }
    if (i <= MAXP) Log("player %d is called %s", i, Who(i));
}

// The letters to choose from, for whoever has no keyboard at hand: with a controller, the arrow keys or the mouse. For our
// names and for the game's profiles (windows.h). The last place of the third row is the space.
static const char GRID[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ-_& 1234567890";

enum { GRID_WIDE = 10, GRID_N = sizeof GRID - 1, GRID_BACK = 100, GRID_LESS, GRID_DONE };

static struct {
    int at;
    float x, y, dx, dy;  // the middle of its first letter on the screen, and from one to the next
    float foot[3][4];  // the signs below: back, delete, done
    LONG drawn;
    u32 steps;
    bool down;
} g_grid;

static void GridMove(int right, int below) {
    const int x = (g_grid.at % GRID_WIDE + right + GRID_WIDE) % GRID_WIDE, rows = GRID_N / GRID_WIDE,
              y = (g_grid.at / GRID_WIDE + below + rows) % rows;
    g_grid.at = y * GRID_WIDE + x;
}

static bool MouseHere(), MouseStep(u32& known);
static void MouseAt(float* at), MouseDraw(int H, bool always);

// What lies under the mouse: a letter or one of the signs, -1 nothing. The letter it is moved onto becomes the chosen one
static int GridMouse(bool& click) {
    click = false;
    if (!MouseHere() || g_frame - g_grid.drawn > 2) return -1;
    float m[2];
    MouseAt(m);
    const bool moved = MouseStep(g_grid.steps), down = g_windows[0x1DD] != 0;
    click = down && !g_grid.down;
    g_grid.down = down;
    for (int k = 0; k < 3; k++) {
        const float* f = g_grid.foot[k];
        if (m[0] >= f[0] && m[0] < f[2] && m[1] >= f[1] && m[1] < f[3]) return GRID_BACK + k;
    }
    const int x = (int)floorf((m[0] - g_grid.x) / g_grid.dx + .5f), y = (int)floorf((m[1] - g_grid.y) / g_grid.dy + .5f);
    if (x < 0 || y < 0 || x >= GRID_WIDE || y >= GRID_N / GRID_WIDE) return -1;
    if (moved || click) g_grid.at = y * GRID_WIDE + x;
    return y * GRID_WIDE + x;
}

static void GridText(float x, float y, float dx, float dy, float s) {
    g_grid.x = x, g_grid.y = y, g_grid.dx = dx, g_grid.dy = dy, g_grid.drawn = g_frame;
    for (int k = 0; k < GRID_N; k++) {
        const bool on = k == g_grid.at, space = GRID[k] == ' ';
        const char t[2] = { GRID[k], 0 };
        const char* w = space ? "SPACE" : t;
        const float z = s * (space ? .62f : 1.15f), l = x + k % GRID_WIDE * dx - OvWidth(F_HEADER, w, z) / 2,
                    mid = y + k / GRID_WIDE * dy;
        OvLine(F_HEADER, l, mid - 7.25f * z, z, w, on ? WIN_DIM : C_WHITE);
        if (on) OvBox(x + k % GRID_WIDE * dx - 12 * s, floorf(mid + 12 * s), 24 * s, max(1.0f, floorf(1.5f * s)), C_WHITE);
    }
}

static void GridFoot(int k, float x0, float y0, float x1, float y1) {
    float* f = g_grid.foot[k];
    f[0] = x0, f[1] = y0, f[2] = x1, f[3] = y1;
}

// once a frame while a name is being changed; the menu gets no buttons meanwhile, and none before everything is let go of
static void SuitTest();

static void NamePages() {
    SuitTest();
    if (!g_naming && !OwnAgain() && !PauseAgain()) return;
    if (g_naming == -7) {
        PauseFrame();
        return;
    }
    if (g_naming == -5) {
        OwnFrame();
        return;
    }
    if (g_naming == -6) {
        LoadFrame();
        return;
    }
    if (g_naming == -2) {
        BtnFrame();
        return;
    }
    if (g_naming == -3) {
        SwapFrame();
        return;
    }
    if (g_naming == -4) {
        SuitFrame();
        return;
    }
    if (g_naming == -8) {
        ListenFrame();
        return;
    }
    DWORD now = GetTickCount();
    size_t n = strlen(g_nameNew);
    int key = 0;

    enum { UP = 1001, DOWN, LEFT, RIGHT, LESS, PICK, KEEP, LEAVE, CLICK };

    for (int i = 1; i <= max(g_want, 1); i++) {
        Pad& q = PadOf(i);
        if (!q.on) continue;
        if (q.now & XINPUT_GAMEPAD_A)
            key = PICK;
        else if (q.now & (XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_Y))
            key = KEEP;
        else if (q.now & XINPUT_GAMEPAD_B)
            key = LEAVE;
        else if (q.now & XINPUT_GAMEPAD_X)
            key = LESS;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_UP) || q.ly > 0.6f)
            key = UP;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_DOWN) || q.ly < -0.6f)
            key = DOWN;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_RIGHT) || q.lx > 0.6f)
            key = RIGHT;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_LEFT) || q.lx < -0.6f)
            key = LEFT;
        if (key) break;
    }
    if (!key && KeysHere()) {
        auto down = [](int k) { return (GetAsyncKeyState(k) & 0x8000) != 0; };

        static const int K[][2] = { { VK_RETURN, KEEP }, { VK_ESCAPE, LEAVE }, { VK_BACK, LESS },   { VK_UP, UP },
                                    { VK_DOWN, DOWN },   { VK_LEFT, LEFT },    { VK_RIGHT, RIGHT }, { VK_SPACE, ' ' } };
        for (auto& k : K)
            if (!key && down(k[0])) key = k[1];
        for (int k = '0'; k <= 'Z' && !key; k++)
            if ((k <= '9' || k >= 'A') && down(k)) key = k;
        if (!key && down(VK_LBUTTON)) key = CLICK;
    }
    if (g_nameEnds) {
        if (!key) {
            g_naming = 0;
            g_nameEnds = false;
        }
        return;
    }
    // the table of records.h
    if (g_naming < 0) {
        if (g_nameKey == 1) {
            if (!key) g_nameKey = 0;
        } else if (key == PICK || key == KEEP || key == LEAVE || key == CLICK)
            g_nameEnds = true;
        return;
    }
    bool click;
    const int under = GridMouse(click);
    // 1: what opened the entry is still held down
    if (key == g_nameKey) {
        if (key < UP || key > LESS || (int)(now - g_nameNext) < 0) return;
        g_nameNext = now + 110;
    } else {
        bool held = g_nameKey == 1;
        if (held && key) return;
        g_nameKey = key;
        g_nameNext = now + 420;
    }
    if (key == CLICK)
        key = under == GRID_BACK ? LEAVE : under == GRID_LESS ? LESS : under == GRID_DONE ? KEEP : under >= 0 ? PICK : 0;
    if (key == PICK) key = GRID[g_grid.at];
    if (key == KEEP)
        NameEnd(true);
    else if (key == LEAVE)
        NameEnd(false);
    else if (key == LESS) {
        if (n) g_nameNew[n - 1] = 0;
    } else if (key >= UP && key <= RIGHT)
        GridMove(key == RIGHT ? 1 : key == LEFT ? -1 : 0, key == DOWN ? 1 : key == UP ? -1 : 0);
    else if (key >= ' ' && key <= '_' && n < NAME_LEN && (key != ' ' || n) &&
             (g_naming <= MAXP || (key >= '0' && key <= '9' && n < 5))) {
        g_nameNew[n] = (char)key;
        g_nameNew[n + 1] = 0;
    }
}

static void NameFrame() {
    NamePages();
    if (!g_naming && OwnUp()) OwnAgain();  // at once, or for one frame there was no page at all
}

static void RecText(int W, int H);

static void NameText(int W, int H) {
    if (g_naming == -5) {
        OwnText(W, H);
        return;
    }
    if (!g_naming || g_nameEnds || g_naming == -7) return;  // -7: pause.h
    if (g_naming == -6) {
        LoadText(W, H);
        return;
    }
    if (g_naming == -2) {
        BtnAsk(W, H);
        return;
    }
    if (g_naming == -3) {
        SwapAsk(W, H);
        return;
    }
    if (g_naming == -4) {
        SuitAsk(W, H);
        return;
    }
    if (g_naming == -8) {
        ListenText(W, H);
        return;
    }
    if (g_naming < 0) {
        RecText(W, H);
        return;
    }
    char t[60];
    sprintf_s(t, g_naming > MAXP ? "Run number" : "Name of player %d", g_naming);
    const Pop p(W, H, 560, 330, t);
    OvBox(p.X(14), p.Y(40), 532 * p.s, 26 * p.s, 0xFF141414);
    sprintf_s(t, "%s", g_nameNew);
    const float wide = p.put(24, 53, t, g_naming > MAXP ? C_WHITE : ColourOf(g_naming));
    if (GetTickCount() / 400 & 1) OvBox(p.X(26 + wide), p.Y(44), max(1.0f, floorf(1.5f * p.s)), 18 * p.s, C_WHITE);
    GridText(p.X(42), p.Y(102), 52.8f * p.s, 48 * p.s, p.s);

    static const struct {
        float at;
        const char* word;
        int button;
        const char* key;
    } FOOT[3] = { { 14, "Back", 5, "ESC" }, { 180, "Delete", 6, "DEL" }, { 440, "Done", 7, "ENTER" } };

    for (int k = 0; k < 3; k++) {
        const float a = FOOT[k].at, room = FootSign(p, a, 318.5f, FOOT[k].button, k == 1 ? 0 : FOOT[k].key),
                    w = p.put(a + room, 318.5f, FOOT[k].word, C_WHITE);
        GridFoot(k, p.X(a - 4), p.Y(306), p.X(a + room + w + 4), p.Y(330));
    }
    MouseDraw(H, HandOf(1) == 0);
}

// The name over every partner, in his colour, seen through walls so that people find each other. Small, and fainter the further
// away.
static bool InvOpen(int i);

static bool TagsOn() { return g_n > 1 && Opt(O_TAGS) && !Special(SR_BLACKOUT) && !Special(SR_SAME) && g_frame - g_lastUpd <= 3; }

struct Tag {
    float x, y, w;
    int i;
    DWORD a;
    char t[40];
};

// Names of players who stand close together lay on top of each other (wish of the owner; on the map: NameUp, onmap.h). The lower
// one stays, whatever it covers moves up by a line. Who is above only changes when one is clearly higher than the other, so
// that nothing flickers.
static void TagsApart(Tag* g, int n, int v, float line) {
    static bool above[MAXP + 1][MAXP + 1][MAXP + 1];
    auto& up = above[v];
    for (int a = 0; a < n; a++)
        for (int b = 0; b < a; b++) {
            float d = g[b].y - g[a].y;  // downwards on the screen
            bool& it = up[g[a].i][g[b].i];
            if (d > line / 2) it = true;
            if (d < -line / 2) it = false;
            up[g[b].i][g[a].i] = !it;
        }
    // from the lowest up
    for (int a = 1; a < n; a++)
        for (int b = a; b > 0 && up[g[b - 1].i][g[b].i]; b--) {
            Tag s = g[b];
            g[b] = g[b - 1], g[b - 1] = s;
        }
    for (int a = 1; a < n; a++)
        for (int again = 0; again < n; again++)
            for (int b = 0; b < a; b++)
                if (g[a].x < g[b].x + g[b].w && g[b].x < g[a].x + g[a].w && fabsf(g[a].y - g[b].y) < line) g[a].y = g[b].y - line;
}

static void TagsText(int W, int H) {
    if (!TagsOn() || !g_two) return;
    float s = OvScale(H) * 0.85f;
    for (int v = 1; v <= g_n; v++) {
        if (InvOpen(v) || HasMap(v) || Watching(v) || !HudTop(v)) continue;
        RECT r = PartOf(v, W, H);
        float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top), *c = CamXf(v);
        Tag tag[MAXP];
        int n = 0;
        for (int i = 1; i <= g_n; i++)
            if (i != v) {
                float p[3], d[3], f, rt, up;
                WorldPos(P[i].geom, p);
                for (int k = 0; k < 3; k++) d[k] = p[k] - c[9 + k] + (k == 1 ? 195 : 0);
                FromCamera(v, d, f, rt, up);
                if (f < 60) continue;
                float nx, ny;
                Spot(v, f, rt, up, w, h, nx, ny);
                if (fabsf(nx) > 0.95f || fabsf(ny) > 0.93f) continue;
                float far_ = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / 100;
                Tag& g = tag[n++];
                if (far_ > 12)
                    sprintf_s(g.t, "%s  %.0f m", Who(i), far_);
                else
                    strcpy_s(g.t, Who(i));
                g.i = i;
                g.w = OvWidth(F_MENU, g.t, s);
                g.x = max(r.left + 4 * s, min(r.right - g.w - 4 * s, r.left + w / 2 + nx / 2 * w - g.w / 2));
                g.y = r.top + h / 2 - ny / 2 * h - 8 * s;
                g.a = far_ < 15 ? 235 : far_ < 60 ? (DWORD)(235 - (far_ - 15) * 2.4f) : 127;
            }
        if (Opt(O_APART)) TagsApart(tag, n, v, 17 * s);
        for (int k = 0; k < n; k++) {
            Tag& g = tag[k];
            OvLine(F_MENU, g.x + s, g.y + s, s, g.t, g.a / 2 << 24);
            OvLine(F_MENU, g.x, g.y, s, g.t, (ColourOf(g.i) & 0xFFFFFF) | g.a << 24);
        }
    }
}
