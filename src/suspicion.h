// The yellow bar per player, fights.

// The yellow bar (guide: ZOSD::UpdateTension and UpdateDisguiseBar) shows the highest alarm of all guards. Here each player gets
// the highest alarm of the guards who deal with him, moved as the game does it.
// Alarmed guards who have not seen anybody yet count for everyone. Display +0x188: how far somebody has seen through the clothes;
// kept per player (hCloth).
static void ShowBar(u8* o, int i) {
    float v = g_bar[i].value;
    *(float*)(o + 0x18C) = v;
    u32 c = v > 75 ? 0xFFDA0000 : v > 50 ? 0xFFE9C616 : 0xFF00AE09;
    if (u8* s = *(u8**)(o + 0x3B4))
        for (int k = 0; k < 4; k++) *(u32*)(s + 0x64 + k * 4) = c;
}

// While guards fight, but nobody fights him in these clothes, his bar stops at 60 (guide: ZFightController::TimeUpdate,
// ZOSD::m_bClampTension; PC 0x655D20: list +0x38, 0x18 each, target +0x10, his clothes +0x14, count +0x4E8).
static Void1_t oFight;
static bool g_clamp[MAXP + 1];

static u32 RefOf(void* geom) { return geom ? ((u32(__fastcall*)(void*, void*))0x4E50F0)(geom, 0) : 0; }

static void BackupOver(u8* t);

static void __fastcall hFight(u8* t, void* e) {
    g_fights = t;
    if (g_n > 1 && g_guardFix) {
        int n = *(int*)(t + 0x4E8);
        for (int i = 1; i <= g_n; i++) {
            u32 suit = RefOf(*(u8**)(P[i].geom + 0xFD0));
            int at = 0;
            for (int k = 0; k < n && k < 50; k++) {
                u32* q = (u32*)(t + 0x38 + k * 0x18);
                if (q[4] == P[i].ref && q[5] == suit) at++;
            }
            bool c = n > 0 && !at;
            if (c != g_clamp[i]) {
                g_clamp[i] = c;
                static int said;
                if (said++ < 60)
                    Log("fight: %d guards in it, %d against player %d as he is dressed now%s", n, at, i,
                        c ? ", his bar stops at 60" : "");
            }
        }
    }
    BackupOver(t);
    oFight(t, e);
}

static void __fastcall hBar(u8* o, void* e) {
    if (g_n < 2 || !g_guardFix) {
        ((Void1_t)0x65F8D0)(o, e);
        return;
    }
    float most[MAXP + 1] = {}, own[MAXP + 1] = {};
    for (auto& g : g_guard)
        if (g.geom && g.alarm > 1) {
            bool met = g.sees != 0;
            for (int i = 1; i <= g_n; i++) met |= g.last[i] != 0;
            for (int i = 1; i <= g_n; i++)
                if (!met || i == g.who) {
                    most[i] = max(most[i], g.alarm);
                    if (met) own[i] = max(own[i], g.alarm);
                }
        }
    // seeing through a disguise raises the tension too, at 2 a frame and with the heartbeat (guide: ZClothTracker, SetTensionf;
    // PC 0x5BD710, 0x660290)
    for (int i = 1; i <= g_n; i++) {
        Bar& b = g_bar[i];
        most[i] = max(most[i], b.seen);
        own[i] = max(own[i], b.seen);
        b.seen = 0;
        b.mine = b.mine > 1 ? b.mine * 0.998f : 0;
        b.mine = max(b.mine, min(100.0f, own[i]));
        b.felt = b.felt < b.mine ? min(b.felt + 2, b.mine) : max(b.felt - 2, b.mine);
        b.goal = b.goal > 1 ? b.goal * 0.998f : 0;
        b.goal = max(b.goal, min(100.0f, most[i]));
        b.tense = b.tense < b.goal ? min(b.tense + 2, b.goal) : max(b.tense - 2, b.goal);
        b.worn = b.worn > 1 ? b.worn * 0.998f : 0;
        float worn = b.worn;
        if (i == 1) *(float*)(o + 0x188) = worn;
        float shown = g_clamp[i] ? min(b.tense, 60.0f) : b.tense;
        b.value = max(b.value, shown);
        if (fabsf(b.value - worn) >= 0.5f)
            b.value = b.value < worn ? min(min(b.value + 0.5f, 100.0f), worn) : max(b.value - 0.5f, max(worn, shown));
    }
    // the end of the bar is 100 (guide: ZOSD::UpdateDisguiseBar)
    static int test = Ini("worn", 0);
    if (test) {
        g_bar[2].worn = (float)test;
        static float most2;
        static DWORD said;
        if (g_bar[2].value > most2) most2 = g_bar[2].value;
        if (GetTickCount() - said > 2000) {
            said = GetTickCount();
            Log("test: player 2's clothes are seen through by %d, his bar stands at %.1f, never higher than %.1f", test,
                g_bar[2].value, most2);
        }
    }
    ShowBar(o, 1);
}
