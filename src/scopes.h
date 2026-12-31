// The scopes, finer: drawing them. The game's drawings of scopes are recognised (scopeshapes.h) and ours put in their place; the
// marks of our own scopes (reticle.h) replace the lines and the red dot, and the eyepiece of night vision goes under the display.
struct ShapeFrom {  // where the drawing takes its corners from
    IDirect3DVertexBuffer9* v;
    UINT off, stride;

    explicit ShapeFrom(IDirect3DDevice9* d) : v(0), off(0), stride(0) {
        if (FAILED(d->GetStreamSource(0, &v, &off, &stride))) v = 0;
        if (v) v->Release();  // it is in use, so it stays while the drawing lasts
    }

    u32 At(int base, u32 low) const { return off + (base + low) * stride; }
};

struct ShapeMade {
    IDirect3DVertexBuffer9* v;
    IDirect3DIndexBuffer9* i;
    int height, nv, nt, soft;
};

static struct ShapeSeen {  // which of the game's buffers hold which shape in this level, and ours for up to three heights of view
    IDirect3DVertexBuffer9* v;
    u32 at;
    int nv, nt, shape;
    LONG used;  // the picture in which it was drawn last
    ShapeMade made[3];
} g_shapeSeen[512];

static int g_shapeSeenN;
static LONG g_shapeLevel;
static IDirect3DDevice9* g_shapeDev;
static bool g_shapeBad;
static int g_shapeLast;  // the part drawn last

// How often buffers are opened to look at what the game draws. DXVK may copy the whole buffer (12 MB) every time, so once for a
// drawing and level, not once for a corner (report 184: on a Steam Deck the game stood still as soon as a scope was raised).
static struct {
    int corners, lists, dots, whole;
    double ms, list, copy, search;
} g_shapeReads;

static double ShapeClock() {  // ms
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t);
    QueryPerformanceFrequency(&f);
    return t.QuadPart * 1000.0 / f.QuadPart;
}

// "Nothing in use is changed" lets DXVK open them without waiting for the graphics card. Asked "only to read" it does wait
// (measured with report 213: 224 ms instead of 18 in the second a scope is raised). Windows' own may refuse: then plainly.
template<class B> static bool ShapeOpen(B* b, u32 at, u32 n, void** p) {
    return SUCCEEDED(b->Lock(at, n, p, D3DLOCK_NOOVERWRITE)) || SUCCEEDED(b->Lock(at, n, p, 0));
}

// The third look at the same buffer in one picture takes a copy of all of it, and the rest of the picture looks there, until the
// game writes into its buffers again.
struct ShapeCopy {
    void* of;
    LONG frame, written;
    int looks;
    std::vector<u8> all;
};

// The game goes back and forth between several buffers, so a few copies are kept (report 213: with only one, a look at another
// buffer threw it away, and the search of a picture opened them 180 times).
enum { SHAPE_COPIES = 6 };

template<class B, class D> static const u8* ShapeWhole(ShapeCopy* of, B* b, u32 at, u32 n) {
    ShapeCopy* c = 0;
    for (int k = 0; k < SHAPE_COPIES && !c; k++)
        if (of[k].of == b) c = &of[k];
    if (!c) {  // the one not used for longest
        c = of;
        for (int k = 1; k < SHAPE_COPIES; k++)
            if (of[k].frame < c->frame) c = &of[k];
        c->of = 0;
    }
    if (c->of != b || g_frame - c->frame > 60 || c->written != g_vbWritten)
        c->of = b, c->looks = 0, std::vector<u8>().swap(c->all);
    c->frame = g_frame, c->written = g_vbWritten;
    if (c->all.empty() && ++c->looks == 3) {
        D q;
        void* p = 0;
        // what is written anew all the time is changed behind our back, and DXVK never copies it
        if (SUCCEEDED(b->GetDesc(&q)) && !(q.Usage & D3DUSAGE_DYNAMIC) && q.Size <= 16u << 20 && ShapeOpen(b, 0, 0, &p)) {
            g_shapeReads.whole++;
            const double t0 = ShapeClock();
            c->all.assign((u8*)p, (u8*)p + q.Size);
            g_shapeReads.copy += ShapeClock() - t0;
            b->Unlock();
        }
    }
    return c->all.size() >= (size_t)at + n ? &c->all[at] : 0;
}

static ShapeCopy g_shapeCopies[2][SHAPE_COPIES];  // corners, lists

static void ShapeCopiesDrop() {  // nobody looks through anything any more: their memory back
    for (auto& kind : g_shapeCopies)
        for (auto& c : kind)
            if (c.of && g_frame - c.frame > 120) c.of = 0, std::vector<u8>().swap(c.all);
}

// The game keeps the light (12 bytes a corner) in a second list, or behind the 40 bytes of the first one: then they are 52 each.
static bool ShapeRead(IDirect3DVertexBuffer9* v, u32 at, void* to, u32 n) {
    void* p = 0;
    if (const u8* c = ShapeWhole<IDirect3DVertexBuffer9, D3DVERTEXBUFFER_DESC>(g_shapeCopies[0], v, at, n))
        return memcpy(to, c, n), true;
    g_shapeReads.corners++;
    if (!ShapeOpen(v, at, n, &p)) return false;
    memcpy(to, p, n);
    v->Unlock();
    return true;
}

static bool ShapeList(IDirect3DIndexBuffer9* i, u32 start, int n, std::vector<int>& to) {
    D3DINDEXBUFFER_DESC q;
    void* p = 0;
    if (FAILED(i->GetDesc(&q))) return false;
    const u32 each = q.Format == D3DFMT_INDEX32 ? 4 : 2;
    const u8* const c = ShapeWhole<IDirect3DIndexBuffer9, D3DINDEXBUFFER_DESC>(g_shapeCopies[1], i, start * each, n * each);
    if (!c) {
        g_shapeReads.lists++;
        if (!ShapeOpen(i, start * each, n * each, &p)) return false;
    } else
        p = (void*)c;
    to.resize(n);
    for (int k = 0; k < n; k++) to[k] = each == 4 ? ((int*)p)[k] : ((WORD*)p)[k];
    if (!c) i->Unlock();
    return true;
}

static void ShapeForget(bool gone) {  // gone: the device they were made on is no more
    for (int k = 0; k < g_shapeSeenN; k++)
        for (auto& m : g_shapeSeen[k].made)
            if (m.v && !gone) m.v->Release(), m.i->Release();
    g_shapeSeenN = 0;
}

static void ShapeUnmake(ShapeSeen& of) {
    for (auto& m : of.made)
        if (m.v) m.v->Release(), m.i->Release();
    memset(of.made, 0, sizeof of.made);
}

// The game makes the scope anew each time it is raised, six shapes at new places: after 85 times the list was full, and from
// then on the original's scope was seen (report 278). So the one not drawn for the longest time makes room. scoperoom=0: as
// before; scopeslots=N: a shorter list, for tests.
static ShapeSeen* ShapeKnown(IDirect3DVertexBuffer9* v, u32 at, u32 stride, int nv, int nt) {  // which shape; 0: none of them
    static const bool room = Ini("scoperoom", 1) != 0;
    static const int slots = max(8, min(512, Ini("scopeslots", 512)));
    if (g_shapeLevel != g_changes) g_shapeLevel = g_changes, ShapeForget(false);
    for (int k = 0; k < g_shapeSeenN; k++) {
        auto& q = g_shapeSeen[k];
        if (q.v != v || q.at != at || q.nv != nv || q.nt != nt) continue;
        const bool back = g_frame - q.used > 2;
        q.used = g_frame;
        if (back && room) {  // not drawn for a while: is it still the same one in this place?
            std::vector<u8> c(nv * stride);
            const int is = ShapeRead(v, at, &c[0], nv * stride) ? ShapeWhich(&c[0], stride, nv, nt, g_shapeLast) : -1;
            if (is != q.shape) ShapeUnmake(q), q.shape = is;
        }
        if (q.shape < 0) return 0;
        g_shapeLast = q.shape;
        return &q;
    }
    int at_ = g_shapeSeenN;
    if (at_ >= slots) {
        if (!room) return 0;
        at_ = 0;
        for (int k = 1; k < g_shapeSeenN; k++)
            if (g_shapeSeen[k].used - g_shapeSeen[at_].used < 0) at_ = k;
        ShapeUnmake(g_shapeSeen[at_]);
        static int said;
        if (said++ < 5) Log("scope: %d shapes known, the oldest makes room", g_shapeSeenN);
    }
    std::vector<u8> c(nv * stride);
    const int is = ShapeRead(v, at, &c[0], nv * stride) ? ShapeWhich(&c[0], stride, nv, nt, g_shapeLast) : -1;
    ShapeSeen& q = g_shapeSeen[at_];
    if (at_ == g_shapeSeenN) g_shapeSeenN++;
    q = { v, at, nv, nt, is, g_frame };
    static int say = Ini("scopelog", 0) * 60;
    if (say > 0 && say--) Log("scope: a shape of %d corners, %d triangles, %lu bytes each, is %d", nv, nt, stride, is);
    if (is < 0) return 0;
    g_shapeLast = is;
    return &q;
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
    const StreamKeep stream(d);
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
    if (of) g_ret[ReticleView()].part = g_frame;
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
            g_ret[ReticleView()].tube = g_frame;
            done = true;
        }
        i->Release();
    }
    if (light) light->Release();
    v->Release();
    return done;
}

// Parts of one material that lie beside each other are drawn in one go (the black around the lens and its edge). So while
// somebody looks through a scope, such a drawing is searched for our shapes: each is one piece of the list with corners of its
// own. What was found is kept, so every drawing is searched once in a level.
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
    if (!nt) return o;
    // all its corners at once
    const int least = *std::min_element(t.begin(), t.end()), most = *std::max_element(t.begin(), t.end());
    // numbers above 65535 are usual in large levels (report 239: the edge of three scopes stayed angular there)
    if (least < 0 || most - least > 65535) {
        static int said;
        if (said++ < 5)
            Log("scope: a list of %d corners from %d to %d, begins %d %d %d", (int)t.size(), least, most, t[0], t[1], t[2]);
        return o;
    }
    std::vector<u8> all;
    static std::vector<std::pair<int, int>> sizes;  // corners, triangles; two shapes with the same numbers: once is enough
    if (sizes.empty())
        for (auto& s : SHAPES) {
            const std::pair<int, int> is(s.nv, s.nt);
            if (s.own != 3 && std::find(sizes.begin(), sizes.end(), is) == sizes.end()) sizes.push_back(is);
        }
    // A piece has corners of its own, so it can only begin and end where two triangles share none. Without this first look the
    // picture in which a scope was raised took 0.2 s (report 213)
    std::vector<char> gap(nt + 1, 1);
    for (int k = 1; k < nt; k++)
        for (int a = 0; a < 9 && gap[k]; a++) gap[k] = t[k * 3 - 3 + a / 3] != t[k * 3 + a % 3];
    for (int from = 0; from < nt; from++) {
        int found = 0;
        for (size_t s = 0; s < sizes.size() && !found && gap[from]; s++) {
            const int nv = sizes[s].first, n = sizes[s].second;
            if (n > nt - from || !gap[from + n]) continue;
            int low = t[from * 3], high = low;
            for (int k = from * 3; k < (from + n) * 3 && high - low < nv; k++) low = min(low, t[k]), high = max(high, t[k]);
            if (high - low + 1 != nv) continue;
            if (all.empty()) {
                all.resize((most - least + 1) * stride);
                if (!ShapeRead(v, at0 + least * stride, &all[0], (u32)all.size())) return o;
            }
            if (ShapeWhich(&all[(low - least) * stride], stride, nv, n, g_shapeLast) < 0) continue;
            o.push_back({ from, n, low, nv, t[from * 3] });
            found = n;
        }
        if (found) from += found - 1;
    }
    return o;
}

// Lens edge and black surround (48 and 32 triangles) are the one pair the game is known to draw in one go: searched at once. The
// search of all other drawings may take one millisecond of a picture and otherwise waits for the next: together they took 0.2 s
// of the picture in which a scope was raised (report 213).
enum { SHAPE_PAIR = 48 + 32 };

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
    if (it == known.end() && known.size() > 5000) known.clear(), it = known.end();  // much of the level seen through scopes
    static LONG of;
    static double spent;
    static const double most = Ini("scopems", 10) / 10.0;
    static int left, all, now[MAXP + 1], was[MAXP + 1];  // of each view: drawings not known yet, in this picture and the last
    static const bool tell = Ini("scopelog", 0) != 0;
    static LONG began;  // the picture in which somebody began to look: more time in the first ones
    if (of != g_frame) {
        if (g_frame - of > 30) began = g_frame;
        if (tell && all) Log("scope: %d drawings looked through in %.1f ms, %d left for later", all, spent, left);
        of = g_frame, spent = 0, left = all = 0;
        memcpy(was, now, sizeof was), memset(now, 0, sizeof now);
    }
    // A scope is drawn after everything else of its view, so the last drawings are looked through first: from the front it took
    // 169 pictures until the scope of the elephant rifle was ours (report 278). scopelast=0: from the front as before.
    static const int last = Ini("scopelast", 16);
    const int view = max(0, min(MAXP, ReticleView()));
    // Corners and triangles of drawings that held parts of a scope: the nine scopes of the game, and what is found while playing.
    // They are looked through at once, wherever they come in the picture.
    static std::set<std::pair<u32, u32>> sizes = { { 195, 160 }, { 53, 66 },   { 231, 142 }, { 768, 126 },
                                                   { 81, 80 },   { 169, 125 }, { 126, 110 }, { 317, 59 },
                                                   { 258, 296 }, { 297, 138 }, { 995, 138 } };
    if (it == known.end()) {
        const int nth = now[view]++;
        // Behind the first part of a scope only more of it is drawn: looked through at once, or the original's marks were seen
        // for one picture (sniper rifle, report 278). scopenext=0: not
        static const int next = Ini("scopenext", 40);
        if (!next) sizes.clear();
        static LONG at;
        static int more;
        if (at != g_frame) at = g_frame, more = 0;
        const bool part = g_ret[view].part == g_frame && more < next;
        if (part) more++;
        if (nt != SHAPE_PAIR && !part && !sizes.count({ nv, nt }) &&
            (spent > (g_frame - began < 10 ? 4 * most : most) || (last && (!was[view] || nth < was[view] - last))))
            return left++, false;
        all++;
    }
    if (FAILED(d->GetIndices(&i)) || !i) return false;
    i->Release();
    std::vector<int> t;
    const double t0 = ShapeClock();
    if (!ShapeList(i, start, nt * 3, t)) return false;
    const double t1 = ShapeClock();
    g_shapeReads.list += t1 - t0;
    if (it == known.end()) {
        it = known.insert(std::make_pair(key, ShapeSearch(v, at0, stride, t))).first;
        if (!it->second.empty() && sizes.size() < 200) sizes.insert({ nv, nt });
        g_shapeReads.search += ShapeClock() - t1, spent += ShapeClock() - t0;
        static int say = Ini("scopelog", 0) * 40;
        if (!it->second.empty() && say > 0 && say--)
            Log("scope: %d of our shapes in a drawing of %lu corners, %lu triangles, unknown one number %d of about %d",
                (int)it->second.size(), nv, nt, now[view], was[view]);
    }
    if (it->second.empty()) return false;
    for (auto& q : it->second)
        if (t[q.from * 3] != q.first) return known.erase(it), false;  // another list by now: searched anew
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

static int ShapeFault(EXCEPTION_POINTERS* e) {
    const EXCEPTION_RECORD& r = *e->ExceptionRecord;
    g_shapeBad = true;
    if (r.ExceptionCode == 0xE06D7363 && r.NumberParameters > 2 && r.ExceptionInformation[2])  // C++: what was thrown
        Log("scope: %s", *(char**)(*(u8**)(*(u8**)(r.ExceptionInformation[2] + 0xC) + 4) + 4) + 8);
    Log("scope: a fault, the original's shapes from now on (%lx at %p, address %lx, ours begins at %p)", r.ExceptionCode,
        r.ExceptionAddress, r.NumberParameters > 1 ? (u32)r.ExceptionInformation[1] : 0, g_self);
    std::string ours;  // where in ours: the stack of the fault, from the beginning of ours
    const u32* at = (u32*)e->ContextRecord->Esp;
    MEMORY_BASIC_INFORMATION m;
    const IMAGE_DOS_HEADER* const dos = (IMAGE_DOS_HEADER*)g_self;
    const u32 size = ((IMAGE_NT_HEADERS*)((u8*)g_self + dos->e_lfanew))->OptionalHeader.SizeOfImage;
    const u32* const end = VirtualQuery(at, &m, sizeof m) ? (u32*)((u8*)m.BaseAddress + m.RegionSize) : at;
    for (char t[16]; at < end && ours.size() < 200; at++)
        if (*at - (u32)g_self < size) sprintf_s(t, " %x", *at - (u32)g_self), ours += t;
    Log("scope: on the stack of ours:%s", ours.c_str());
    return EXCEPTION_EXECUTE_HANDLER;
}

static bool ShapeTry(IDirect3DDevice9* d, int base, u32 low, u32 nv, u32 start, u32 nt, HRESULT& hr, bool merged) {
    const double t0 = ShapeClock();
    __try {
        const bool is = merged ? ShapeMerged(d, base, low, nv, start, nt, hr) : ShapeDraw(d, base, low, nv, start, nt, hr);
        g_shapeReads.ms += ShapeClock() - t0;
        return is;
    } __except (ShapeFault(GetExceptionInformation())) {}
    return false;
}

// The red dot of a scope whose cross has just been left out: the game draws it after the cross in the same picture. Its disc (48
// corners, 64 triangles) and its glow (4, 2) may come in one go, at another place of the list each time. A red dot sight has no
// cross: its dot stays.
static bool ShapeDot(IDirect3DDevice9* d, int base, u32 low, u32 nv, u32 nt) {
    const ShapeFrom list(d);
    const u32 stride = list.stride;
    if (!list.v || (stride != 40 && stride != sizeof(ShapeVert))) return false;

    // looked at every half second, not in every picture
    static struct Dot {
        void* v;
        u32 at, nv, nt;
        LONG frame, level;
        bool is;
    } seen[16];

    static int next;
    const u32 at = list.At(base, low);
    Dot* q = 0;
    for (auto& s : seen)
        if (s.v == list.v && s.at == at && s.nv == nv && s.nt == nt) q = &s;
    if (q && q->level == g_changes && g_frame - q->frame < 30) return q->is;
    if (!q) q = &seen[next++ % 16];
    std::vector<u8> c(nv * stride);
    g_shapeReads.dots++;
    if (!ShapeRead(list.v, at, &c[0], nv * stride)) return false;
    bool is = false;
    for (int k = 0; k < SHAPE_N && !is; k++)
        if (SHAPES[k].own == 3 && SHAPES[k].nt * 10 >= (int)nt * 9)
            for (int from = 0; from + SHAPES[k].nv <= (int)nv && !is; from++) is = ShapeOff(k, &c[from * stride], stride) >= 0;
    *q = { list.v, at, nv, nt, g_frame, g_changes, is };
    static int said;
    if (is && said++ < 20) Log("scope: a red dot of %lu corners, left out", nv);
    return is;
}

// The eyepiece of night vision, just before the game draws its display: that comes as flat pictures of 24 bytes a corner.
static void ShapeRing(IDirect3DDevice9* d) {
    if (g_ret[ReticleView()].rubber == g_frame) return;
    const ShapeFrom of(d);
    D3DVIEWPORT9 p;
    if (!of.v || of.stride != 24 || FAILED(d->GetViewport(&p))) return;
    std::vector<Vert> q;
    if (!ReticleRing((float)p.Width, (float)p.Height, q) || q.empty() || !SideKeep(d)) return;
    const StreamKeep stream(d);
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
    } __except (ShapeFault(GetExceptionInformation())) {}
}

static bool ShapeDotTry(IDirect3DDevice9* d, int base, u32 low, u32 nv, u32 nt) {
    __try {
        return ShapeDot(d, base, low, nv, nt);
    } __except (ShapeFault(GetExceptionInformation())) {}
    return false;
}

static u32 g_modelsDrawn[2];  // how often the game drew models and how many triangles, for the line in the log (draw.h)

static bool ShapesOn() {
    static const bool on = Ini("scopes", 1) != 0;
    return on && !g_shapeBad && HudNew();
}

static HRESULT STDMETHODCALLTYPE hShape(IDirect3DDevice9* d, D3DPRIMITIVETYPE type, INT base, UINT low, UINT nv, UINT start,
                                        UINT nt) {
    ArmLearn(nt);
    if (g_portCam && !g_portPart) return 0;  // portrait.h: 47 alone
    static bool many[512];
    static const bool on = [] {
        for (auto& s : SHAPES) many[s.nv] |= s.own != 3;
        return Ini("scopes", 1) != 0;
    }();
    HRESULT hr = 0;
    g_modelsDrawn[0]++, g_modelsDrawn[1] += nt;
    static const bool tell = Ini("scopelog", 0) != 0;
    static LONG said, slow;
    if (g_frame - said >= 60) {
        auto& q = g_shapeReads;
        static double from;
        const double now = ShapeClock();
        if ((tell && q.corners + q.lists) || (q.ms > 60 && slow++ < 30))
            Log("scope: %ld pictures in %.0f ms, %.1f of them ours: corners %d times (%d for a dot), lists %d (%.1f ms), whole buffers %d (%.1f), searching %.1f",
                g_frame - said, now - from, q.ms, q.corners, q.dots, q.lists, q.list, q.whole, q.copy, q.search);
        memset(&q, 0, sizeof q), said = g_frame, from = now;
        ShapeCopiesDrop();
    }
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
