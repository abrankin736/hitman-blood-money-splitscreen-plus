// The scopes, finer (draft approved by the owner on 28 December; part of "New display and menus"). The game's scopes are shapes
// with few corners: every rim is a circle of 16 to 24 straight pieces with a hard edge. When such a shape is about to be
// drawn, a finer one made from it is drawn in its place: arcs are divided onto their circle, edges fade out over a dot or so.
// Place, sway, recoil, blur, reflections and colours stay the game's, because only the corners change.
// The game turns and moves most of them when a level is loaded. So a shape is known by its number of corners and triangles and
// the distances between three of them (scopes.inc, written by tools/scopes.py), and it is turned back before it is made finer.
// What is not known is drawn as it is. scopes=0: the original's shapes; scopelog=1: what was found.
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
