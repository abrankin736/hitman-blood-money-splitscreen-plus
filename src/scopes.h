// The scopes, finer (draft approved by the owner on 28 December; part of "New display and menus"). The game's scopes are shapes
// with few corners: every rim is a circle of 16 to 24 straight pieces with a hard edge. When such a shape is about to be
// drawn, a finer one made from it is drawn in its place: arcs are divided onto their circle, edges fade out over a dot or so.
// Place, sway, recoil, blur, reflections and colours stay the game's, because only the corners change.
// The game turns and moves most of them when a level is loaded. So a shape is known by its number of corners and triangles and
// the
// distances between three of them (scopes.inc, written by tools/scopes.py), and it is turned back before it is made finer. What
// is
// not known is drawn as it is. scopes=0: the original's shapes; scopelog=1: what was found.
// The binoculars (draft approved the same day) are made anew instead: their rim is two circles, cut flat at the top and bottom.
struct ShapeVert {
    float p[3];
    u8 n[4], c[4];  // direction, colour (the last one: how solid)
    float uv[2];
    u8 t[12];
    u8 l[12];  // light: three colours the game works out when a level starts, in a list of its own or behind the rest
};

static const struct {
    int nv, nt;
    float eye;  // how far from the eye
    float mid;  // the middle of an arch
    bool thin;  // lines and dots; the others are rims and tints
    int own;  // made anew: 1 the rim of the binoculars, 2 the line under their distance; 3: a red dot, never made anew
    bool aim;  // what one aims with (reticle.h)
    int k[3];  // three corners,
    float dist[4];  // the distances 1-2, 1-3 and 2-3, and how far all corners are from the first on average;
    float at[3], way[9];  // where the first is in the level file, and the directions the three make there
} SHAPES[] = {

#include "scopes.inc"
};

static const int SHAPE_N = sizeof SHAPES / sizeof *SHAPES;

struct ShapeTurned {  // from where the game has put a shape back to where it is in the level file: at + way * (x - from)
    float from[3], at[3], way[3][3];

    void Back(float* p) const {
        const float d[3] = { p[0] - from[0], p[1] - from[1], p[2] - from[2] };
        for (int k = 0; k < 3; k++) p[k] = at[k] + way[k][0] * d[0] + way[k][1] * d[1] + way[k][2] * d[2];
    }

    void Forth(float* p) const {
        const float d[3] = { p[0] - at[0], p[1] - at[1], p[2] - at[2] };
        for (int k = 0; k < 3; k++) p[k] = from[k] + way[0][k] * d[0] + way[1][k] * d[1] + way[2][k] * d[2];
    }
};

static float ShapeFar(const float* a, const float* b) {
    const float d[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
    return sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}

// are these the corners of that shape, wherever they are? 0: exactly, -1: no
static float ShapeOff(int is, const u8* c, u32 stride) {
    auto at = [&](int k) { return (const float*)(c + k * stride); };
    const auto& s = SHAPES[is];
    float d[4] = { ShapeFar(at(s.k[0]), at(s.k[1])), ShapeFar(at(s.k[0]), at(s.k[2])), ShapeFar(at(s.k[1]), at(s.k[2])), 0 };
    for (int k = 0; k < s.nv; k++) d[3] += ShapeFar(at(s.k[0]), at(k)) / s.nv;
    float off = 0;
    for (int k = 0; k < 4; k++) {
        const float o = fabsf(d[k] - s.dist[k]);
        if (!(o <= .01f + s.dist[k] * .001f)) return -1;
        off += o;
    }
    return off;
}

// Which shape. Two differ by less than a thousandth: the nearest. Two are the very same in two scopes: the one beside the part
// drawn last, because the parts of a scope stand together in the list and are drawn one after the other.
static int ShapeWhich(const u8* c, u32 stride, int nv, int nt, int last) {
    int which = -1;
    float best = 0;
    for (int k = 0; k < SHAPE_N; k++) {
        if (SHAPES[k].nv != nv || SHAPES[k].nt != nt || SHAPES[k].own == 3) continue;
        const float off = ShapeOff(k, c, stride);
        if (off < 0) continue;
        const bool same = which >= 0 && fabsf(off - best) < .02f;
        if (which < 0 || (same ? abs(k - last) < abs(which - last) : off < best)) which = k, best = off;
    }
    return which;
}

static ShapeTurned ShapePlace(int is, const std::vector<ShapeVert>& v) {
    const auto& s = SHAPES[is];
    const float *i = v[s.k[0]].p, *j = v[s.k[1]].p, *k = v[s.k[2]].p;
    float f[3][3];  // the same three directions as they are now
    const float l = max(ShapeFar(i, j), 1e-6f);
    float e[3];
    for (int c = 0; c < 3; c++) f[0][c] = (j[c] - i[c]) / l, e[c] = k[c] - i[c];
    auto cross = [](const float* a, const float* b, float* o) {
        o[0] = a[1] * b[2] - a[2] * b[1], o[1] = a[2] * b[0] - a[0] * b[2], o[2] = a[0] * b[1] - a[1] * b[0];
    };
    cross(f[0], e, f[2]);
    const float m = max(sqrtf(f[2][0] * f[2][0] + f[2][1] * f[2][1] + f[2][2] * f[2][2]), 1e-6f);
    for (float& c : f[2]) c /= m;
    cross(f[2], f[0], f[1]);
    ShapeTurned o;
    for (int c = 0; c < 3; c++) {
        o.from[c] = i[c], o.at[c] = s.at[c];
        for (int q = 0; q < 3; q++) o.way[c][q] = s.way[c] * f[0][q] + s.way[3 + c] * f[1][q] + s.way[6 + c] * f[2][q];
    }
    return o;
}

// ---- the finer shape
struct ShapeWork {
    std::vector<ShapeVert> v;
    std::vector<int> t, soft;  // three for each triangle; soft: the strips at the edges
    int a, b;  // the two directions the circles lie in
    float mid;  // an arch: how high the middle of its bow lies; 0: circles around the middle of the scope
    std::vector<float> r, turn;  // of the corners as they came
    std::vector<char> round;  // lies on a circle with others
    std::vector<std::vector<int>> arcs;  // points already made between two corners
    float in;  // how broad the soft inner edge is; 0: by the size of the circle
};

static ShapeVert ShapeMix(const ShapeVert& x, const ShapeVert& y, float f) {
    ShapeVert o = x;
    auto bytes = [&](u8* q, const u8* s, const u8* e, int n) {
        for (int k = 0; k < n; k++) q[k] = (u8)(s[k] + (e[k] - s[k]) * f + .5f);
    };
    for (int k = 0; k < 3; k++) o.p[k] = x.p[k] + (y.p[k] - x.p[k]) * f;
    for (int k = 0; k < 2; k++) o.uv[k] = x.uv[k] + (y.uv[k] - x.uv[k]) * f;
    bytes(o.n, x.n, y.n, 4), bytes(o.c, x.c, y.c, 4), bytes(o.t, x.t, y.t, 12), bytes(o.l, x.l, y.l, 12);
    return o;
}

static float ShapeTurn(const ShapeWork& w, int i, int j) {  // how much of the circle lies between two corners; 0: no arc
    if (!w.round[i] || !w.round[j] || fabsf(w.r[i] - w.r[j]) > (w.mid ? .045f : .012f) * w.r[i]) return 0;
    float d = w.turn[j] - w.turn[i];
    if (d > 3.14159265f) d -= 6.2831853f;
    if (d < -3.14159265f) d += 6.2831853f;
    return fabsf(d) > .07f && fabsf(d) < .9f ? d : 0;
}

static std::vector<int> ShapeArc(ShapeWork& w, int i, int j, float d) {
    for (auto& q : w.arcs) {
        if (q.front() == i && q.back() == j) return q;
        if (q.front() == j && q.back() == i) return std::vector<int>(q.rbegin(), q.rend());
    }
    const int k = max(1, (int)ceilf(floorf(fabsf(d) * 57.29578f * 10 + .5f) / 10 / 2.5f));
    std::vector<int> q(1, i);
    for (int s = 1; s < k; s++) {
        const float f = (float)s / k, r = w.r[i] + (w.r[j] - w.r[i]) * f, t = w.turn[i] + d * f;
        ShapeVert v = ShapeMix(w.v[i], w.v[j], f);
        v.p[w.a] = r * cosf(t), v.p[w.b] = r * sinf(t) + w.mid;
        q.push_back((int)w.v.size());
        w.v.push_back(v);
    }
    q.push_back(j);
    w.arcs.push_back(q);
    return q;
}

static void ShapeRound(ShapeWork& w) {
    const int n = (int)w.v.size();
    int best = -1;
    for (int ax = w.mid ? 2 : 0; ax < 3; ax++) {  // which way does it look?
        const int a = ax == 0, b = ax == 2 ? 1 : 2;
        std::vector<float> r(n), turn(n);
        std::vector<char> round(n);
        int count = 0;
        for (int i = 0; i < n; i++)
            r[i] = hypotf(w.v[i].p[a], w.v[i].p[b] - w.mid), turn[i] = atan2f(w.v[i].p[b] - w.mid, w.v[i].p[a]);
        for (int i = 0; i < n; i++) {
            bool seen[360] = {};
            int m = 0;
            for (int j = 0; j < n && r[i] > .5f; j++)
                if (fabsf(r[i] - r[j]) <= (w.mid ? .045f : .012f) * r[i]) {
                    bool& s = seen[((int)floorf(turn[j] * 57.29578f + .5f) + 360) % 360];
                    m += !s, s = true;
                }
            round[i] = m >= 8 && (!w.mid || (turn[i] > .29f && turn[i] < 2.85f));  // the bow of an arch, not its sides
            count += round[i];
        }
        if (count > best) best = count, w.a = a, w.b = b, w.r = r, w.turn = turn, w.round = round;
    }
    if (best < 8) {  // nothing round: the side it is largest from
        float most = -1;
        for (int ax = 0; ax < 3; ax++) {
            const int a = ax == 0, b = ax == 2 ? 1 : 2;
            float sum = 0;
            for (size_t k = 0; k < w.t.size(); k += 3) {
                const float *i = w.v[w.t[k]].p, *j = w.v[w.t[k + 1]].p, *c = w.v[w.t[k + 2]].p;
                sum += fabsf((j[a] - i[a]) * (c[b] - i[b]) - (c[a] - i[a]) * (j[b] - i[b]));
            }
            if (sum > most) most = sum, w.a = a, w.b = b;
        }
        return;
    }
    const std::vector<int> t = w.t;
    const int nt = (int)t.size() / 3;
    w.t.clear();

    struct Side {
        int n, i, j, c;  // arcs of the triangle; the last one: from, to, the third corner
        float d;
    };

    std::vector<Side> q(nt);
    for (int k = 0; k < nt; k++) {
        q[k].n = 0;
        for (int e = 0; e < 3; e++) {
            const int i = t[k * 3 + e], j = t[k * 3 + (e + 1) % 3];
            if (const float d = ShapeTurn(w, i, j)) q[k].n++, q[k].i = i, q[k].j = j, q[k].c = t[k * 3 + (e + 2) % 3], q[k].d = d;
        }
    }
    auto add = [&](int x, int y, int z) { w.t.push_back(x), w.t.push_back(y), w.t.push_back(z); };
    std::vector<char> used(nt);
    for (int k = 0; k < nt; k++) {
        if (used[k]) continue;
        const int* c = &t[k * 3];
        if (!q[k].n) {
            add(c[0], c[1], c[2]);
            continue;
        }
        if (q[k].n > 1) {  // the tip of a filled disc: from its middle
            const int mid = (int)w.v.size();
            w.v.push_back(ShapeMix(ShapeMix(w.v[c[0]], w.v[c[1]], .5f), w.v[c[2]], 1 / 3.0f));
            for (int e = 0; e < 3; e++) {
                const int i = c[e], j = c[(e + 1) % 3];
                const float d = ShapeTurn(w, i, j);
                std::vector<int> p;
                if (d)
                    p = ShapeArc(w, i, j, d);
                else
                    p.push_back(i), p.push_back(j);
                for (size_t s = 0; s + 1 < p.size(); s++) add(mid, p[s], p[s + 1]);
            }
            continue;
        }
        const Side& x = q[k];
        const std::vector<int> p = ShapeArc(w, x.i, x.j, x.d);
        std::vector<int> o;
        // the other half of a piece of a ring: both arcs are divided alike
        for (int m = k + 1; m < nt && o.empty(); m++) {
            const Side& y = q[m];
            if (used[m] || y.n != 1 || (x.c != y.i && x.c != y.j) || (y.c != x.i && y.c != x.j) ||
                fabsf(fabsf(y.d) - fabsf(x.d)) > .01f)
                continue;
            o = ShapeArc(w, y.i, y.j, y.d);
            if (o.size() != p.size())
                o.clear();
            else
                used[m] = 1, std::reverse(o.begin(), o.end());
        }
        for (size_t s = 0; s + 1 < p.size(); s++)
            if (o.empty())
                add(p[s], p[s + 1], x.c);
            else
                add(p[s], p[s + 1], o[s]), add(p[s + 1], o[s + 1], o[s]);
    }
}

// ---- the binoculars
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

static int ShapeSteps(bool thin) { return thin ? 4 : 10; }  // of the strip at the edge

static float ShapeSolid(float at) { return at < 1 ? powf(1 - at, 1.5f) : 0; }  // how solid it is there

// An edge that belongs to one triangle only gets a strip that runs out to nothing, `wide` broad; the inner edge of a rim a
// broader one, so that the picture darkens softly towards it. Thin lines are drawn in a little, so that they do not become
// fatter.
static void ShapeSoft(ShapeWork& w, float wide, bool thin) {
    struct Key {
        int x, y, z;

        bool operator<(const Key& o) const { return x != o.x ? x < o.x : y != o.y ? y < o.y : z < o.z; }
    };

    struct Edge {
        int n, i, j, c;
    };

    std::map<Key, int> same;
    std::vector<int> id(w.v.size());
    for (size_t i = 0; i < w.v.size(); i++) {
        const float* p = w.v[i].p;
        const Key k = { (int)floorf(p[0] * 50 + .5f), (int)floorf(p[1] * 50 + .5f), (int)floorf(p[2] * 50 + .5f) };
        id[i] = same.insert(std::make_pair(k, (int)same.size())).first->second;
    }
    std::map<std::pair<int, int>, Edge> edges;
    for (size_t k = 0; k < w.t.size(); k += 3)
        for (int e = 0; e < 3; e++) {
            const int i = w.t[k + e], j = w.t[k + (e + 1) % 3];
            if (id[i] == id[j]) continue;
            Edge& q = edges[std::make_pair(min(id[i], id[j]), max(id[i], id[j]))];
            q.n++, q.i = i, q.j = j, q.c = w.t[k + (e + 2) % 3];
        }

    struct Out {
        float x, y;
        int n;
    };

    std::vector<Out> out(same.size());
    for (auto& f : edges) {
        const Edge& q = f.second;
        const float *i = w.v[q.i].p, *j = w.v[q.j].p, *c = w.v[q.c].p, x = j[w.a] - i[w.a], y = j[w.b] - i[w.b], l = hypotf(x, y);
        if (q.n != 1 || l < 1e-4f) continue;
        const float s = (y * (c[w.a] - i[w.a]) - x * (c[w.b] - i[w.b]) > 0 ? -1 : 1) / l;
        for (int k : { q.i, q.j }) out[id[k]].x += y * s, out[id[k]].y -= x * s, out[id[k]].n++;
    }
    for (Out& o : out)  // straight away from both edges; at a sharp corner further, but not without end
        if (o.n) {
            const float l = max(hypotf(o.x, o.y), 1e-6f), k = min(2.0f, o.n / l) / l;
            o.x *= k, o.y *= k;
        }
    const int steps = ShapeSteps(thin);
    std::vector<std::vector<int>> strip(steps);
    std::map<int, int> made;
    const int n = (int)w.v.size();
    for (auto& f : edges) {
        const Edge& q = f.second;
        if (q.n != 1 || !out[id[q.i]].n || !out[id[q.j]].n || w.v[q.i].c[3] + w.v[q.j].c[3] == 0) continue;
        int from[2] = { q.i, q.j };
        for (int s = 0; s < steps; s++) {
            const float at = (s + 1.0f) / steps;
            int to[2];
            for (int e = 0; e < 2; e++) {
                const int i = e ? q.j : q.i;
                auto m = made.insert(std::make_pair(i * 16 + s, (int)w.v.size()));
                to[e] = m.first->second;
                if (!m.second) continue;
                ShapeVert v = w.v[i];
                const Out& o = out[id[i]];
                const float r = hypotf(v.p[w.a], v.p[w.b] - w.mid);
                const bool in = o.x * v.p[w.a] + o.y * (v.p[w.b] - w.mid) < 0;
                const float by = at * (thin ? wide : in ? max(wide, w.in ? w.in : .02f * r) : wide);
                v.p[w.a] += o.x * by, v.p[w.b] += o.y * by;
                v.c[3] = (u8)(v.c[3] * ShapeSolid(at));
                w.v.push_back(v);
            }
            for (int k : { from[1], from[0], to[0], from[1], to[0], to[1] }) strip[s].push_back(k);
            from[0] = to[0], from[1] = to[1];
        }
    }
    for (auto& q : strip) w.soft.insert(w.soft.end(), q.begin(), q.end());  // one step after the other
    if (thin)
        for (int i = 0; i < n; i++) w.v[i].p[w.a] -= out[id[i]].x * .3f * wide, w.v[i].p[w.b] -= out[id[i]].y * .3f * wide;
}

// ---- drawing it
struct ShapeMade {
    IDirect3DVertexBuffer9* v;
    IDirect3DIndexBuffer9* i;
    int height, nv, nt, soft;
};

static struct ShapeSeen {  // which of the game's buffers hold which shape in this level, and ours for up to three heights of view
    IDirect3DVertexBuffer9* v;
    u32 at;
    int nv, nt, shape;
    ShapeMade made[3];
} g_shapeSeen[512];

static int g_shapeSeenN;
static LONG g_shapeLevel;
static IDirect3DDevice9* g_shapeDev;
static bool g_shapeBad;
static int g_shapeLast;  // the part drawn last

// The game keeps the light (12 bytes a corner) in a second list, or behind the 40 bytes of the first one: then they are 52 each.
static bool ShapeRead(IDirect3DVertexBuffer9* v, u32 at, void* to, u32 n) {
    void* p = 0;
    if (FAILED(v->Lock(at, n, &p, D3DLOCK_NOOVERWRITE)) && FAILED(v->Lock(at, n, &p, 0))) return false;
    memcpy(to, p, n);
    v->Unlock();
    return true;
}

static bool ShapeList(IDirect3DIndexBuffer9* i, u32 start, int n, std::vector<int>& to) {
    D3DINDEXBUFFER_DESC q;
    void* p = 0;
    if (FAILED(i->GetDesc(&q))) return false;
    const u32 each = q.Format == D3DFMT_INDEX32 ? 4 : 2;
    if (FAILED(i->Lock(start * each, n * each, &p, q.Usage & D3DUSAGE_DYNAMIC ? D3DLOCK_NOOVERWRITE : 0))) return false;
    to.resize(n);
    for (int k = 0; k < n; k++) to[k] = each == 4 ? ((int*)p)[k] : ((WORD*)p)[k];
    i->Unlock();
    return true;
}

static void ShapeForget(bool gone) {  // gone: the device they were made on is no more
    for (int k = 0; k < g_shapeSeenN; k++)
        for (auto& m : g_shapeSeen[k].made)
            if (m.v && !gone) m.v->Release(), m.i->Release();
    g_shapeSeenN = 0;
}

static ShapeSeen* ShapeKnown(IDirect3DVertexBuffer9* v, u32 at, u32 stride, int nv, int nt) {  // which shape; 0: none of them
    if (g_shapeLevel != g_changes) g_shapeLevel = g_changes, ShapeForget(false);
    for (int k = 0; k < g_shapeSeenN; k++) {
        auto& q = g_shapeSeen[k];
        if (q.v != v || q.at != at || q.nv != nv || q.nt != nt) continue;
        if (q.shape < 0) return 0;
        g_shapeLast = q.shape;
        return &q;
    }
    if (g_shapeSeenN == 512) return 0;
    std::vector<u8> c(nv * stride);
    const int is = ShapeRead(v, at, &c[0], nv * stride) ? ShapeWhich(&c[0], stride, nv, nt, g_shapeLast) : -1;
    ShapeSeen& q = g_shapeSeen[g_shapeSeenN++];
    q = { v, at, nv, nt, is };
    static int say = Ini("scopelog", 0) * 60;
    if (say > 0 && say--) Log("scope: a shape of %d corners, %d triangles, %lu bytes each, is %d", nv, nt, stride, is);
    if (is < 0) return 0;
    g_shapeLast = is;
    return &q;
}

static double ShapeClock() {  // ms
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return t.QuadPart * 1000.0 / f.QuadPart;
}

static ShapeMade* ShapeMake(IDirect3DDevice9* d, ShapeSeen& of, int height, IDirect3DVertexBuffer9* v, u32 at, u32 stride,
                            IDirect3DVertexBuffer9* light, u32 lightAt, IDirect3DIndexBuffer9* ib, u32 start, int low) {
    const int is = of.shape;
    ShapeMade* q = 0;
    for (auto& m : of.made) {
        if (m.v && abs(m.height - height) * 10 <= height) return &m;
        if (!m.v && !q) q = &m;
    }
    if (!q) {  // a fourth height: the window has been changed
        q = &of.made[0];
        q->v->Release(), q->i->Release();
        q->v = 0;
    }
    const double t0 = ShapeClock();
    ShapeWork w;
    const int nv = SHAPES[is].nv, ni = SHAPES[is].nt * 3;
    w.v.resize(nv), w.mid = SHAPES[is].mid;
    void* p = 0;
    std::vector<u8> c(nv * stride), l(nv * 12);
    if (light ? !ShapeRead(light, lightAt, &l[0], nv * 12) : stride < sizeof(ShapeVert)) return 0;
    if (!ShapeRead(v, at, &c[0], nv * stride) || !ShapeList(ib, start, ni, w.t)) return 0;
    for (int& k : w.t) k -= low;
    for (int k = 0; k < nv; k++) {
        memcpy(&w.v[k], &c[k * stride], light ? 40 : sizeof(ShapeVert));
        if (light) memcpy(w.v[k].l, &l[k * 12], 12);
    }
    for (int k : w.t)
        if (k < 0 || k >= nv) return 0;
    const ShapeTurned turned = ShapePlace(is, w.v);
    for (auto& x : w.v) turned.Back(x.p);
    w.in = 0;
    if (SHAPES[is].own == 1) {
        if (!BinoRim(w)) return 0;
    } else if (SHAPES[is].own == 2)
        BinoLine(w);
    else
        ShapeRound(w);
    ShapeSoft(w, SHAPES[is].eye / (.49f * height) * 1.2f, SHAPES[is].thin);
    if (SHAPES[is].own == 1)
        for (auto& x : w.v) x.p[0] += BINO_MID;
    for (auto& x : w.v) turned.Forth(x.p);
    if (w.v.size() > 60000) return 0;
    std::vector<WORD> all;
    for (int k : w.t) all.push_back((WORD)k);
    for (int k : w.soft) all.push_back((WORD)k);
    const u32 vb = (u32)(w.v.size() * sizeof(ShapeVert)), ibs = (u32)all.size() * 2;
    if (FAILED(d->CreateVertexBuffer(vb, D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED, &q->v, 0))) return q->v = 0, (ShapeMade*)0;
    if (FAILED(d->CreateIndexBuffer(ibs, D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_MANAGED, &q->i, 0))) {
        q->v->Release(), q->v = 0;
        return 0;
    }
    if (SUCCEEDED(q->v->Lock(0, 0, &p, 0))) memcpy(p, &w.v[0], vb), q->v->Unlock();
    if (SUCCEEDED(q->i->Lock(0, 0, &p, 0))) memcpy(p, &all[0], ibs), q->i->Unlock();
    q->height = height, q->nv = (int)w.v.size(), q->nt = (int)w.t.size() / 3, q->soft = (int)w.soft.size() / 3;
    static int said;
    if (said++ < 60)
        Log("scope: shape %d made finer for a view %d high: %d corners instead of %d, %d + %d triangles instead of %d, %.1f ms",
            is, height, q->nv, nv, q->nt, q->soft, ni / 3, ShapeClock() - t0);
    return q;
}

static IDirect3DStateBlock9* g_sideState;

static void SideDrop() {  // the device is made anew
    if (g_sideState) g_sideState->Release();
    g_sideState = 0;
}

static bool SideKeep(IDirect3DDevice9* d) { return g_sideState || SUCCEEDED(d->CreateStateBlock(D3DSBT_ALL, &g_sideState)); }

static void SidePlain(IDirect3DDevice9* d) {  // a flat picture on top of everything; g_sideState->Apply() puts back what was
    g_sideState->Capture();
    static const DWORD R[][2] = { { D3DRS_ZENABLE, 0 },
                                  { D3DRS_ZWRITEENABLE, 0 },
                                  { D3DRS_ALPHATESTENABLE, 0 },
                                  { D3DRS_ALPHABLENDENABLE, 1 },
                                  { D3DRS_SRCBLEND, D3DBLEND_SRCALPHA },
                                  { D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA },
                                  { D3DRS_BLENDOP, D3DBLENDOP_ADD },
                                  { D3DRS_CULLMODE, D3DCULL_NONE },
                                  { D3DRS_FOGENABLE, 0 },
                                  { D3DRS_LIGHTING, 0 },
                                  { D3DRS_STENCILENABLE, 0 },
                                  { D3DRS_COLORWRITEENABLE, 7 },
                                  { D3DRS_SRGBWRITEENABLE, 0 } };
    for (auto& r : R) d->SetRenderState((D3DRENDERSTATETYPE)r[0], r[1]);
}

// Black round a scope or binoculars that are seen from further away (MaskFit, camera.h), where their own black ends.
static void MaskSides(IDirect3DDevice9* d) {
    const float bx = g_maskBlack[0], by = g_maskBlack[1];
    g_maskBlack[0] = g_maskBlack[1] = 0;
    if (!SideKeep(d)) return;
    D3DVIEWPORT9 p;
    d->GetViewport(&p);
    SidePlain(d);
    d->SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
    d->SetVertexShader(0), d->SetPixelShader(0), d->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE), d->SetTexture(0, 0);
    d->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1), d->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    d->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    const float w = (float)p.Width, h = (float)p.Height, x = (float)p.X, y = (float)p.Y;
    const float ax = max(0.0f, w / 2 * (1 - bx)), ay = max(0.0f, h / 2 - w / 2 * by);
    const float box[4][4] = {
        { x, y, x + ax, y + h }, { x + w - ax, y, x + w, y + h }, { x, y, x + w, y + ay }, { x, y + h - ay, x + w, y + h }
    };
    for (auto& b : box) {
        struct {
            float x, y, z, w;
            D3DCOLOR c;
        } q[4] = { { b[0], b[1], 0, 1, 0xFF000000 },
                   { b[2], b[1], 0, 1, 0xFF000000 },
                   { b[0], b[3], 0, 1, 0xFF000000 },
                   { b[2], b[3], 0, 1, 0xFF000000 } };

        if (b[2] > b[0] && b[3] > b[1]) d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof q[0]);
    }
    g_sideState->Apply();
}

static bool ShapeDraw(IDirect3DDevice9* d, int base, u32 low, u32 nv, u32 start, u32 nt, HRESULT& hr) {
    IDirect3DVertexBuffer9* v = 0;
    IDirect3DIndexBuffer9* i = 0;
    UINT off = 0, stride = 0;
    if (FAILED(d->GetStreamSource(0, &v, &off, &stride)) || !v) return false;
    bool done = false;
    IDirect3DVertexBuffer9* light = 0;
    UINT lightOff = 0, lightStride = 0;
    if (stride == 40 && (FAILED(d->GetStreamSource(1, &light, &lightOff, &lightStride)) || !light || lightStride != 12)) {
        if (light) light->Release();
        v->Release();
        return false;
    }
    const u32 at = off + (base + low) * stride;
    ShapeSeen* const of = stride == 40 || stride == sizeof(ShapeVert) ? ShapeKnown(v, at, stride, nv, nt) : 0;
    if (of && g_maskBlack[0] > 0) MaskSides(d);
    if (of && SHAPES[of->shape].mid) g_ret[ReticleView()].arch = g_frame;
    if (of && SHAPES[of->shape].aim && ReticleHide()) {  // reticle.h: ours instead
        if (light) light->Release();
        v->Release();
        return hr = 0, true;
    }
    if (of && SUCCEEDED(d->GetIndices(&i)) && i) {
        D3DVIEWPORT9 port;
        d->GetViewport(&port);
        if (ShapeMade* m = ShapeMake(d, *of, port.Height, v, at, stride, light, lightOff + (base + low) * 12, i, start, low)) {
            DWORD mix = 0, from = 0, to = 0;
            d->GetRenderState(D3DRS_ALPHABLENDENABLE, &mix);
            d->GetRenderState(D3DRS_SRCBLEND, &from);
            d->GetRenderState(D3DRS_DESTBLEND, &to);
            static const bool tell = Ini("scopelog", 0) != 0;
            static bool told[SHAPE_N];
            if (tell && !told[of->shape] && (told[of->shape] = true))
                Log("scope: shape %d drawn, view %lu high, mixed %lu, %lu to %lu", of->shape, port.Height, mix, from, to);
            d->SetStreamSource(0, m->v, 0, sizeof(ShapeVert));
            if (light) d->SetStreamSource(1, m->v, offsetof(ShapeVert, l), sizeof(ShapeVert));
            d->SetIndices(m->i);
            hr = oShape(d, D3DPT_TRIANGLELIST, 0, 0, m->nv, 0, m->nt);
            if (m->soft) {
                // the strip hides nothing that is drawn later and lies behind it: crosshair and tint reach the rim
                DWORD deep = 0;
                d->GetRenderState(D3DRS_ZWRITEENABLE, &deep);
                d->SetRenderState(D3DRS_ZWRITEENABLE, 0);
                const bool own = !mix || (from == D3DBLEND_ONE && to == D3DBLEND_ZERO);
                // what is drawn without mixing does not mind the alpha of its corners: step by step, each as solid as it is
                if (own) {
                    DWORD factor = 0;
                    d->GetRenderState(D3DRS_BLENDFACTOR, &factor);
                    d->SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
                    d->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_BLENDFACTOR);
                    d->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVBLENDFACTOR);
                    const int steps = ShapeSteps(SHAPES[of->shape].thin), n = m->soft / steps;
                    for (int s = 0; s < steps; s++) {
                        const int c = (int)(255 * ShapeSolid((s + .5f) / steps) + .5f);
                        d->SetRenderState(D3DRS_BLENDFACTOR, c * 0x01010101u);
                        oShape(d, D3DPT_TRIANGLELIST, 0, 0, m->nv, (m->nt + s * n) * 3, n);
                    }
                    d->SetRenderState(D3DRS_BLENDFACTOR, factor);
                    d->SetRenderState(D3DRS_ALPHABLENDENABLE, mix);
                    d->SetRenderState(D3DRS_SRCBLEND, from);
                    d->SetRenderState(D3DRS_DESTBLEND, to);
                } else
                    oShape(d, D3DPT_TRIANGLELIST, 0, 0, m->nv, m->nt * 3, m->soft);
                d->SetRenderState(D3DRS_ZWRITEENABLE, deep);
            }
            d->SetStreamSource(0, v, off, stride);
            if (light) d->SetStreamSource(1, light, lightOff, lightStride);
            d->SetIndices(i);
            done = true;
        }
        i->Release();
    }
    if (light) light->Release();
    v->Release();
    return done;
}

// Parts of one material that lie beside each other are drawn in one go (the black around the lens and its edge). So while
// somebody
// looks through a scope, such a drawing is searched for our shapes: each is one piece of the list with corners of its own. What
// was found is kept, so every drawing is searched once in a level.
struct ShapePiece {
    // in triangles from the start; the first corner's number, to see that it is still the same list
    int from, nt, low, nv, first;
};

static bool ShapeLooking() {
    u8* const m = MaskCam();
    if (m && *(u32*)(m + 0x190)) return true;
    for (int i = 1; i <= g_n && g_n > 1; i++)
        if (*(u32*)P[i].mask) return true;
    return false;
}

static std::vector<ShapePiece> ShapeSearch(IDirect3DVertexBuffer9* v, u32 at0, u32 stride, const std::vector<int>& t) {
    std::vector<ShapePiece> o;
    const int nt = (int)t.size() / 3;
    for (int from = 0; from < nt; from++) {
        int found = 0;
        for (int s = 0; s < SHAPE_N && !found; s++) {
            const int nv = SHAPES[s].nv, n = SHAPES[s].nt;
            if (n > nt - from || SHAPES[s].own == 3) continue;
            bool again = false;  // two shapes with the same numbers: once is enough
            for (int q = 0; q < s; q++) again = again || (SHAPES[q].nv == nv && SHAPES[q].nt == n);
            if (again) continue;
            int low = t[from * 3], high = low;
            for (int k = from * 3; k < (from + n) * 3 && high - low < nv; k++) low = min(low, t[k]), high = max(high, t[k]);
            if (high - low + 1 != nv) continue;
            std::vector<u8> c(nv * stride);
            if (!ShapeRead(v, at0 + low * stride, &c[0], nv * stride) || ShapeWhich(&c[0], stride, nv, n, g_shapeLast) < 0)
                continue;
            o.push_back({ from, n, low, nv, t[from * 3] });
            found = n;
        }
        if (found) from += found - 1;
    }
    return o;
}

static bool ShapeMerged(IDirect3DDevice9* d, int base, u32 low, u32 nv, u32 start, u32 nt, HRESULT& hr) {
    typedef std::pair<std::pair<void*, u32>, std::pair<u32, u32>> Key;
    static std::map<Key, std::vector<ShapePiece>> known;
    static LONG level;
    if (level != g_changes) known.clear(), level = g_changes;
    IDirect3DVertexBuffer9* v = 0;
    IDirect3DIndexBuffer9* i = 0;
    UINT off = 0, stride = 0;
    if (FAILED(d->GetStreamSource(0, &v, &off, &stride)) || !v) return false;
    v->Release();
    if (stride != sizeof(ShapeVert)) return false;
    const u32 at0 = off + base * stride;
    const Key key(std::make_pair((void*)v, at0 + low * stride), std::make_pair(nv, nt));
    auto it = known.find(key);
    if (it != known.end() && it->second.empty()) return false;
    if (it == known.end() && known.size() > 5000) return false;
    if (FAILED(d->GetIndices(&i)) || !i) return false;
    i->Release();
    std::vector<int> t;
    if (!ShapeList(i, start, nt * 3, t)) return false;
    if (it == known.end()) {
        it = known.insert(std::make_pair(key, ShapeSearch(v, at0, stride, t))).first;
        static int say = Ini("scopelog", 0) * 40;
        if (!it->second.empty() && say > 0 && say--)
            Log("scope: %d of our shapes in a drawing of %lu corners, %lu triangles", (int)it->second.size(), nv, nt);
    }
    if (it->second.empty()) return false;
    for (auto& q : it->second)
        if (t[q.from * 3] != q.first) return false;
    int done = 0;
    for (auto& q : it->second) {
        if (q.from > done) hr = oShape(d, D3DPT_TRIANGLELIST, base, low, nv, start + done * 3, q.from - done);
        if (!ShapeDraw(d, base, q.low, q.nv, start + q.from * 3, q.nt, hr))
            hr = oShape(d, D3DPT_TRIANGLELIST, base, low, nv, start + q.from * 3, q.nt);
        done = q.from + q.nt;
    }
    if ((int)nt > done) hr = oShape(d, D3DPT_TRIANGLELIST, base, low, nv, start + done * 3, nt - done);
    return true;
}

static bool ShapeTry(IDirect3DDevice9* d, int base, u32 low, u32 nv, u32 start, u32 nt, HRESULT& hr, bool merged) {
    __try {
        return merged ? ShapeMerged(d, base, low, nv, start, nt, hr) : ShapeDraw(d, base, low, nv, start, nt, hr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_shapeBad = true;
        Log("scope: a fault, the original's shapes from now on");
    }
    return false;
}

// The red dot of a scope whose cross has just been left out: the game draws it after the cross in the same picture. Its disc (48
// corners, 64 triangles) and its glow (4, 2) may come in one go, at another place of the list each time. A red dot sight has no
// cross: its dot stays.
static bool ShapeDot(IDirect3DDevice9* d, int base, u32 low, u32 nv, u32 nt) {
    IDirect3DVertexBuffer9* v = 0;
    UINT off = 0, stride = 0;
    if (FAILED(d->GetStreamSource(0, &v, &off, &stride)) || !v) return false;
    v->Release();
    if (stride != 40 && stride != sizeof(ShapeVert)) return false;
    std::vector<u8> c(nv * stride);
    if (!ShapeRead(v, off + (base + low) * stride, &c[0], nv * stride)) return false;
    bool is = false;
    for (int k = 0; k < SHAPE_N && !is; k++)
        if (SHAPES[k].own == 3 && SHAPES[k].nt * 10 >= (int)nt * 9)
            for (int from = 0; from + SHAPES[k].nv <= (int)nv && !is; from++) is = ShapeOff(k, &c[from * stride], stride) >= 0;
    static int said;
    if (is && said++ < 20) Log("scope: a red dot of %lu corners, left out", nv);
    return is;
}

// The eyepiece of night vision, just before the game draws its display: that comes as flat pictures of 24 bytes a corner.
static void ShapeRing(IDirect3DDevice9* d) {
    if (g_ret[ReticleView()].rubber == g_frame) return;
    IDirect3DVertexBuffer9* v = 0;
    UINT off = 0, stride = 0;
    if (FAILED(d->GetStreamSource(0, &v, &off, &stride)) || !v) return;
    v->Release();
    D3DVIEWPORT9 p;
    if (stride != 24 || FAILED(d->GetViewport(&p))) return;
    std::vector<Vert> q;
    if (!ReticleRing((float)p.Width, (float)p.Height, q) || q.empty() || !SideKeep(d)) return;
    for (Vert& c : q) c.x += p.X, c.y += p.Y;
    SidePlain(d);
    d->SetVertexShader(0), d->SetPixelShader(0), d->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1), d->SetTexture(0, 0);
    for (auto s : { D3DTSS_COLOROP, D3DTSS_ALPHAOP })
        d->SetTextureStageState(0, s, D3DTOP_SELECTARG1), d->SetTextureStageState(1, s, D3DTOP_DISABLE);
    for (auto s : { D3DTSS_COLORARG1, D3DTSS_ALPHAARG1 }) d->SetTextureStageState(0, s, D3DTA_DIFFUSE);
    d->DrawPrimitiveUP(D3DPT_TRIANGLELIST, (UINT)q.size() / 3, &q[0], sizeof q[0]);
    g_sideState->Apply();
}

static void ShapeRingTry(IDirect3DDevice9* d) {
    __try {
        ShapeRing(d);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_shapeBad = true, Log("scope: a fault, the original's shapes from now on"); }
}

static bool ShapeDotTry(IDirect3DDevice9* d, int base, u32 low, u32 nv, u32 nt) {
    __try {
        return ShapeDot(d, base, low, nv, nt);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_shapeBad = true;
        Log("scope: a fault, the original's shapes from now on");
    }
    return false;
}

static bool ShapesOn() {
    static const bool on = Ini("scopes", 1) != 0;
    return on && !g_shapeBad && HudNew();
}

static HRESULT STDMETHODCALLTYPE hShape(IDirect3DDevice9* d, D3DPRIMITIVETYPE type, INT base, UINT low, UINT nv, UINT start,
                                        UINT nt) {
    static bool many[512];
    static const bool on = [] {
        for (auto& s : SHAPES) many[s.nv] |= s.own != 3;
        return Ini("scopes", 1) != 0;
    }();
    HRESULT hr = 0;
    if (g_portIn) {  // port.h
        IDirect3DBaseTexture9* was[8] = {};
        if (PortShape(d, nv, nt, was)) {
            hr = oShape(d, type, base, low, nv, start, nt);
            for (u32 s = 0; s < 8; s++)
                if (was[s]) d->SetTexture(s, was[s]);
            return hr;
        }
    }
    if (type != D3DPT_TRIANGLELIST || !on || nt > 1200 || g_shapeBad || !g_n || !HudNew())
        return oShape(d, type, base, low, nv, start, nt);
    if (g_shapeDev != d) g_shapeDev = d, ShapeForget(true);  // another device: its buffers are gone with it
    bool one = false;
    if (nv < 512 && many[nv])
        for (auto& s : SHAPES) one = one || (s.own != 3 && s.nv == (int)nv && s.nt == (int)nt);
    if (ReticleHid()) ShapeRingTry(d);
    if (((nv == 4 && nt == 2) || (nv < 60 && (nt == 64 || nt == 66))) && ReticleHid() && ShapeDotTry(d, base, low, nv, nt))
        return hr;
    if (one && ShapeTry(d, base, low, nv, start, nt, hr, false)) return hr;
    if (!one && ShapeLooking() && ShapeTry(d, base, low, nv, start, nt, hr, true)) return hr;
    return oShape(d, type, base, low, nv, start, nt);
}
