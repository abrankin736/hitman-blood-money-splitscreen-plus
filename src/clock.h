// How long the mission has been going on (wish of the owner, 27 December; option "Mission timer"), beside the rank and hidden
// whenever that is. It is the game's own time, the one the results page gives (PC 0x6AEEE2: *0x81F820 +0x48, in 1/1000 s), so
// pauses do not count and a loaded save goes on where it was.
static bool ClockOn() { return OptNum(O_CLOCK) && (g_n > 1 || Solo()); }

static void ClockText(int W, int H) {
    int how = OptNum(O_CLOCK);
    if (!ClockOn() || Paused()) return;
    u32 now = *(u32*)(*(u8**)0x81F820 + 0x48) / 1000;
    static u32 said = ~0u;
    if (now / 30 != said) said = now / 30, Log("clock: %u s", now);
    char t[20];
    if (now >= 3600)
        sprintf_s(t, "%u:%02u:%02u", now / 3600, now / 60 % 60, now % 60);
    else
        sprintf_s(t, "%02u:%02u", now / 60, now % 60);
    float s = OvScale(H) * 0.85f * (g_n < 2 ? 0.8f : 0.92f), x, y;
    bool any = false;
    for (int v = g_n < 2 ? 0 : 1; v <= (g_n < 2 ? 0 : g_n); v++) {
        if (!RankSpot(v, W, H, &x, &y)) continue;
        any = true;
        if (how == 2 || g_n < 2)
            RankPlate(x + (g_rankWide[v] ? g_rankWide[v] + 4 * s : 0), y, s, t, false, v ? ColourOf(v) : 0xFFBED4D4, 9999);
    }
    // one for all: in the middle at the top, between the views
    if (how == 1 && g_n > 1 && any)
        RankPlate(W * 0.5f - (OvWidth(F_MENU, t, s) + 13 * s) / 2, 8 * s, s, t, false, 0xFFBED4D4, 9999);
}
