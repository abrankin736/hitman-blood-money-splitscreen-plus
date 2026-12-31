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

static void LimpTurn() {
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
        if (is && age < 2.5f) continue;
        // he lives: up again, where he lies
        float m[9], r[3], hit[3];
        RootOf(l.who, m, r);
        if (is) {
            const float over[3] = { p[0], p[1] + 40, p[2] };
            r[0] = p[0], r[2] = p[2];
            if (Blocked(over, 0, -400, 0, 0x40, hit)) r[1] = hit[1];
        }
        ((bool(__fastcall*)(void*, void*, int, int, int))0x6372E0)(l.who, 0, 0, 0, 0);
        // upright, looking the way he did
        PersonTo(l.who, r);
        Log("wacky: %p gets up at %.0f %.0f %.0f", l.who, r[0], r[1], r[2]);
        l.who = 0;
    }
}
