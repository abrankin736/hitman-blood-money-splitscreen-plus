// Contracts and rank display: what stands on the screen
static u8* RaceTarget(int i) {
    GoalOf o(Own() ? i : 0);
    return g_c.state == C_HUNT ? g_c.target : g_c.state == C_FLEE && g_c.marked ? P[g_c.marked].geom : 0;
}

static bool InvOpen(int i);
static float RankSize(float d);

// The strip at the top in the look of the health display: whom, how, and below the line the points of all with their colours.
// Without a name only the points. r: the view
static void ContractHead(const RECT& r, int v, const char* name, D3DCOLOR c, const char* last, const char* way) {
    // between the buttons and the compass, which begins 134 dots from the edge; where that is too narrow, below them
    const float d = HudDots(), full = (float)(r.right - r.left), room = full - 292 * d;
    const bool below = room < full * .4f;
    const float k = RankSize(d), w = min(full * .52f, below ? full : room), cx = (r.left + r.right) / 2.0f, x = cx - w / 2,
                y = r.top + max((r.bottom - r.top) * .03f, below ? 52 * d : 0), high = OvCapital(F_MENU);

    struct {
        char t[300];
        float k;
        D3DCOLOR c;
    } row[3] = { { "", k * 1.06f, c }, { "", k * .92f, 0xFFCED8D8 }, { "", k * .92f, 0xFFEEF0F0 } };

    const char* from[3] = { name, last, way };
    float wide = 0, at = 0;
    for (int j = 0; j < 3; j++) {
        if (!from[j] || !*from[j]) continue;
        strncpy_s(row[j].t, from[j], _TRUNCATE);
        _strupr_s(row[j].t);
        at = OvWords(F_MENU, x, at, w, row[j].k, (high + 4) * row[j].k, row[j].t, 0, true, &wide);
    }
    // the points: a square in the player's colour, his name, how many
    char pts[MAXP + 1][60], goal[40], extra[60] = "";
    float all = 0, z = k * .86f;
    for (int i = 1; i <= g_n; i++) {
        char who[40];
        if (i != v && !*g_name[i])
            sprintf_s(who, "P%d", i);
        else
            strncpy_s(who, i == v ? "You" : Who(i), _TRUNCATE);
        sprintf_s(pts[i], "%s %d", who, g_c.points[i]);
        all += 8 * d + OvWordWide(pts[i], z) + 9 * d;
    }
    sprintf_s(goal, "First to %d", PointsToWin());
    if (int kind = SpecialNow()) strncpy_s(extra, SPECIAL[kind].name, _TRUNCATE);
    all += OvWordWide(goal, z) + (*extra ? 9 * d + OvWordWide(extra, z) : 0);
    // four long names in a small view
    const float most = min(full * .66f, below ? full : room), fit = all > most ? most / all : 1;
    wide = max(wide, all * fit);
    const float top = at > 0 ? 5 * d : 0, line = at > 0 ? floorf(at + top + 1 * d) : 0, rows[3] = { 0, line, line + 15 * d };
    if (at > 0)
        OvStrip(cx - wide / 2, y, wide, d, rows, 3, true);
    else
        OvStrip(cx - wide / 2, y, wide, d, rows + 1, 2, true);
    SpotTaken("contract", cx - wide / 2, y, wide, rows[2]);
    g_headEnd[v] = (y + rows[2] - r.top) / d, g_headAt[v] = g_frame;  // the game's message sign moves below it (display.h)
    float to = y + top;
    for (auto& q : row) {
        if (!*q.t) continue;
        const float off = max(1.0f, floorf(q.k * .9f + .3f));
        OvWords(F_MENU, x + off, to + off, w, q.k, (high + 4) * q.k, q.t, 0xB2000000, true);
        to = OvWords(F_MENU, x, to, w, q.k, (high + 4) * q.k, q.t, q.c, true);
    }
    const float mid = y + line + 8 * d, e = max(2.0f, floorf(4.5f * d * fit + .5f));
    float px = cx - all * fit / 2;
    for (int i = 1; i <= g_n; i++) {
        OvBox(floorf(px), floorf(mid - e / 2 + .5f), e, e, ColourOf(i));
        px = OvWord(px + 8 * d * fit, mid, z * fit, pts[i], i == v ? 0xFFEEF0F0 : 0xFFCED8D8) + 9 * d * fit;
    }
    px = OvWord(px, mid, z * fit, goal, 0xFFA0A8A8) + 9 * d * fit;
    if (*extra) OvWord(px, mid, z * fit, extra, 0xFFFFD060);
}

// what is shown of the race in the view of one player
struct RaceView {
    int v;
    RECT r;
    float s, w, h, x, y;
    DWORD now;
    bool flee, me, map, fresh;  // somebody is on the run; it is this player; his map is open; our own display
    char t[300], head[300], seen[200];  // the new strip: whom, where last
    const char* how;
    D3DCOLOR headC;

    void Mark();
    void Words();
    void Unseen();
    void Points();
    void News();
};

// the mark over the target, the exit or the one on the run, and how far it is
void RaceView::Mark() {
    float p[3], a[3], way = 0;
    if (me)
        way = NearestExit(v, p), p[1] -= 60;
    else
        WorldPos(flee ? P[g_c.marked].geom : g_c.target, p);
    WorldPos(P[v].geom, a);
    float d[3], f, rt, up,
        *c = CamXf(v),
        far_ = sqrtf((p[0] - a[0]) * (p[0] - a[0]) + (p[1] - a[1]) * (p[1] - a[1]) + (p[2] - a[2]) * (p[2] - a[2])) / 100;
    for (int k = 0; k < 3; k++) d[k] = p[k] - c[9 + k] + (k == 1 ? 200 : 0);
    FromCamera(v, d, f, rt, up);
    float nx = rt > 0 ? 9.0f : -9.0f, ny = 0;
    if (f > 1) Spot(v, f, rt, up, w, h, nx, ny);
    // the mark: a red diamond over his head, seen through walls; beside or behind the player it becomes an arrow at the
    // edge of his view (wish of the owner: the target must be easy to make out)
    bool off = f <= 1 || fabsf(nx) > 0.92f || ny > 0.62f || ny < -0.8f;
    float mx = x + w / 2 + max(-0.45f, min(0.45f, nx / 2)) * w, my = r.top + h / 2 - max(-0.36f, min(0.29f, ny / 2)) * h,
          q = 9 * s;
    auto shape = [&](float grow, D3DCOLOR col) {
        float z = q + grow;
        OvTex(0);
        auto tri = [&](float ax, float ay, float bx, float by, float cx, float cy) {
            float pt[3][2] = { { ax, ay }, { bx, by }, { cx, cy } };
            for (auto& o : pt) g_vert.push_back({ o[0] - 0.5f, o[1] - 0.5f, 0, 1, col, 0, 0 });
        };
        if (off) {
            float side = f <= 1 ? (rt > 0 ? 1.0f : -1.0f) : fabsf(nx) > 0.92f ? (nx > 0 ? 1.0f : -1.0f) : 0;
            if (side != 0)
                tri(mx + side * z, my, mx - side * z * 0.7f, my - z, mx - side * z * 0.7f, my + z);
            else {
                float d = ny > 0 ? -1.0f : 1.0f;
                tri(mx, my + d * z, mx - z, my - d * z * 0.7f, mx + z, my - d * z * 0.7f);
            }
        } else {
            tri(mx, my - z, mx + z * 0.75f, my, mx, my + z);
            tri(mx, my - z, mx, my + z, mx - z * 0.75f, my);
        }
    };
    float beat = off ? 0.5f + 0.5f * sinf(now * 0.006f) : 1;
    shape(2.5f * s, 0xE0000000);
    shape(0, me ? D3DCOLOR_ARGB(255, (int)(60 + 60 * (1 - beat)), 210, (int)(80 + 60 * (1 - beat)))
                : D3DCOLOR_ARGB(255, 225, (int)(40 + 60 * (1 - beat)), (int)(35 + 60 * (1 - beat))));
    char m[60];
    if (me)
        sprintf_s(m, "EXIT  %.0f m", way / 100);
    else if (flee && !off)
        sprintf_s(m, "%s  %.0f m", Who(g_c.marked), far_);
    else
        sprintf_s(m, far_ < 25 && !off ? "TARGET  %.0f m" : "%.0f m", far_);
    if (flee || fresh) _strupr_s(m);
    const float ms = fresh ? RankSize(HudDots()) : s;
    float mw = OvWidth(F_MENU, m, ms), ml = max(x + 6 * s, min(x + w - mw - 6 * s, mx - mw / 2));
    if (fresh)
        OvWord(ml, my + 12 * s + OvCapital(F_MENU) * ms / 2, ms, m, me ? 0xFF60E070 : 0xFFFF5848);
    else
        OvLine(F_MENU, ml, my + 12 * s, s, m, me ? 0xFF60E070 : 0xFFFF6050);
}

// whom and how, at the top
void RaceView::Words() {
    // white walls: the words need something dark behind them
    if (!fresh) OvBox(x + w * 0.29f, y - 4 * s, w * 0.42f, 54 * s, 0x78000000);
    if (fresh && flee) {
        sprintf_s(head, me ? "Reach the exit" : "Stop %s", Who(g_c.marked));
        how = "Friendly fire on";
        if (me) headC = 0xFF60E070;
    } else if (fresh) {
        const bool worn = g_c.clothes[0] && _stricmp(g_c.name, g_c.clothes);
        sprintf_s(head, worn ? "%s (%s)" : "%s", g_c.name, g_c.clothes);
        how = CWAY[g_c.way].text;
    } else if (flee) {
        if (me)
            strcpy_s(t, "Reach the exit");
        else
            sprintf_s(t, "Stop %s", Who(g_c.marked));
        y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s * 1.1f, 17 * s, t, me ? 0xFF60E070 : 0xFFFF5040, true);
        y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s, 16 * s, "Friendly fire on", C_WHITE, true);
    } else {
        sprintf_s(t, "%s%s%s%s", g_c.name, g_c.clothes[0] && _stricmp(g_c.name, g_c.clothes) ? " (" : "",
                  g_c.clothes[0] && _stricmp(g_c.name, g_c.clothes) ? g_c.clothes : "",
                  g_c.clothes[0] && _stricmp(g_c.name, g_c.clothes) ? ")" : "");
        y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s * 1.1f, 17 * s, t, 0xFFFF5040, true);
        y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s, 16 * s, CWAY[g_c.way].text, C_WHITE, true);
    }
}

// the same for an elusive target: no mark, only where it was seen last
void RaceView::Unseen() {
    bool worn = g_c.clothes[0] && _stricmp(g_c.name, g_c.clothes);
    sprintf_s(t, worn ? "%s (%s)" : "%s", g_c.name, g_c.clothes);
    if (g_c.place[0]) sprintf_s(seen, "Last seen: %s", g_c.place);
    if (fresh)
        strcpy_s(head, t), how = CWAY[g_c.way].text;
    else {
        OvBox(x + w * 0.24f, y - 4 * s, w * 0.52f, (g_c.place[0] ? 70 : 54) * s, 0x78000000);
        y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s * 1.1f, 17 * s, t, 0xFFFF5040, true);
        if (*seen) y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s, 16 * s, seen, C_WHITE, true);
        y = OvWords(F_MENU, x + w * 0.2f, y, w * 0.6f, s, 16 * s, CWAY[g_c.way].text, C_WHITE, true);
    }
}

void RaceView::Points() {
    char k[200] = "";
    for (int i = 1; i <= g_n; i++)
        if (i != v && !*g_name[i])
            sprintf_s(k + strlen(k), sizeof k - strlen(k), "P%d %d   ", i, g_c.points[i]);
        else
            sprintf_s(k + strlen(k), sizeof k - strlen(k), "%s %d   ", i == v ? "You" : Who(i), g_c.points[i]);
    sprintf_s(k + strlen(k), sizeof k - strlen(k), "First to %d", PointsToWin());
    if (int kind = SpecialNow()) sprintf_s(k + strlen(k), sizeof k - strlen(k), "   %s", SPECIAL[kind].name);
    if (fresh && !map)
        ContractHead(r, v, head, headC, seen, how);
    else if (!map)
        OvLine(F_MENU, x + (w - OvWidth(F_MENU, k, s * 0.85f)) / 2, y, s * 0.85f, k, C_BLUE);
}

// the big words in the middle, one at a time
void RaceView::News() {
    RECT m = r;
    m.top += (LONG)(h * 0.3f);
    if (g_c.out[v]) {
        sprintf_s(t, "Respawn in %d", (int)(5 - min(4u, (now - g_c.out[v]) / 1000)));
        OvNotice(m, s * 1.2f, t, 0xFFFF6050);
    } else if (g_c.state == C_SHOW || g_c.state == C_OVER)
        OvNotice(m, s * (g_c.state == C_OVER ? 1.8f : 1.4f), g_c.news, 0xFFFFD060);
    else if (g_c.state == C_WAIT && SpecialNow() && !map) {
        sprintf_s(t, "Special round: %s\n%s", SPECIAL[SpecialNow()].name, SPECIAL[SpecialNow()].rule);
        if (fresh)
            OvMessage(m, s * 1.3f, "Special round", SPECIAL[SpecialNow()].name, SPECIAL[SpecialNow()].rule, 0xFFFFD060);
        else
            OvNotice(m, s * 1.4f, t, 0xFFFFD060);
    } else if (g_sp.noteFor == v && g_sp.noteAt && now - g_sp.noteAt < 4000)
        OvNotice(m, s * 1.4f, g_sp.note, 0xFFFFD060);
    else if (flee && now - g_c.at < 6000 && !InvOpen(v)) {
        if (me)
            strcpy_s(t, "You are marked\nReach the exit");
        else
            sprintf_s(t, "%s got the kill\nStop them", Who(g_c.marked));
        if (fresh)
            *strchr(t, '\n') = 0, OvMessage(m, s * 1.3f, 0, t, me ? "Reach the exit" : "Stop them", me ? 0xFF60E070 : 0xFFFFD060);
        else
            OvNotice(m, s * 1.4f, t, me ? 0xFF60E070 : 0xFFFFD060);
    } else if (g_goalOf && !g_c.target && g_goalNoteAt && now - g_goalNoteAt < 6000 && !InvOpen(v))
        OvNotice(m, s * 1.4f, g_goalNote, 0xFFFFD060);
    else if (g_c.state == C_HUNT && g_c.target && now - (g_goalOf ? g_goalAt : g_c.at) < 6000 && !InvOpen(v)) {
        if (Elusive())
            sprintf_s(t, "Elusive target\n%s%s%s\n%s", g_c.name, g_c.place[0] ? "\n" : "", g_c.place, CWAY[g_c.way].text);
        else
            sprintf_s(t, g_goalOf ? "Your target: %s\n%s" : "New target: %s\n%s", g_c.name, CWAY[g_c.way].text);
        if (fresh) {
            sprintf_s(t, "%s%s%s", Elusive() ? g_c.place : "", Elusive() && g_c.place[0] ? "   " : "", CWAY[g_c.way].text);
            OvMessage(m, s * 1.3f,
                      Elusive()  ? "Elusive target"
                      : g_goalOf ? "Your target"
                                 : "New target",
                      g_c.name, t, 0xFFFFD060);
        } else
            OvNotice(m, s * 1.4f, t, 0xFFFFD060);
    }
}

static void ContractText(int W, int H) {
    if (!ContractOn() || g_n < 2 || Paused()) return;
    for (int v = 1; v <= g_n; v++) {
        if (Watching(v) || (!HudTop(v) && !HasMap(v) && !g_c.out[v])) continue;
        GoalOf own(Own() && g_c.state == C_HUNT ? v : 0);
        RaceView c = {};
        c.v = v;
        c.s = OvScale(H);
        c.now = GetTickCount();
        c.r = PartOf(v, W, H);
        c.w = (float)(c.r.right - c.r.left), c.h = (float)(c.r.bottom - c.r.top), c.x = (float)c.r.left,
        c.y = c.r.top + c.h * 0.035f;
        c.flee = g_c.state == C_FLEE && g_c.marked, c.me = c.flee && v == g_c.marked, c.map = HasMap(v);
        c.fresh = HudNew();
        c.headC = 0xFFFF5848;
        if (!c.map && !(g_c.state == C_HUNT && Elusive()) && ((g_c.state == C_HUNT && g_c.target) || c.flee)) c.Mark(), c.Words();
        if (!c.map && g_c.state == C_HUNT && Elusive() && g_c.target) c.Unseen();
        if (c.map && Special(SR_BLACKOUT)) {  // he can open it, there is nothing on it
            OvBox((float)c.r.left, (float)c.r.top, c.w, c.h, 0xFF000000);
            OvNotice(c.r, c.s * 1.2f, "Blackout\nNo map in this round", C_WHITE);
        }
        c.Points();
        c.News();
    }
}

// The rank so far, above the health display of every player: his own work by the game's own rule; in a mission also the team's,
// because that is the one the results page gives.
// just above the health display, in a wide and in a tall view (seen in pictures)
static const float RANK_AT = 0.735f, RANK_TALL = 0.835f, SOLO_X = 0.04f, SOLO_Y = 0.83f;

static bool Solo() { return g_n < 2 && g_frame - g_solo <= 3; }

static bool RankOn() { return Opt(O_RANK) && (g_n > 1 || Solo()); }

// On a dark strip with a thin line in the player's colour, like the game's own windows. Quiet most of the time, bright for four
// seconds when it has changed.
static float RankPlate(float x, float y, float s, const char* rank, bool top, D3DCOLOR line, DWORD since) {
    char t[60];
    strcpy_s(t, rank);
    _strupr_s(t);
    float f = since < 4000 ? 1 : since < 5000 ? (5000 - since) / 1000.0f : 0, k = 0.62f + 0.38f * f;
    auto dim = [&](D3DCOLOR c) { return (c & 0xFFFFFF) | (DWORD)((c >> 24) * k) << 24; };
    float w = OvWidth(F_MENU, t, s);
    OvBox(x, y - 4.5f * s, w + 13 * s, 21 * s, dim(0xA0000000));
    OvBox(x, y - 4.5f * s, 2.5f * s, 21 * s, dim(line));
    if (f > 0) OvBox(x + 2.5f * s, y + 15.5f * s, (w + 10.5f * s) * f, s, dim(line));
    OvLine(F_MENU, x + 7.5f * s, y, s, t, dim(top ? 0xFF60E070 : C_WHITE));
    return w + 13 * s;
}

// where the plate of view v is; false: that view shows no display just now
static bool RankSpot(int v, int W, int H, float* x, float* y) {
    float f = HudScale() / FitScale(); /* the health display grows from its corner, the rank stays on top of it */
    if (g_n < 2) {
        *x = W * SOLO_X * f, *y = H * (1 - (1 - SOLO_Y) * f);
        return !HasMap(1) && HudLow(0);
    }
    RECT r = PartOf(v, W, H);
    bool tall = r.bottom - r.top > r.right - r.left;
    *x = r.left + (r.right - r.left) * (tall ? 0.07f : 0.057f) * f;
    *y = r.bottom - (r.bottom - r.top) * (Stacked() ? 2 : 1) * (1 - (tall || Stacked() ? RANK_TALL : RANK_AT)) * f;
    return !Watching(v) && HudLow(v) && !HasMap(v) && !InvOpen(v);
}

// The new look (28 December, wish of the owner): the rank and the time as one more row on top of the health display, with its
// ground, its lines and the way it fades out. Where that display lies was measured in pictures of 1280x720, 1920x1080 and
// 3840x1612 with one, two and four views: it begins 48 of its own dots from the left, its upper line 100 above the lower edge.
static bool RankCorner(int v, int W, int H, float* x, float* y) {
    const RECT r = g_n < 2 ? RECT{ 0, 0, W, H } : PartOf(v, W, H);
    *x = floorf(r.left + 48 * HudDots() + .5f), *y = floorf(r.bottom - 100 * HudDots() + .5f);
    return g_n < 2 ? !HasMap(1) && HudLow(0) : !Watching(v) && HudLow(v) && !HasMap(v) && !InvOpen(v);
}

static float RankSize(float d) { return d * (g_want > 2 ? .86f : .78f); }  // of the letters, as large as before

// x, y: where the upper line of the health display begins. rank, time, team, why: 0 when there is none
static float RankRow(float x, float y, float d, const char* rank, bool top, D3DCOLOR who, DWORD since, const char* time,
                     const char* team, const char* why) {
    const float f = since < 4000   ? 1
                    : since < 5000 ? (5000 - since) / 1000.0f
                                   : 0,
                k = .84f + .16f * f, s = RankSize(d), high = floorf(16 * d + .5f), text = x + floorf(13.5f * d),
                rows[2] = { 0, high };
    const D3DCOLOR white = 0xFFEEF0F0, pale = 0xFFCED8D8;
    const float part = rank ? OvWordWide(rank, s) : 0, clock = time ? OvWordWide(time, s * .94f) : 0,
                wide = 13.5f * d + part + (rank && time ? 13 * d : 0) + clock;
    float up = y - high, mid = up + high / 2 + .5f;
    SpotTaken("rank", x, up, wide, high);
    OvStrip(x, up, wide, d, rows, 2, false, k);
    if (f > 0) OvFade(x, up, wide, max(1.0f, floorf(d + .5f)), d, FADE_LINE, 12, Fainter(who, f), false);  // it has just changed
    const float e = max(2.0f, floorf(5 * d + .5f));
    OvBox(x + floorf(4.5f * d), floorf(mid - e / 2 + .5f), e, e, Fainter(who, k));
    float at = text;
    if (rank) at = OvWord(at, mid, s, rank, Fainter(top ? 0xFF70D078 : white, k));
    if (rank && time)
        OvBox(floorf(at + 6 * d), floorf(mid - 4 * d), max(1.0f, floorf(.8f * d)), floorf(8 * d), Fainter(white, .45f)),
            at += 13 * d;
    if (time) OvWord(at, mid, s * .94f, time, Fainter(pale, k));
    if (team) {
        up -= high;
        const float w = 13.5f * d + OvWordWide("Team", s) + 5 * d + OvWordWide(team, s);
        OvFade(x, up, w, high, d, FADE_BACK, 11, Fainter(0xFF000000, k), false);  // the ground first, then the line above it
        OvStrip(x, up, w, d, rows, 1, false, k);
        mid = up + high / 2 + .5f;
        OvWord(OvWord(text, mid, s, "Team", Fainter(0xFFA0A8A8, k)) + 5 * d, mid, s, team, Fainter(white, k));
    }
    if (why) OvWord(text, up - 8 * d, s * .92f, why, white);
    return wide;
}

static const char* ClockOwn();  // clock.h: the time in every player's own corner, or 0

// Why the rank has changed (option, wish of the owner, 27 December): what went up in the table the game rates by (guide:
// ZRatingSystem::CalculateRating), the heaviest first, at most two. Only a witness can also go away: he is dead.
static void RankWhy(const int* was, const int* now, char* out, size_t n, bool early) {
    static const struct {
        short at;
        const char *one, *more;
    } WHY[] = { { 0x58, "Killed a bystander", "Killed bystanders" },
                { 0xEC, "Caught on camera", "Caught on camera" },
                { 0x50, "Killed a police officer", "Killed police officers" },
                { 0x3C, "Seen by a witness", "Seen by witnesses" },
                { 0x40, "Killed a guard", "Killed guards" },
                { 0x5C, "Wounded a bystander", "Wounded bystanders" },
                { 0xDC, "Cover blown", "Cover blown" },
                { 0xC8, "Failed a search", "Failed a search" },
                { 0xD0, "Body found", "Bodies found" },
                { 0xD4, "Target's body found", "Targets' bodies found" },
                { 0xD8, "Sedated person found", "Sedated people found" },
                { 0x54, "Wounded a police officer", "Wounded police officers" },
                { 0xF4, "Weapon left behind", "Weapons left behind" },
                { 0xA4, "Suit left behind", "Suit left behind" },
                { 0x48, "Wounded a guard", "Wounded guards" } };

    *out = 0;
    int k = 0;
    for (auto& w : WHY) {
        int d = now[w.at / 4] - was[w.at / 4];
        if (d <= 0) continue;
        if (k) strcat_s(out, n, ", ");
        strcat_s(out, n, d > 1 ? w.more : w.one);
        if (++k == 2) break;
    }
    if (k) return;

    static const struct {
        short at;
        const char* text;
    } LESS[] = {
        { 0x3C, "Witness gone" }, { 0xF4, "Weapon recovered" }, { 0xA4, "Own suit on again" }, { 0xEC, "Camera tape taken" }
    };

    for (auto& w : LESS)
        if (now[w.at / 4] < was[w.at / 4] && !(early && w.at == 0xF4)) {
            strcpy_s(out, n, w.text);
            return;
        }
}

static float g_rankWide[MAXP + 1];  // how wide the plate of this view is just now, 0: none (clock.h stands beside it)

static void RankText(int W, int H) {
    memset(g_rankWide, 0, sizeof g_rankWide);
    if (!RankOn() || Paused()) return;
    static const char* mine[MAXP + 1];
    static bool top[MAXP + 1];
    static DWORD at, when[MAXP + 1];
    static LONG of;
    static int from[MAXP + 1][0x120 / 4];
    static char why[MAXP + 1][80];
    DWORD now = GetTickCount();
    static DWORD began;
    if (of != g_changes) of = g_changes, began = now, memset(mine, 0, sizeof mine), memset(why, 0, sizeof why);
    if (now - at > 500 || !mine[0] || !mine[g_n]) {
        at = now;
        // A run hands out the weapons after the start, which looks as if left ones had been picked up (report 263)
        const bool early = now - began < 15000;
        for (int i = 0; i <= g_n; i++) {
            const char* was = mine[i];
            bool t = false;
            mine[i] = RankOf(i, &t);
            top[i] = t;
            if (was && strcmp(was, mine[i])) {
                RankOf(i, 0, true), when[i] = now;
                RankWhy(from[i], g_rankOf[i], why[i], sizeof why[i], early);
                Log("rank of player %d: %s to %s, because: %s", i, was, mine[i], why[i]);
            } else if (!was)
                when[i] = now;
            else if (i || g_n < 2) {  // said even if the rank keeps its name (the camera: report 215)
                const char* t = 0;
                for (int at : { 0xF4, 0xA4, 0xEC }) {
                    const int d = g_rankOf[i][at / 4] - from[i][at / 4];
                    if (d && !(early && d < 0 && at == 0xF4))
                        t = at == 0xEC   ? d > 0 ? "Caught on camera" : "Camera tape taken"
                            : at == 0xA4 ? d > 0 ? "Suit left behind" : "Own suit on again"
                            : d > 0      ? "Weapon left behind"
                                         : "Weapon recovered";
                }
                if (t) strcpy_s(why[i], t), when[i] = now, Log("rank of player %d stays: %s", i, t);
            }
            memcpy(from[i], g_rankOf[i], sizeof from[i]);
        }
    }
    auto because = [&](int i, float x, float y, float s) {
        if (!Opt(O_RANKWHY) || !*why[i] || now - when[i] > 6000) return;
        char t[80];
        strcpy_s(t, why[i]);
        _strupr_s(t);
        OvLine(F_MENU, x, y, s * 0.8f, t, C_WHITE);
    };
    float s = OvScale(H) * 0.85f, x, y;
    if (HudNew()) {
        for (int v = g_n < 2 ? 0 : 1; v <= (g_n < 2 ? 0 : g_n); v++) {
            if (!mine[v] || !RankCorner(v, W, H, &x, &y)) continue;
            const bool team = g_n > 1 && !ContractOn() && strcmp(mine[0], mine[v]),
                       because = Opt(O_RANKWHY) && *why[v] && now - when[v] <= 6000;
            g_rankWide[v] = RankRow(x, y, HudDots(), mine[v], top[v], v ? ColourOf(v) : 0xFFBED4D4, now - when[v], ClockOwn(),
                                    team ? mine[0] : 0, because ? why[v] : 0);
        }
        return;
    }
    if (g_n < 2) {
        if (RankSpot(0, W, H, &x, &y))
            because(0, x, y - 17 * s, s), g_rankWide[0] = RankPlate(x, y, s * 0.8f, mine[0], top[0], 0xFFBED4D4, now - when[0]);
        return;
    }
    for (int v = 1; v <= g_n; v++) {
        if (!mine[v] || !RankSpot(v, W, H, &x, &y)) continue;
        g_rankWide[v] = RankPlate(x, y, s * 0.92f, mine[v], top[v], ColourOf(v), now - when[v]);
        bool team = !ContractOn() && strcmp(mine[0], mine[v]);
        because(v, x, y - (team ? 36 : 19) * s, s);
        if (team) {
            char t[80];
            sprintf_s(t, "TEAM RANK: %s", mine[0]);
            _strupr_s(t);
            OvLine(F_MENU, x, y - 19 * s, s * 0.85f, t, C_BLUE);
        }
    }
}
