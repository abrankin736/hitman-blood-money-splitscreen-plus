// The way out. Option "together" (wish of the owner): the mission can only be left when everybody is there. Nearly every way out
// is an action called "Escape" on something at the exit (guide: ZAction::Run, table slot 38, PC 0x52ADA0; the mission's own
// code does the rest), so this is the one place to ask. Everybody has to be within 10 m of the one who presses it and on the
// same floor; somebody who is dying has to be saved first. The distance is ours, the game has no rule for it.
static const float EXIT_NEAR = 1000, EXIT_FLOOR = 300;

static struct {
    int by;
    u32 missing;
    DWORD at;
} g_exit;

typedef void(__fastcall* ActRun_t)(u8*, void*, u32);
static ActRun_t oActRun;

static bool Has(const char* t, const char* w) {
    size_t n = strlen(w);
    for (; *t; t++)
        if (!_strnicmp(t, w, n)) return true;
    return false;
}

static bool IsWayOut(u8* a) {
    return *(int*)(a + g_actType) == 6 && (Has(ActText(a, 0x68), "escape") || Has(ActText(a, 0x6C), "escape"));
}

static u32 NotThere(int by) {
    u32 m = 0;
    float p[3], q[3];
    WorldPos(P[by].geom, p);
    for (int i = 1; i <= g_n; i++)
        if (i != by && !Gone(i)) {
            WorldPos(P[i].geom, q);
            float x = q[0] - p[0], z = q[2] - p[2];
            if (!Fit(i) || sqrtf(x * x + z * z) > EXIT_NEAR || fabsf(q[1] - p[1]) > EXIT_FLOOR) m |= 1u << i;
        }
    return m;
}

static void __fastcall hActRun(u8* a, void* e, u32 who) {
    int i = g_n > 1 ? ByRef(who) : 0;
    if (i && *(int*)(a + g_actType) == 6) DeedBy(i, 0, *(u8**)(a + 0x24));
    if (i && ContractOn() && IsWayOut(a)) {
        if (g_c.state == C_FLEE && i == g_c.marked)
            g_c.gone = true;
        else
            Log("contract: nobody leaves");
        return;
    }
    if (RandOn() && IsWayOut(a) && RandLeaves(max(1, i))) return;
    if (i && IsWayOut(a)) {
        u32 m = Opt(O_EXIT) ? NotThere(i) : 0;
        Log("way out: player %d takes '%s' on '%s', missing: %lx", i, ActText(a, 0x68), GeomName(*(u8**)(a + 0x24)), m);
        if (m) {
            g_exit = { i, m, GetTickCount() };
            return;
        }
        Leaves(i);
    }
    if (i && !LevelMay(i, a)) return;
    int was = g_actBy;
    g_actBy = i;
    oActRun(a, e, who);
    g_actBy = was;
}

static void ExitText(int W, int H) {  // for a few seconds after somebody wanted to leave
    if (!g_exit.by || g_n < 2 || Paused()) return;
    if (GetTickCount() - g_exit.at > 6000 || g_exit.by > g_n) {
        g_exit.by = 0;
        return;
    }
    static bool always = Ini("uiclash", 0) != 0;  // test: it stays although they are near
    if (!always) g_exit.missing &= NotThere(g_exit.by);
    if (!g_exit.missing) {
        g_exit.by = 0;
        return;
    }
    char who[100] = "";
    for (int i = 1, n = 0; i <= g_n; i++)
        if (g_exit.missing >> i & 1) sprintf_s(who + strlen(who), sizeof who - strlen(who), "%s%s", n++ ? ", " : "", Who(i));
    for (int v = 1; v <= g_n; v++) {
        RECT r = PartOf(v, W, H);
        r.top += (r.bottom - r.top) * 14 / 100;
        char t[200];
        if (g_exit.missing >> v & 1)
            sprintf_s(t, "%s is at the exit", Who(g_exit.by));
        else if (v == g_exit.by)
            sprintf_s(t, "Waiting for %s", who);
        else
            sprintf_s(t, "Waiting for %s", who);
        OvNotice(r, OvScale(H) * 1.2f, t, 0xFFFFD060);
    }
}

static bool ExitWaits() { return g_exit.by != 0; }

static void ExitHook() {
    void** s = (void**)(0x776C54 + 38 * 4);
    if ((u32)*s == 0x52ADA0)
        oActRun = (ActRun_t)PatchSlot(s, hActRun);
    else
        Log("way out: action code differs, nobody waits for the others");
}
