// The sound while somebody is dying (report 60: "after reviving someone the audio still stays slowed down"). Guide:
// ActivateDeathSequence plays ZGameData::eDying, a sound whose only job is a GroupModifier
// (audiocontrollertype_groupmodifier.cpp): it notes the
// values of a group of sounds (volume, pitch), changes them, and puts the noted ones back at its end. Made for one: if a second
// one starts meanwhile (two players down, or down again), it notes the changed values as the usual ones, and puts those back for
// good.
// PC: its table 0x785788 (0 end of its life 0x5A7910, 2 Init 0x5A9980, 3 Update 0x5A9AC0, 4 End 0x5A9D00); +0x08 its data (+0x1C
// the group), +0x18 values now, +0x24 values noted, +0x30 when its fading begins, +0x40 1 coming, 2 going; group: SetValues
// 0x5A52D0, values +0x24.
// Now everyone who starts takes over what the first one noted, and as long as another one is still at work the group keeps the
// values of that one. soundkeep=0: as the original does it; soundlog=1: what happens.
static struct Slowed {
    u8* it;
    u8* group;
} g_slowed[32];

static int g_slowLog;
typedef void*(__fastcall* SlowEnd_t)(u8*, void*, u32);
static SlowEnd_t oSlowGone;
static Void1_t oSlowInit, oSlowUpdate, oSlowOff;

static u8* SlowGroup(u8* it) {
    u8* s = *(u8**)(*(u8**)0x81F820 + 0xB0C);
    return s ? ((u8 * (__fastcall*)(void*, void*, u32))(*(void***)s)[0x58 / 4])(s, 0, *(u32*)(*(u8**)(it + 8) + 0x1C)) : 0;
}

// it is fading out or over
static bool SlowGoing(u8* it) {
    return *(int*)(it + 0x40) != 1 && !(*(int*)(it + 0x40) == 2 && *(float*)(it + 0x30) * 1024 > *(int*)(*(u8**)0x81F820 + 0x48));
}

static Slowed* SlowOther(u8* it, u8* group, bool works) {
    for (auto& s : g_slowed)
        if (s.it && s.it != it && s.group == group && !(works && SlowGoing(s.it))) return &s;
    return 0;
}

static void SlowSay(const char* what, u8* it, u8* g) {
    if (!g_slowLog || !g) return;
    int n = 0;
    for (auto& s : g_slowed) n += s.it && s.group == g;
    Log("slowed sound: %s %p, group %p volume %.2f pitch %.0f, at work %d", what, it, g, *(float*)(g + 0x24), *(float*)(g + 0x28),
        n);
}

// How fast the slowed sounds play now, for the players' own music (player.h). The game's own sum for it (0x4C5009, guide:
// ZDllSound::GetPitchChange).
static float SlowedRate() {
    float rate = 1;
    for (auto& s : g_slowed) {
        if (!s.it || !s.group || !Readable(s.group + 0x24, 8)) continue;
        const float p = *(float*)(s.group + 0x28);
        rate = min(rate, p < 0 ? 1 / (1 - p / 1200) : 1.0f);
    }
    return max(0.25f, rate);
}

static void SlowHold(u8* it, u8* g) {
    if (g)
        if (Slowed* o = SlowOther(it, g, true)) ((void(__fastcall*)(void*, void*, void*))0x5A52D0)(g, 0, o->it + 0x18);
}

static void __fastcall hSlowInit(void* t, void* e) {
    u8 *it = (u8*)t, *g = SlowGroup(it);
    Slowed* o = g ? SlowOther(it, g, false) : 0;
    oSlowInit(t, e);
    if (!g) return;
    if (o) memcpy(it + 0x24, o->it + 0x24, 12);
    Slowed* place = 0;
    for (auto& s : g_slowed)
        if (s.it == it) {
            place = &s;
            break;
        } else if (!s.it && !place)
            place = &s;
    if (place) *place = { it, g };
    SlowSay(o ? "one more starts" : "starts", it, g);
}

// it may be gone after its last Update
static void __fastcall hSlowUpdate(void* t, void* e) {
    u8 *it = (u8*)t, *g = 0;
    for (auto& s : g_slowed)
        if (s.it == it) g = s.group;
    bool going = SlowGoing(it);
    oSlowUpdate(t, e);
    if (g && going) SlowHold(it, g);
}

static void __fastcall hSlowOff(void* t, void* e) {
    u8 *it = (u8*)t, *g = 0;
    for (auto& s : g_slowed)
        if (s.it == it) g = s.group;
    oSlowOff(t, e);
    SlowHold(it, g);
    SlowSay("ends", it, g);
}

static void* __fastcall hSlowGone(u8* it, void* e, u32 del) {
    u8* g = 0;
    for (auto& s : g_slowed)
        if (s.it == it) g = s.group;
    void* r = oSlowGone(it, e, del);
    SlowHold(it, g);
    for (auto& s : g_slowed)
        if (s.it == it) s = { 0, 0 };
    SlowSay("gone", it, g);
    return r;
}

static void SlowedHook() {
    void** v = (void**)0x785788;
    if ((u32)v[0] != 0x5A7910 || (u32)v[2] != 0x5A9980 || (u32)v[3] != 0x5A9AC0 || (u32)v[4] != 0x5A9D00) {
        Log("slowed sound: code differs");
        return;
    }
    g_slowLog = Ini("soundlog", 0);
    oSlowGone = (SlowEnd_t)PatchSlot(v, hSlowGone);
    oSlowInit = (Void1_t)PatchSlot(v + 2, hSlowInit);
    oSlowUpdate = (Void1_t)PatchSlot(v + 3, hSlowUpdate);
    oSlowOff = (Void1_t)PatchSlot(v + 4, hSlowOff);
}
