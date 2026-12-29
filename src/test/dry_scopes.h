// The finer shapes of the scopes, made from the game's own: scopes.bin beside dry.exe (number, corners, triangles; not in the
// repository, because the shapes are the game's). What comes out is written down as well, to be looked at.
static bool GetCorners(ShapeWork& w, int nv, FILE* f) {  // 40 bytes each, as in the level files: without the light
    for (int k = 0; k < nv; k++)
        if (fread(&w.v[k], 40, 1, f) != 1) return false;
    return true;
}

static void PutCorners(const ShapeWork& w, FILE* f) {
    for (auto& v : w.v) fwrite(&v, 40, 1, f);
}

static float ScopeArea(const ShapeWork& q, const std::vector<int>& t, int a, int b, float& back) {
    float sum[2] = {};  // seen along the axis; back: the smaller side
    for (size_t k = 0; k < t.size(); k += 3) {
        const float *i = q.v[t[k]].p, *j = q.v[t[k + 1]].p, *c = q.v[t[k + 2]].p;
        const float x = (j[a] - i[a]) * (c[b] - i[b]) - (c[a] - i[a]) * (j[b] - i[b]);
        sum[x < 0] += fabsf(x) / 2;
    }
    back = min(sum[0], sum[1]);
    return sum[0] + sum[1];
}

static void Scopes() {
    char path[MAX_PATH];
    sprintf_s(path, "%s\\scopes.bin", g_dir);
    FILE *f = _fsopen(path, "rb", _SH_DENYNO), *o = 0;
    if (!f) {
        printf("  (no shapes there to try it with)\n");
        return;
    }
    sprintf_s(path, "%s\\scopes_out.bin", g_dir);
    fopen_s(&o, path, "wb");
    int is;
    while (fread(&is, 4, 1, f) == 1 && is >= 0 && is < SHAPE_N) {
        ShapeWork w;
        const int nv = SHAPES[is].nv, ni = SHAPES[is].nt * 3;
        w.v.resize(nv), w.t.resize(ni), w.mid = SHAPES[is].mid;
        if (!GetCorners(w, nv, f) || (int)fread(&w.t[0], 4, ni, f) != ni) break;
        const ShapeWork was = w;
        ShapeWork put = w;
        const float ca = cosf(is * .7f), sa = sinf(is * .7f), cb = cosf(is * 1.3f), sb = sinf(is * 1.3f);
        for (auto& v : put.v) {
            const float x = v.p[0] * ca - v.p[1] * sa, y = v.p[0] * sa + v.p[1] * ca, z = v.p[2];
            v.p[0] = x + 310.5f, v.p[1] = y * cb - z * sb - 77.25f, v.p[2] = y * sb + z * cb + 12;
        }
        if (SHAPES[is].own == 3) {  // a red dot: known where it is looked for, and nowhere else
            Check(ShapeOff(is, (u8*)&put.v[0], sizeof(ShapeVert)) >= 0, "scope shape %d: the dot is not known", is);
            Check(ShapeWhich((u8*)&put.v[0], sizeof(ShapeVert), nv, ni / 3, is) < 0, "scope shape %d: a dot is made anew", is);
            continue;
        }
        const int found = ShapeWhich((u8*)&put.v[0], sizeof(ShapeVert), nv, ni / 3, is ? is - 1 : 1);
        Check(found == is, "scope shape %d: taken for %d", is, found);
        const ShapeTurned turned = ShapePlace(is, put.v);
        float off = 0, back = 0;
        for (int k = 0; k < nv; k++) {
            ShapeVert a = put.v[k];
            turned.Back(a.p), off = max(off, ShapeFar(a.p, was.v[k].p));
            turned.Forth(a.p), back = max(back, ShapeFar(a.p, put.v[k].p));
        }
        Check(off < .01f && back < .01f, "scope shape %d: turned back %.4f off, forth %.4f", is, off, back);
        ShapeRound(w);
        float back0, back1, back2;
        const float a0 = ScopeArea(was, was.t, w.a, w.b, back0), a1 = ScopeArea(w, w.t, w.a, w.b, back1);
        const size_t whole = w.t.size();
        ShapeSoft(w, SHAPES[is].eye / 529 * 1.2f, SHAPES[is].thin);
        const float a2 = ScopeArea(w, w.soft, w.a, w.b, back2);
        Check(a1 > a0 * .9f && a1 < a0 * 1.12f, "scope shape %d: %.0f large, was %.0f", is, a1, a0);
        Check(back0 > a0 * .02f || back1 <= a1 * (w.mid ? .015f : .005f) + back0,
              "scope shape %d: %.1f of %.0f looks the other way", is, back1, a1);
        Check(w.mid || back0 > a0 * .02f || back2 <= a2 * .03f, "scope shape %d: %.1f of %.0f of the edge looks the other way",
              is, back2, a2);
        bool fine = w.v.size() < 60000;
        for (int k : w.t) fine = fine && k >= 0 && k < (int)w.v.size();
        for (int k : w.soft) fine = fine && k >= 0 && k < (int)w.v.size();
        for (auto& v : w.v) fine = fine && fabsf(v.p[0]) < 2000 && fabsf(v.p[1]) < 2000 && fabsf(v.p[2]) < 2000;
        Check(fine, "scope shape %d: a corner or number is off", is);
        const int head[4] = { is, (int)w.v.size(), (int)whole, (int)w.soft.size() };
        if (o) fwrite(head, 4, 4, o), PutCorners(w, o), fwrite(&w.t[0], 4, whole, o);
        if (o && !w.soft.empty()) fwrite(&w.soft[0], 4, w.soft.size(), o);
    }
    if (o) fclose(o);
    fclose(f);
}
