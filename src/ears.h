// Hearing. The game hears everything from the one camera (guide: ZDllSound::RenderFrame, GetListenerLocation), so everybody heard
// only what is around player 1. A sound that is clearly nearer to another player is now put where it
// would be for that player: as far away and in the same direction from player 1's camera as it really is from his. Player 1's own
// hearing stays as it was, with walls and rooms. For the others walls do not count: the game works
// those out for one listener only (its own code for several, ZDllSound::RenderFrameMulti, PC 0x4C8230, leaves them out too).
// ZDllSound::GetAudiable (PC 0x4C58B0, slot 122) decides what can be heard. Sound object: position +0x50, orientation +0x5C,
// flags +0x84 (1: always audible, 0x200: tied to the listener), kind +0x120, state +0x124, room paths +0x12D; the listener's
// matrix is at +0x5014, his place at +0x5038.
typedef void(__fastcall* Aud_t)(u8*, void*, void*, void*, void*, void*);
static Aud_t oAud;

static struct {
    u32 ref;
    int who;
} g_ear[256];

// sounds moved for this frame; the next frame starts by putting them back, unless their owner has moved them himself meanwhile
static struct Shift {
    u32 ref;
    float was[6], now[6];
} g_shift[300];

static int g_shifts;

static void EarsForget() {
    g_shifts = 0;
    memset(g_shift, 0, sizeof g_shift);
    memset(g_ear, 0, sizeof g_ear);
}

static void EarsBack(void* pool) {
    for (int k = 0; k < g_shifts; k++) {
        auto& m = g_shift[k];
        u8* s = ((u8 * (__fastcall*)(void*, void*, u32))0x45B1C0)(pool, 0, m.ref);
        if (!s) continue;
        for (int j = 0; j < 6; j += 3)
            if (!memcmp(s + 0x50 + j * 4, m.now + j, 12)) memcpy(s + 0x50 + j * 4, m.was + j, 12);
    }
    g_shifts = 0;
}

static void __fastcall hAud(u8* t, void* e, void* src, void* pre, void* aud, void* sus) {
    static int mute = Ini("mute", 0);
    if (mute) *(float*)(t + 0x50B4) = mute == 3 ? 0.0003f : 0;  // 3: 70 dB down, for what the game leaves out in silence
    if (mute == 1) *(int*)(t + 0x5088) = 0;  // 2: everything runs, only nothing is heard
    void* pool = Engine();
    if (g_shifts) EarsBack(pool);
    // Every new 47 makes himself the one who listens (guide: ZGameData::SetPlayer), and the game asks from his room what walls
    // take away: voices beside player 1 were muffled or gone after a start or restart (report 154). ambient.h put it right, but
    // only in levels with sounds of its kinds, not in M03. Here it is every frame. listenerone=0: as before.
    static const int one = Ini("listenerone", 1);
    u8*& listens = *(u8**)(t + 0x5050);
    if (one && g_n > 1 && P[1].geom && IndexOf(listens) > 1) {
        static int said;
        if (said++ < 30) Log("ears: player %d was the one who listens, now player 1 again", IndexOf(listens));
        listens = P[1].geom;
    }
    if (src) LoudWatch(t, src);
    if (g_n < 2 || !g_two || !src) {
        oAud(t, e, src, pre, aud, sus);
        return;
    }
    float *L = (float*)(t + 0x5038), *R = (float*)(t + 0x5014), ear[MAXP + 1][3];
    static int flips;
    static u8* moved[300];
    int n = 0, all = 0, by[MAXP + 1] = {};
    static DWORD told;
    bool tell = GetTickCount() - told > 2000;
    if (tell) told = GetTickCount();
    auto dist = [](const float* a, const float* b) {
        return sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
    };
    // A scene takes the listener away from player 1's camera (guide: ZCutSequenceCamera, SetCameraListener): he heard the scene
    // of somebody else and nothing of what was around him. Then the scene is one more place to hear from (0), and he keeps his
    // own.
    static int own = Ini("sceneear", 1);
    const int home = own && dist(L, CamXf(1) + 9) > 150 ? 0 : 1;
    memcpy(ear[0], L, 12);
    for (int i = 1; i <= g_n; i++) memcpy(ear[i], i == home ? L : CamXf(i) + 9, 12);
    typedef u32(__fastcall * Run_t)(void*, void*, void*);
    void** vt = *(void***)src;
    u32 run[8] = {};
    ((Run_t)vt[0x50 / 4])(src, 0, run);
    for (u32 ref = ((Run_t)vt[0x60 / 4])(src, 0, run); run[0] && all < 2000; ref = ((Run_t)vt[0x60 / 4])(src, 0, run)) {
        all++;
        u8* s = ((u8 * (__fastcall*)(void*, void*, u32))0x45B1C0)(pool, 0, ref);
        if (!s) continue;
        int kind = *(int*)(s + 0x120);
        if (kind == 3 || kind == 4 || kind == 6 || kind == 7 || kind == 11 || *(int*)(s + 0x124) == 11 ||
            (*(u32*)(s + 0x84) & 0x200))
            continue;
        // the game's own rule for several listeners (guide: RenderFrameMulti): the nearest camera within the sound's reach
        float* p = (float*)(s + 0x50);
        auto& was = g_ear[ref * 2654435761u >> 24];
        if (was.ref != ref) was.ref = ref, was.who = 1;
        float d1 = dist(p, ear[1]), best = 1e30f, reach = *(float*)(s + 0xC4);
        int who = -1;
        for (int i = home; i <= g_n; i++) {
            float d = dist(p, ear[i]);
            if (d < reach && d < best) best = d, who = i;
        }
        if (who < 0) who = home;
        if (was.who != who) flips++;
        was.who = who;
        by[who]++;
        if (who == home || g_shifts >= 300) continue;
        float *c = CamXf(who), d[3] = { p[0] - c[9], p[1] - c[10], p[2] - c[11] }, *o = (float*)(s + 0x5C), a[3], b[3],
              real[3] = { p[0], p[1], p[2] };
        for (int k = 0; k < 3; k++)
            a[k] = d[0] * c[k * 3] + d[1] * c[k * 3 + 1] + d[2] * c[k * 3 + 2],
            b[k] = o[0] * c[k * 3] + o[1] * c[k * 3 + 1] + o[2] * c[k * 3 + 2];
        auto& m = g_shift[g_shifts];
        m.ref = ref;
        memcpy(m.was, s + 0x50, 24);
        for (int k = 0; k < 3; k++)
            p[k] = L[k] + a[0] * R[k] + a[1] * R[3 + k] + a[2] * R[6 + k], o[k] = b[0] * R[k] + b[1] * R[3 + k] + b[2] * R[6 + k];
        memcpy(m.now, s + 0x50, 24);
        g_shifts++;
        s[0x12D] = 0;
        if (!(*(u32*)(s + 0x84) & 1)) *(u32*)(s + 0x84) |= 1, moved[n++] = s;
        if (tell && by[who] <= 2)
            Log("  ears: %lx kind %d at %.0f %.0f %.0f, %.0f from player %d and %.0f from player 1, now %.0f from player 1; reach %.0f, state %d, channel %d",
                ref, kind, real[0], real[1], real[2], best, who, d1, dist(p, ear[1]), *(float*)(s + 0xC4), *(int*)(s + 0x124),
                *(signed char*)(s + 0x12E));
    }
    if (tell) {
        float* c = CamXf(1);
        Log("ears: %d sounds, nearest to the scene/player 1/2/3/4: %d/%d %d %d %d; %d changed over; listener %.0f %.0f %.0f, camera of player 1 %.0f %.0f %.0f, axes %.2f %.2f %.2f / %.2f %.2f %.2f",
            all, by[0], by[1], by[2], by[3], by[4], flips, L[0], L[1], L[2], c[9], c[10], c[11], R[0], R[1], R[2], c[0], c[1],
            c[2]);
        flips = 0;
    }
    if (tell) {
        int plays[2] = {}, count[2] = {};
        u32 r2[8] = {};
        ((Run_t)vt[0x50 / 4])(src, 0, r2);
        for (u32 ref = ((Run_t)vt[0x60 / 4])(src, 0, r2); r2[0]; ref = ((Run_t)vt[0x60 / 4])(src, 0, r2)) {
            u8* s = ((u8 * (__fastcall*)(void*, void*, u32))0x45B1C0)(pool, 0, ref);
            if (!s) continue;
            bool other = false;
            for (int k = 0; k < g_shifts; k++) other |= g_shift[k].ref == ref;
            count[other]++;
            if (*(signed char*)(s + 0x12E) >= 0) plays[other]++;
        }
        Log("ears: on a channel (since the last frame): %d of %d heard by player 1 or by all, %d of %d heard by others", plays[0],
            count[0], plays[1], count[1]);
    }
    oAud(t, e, src, pre, aud, sus);
    for (int k = 0; k < n; k++) *(u32*)(moved[k] + 0x84) &= ~1u;
}

// A sound that ends tells the thing that played it (PC 0x547DB0, called back from 0x4F9834). Once in the players' log (28
// December, M00) that thing had been cleared away and its place used for something else: where its body should be stood 0xA.
// "It has no sound" is an answer the game copes with (0x547DC5). An observed fault of the callback, why nobody took it off the
// list is not known.
typedef void*(__fastcall* SoundOf_t)(u8*, void*);

static void* __fastcall hSoundOf(u8* body, void* e) {
    if ((u32)body >= 0x10000 && Readable(body, 0x18)) return ((SoundOf_t)0x4F9160)(body, e);
    static int said;
    if (said++ < 10) Log("a sound ends whose owner is gone already (%p): let be", body);
    return 0;
}

static void EarsHook() {
    if (!PatchCall(0x547DBE, 0x4F9160, (void*)hSoundOf)) Log("sound owner code differs");
    NoCheck(0x547DBA);  // "there is an owner": hSoundOf answers for none as well
    void** s = (void**)(0x76730C + 122 * 4);
    if ((u32)*s == 0x4C58B0)
        oAud = (Aud_t)PatchSlot(s, hAud);
    else
        Log("sound code differs, everybody hears from player 1");
}

// Test earslog=1: is the sound engine there and running? (*(0x81F820)+0xB0C; +0x50A0 = can play, +0x5010 = several listeners)
static void EarsLine() {
    static int on = Ini("earslog", 0);
    static DWORD at;
    DWORD now = GetTickCount();
    if (!on || now - at < 5000) return;
    at = now;
    u8* t = *(u8**)(Sys() + 0xB0C);
    if (!t || !Readable(t + 0x5038, 0x90)) {
        Log("earslog: no sound engine (%p)", t);
        return;
    }
    void* who = ((void*(__fastcall*)(void*, void*))(*(void***)t)[0xC8 / 4])(t, 0);
    Log("earslog: engine %p table %p, can play %d, several listeners %d, listener %p, his place %.0f %.0f %.0f, volume %.2f, slot 122 is %s",
        t, *(void**)t, t[0x50A0], t[0x5010], who, *(float*)(t + 0x5038), *(float*)(t + 0x503C), *(float*)(t + 0x5040),
        *(float*)(t + 0x50B4), (*(void***)t)[122] == (void*)hAud ? "ours" : "not ours");
}
