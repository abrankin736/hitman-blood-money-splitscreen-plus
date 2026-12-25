// Things the game does for "the" 47 only, although nobody's turn is running, so that they were player 1's or the wrong player's
// (wish of the owner, 24 December: "see what only affects player 1 when it should affect everyone"). everybody=0: as before.
//  1. A body is found with 47 beside it (guide: ZHM3Actor::GetBodyFlags, VISIBLE_HitmanNearBody within 500; PC 0x6342E0, slot
//      0x6DC of the actors; the camera's own 0x5BB370, called at 0x5BBF3F): asked for whoever stands closest to the body. A guard
//      who is not busy with an offender then deals with that player.
//  2. A body is dragged (guide: UpdateDragCarry, PC 0x638380; +0x91C who drags): its update asks whether the dragger is "the" 47.
//      It was run for whoever had knocked the person out (split.cpp, hGuardUpdate); now for whoever drags.
//  3. A living person is thrown into a container and dies there (guide: CBodyContainer::FrameUpdate, damage of kind 16 by "the"
//      47): it is the kill of whoever dragged him last (split.cpp, hSend).
//  4. Training mission: after the scene at the gate 47 is put behind it (guide: ZHM3LevelControlM00::Command,
//      GateCutsceneFinished; PC 0x6B45B0, number at +0x690 -> +8): the others come along.
//  5. Somebody harmless keeps the first player he sees (guards.h, Rather). When nobody does anything wrong he now deals with the
//      one who stands beside him (guide: many scripts ask for "Hitman" within 200 to 300).
static struct {
    void* body;
    int by;
    DWORD at;
} g_dragged[32];

static int g_draggeds;

static int DraggedBy(void* t) {
    static int on = Ini("everybody", 1);
    u8* d = on ? *(u8**)((u8*)t + 0x91C) : 0;
    int k = d ? IndexOf(d) : 0;
    if (!k) return 0;
    int j = -1;
    for (int q = 0; q < 32; q++)
        if (g_dragged[q].body == t) j = q;
    if (j < 0) j = g_draggeds++ & 31;
    if (g_dragged[j].body != t || g_dragged[j].by != k) Log("body %p is dragged by player %d", t, k);
    g_dragged[j] = { t, k, GetTickCount() };
    return k;
}

static int LastDragged(void* t) {
    for (auto& d : g_dragged)
        if (d.body == t && GetTickCount() - d.at < 120000) return d.by;
    return 0;
}

static int BesideBody(u8* body, float* how = 0) {
    float a[3], b[3], least = 500;
    int k = 0;
    WorldPos(body, a);
    for (int i = 1; i <= g_n; i++) {
        if (Gone(i)) continue;
        WorldPos(P[i].geom, b);
        float d = sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
        if (d < least) least = d, k = i;
    }
    if (how) *how = least;
    return k;
}

// his man and player i have both done nothing: does he turn to player i, who stands beside him?
static bool Searching(void* t);

static bool HarmlessNear(Guard* g, int i, DWORD now) {
    // he is just telling somebody off
    static int on = Ini("everybody", 1);
    if (!on || g->grudge || g->mad || g->alarm > 1 || g->talks || Bad(i, g) || Bad(g->who, g) || now - g->since < 3000 ||
        Searching(g->geom))
        return false;
    for (int k = 0; k < g_owns; k++)
        if (g_own[k].guard)
            for (int p = 1; p <= g_n; p++)
                if ((p == g_ownOf ? *g_own[k].at : g_own[k].of[p]) == ((u32(__fastcall*)(void*, void*))0x4E50F0)(g->geom, 0))
                    return false;
    float d = Away(g, i);
    return d < 300 && Away(g, g->who) > d * 2 + 100;
}
