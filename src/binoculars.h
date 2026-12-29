// The binoculars of the finer scopes (scopeshapes.h): their rim is not made from the game's corners but anew.
// The opening: two circles of 149.2, 125 beside the middle, cut flat at 136. The corners at the flat pieces are arcs of 70, the
// notch between the circles one of 20, so that it is as deep as in the original (93.6). All pieces meet without a corner, so
// the rim is the same line moved outwards.
struct BinoPoint {
    float x, y, nx, ny;  // on the edge of the opening, and the way out
};

static std::vector<BinoPoint> BinoEdge() {
    const float R = 149.2f, OFF = 125, FLAT = 136, NOTCH = 20, BEND = 70, PI = 3.14159265f;
    const float fy = sqrtf((R + NOTCH) * (R + NOTCH) - OFF * OFF);  // middle of the arc in the notch: 0, fy
    const float ky = FLAT - BEND, kx = sqrtf((R - BEND) * (R - BEND) - ky * ky);  // of those at the flat piece: OFF -+ kx, ky
    std::vector<BinoPoint> q;  // the upper right quarter, from the notch to the side
    auto arc = [&](float x, float y, float r, float from, float to, int n, bool hollow) {
        for (int k = 0; k <= n; k++) {
            const float t = from + (to - from) * k / n, c = cosf(t), s = sinf(t);
            const BinoPoint p = { x + r * c, y + r * s, hollow ? -c : c, hollow ? -s : s };
            if (q.empty() || hypotf(p.x - q.back().x, p.y - q.back().y) > .01f) q.push_back(p);
        }
    };
    const float bend = atan2f(ky, -kx), notch = atan2f(fy, -OFF);
    arc(0, fy, NOTCH, -PI / 2, notch - PI, 12, true);
    arc(OFF, 0, R, notch, bend, 6, false);
    arc(OFF - kx, ky, BEND, bend, PI / 2, 10, false);
    arc(OFF + kx, ky, BEND, PI / 2, PI - bend, 10, false);
    arc(OFF, 0, R, PI - bend, 0, 24, false);
    std::vector<BinoPoint> all = q;  // once round: the quarter, then its three mirror pictures
    const int n = (int)q.size();
    auto mirror = [&](int sx, int sy, bool back) {
        for (int k = 1; k < n; k++) {
            const BinoPoint& p = q[back ? n - 1 - k : k];
            all.push_back({ p.x * sx, p.y * sy, p.nx * sx, p.ny * sy });
        }
    };
    mirror(1, -1, true), mirror(-1, -1, false), mirror(-1, 1, true);
    all.pop_back();  // the first one again
    return all;
}

// Colour and light at a place: from the nearest two of the game's corners in the same ring. Corners at one place count as one.
static ShapeVert BinoLook(const std::vector<ShapeVert>& ring, float x, float y) {
    auto far2 = [&](const ShapeVert& v) { return hypotf(v.p[0] - x, v.p[1] - y); };
    auto same = [&](const ShapeVert& v, const ShapeVert& o) { return hypotf(v.p[0] - o.p[0], v.p[1] - o.p[1]) < .5f; };
    auto all = [&](const ShapeVert& o) {
        ShapeVert m = o;
        int n = 0;
        for (auto& v : ring)
            if (same(v, o)) m = n ? ShapeMix(m, v, 1.0f / (n + 1)) : v, n++;
        return m;
    };
    const ShapeVert *a = 0, *b = 0;
    for (auto& v : ring)
        if (!a || far2(v) < far2(*a)) a = &v;
    for (auto& v : ring)
        if (!same(v, *a) && (!b || far2(v) < far2(*b))) b = &v;
    if (!b) return *a;
    const float da = far2(*a), db = far2(*b);
    return ShapeMix(all(*a), all(*b), da / max(da + db, 1e-4f));
}

static const float BINO_MID = 125;  // the game counts from the middle of the left circle, we from the middle of the picture

static bool BinoRim(ShapeWork& w) {
    const float BY[4] = { 0, 12.2f, 15.2f, 19 }, HIGH[4] = { 60, 70, 70, 60 };
    const std::vector<BinoPoint> edge = BinoEdge();
    std::vector<ShapeVert> ring[4];  // the game's corners: opening, crest from and to, outside
    for (auto& v : w.v) {
        v.p[0] -= BINO_MID;
        const BinoPoint* near1 = 0;
        float best = 1e9f;
        for (auto& e : edge) {
            const float d = hypotf(v.p[0] - e.x, v.p[1] - e.y);
            if (d < best) best = d, near1 = &e;
        }
        const float off = (v.p[0] - near1->x) * near1->nx + (v.p[1] - near1->y) * near1->ny;
        ring[v.p[2] > 65 ? (off < 14.2f ? 1 : 2) : off < 8 ? 0 : 3].push_back(v);
    }
    for (auto& r : ring)
        if (r.empty()) return false;
    float area = 0;
    for (size_t k = 0; k + 2 < w.t.size(); k += 3) {
        const float *p = w.v[w.t[k]].p, *q = w.v[w.t[k + 1]].p, *o = w.v[w.t[k + 2]].p;
        area += (q[0] - p[0]) * (o[1] - p[1]) - (o[0] - p[0]) * (q[1] - p[1]);
    }
    const bool left = area > 0;  // which way round the game's triangles go
    w.v.clear(), w.t.clear();
    const int n = (int)edge.size();
    for (auto& e : edge)
        for (int k = 0; k < 4; k++) {
            // at the two far sides the game's rim is a tenth broader
            const float side = e.nx * e.x > 0 ? e.nx * e.nx * .095f : 0, by = BY[k] * (1 + side);
            const float x = e.x + e.nx * by, y = e.y + e.ny * by;
            ShapeVert v = BinoLook(ring[k], x, y);
            v.p[0] = x, v.p[1] = y, v.p[2] = HIGH[k];
            w.v.push_back(v);
        }
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 3; k++) {
            const int a = i * 4 + k, b = (i + 1) % n * 4 + k;  // clockwise round the opening
            for (int c : { a, left ? b : a + 1, left ? a + 1 : b, b, left ? b + 1 : a + 1, left ? a + 1 : b + 1 })
                w.t.push_back(c);
        }
    w.a = 0, w.b = 1, w.in = 3.2f;
    return true;
}

static void BinoLine(ShapeWork& w) {  // the game's line drops by its own height from left to right, in steps
    const ShapeVert like = w.v[0];
    w.v.clear(), w.t.clear();
    auto box = [&](float x0, float y0, float x1, float y1, u8 a0, u8 a1) {
        const int n = (int)w.v.size();
        for (int k = 0; k < 4; k++) {
            ShapeVert v = like;
            v.p[0] = k & 1 ? x1 : x0, v.p[1] = k & 2 ? y1 : y0, v.c[3] = k & 1 ? a1 : a0;
            w.v.push_back(v);
        }
        for (int k : { 0, 1, 2, 2, 1, 3 }) w.t.push_back(n + k);
    };
    box(80.1f, -194.2f, 81.1f, -180.7f, 0x40, 0x40);
    box(80.1f, -195.2f, 195, -194.2f, 0xC0, 0xC0);
    box(195, -195.2f, 218.1f, -194.2f, 0xC0, 0);
    w.a = 0, w.b = 1;
}
