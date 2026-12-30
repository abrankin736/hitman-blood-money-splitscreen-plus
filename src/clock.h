// How long the mission has been going on (wish of the owner, 27 December; option "Mission timer"), beside the rank and hidden
// whenever that is. It is the game's own time, the one the results page gives (PC 0x6AEEE2: *0x81F820 +0x48, in 1/1000 s), so
// pauses do not count and a loaded save goes on where it was.
static bool ClockOn() { return OptNum(O_CLOCK) && (g_n > 1 || Solo()); }

static void ClockWords(char* t, int size) {
    const u32 now = (u32)GameMs() / 1000;
    if (now >= 3600)
        sprintf_s(t, size, "%u:%02u:%02u", now / 3600, now / 60 % 60, now % 60);
    else
        sprintf_s(t, size, "%02u:%02u", now / 60, now % 60);
}

// the time as every player has it in his own corner, or nothing (contracttext.h: it stands in the row of the rank)
static const char* ClockOwn() {
    static char t[20];
    if (!ClockOn() || (OptNum(O_CLOCK) != 2 && g_n > 1)) return 0;
    ClockWords(t, sizeof t);
    return t;
}

static void ClockText(int W, int H) {
    int how = OptNum(O_CLOCK);
    if (!ClockOn() || Paused()) return;
    u32 now = (u32)GameMs() / 1000;
    static u32 said = ~0u;
    if (now / 30 != said) said = now / 30, Log("clock: %u s", now);
    char t[20];
    ClockWords(t, sizeof t);
    if (HudNew()) {  // in the look of the health display (28 December)
        const float d = HudDots(), k = RankSize(d);
        bool seen = false;
        for (int v = g_n < 2 ? 0 : 1; v <= (g_n < 2 ? 0 : g_n); v++) {
            float x, y;
            if (!RankCorner(v, W, H, &x, &y)) continue;
            seen = true;
            if (!g_rankWide[v] && ClockOwn()) RankRow(x, y, d, 0, false, v ? ColourOf(v) : 0xFFBED4D4, 9999, t, 0, 0);
        }
        if (how == 1 && g_n > 1 && seen) {
            // Views side by side: below the line of the compass, whose letters reach to 48 dots from the middle (report 185). One
            // above the other: at the top in the middle, in a contract under the compass, because its header is in the middle
            const bool corner = Stacked() && ContractOn();
            const float wide = OvWordWide(t, k * 1.05f), rows[2] = { 0, 17 * d }, x = corner ? W - 96 * d : W * .5f,
                        y = (Stacked() && !corner ? 8 : 54) * d;
            OvStrip(x - wide / 2, y, wide, d, rows, 2, true);
            OvWord(x, y + 9 * d, k * 1.05f, t, 0xFFEEF0F0, true);
            SpotTaken("timer", x - wide / 2 - 12 * d, y, wide + 24 * d, rows[1]);
        }
        return;
    }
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
