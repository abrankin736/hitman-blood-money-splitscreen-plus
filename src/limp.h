// A living person becomes a rag doll in the moment of the hit and is thrown (reports 237 and 275: "They ragdoll after being shot
// not on shot"): cannon rounds away from the shooter, magnet rounds to him, party rounds up. Whoever survives gets up again.
// The game has it all (guide: ZHM3Actor::ActivateRagdoll, PC 0x6372E0; ZBoneModifyBase at +0x84, its body +0x308; CRagdoll2:
// active +0x21B, points +0x148). A point (0x34 long) has its place at +0xC and its way per 0.02 s at +0x24. limp=0: as before.
static struct Limp {
    u8* who;
    float at, told, most;  // seconds of the game; how far he got
    float from[3];
    int by;
} g_limp[16];

static const float LIMP_G = 981;

static u8* LimpBody(u8* g) {  // 0: he is no rag doll
    u8* bones = Readable(g + 0x84, 4) ? *(u8**)(g + 0x84) : 0;
    u8* body = bones && Readable(bones + 0x308, 4) ? *(u8**)(bones + 0x308) : 0;
    return body && Readable(body, 0x23C) && body[0x21B] ? body : 0;
}

static bool LimpAt(u8* g, float* to) {  // the middle of him
    u8* body = LimpBody(g);
    u8* ps = body ? *(u8**)(body + 0x148) : 0;
    if (!ps || !Readable(ps, 0x14)) return false;
    const int n = *(int*)(ps + 0x10);
    u8* p = *(u8**)(ps + 4);
    if (n < 1 || n > 64 || !Readable(p, n * 0x34)) return false;
    float sum[3] = {};
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 3; k++) sum[k] += *(float*)(p + i * 0x34 + 0xC + k * 4) / n;
    memcpy(to, sum, 12);
    return true;
}

static bool LimpGo(u8* g, const float* speed) {  // cm in a second, for all of him
    u8* body = LimpBody(g);
    u8* ps = body ? *(u8**)(body + 0x148) : 0;
    if (!ps || !Readable(ps, 0x14)) return false;
    const int n = *(int*)(ps + 0x10);
    u8* p = *(u8**)(ps + 4);
    if (n < 1 || n > 64 || !Readable(p, n * 0x34)) return false;
    static const float unit = Ini("limpunit", 200) / 10000.0f;
    // not every part the same, or he flies as stiff as he stood
    const float some = sqrtf(speed[0] * speed[0] + speed[1] * speed[1] + speed[2] * speed[2]) * 0.3f;
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 3; k++)
            *(float*)(p + i * 0x34 + 0x24 + k * 4) = (speed[k] + some * (rand() % 201 / 100.0f - 1)) * unit;
    return true;
}

static Limp* LimpOf(u8* g) {
    for (auto& l : g_limp)
        if (l.who && l.who == g) return &l;
    return 0;
}

static bool LimpThrow(int by, u8* g, const float* speed) {  // false: he has to fly as he stands
    if (!Ini("limp", 1) || !Human(g)) return false;
    if (!LimpBody(g) && !((bool(__fastcall*)(void*, void*, int, int, int))0x6372E0)(g, 0, 1, 1, 0)) return false;
    if (!LimpGo(g, speed)) return false;
    Limp* l = LimpOf(g);
    for (auto& o : g_limp)
        if (!l && !o.who) l = &o;
    if (l) {
        *l = { g, GameSeconds(), 0, 0, {}, by };
        LimpAt(g, l->from);
    }
    Log("wacky: player %d, %p is a rag doll, %.0f %.0f %.0f cm/s", by, g, speed[0], speed[1], speed[2]);
    return true;
}

// Getting up (issue 113): every mission has movements for it that the original never uses, "/Crouch_Rise/From_Back" and
// "/Crouch_Rise/From_Stomach". He is shoved in the original's way (guide: ZHM3Actor::OnPushed, PC 0x634460, and
// ZHM3ActorActionPushed::Execute, PC 0x642CA0), which stops what he does and lets him go on with it afterwards, but nobody asks
// where from, how deep he falls or what is behind him, and the movement is this one. limprise=0: upright at once, as before.
static u8* g_riseOf;  // whose next shove is one to get up from
static bool g_rising, g_riseBack;

typedef bool(__fastcall* PushGo_t)(u8*, void*);
typedef int(__fastcall* PushFrom_t)(u8*, void*, u8*);
typedef bool(__fastcall* PushFar_t)(u8*, void*, int);
typedef u8*(__fastcall* PushMove_t)(u8*, void*, int, int);

static PushGo_t oPushGo;

static int __fastcall hPushFrom(u8* a, void* e, u8* by) { return g_rising ? 2 : ((PushFrom_t)0x63FE20)(a, e, by); }

static bool __fastcall hPushFar(u8* a, void* e, int from) { return !g_rising && ((PushFar_t)0x641260)(a, e, from); }

static bool __fastcall hPushHits(u8* a, void* e) { return !g_rising && ((PushGo_t)0x6417F0)(a, e); }

static u8* __fastcall hPushMove(u8* a, void* e, int from, int far_) {
    if (g_rising) {
        u8* const g = *(u8**)(a + 0x10);
        u32 nr[2] = {};
        static const bool fast = Ini("limpfast", 1) != 0;
        const unsigned short* n = ((const unsigned short*(__fastcall*)(u8*, void*, u32*, const char*))0x5151A0)(
            g, 0, nr,
            g_riseBack ? fast ? "/Crouch_Rise/From_Back_Fast" : "/Crouch_Rise/From_Back"
            : fast     ? "/Crouch_Rise/From_Stomach_Fast"
                       : "/Crouch_Rise/From_Stomach");
        u8* head = n && *n ? ((u8 * (__fastcall*)(u8*, void*, u32))0x518FC0)(g, 0, *n) : 0;
        if (head && *(short*)(head + 4) > 1) return head;
        Log("wacky: %p does not know how to get up", g);
    }
    return ((PushMove_t)0x63FDA0)(a, e, from, far_);
}

// The game has room for ten shoves at once and stops at the eleventh (0x6344F7). They are counted, and nobody gets up while there
// are eight: he lies until then.
static u8* g_shoved[16];

typedef void*(__fastcall* PushEnd_t)(u8*, void*, int);
static PushEnd_t oPushEnd;

static void* __fastcall hPushEnd(u8* a, void* e, int how) {
    for (auto& s : g_shoved)
        if (s == a) s = 0;
    return oPushEnd(a, e, how);
}

static bool LimpRoom() {
    int n = 0;
    for (u8* s : g_shoved) n += s != 0;
    return n < 8;
}

static bool __fastcall hPushGo(u8* a, void* e) {
    u8* const g = *(u8**)(a + 0x10);
    u8** free_ = 0;
    for (auto& s : g_shoved)
        if (s == a || (!s && !free_)) free_ = &s;
    if (free_) *free_ = a;
    g_rising = g && g == g_riseOf;
    const bool ok = oPushGo(a, e);
    if (!g_rising) return ok;
    g_rising = false, g_riseOf = 0;
    u8 *const head = *(u8**)(a + 8), *const move = *(u8**)(a + 0x14);
    Log("wacky: %p gets up from his %s, %d frames, %s", g, g_riseBack ? "back" : "stomach", head ? *(short*)(head + 4) : 0,
        ok && move ? "good" : "but does not");
    // from its beginning, not blended with how he stood once
    if (ok && move) *(float*)(move + 4) = 0, *(float*)(move + 0x10) = 0;
    if (ok) a[0x2E] = 1;  // no more looking for walls, or he is knocked out by one beside him
    return ok;
}

// From how he lies to how the movement begins he glides: the game would jump, it only blends from one movement to the next.
static u8* g_limpSeen;  // limplog=1: how he moves after that

static struct Glide {
    u8* who;
    float at;  // seconds of the game; 0: he still lies
    int n;
    float bone[160 * 12], last[12];
} g_glide[16];

static const float GLIDE_SECS = 0.5f;

static void LimpPose(u8* g, bool fallen) {  // his bones are ready to be drawn (wacky.h)
    if (!oPushGo) return;
    Glide* p = 0;
    for (auto& o : g_glide)
        if (o.who == g) p = &o;
    if (!p && !(fallen && LimpOf(g))) return;
    int n;
    float* b = BonesOf(g, n);
    if (!b || n < 2 || n > 160) return;
    if (fallen) {
        if (!LimpOf(g)) return;
        for (auto& o : g_glide)
            if (!p && !o.who) p = &o;
        if (!p) return;
        p->who = g, p->at = 0, p->n = n;
        memcpy(p->bone, b, n * 48);
        return;
    }
    const float age = GameSeconds() - p->at;
    if (!p->at || n != p->n || age < 0 || age > GLIDE_SECS) {
        p->who = 0;
        return;
    }
    if (!memcmp(p->last, b + 12, 48)) return;  // drawn once more for the next player, not worked out anew
    if (Ini("limplog", 0) && age < 0.05f) {
        auto nr = [&](int id) { return ((int(__fastcall*)(void*, void*, int))(*(void***)g)[0x274 / 4])(g, 0, id); };
        const int top = nr(7), mid = nr(2);
        const float *a = p->bone + 9, *c = b + 9;
        float m[9], at[3];
        RootOf(g, m, at);
        if (top > 0 && mid > 0 && top < n && mid < n)
            Log("limp: %p lay with the middle at %.0f %.0f %.0f, head to %.0f; now %.0f %.0f %.0f, head to %.0f; root %.0f %.0f %.0f, rows %.2f %.2f, %.2f %.2f",
                g, a[mid * 12], a[mid * 12 + 1], a[mid * 12 + 2],
                atan2f(a[top * 12 + 2] - a[mid * 12 + 2], a[top * 12] - a[mid * 12]) * 57.3f, c[mid * 12], c[mid * 12 + 1],
                c[mid * 12 + 2], atan2f(c[top * 12 + 2] - c[mid * 12 + 2], c[top * 12] - c[mid * 12]) * 57.3f, at[0], at[1],
                at[2], m[0], m[2], m[6], m[8]);
    }
    float k = age / GLIDE_SECS;
    k = k * k * (3 - 2 * k);
    for (int i = 0; i < n; i++) {
        float *to = b + i * 12, *m = p->bone + i * 12;
        for (int j = 0; j < 12; j++) to[j] = m[j] + (to[j] - m[j]) * k;
        for (int row = 0; row < 9; row += 3) {  // upright to each other and as long as before
            float* v = to + row;
            for (int o = 0; o < row; o += 3) {
                const float d = v[0] * to[o] + v[1] * to[o + 1] + v[2] * to[o + 2];
                for (int j = 0; j < 3; j++) v[j] -= d * to[o + j];
            }
            const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            if (l > 0.001f)
                for (int j = 0; j < 3; j++) v[j] /= l;
        }
    }
    memcpy(p->last, b + 12, 48);
}

// The bones are counted from where and how he stands, and that has just changed.
static void LimpMoved(Glide& p, const float* m0, const float* at0, const float* m1, const float* at1) {
    for (int i = 0; i < p.n * 4; i++) {
        float *v = p.bone + i * 3, w[3];
        const bool place = i % 4 == 3;
        for (int k = 0; k < 3; k++) w[k] = v[0] * m0[k] + v[1] * m0[3 + k] + v[2] * m0[6 + k] + (place ? at0[k] - at1[k] : 0);
        for (int k = 0; k < 3; k++) v[k] = w[0] * m1[k * 3] + w[1] * m1[k * 3 + 1] + w[2] * m1[k * 3 + 2];
    }
}

static void LimpHook() {
    if (!Ini("limprise", 1)) return;
    if (*(u32*)0x79637C != 0x642CA0 || !PatchCall(0x642CB3, 0x63FE20, hPushFrom) || !PatchCall(0x642CC6, 0x641260, hPushFar) ||
        !PatchCall(0x642CD0, 0x6417F0, hPushHits) || !PatchCall(0x642D77, 0x63FDA0, hPushMove))
        return;
    oPushEnd = (PushEnd_t)PatchSlot((void**)0x796374, hPushEnd);
    oPushGo = (PushGo_t)PatchSlot((void**)0x79637C, hPushGo);
}

static bool BoneAt(u8* g, int id, float* p);  // xray.h

// How he lies: his middle, which way his head points (level), and how far his back looks up (1: he lies on his stomach).
static bool LimpLies(u8* g, float* hip, float* way, float* up) {
    float top[3], l[3], r[3];
    if (!BoneAt(g, 1, hip) || !BoneAt(g, 5, top) || !BoneAt(g, 6, l) || !BoneAt(g, 10, r)) return false;
    const float u[3] = { top[0] - hip[0], top[1] - hip[1], top[2] - hip[2] }, s[3] = { l[0] - r[0], l[1] - r[1], l[2] - r[2] };
    const float f[3] = { s[1] * u[2] - s[2] * u[1], s[2] * u[0] - s[0] * u[2], s[0] * u[1] - s[1] * u[0] };
    const float n = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    way[0] = u[0], way[1] = u[2];
    *up = n > 1 ? f[1] / n : 0;
    return true;
}

static void LimpLog(u8* g, const char* what) {
    float hip[3], way[2], up, m[9], p[3];
    if (!Ini("limplog", 0) || !LimpLies(g, hip, way, &up)) return;
    GetXf(g, m, p);
    Log("limp: %p %s: root %.0f %.0f %.0f faces %.0f, middle %+.0f %+.0f %+.0f, head to %.0f (%.0f long), back up %.2f", g, what,
        p[0], p[1], p[2], atan2f(-m[2], -m[0]) * 57.3f, hip[0] - p[0], hip[1] - p[1], hip[2] - p[2],
        atan2f(way[1], way[0]) * 57.3f, sqrtf(way[0] * way[0] + way[1] * way[1]), up);
}

static int g_limpFrames;

// How he stands, as three directions in the level: the game keeps them with left and right swapped (measured against the points
// of
// the rag doll). The same again swaps them back.
static void LimpRoot(float* m) { m[0] = -m[0], m[3] = -m[3], m[6] = -m[6]; }

static void LimpTurn() {
    if (g_limpSeen && g_limpFrames > 0 && g_limpFrames-- % 5 == 0) LimpLog(g_limpSeen, "after");
    static const int tell = Ini("limplog", 0);
    for (auto& l : g_limp) {
        if (!l.who) continue;
        const float age = GameSeconds() - l.at;
        if (age < 0 || !Readable(l.who, 0xB50)) {
            l.who = 0;
            continue;
        }
        float p[3];
        const bool is = LimpAt(l.who, p);
        if (tell && is && age >= l.told) {
            float m[9], r[3];
            RootOf(l.who, m, r);
            Log("limp: %p after %.2f s %.0f along, %.0f up; his place %.0f %.0f from there%s", l.who, age,
                sqrtf((p[0] - l.from[0]) * (p[0] - l.from[0]) + (p[2] - l.from[2]) * (p[2] - l.from[2])), p[1] - l.from[1],
                sqrtf((p[0] - r[0]) * (p[0] - r[0]) + (p[2] - r[2]) * (p[2] - r[2])), p[1] - r[1], Dead_(l.who) ? ", dead" : "");
            l.told = age + 0.2f;
        }
        if (!Human(l.who)) {  // he stays as he lies, like everybody else
            if (age > 6) l.who = 0;
            continue;
        }
        if (is && (age < 2.5f || (oPushGo && !LimpRoom()))) continue;
        // he lives: up again, where he lies
        float m[9], r[3], hit[3], hip[3], lies[2], up = 0;
        RootOf(l.who, m, r);
        const bool way = is && LimpLies(l.who, hip, lies, &up);
        LimpLog(l.who, "lies");
        const float old[3] = { r[0], r[1], r[2] };
        LimpRoot(m);
        float was[9];
        memcpy(was, m, sizeof was);
        if (is) {
            const float over[3] = { p[0], p[1] + 40, p[2] };
            r[0] = p[0], r[2] = p[2];
            if (Blocked(over, 0, -400, 0, 0x40, hit)) r[1] = hit[1];
        }
        ((bool(__fastcall*)(void*, void*, int, int, int))0x6372E0)(l.who, 0, 0, 0, 0);
        g_riseBack = up < 0;
        if (way) {  // his bones are told as he stands: into the world
            const float a = lies[0], b = lies[1], x = hip[0] * m[0] + hip[1] * m[3] + hip[2] * m[6];
            const float z = hip[0] * m[2] + hip[1] * m[5] + hip[2] * m[8];
            lies[0] = a * m[0] + b * m[6], lies[1] = a * m[2] + b * m[8];
            r[0] = old[0] + x, r[2] = old[2] + z;
        }
        if (oPushGo && way && lies[0] * lies[0] + lies[1] * lies[1] > 400) {  // on his stomach he looks where his head lies
            const float at = g_riseBack ? atan2f(-lies[1], -lies[0]) : atan2f(lies[1], lies[0]);
            const float turn = at - atan2f(-m[8], -m[6]), c = cosf(turn), s = sinf(turn);
            for (int k = 0; k < 9; k += 3) {
                const float u = m[k], w = m[k + 2];
                m[k] = u * c - w * s, m[k + 2] = u * s + w * c;
            }
            LimpRoot(m);
            RootTo(l.who, m, r);
        }
        PersonTo(l.who, r);
        if (oPushGo && is) {
            g_riseOf = l.who;
            ((void(__fastcall*)(void*, void*, const float*, int, int))0x634460)(l.who, 0, r, 1, 0);
            for (auto& o : g_glide)
                if (o.who == l.who) {
                    RootOf(l.who, m, r);
                    LimpRoot(m);
                    LimpMoved(o, was, old, m, r);
                    o.at = GameSeconds();
                }
            g_limpSeen = l.who, g_limpFrames = tell ? 240 : 0;
        }
        Log("wacky: %p gets up at %.0f %.0f %.0f", l.who, r[0], r[1], r[2]);
        l.who = 0;
    }
}
