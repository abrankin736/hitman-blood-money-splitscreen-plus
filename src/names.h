// The players' names and colours: chosen on the page "Names and colours", kept in options.ini, shown over the partners' heads and
// in all our own lines.
// A name is typed on the keyboard, or put together with any controller as on an old arcade machine: up and down change the last
// letter, right adds one, left takes it away, A keeps the name, B leaves it as it was.
static const u32 NAME_LEN = 10;
static char g_name[MAXP + 1][NAME_LEN + 1], g_nameNew[NAME_LEN + 1];
static bool g_nameEnds;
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
}

static void NameStart(int i) {
    if (g_naming) return;
    g_naming = i;
    g_nameEnds = false;
    g_nameKey = 1;
    strcpy_s(g_nameNew, g_name[i]);
    Log("name of player %d is being changed", i);
}

static void SuitFrame(), SuitAsk(int W, int H), SwapFrame(), SwapAsk(int W, int H), BtnFrame(), BtnShown(), BtnAsk(int W, int H);
static bool g_btnNew;
static void OwnFrame(), OwnText(int W, int H), LoadFrame(), LoadText(int W, int H);
static bool OwnAgain(), PauseAgain();
static void PauseFrame();
static void NameShown(int i);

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
        WritePrivateProfileStringA("options", k, *g_name[i] ? g_name[i] : 0, p);
    }
    NameShown(i);
    Log("player %d is called %s", i, Who(i));
}

// once a frame while a name is being changed; the menu gets no buttons meanwhile, and none before everything is let go of
static void NameFrame() {
    if (g_btnShow || g_btnNew) {
        g_btnShow = g_btnNew = false;
        BtnShown();
    }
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
    DWORD now = GetTickCount();
    size_t n = strlen(g_nameNew);
    int key = 0;

    enum { UP = 1001, DOWN, MORE, LESS, KEEP, LEAVE };

    for (int i = 1; i <= max(g_want, 1); i++) {
        Pad& q = PadOf(i);
        if (!q.on) continue;
        if (q.now & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_START))
            key = KEEP;
        else if (q.now & XINPUT_GAMEPAD_B)
            key = LEAVE;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_UP) || q.ly > 0.6f)
            key = UP;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_DOWN) || q.ly < -0.6f)
            key = DOWN;
        else if ((q.now & XINPUT_GAMEPAD_DPAD_RIGHT) || q.lx > 0.6f)
            key = MORE;
        else if ((q.now & (XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_X)) || q.lx < -0.6f)
            key = LESS;
        if (key) break;
    }
    if (!key && KeysHere()) {
        auto down = [](int k) { return (GetAsyncKeyState(k) & 0x8000) != 0; };
        if (down(VK_RETURN))
            key = KEEP;
        else if (down(VK_ESCAPE))
            key = LEAVE;
        else if (down(VK_BACK))
            key = LESS;
        else if (down(VK_UP))
            key = UP;
        else if (down(VK_DOWN))
            key = DOWN;
        else if (down(VK_LEFT))
            key = LESS;
        else if (down(VK_RIGHT))
            key = MORE;
        else if (down(VK_SPACE))
            key = ' ';
        else
            for (int k = '0'; k <= 'Z' && !key; k++)
                if ((k <= '9' || k >= 'A') && down(k)) key = k;
        if (!key && down(VK_LBUTTON)) key = 999;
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
        } else if (key == KEEP || key == LEAVE || key == 999)
            g_nameEnds = true;
        return;
    }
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
    static const char L[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";
    const int all = sizeof L - 1;
    if (key == KEEP)
        NameEnd(true);
    else if (key == LEAVE)
        NameEnd(false);
    else if (key == LESS) {
        if (n) g_nameNew[n - 1] = 0;
    } else if (key == UP || key == DOWN) {
        if (!n) {
            g_nameNew[0] = 'A';
            g_nameNew[1] = 0;
            return;
        }
        const char* f = strchr(L, toupper(g_nameNew[n - 1]));
        int at = f ? (int)(f - L) : 0;
        at = (at + (key == UP ? 1 : all - 1)) % all;
        g_nameNew[n - 1] = L[at];
    } else if (key == MORE && n < NAME_LEN) {
        g_nameNew[n] = 'A';
        g_nameNew[n + 1] = 0;
    } else if (key >= ' ' && key <= 'Z' && n < NAME_LEN && (key != ' ' || n)) {
        g_nameNew[n] = (char)key;
        g_nameNew[n + 1] = 0;
    }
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
    if (g_naming < 0) {
        RecText(W, H);
        return;
    }
    char t[200];
    sprintf_s(
        t, "Name of player %d\n%s%s\n \nStick up/down: letter   right: add   left: delete\nEnter or A: done   Esc or B: cancel",
        g_naming, g_nameNew, GetTickCount() / 400 & 1 ? "_" : " ");
    RECT r = { W / 5, H * 2 / 5, W * 4 / 5, H };
    OvBox(0, 0, (float)W, (float)H, 0x90000000);
    OvNotice(r, OvScale(H) * 1.3f, t, C_WHITE);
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
