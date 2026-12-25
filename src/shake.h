// Vibration. The console versions shake the controller at a shot, a hit, a blow, an explosion, a landing and with the heartbeat;
// the PC version has the places but not the calls any more (only the test on its options page is left).
// Strengths and times are those of the guide (ZHapticsBase::Init, ADSREnvelope::GetAmplitude, ZHM3GameData::UpdateHeartBeat), and
// each player's own controller shakes. Left motor: the slow one.
struct Env {
    float rise, fall, stay, end, top, level;
};

static const Env SHAKES[13][2] = { {},
                                   { { 0, 0, 0, .05f, 0, 0 }, { 0, .037f, 0, 0, 1, 1 } },
                                   { { 0, 0, 0, .05f, 0, 0 }, { 0, .04f, 0, 0, 1, 1 } },
                                   { { 0, .015f, .025f, .35f, 1, .5f }, { 0, .04f, .015f, 0, 1, 1 } },
                                   { { 0, .017f, .02f, .3f, 1, 1 }, { 0, .04f, .025f, 0, 1, 1 } },
                                   { { 0, .02f, .025f, .3f, 1, 1 }, { 0, .04f, .035f, .1f, 1, 1 } },
                                   { { .09f, .1f, .5f, .23f, 1, .25f }, { 0, .1f, .02f, 0, 1, 0 } },
                                   { { .09f, .5f, .5f, .23f, 1, .5f }, { 0, .1f, .02f, 0, 1, 0 } },
                                   { { .03f, .09f, .12f, .12f, .6f, .2f }, { 0, .07f, 0, 0, .6f, 0 } },
                                   { { .03f, .05f, .05f, .02f, .6f, .2f }, { 0, .03f, 0, 0, .6f, 0 } },
                                   { { .03f, .09f, .12f, .02f, .8f, .2f }, { 0, .03f, 0, 0, .6f, 0 } },
                                   { { .03f, .15f, .07f, .05f, .6f, .3f }, { 0, .1f, .03f, 0, .8f, .8f } },
                                   { { .03f, .15f, .13f, .05f, .8f, .4f }, { 0, .1f, .05f, 0, 1, 1 } } };

enum {
    SH_SHOT = 1, SH_REVOLVER, SH_PUMP, SH_HIT, SH_HITBIG, SH_BANG, SH_BIGBANG, SH_BLOW, SH_TINY, SH_LAND, SH_LANDFAR, SH_LANDHIGH
};

static struct {
    int who, kind;
    DWORD at;
    bool menu;
} g_shakes[24];

static int g_shaken;
static float g_beat[MAXP + 1][2];
static volatile DWORD g_shakeAt;
static volatile bool g_shakeHold;
typedef DWORD(WINAPI* XSet_t)(DWORD, XINPUT_VIBRATION*);
static XSet_t XSet;

static float EnvAt(const Env& e, float t) {
    if (t < 0) return 0;
    if (t < e.rise) return e.top * t / e.rise;
    t -= e.rise;
    if (t < e.fall) {
        float f = t / e.fall;
        return (1 - f) * e.top + f * e.level;
    }
    t -= e.fall;
    if (t < e.stay) return e.level;
    t -= e.stay;
    return t < e.end ? e.level * (1 - t / e.end) : 0;
}

static void Shake(int p, int kind, bool menu) {
    if (p < 1 || p > MAXP || !Opt(O_SHAKE + p - 1)) return;
    EnterCriticalSection(&g_rawLock);
    auto& s = g_shakes[g_shaken++ % 24];
    s.who = p;
    s.kind = kind;
    s.at = GetTickCount();
    s.menu = menu;
    LeaveCriticalSection(&g_rawLock);
    static int said;
    if (said++ < 150) Log("shake: player %d, kind %d, controller %d", p, kind, g_dev[p]);
}

static void ShakeOut(DWORD t) {  // on the controllers' thread
    static WORD was[DEVS][2];
    static DWORD sent[DEVS];
    for (int d = 0; d < DEVS; d++) {
        if (d >= 4 && d < 12) continue;
        int p = 0;
        for (int i = 1; i <= MAXP; i++)
            if (g_dev[i] == d) p = i;
        float m[2] = {};
        if (p && Opt(O_SHAKE + p - 1)) {
            bool hold = g_shakeHold || t - g_shakeAt > 300;
            if (!hold) m[0] = g_beat[p][0], m[1] = g_beat[p][1];
            EnterCriticalSection(&g_rawLock);
            for (auto& s : g_shakes)
                if (s.who == p && (s.menu || !hold))
                    for (int k = 0; k < 2; k++) m[k] = max(m[k], EnvAt(SHAKES[s.kind][k], (int)(t - s.at) / 1000.0f));
            LeaveCriticalSection(&g_rawLock);
            if (m[0] > 0) m[0] = max(m[0], .15f);
        }
        WORD v[2] = { (WORD)(min(1.0f, m[0]) * 65535), (WORD)(min(1.0f, m[1]) * 65535) };
        bool same = v[0] == was[d][0] && v[1] == was[d][1];
        if (same && (!(v[0] | v[1]) || t - sent[d] < 400)) continue;
        was[d][0] = v[0];
        was[d][1] = v[1];
        sent[d] = t;
        if (d < 4) {
            XINPUT_VIBRATION x = { v[0], v[1] };
            if (XSet) XSet(d, &x);
        } else if (SdlRumble && g_sdl[d - 12].pad)
            SdlRumble(g_sdl[d - 12].pad, v[0], v[1], 1000);
    }
}
