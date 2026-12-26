// The sounds of places. The game has three kinds that ask for one listener only (guide: engine/eventsbase/audio,
// audiocontrollertype_roomcontrolled.cpp), so in the split screen they were only there for player 1:
//  indoors / outdoors   the hum of a building, wind and birds outside: heard when the listener is inside / outside, or near an
//      open door (GetCalculatedVolume, PC 0x5AA5A0, called at 0x5AA7A8 and 0x5AA848). Now the loudest of what the players would
//      hear.
//  areas and lines      sea, crowds, a road: the sound sits at the point of its box or line that is nearest to the listener
//      (ZSoundVolumetricSource, table 0x77AA0C, and ZSoundSpline, 0x77A85C, FrameUpdate = slot 27: 0x5469A0, 0x545650). Now to
//      the player who is nearest to it; ears.h then puts it where he hears it.
// The listener is a field of the sound engine (+0x5050, guide: m_pListenerGeomPlayer); it is changed for the one call and put
// back. Every new 47 makes himself the listener (guide: ZGameData::SetPlayer), so it was the last one made; ManyListen puts it
// back to player 1. ambient=0: player 1 only, as before.
static int g_ambient = 1;

static u8* SoundDll() { return *(u8**)(*(u8**)0x81F820 + 0xB0C); }

struct Listen {
    u8 **at, *was;

    Listen(int i) {
        u8* s = SoundDll();
        at = (u8**)(s + 0x5050);
        was = *at;
        *at = P[i].geom;
    }

    ~Listen() { *at = was; }
};

static int g_ambAsk[3], g_ambMany;  // ambientlog=1: how often each kind asks

static bool ManyListen(int kind) {
    u8* s = SoundDll();
    g_ambAsk[kind]++;
    static int tell = Ini("ambientlog", 0);
    static DWORD at;
    if (tell && GetTickCount() - at > 5000) {
        at = GetTickCount();
        Log("ambient: asked for rooms %d, areas %d, lines %d, with several listeners %d; engine %p, listener %p, player 1 %p",
            g_ambAsk[0], g_ambAsk[1], g_ambAsk[2], g_ambMany, s, s ? *(u8**)(s + 0x5050) : 0, P[1].geom);
    }
    if (g_ambient && g_n > 1 && s)
        if (int other = IndexOf(*(u8**)(s + 0x5050)))
            if (other > 1) {
                *(u8**)(s + 0x5050) = P[1].geom;
                Log("ambient: the listener was player %d, now player 1 again", other);
            }
    bool many = g_ambient && g_n > 1 && s && *(u8**)(s + 0x5050) == P[1].geom;
    g_ambMany += many;
    return many;
}

typedef float(__fastcall* Vol_t)(void*, void*);

static float __fastcall hRoomVol(void* t, void* e) {
    float v = ((Vol_t)0x5AA5A0)(t, 0);
    if (!ManyListen(0)) return v;
    static int said;
    for (int i = 2; i <= g_n && v < 1; i++) {
        if (Dead_(P[i].geom)) continue;
        Listen a(i);
        float w = ((Vol_t)0x5AA5A0)(t, 0);
        if (w > v) {
            static void* saidOf;
            if (said < 20 && w >= 1 && t != saidOf)
                said++, saidOf = t, Log("ambient: a room sound plays for player %d (%.2f instead of %.2f)", i, w, v);
            v = w;
        }
    }
    return v;
}

static Void1_t oArea, oLine;

static void AreaLog(const char* what, u8* t, int who, float a, float b) {
    static struct {
        u8* t;
        int who;
    } l[64];

    static int n, said;
    for (int k = 0; k < n; k++)
        if (l[k].t == t) {
            if (l[k].who == who) return;
            l[k].who = who;
            if (said++ < 60)
                Log("ambient: the %s '%s' is heard by player %d now (%.0f, player 1 %.0f)", what, GeomName(*(u8**)(t + 0x24)),
                    who, a, b);
            return;
        }
    if (n < 64) l[n++] = { t, who };
}

static void __fastcall hArea(u8* t, void* e) {  // box: turn +0x38, middle +0x5C, half sizes +0xA4
    if (!ManyListen(1)) {
        oArea(t, e);
        return;
    }
    int best = 1;
    float least = 0, first = 0, *m = (float*)(t + 0x38), *v = (float*)(t + 0x5C), *z = (float*)(t + 0xA4);
    for (int i = 1; i <= g_n; i++) {
        if (i > 1 && Dead_(P[i].geom)) continue;
        float p[3], d = 0;
        WorldPos(P[i].geom, p);
        for (int k = 0; k < 3; k++) p[k] -= v[k];
        for (int k = 0; k < 3; k++) {
            float l = fabsf(p[0] * m[k * 3] + p[1] * m[k * 3 + 1] + p[2] * m[k * 3 + 2]) - z[k];
            if (l > 0) d += l * l;
        }
        if (i == 1)
            least = first = d;
        else if (d < least * 0.8f)
            least = d, best = i;
    }
    AreaLog("area", t, best, sqrtf(least), sqrtf(first));
    Listen a(best);
    oArea(t, e);
}

static void __fastcall hLine(u8* t, void* e) {  // twice a second everybody in turn, the loudest one counts (+0x3C)

    static struct {
        u8* t;
        int who;
        DWORD at;
    } l[32];

    if (!ManyListen(2)) {
        oLine(t, e);
        return;
    }
    static LONG level;  // the sounds of the level before are gone; without this the list was full after some levels
    if (level != g_changes) {
        memset(l, 0, sizeof l);
        level = g_changes;
    }
    DWORD now = GetTickCount();
    int k = 0;
    while (k < 31 && l[k].t && l[k].t != t) k++;
    auto& q = l[k];
    if (q.t != t) q = { t, 1, 0 };
    if (now - q.at > 500) {
        q.at = now;
        float most = -1, first = 0;
        int best = 1;
        for (int i = 1; i <= g_n; i++) {
            if (i > 1 && Dead_(P[i].geom)) continue;
            Listen a(i);
            oLine(t, e);
            float v = *(float*)(t + 0x3C);
            if (i == 1) first = v;
            if (v > most * 1.05f) most = v, best = i;
        }
        q.who = best;
        AreaLog("line", t, best, most * 100, first * 100);
    }
    Listen a(min(q.who, g_n));
    oLine(t, e);
}

static void AmbientHook() {
    g_ambient = Ini("ambient", 1);
    if (!g_ambient) return;
    void **a = (void**)(0x77AA0C + 27 * 4), **b = (void**)(0x77A85C + 27 * 4);
    if ((u32)*a != 0x5469A0 || (u32)*b != 0x545650) {
        Log("ambient: code differs, only player 1 hears it");
        g_ambient = 0;
        return;
    }
    oArea = (Void1_t)PatchSlot(a, hArea);
    oLine = (Void1_t)PatchSlot(b, hLine);
    if (!PatchCall(0x5AA7A8, 0x5AA5A0, hRoomVol) || !PatchCall(0x5AA848, 0x5AA5A0, hRoomVol))
        Log("ambient: the rule for rooms differs");
}
