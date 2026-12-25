// Guards who fight call for help until they are five times as strong as their target, and go in or hold back by how strong they
// are (guide: ZFightController::BalanceCombatStrength; PC 0x655570, called at 0x65577D and 0x655D62). Decided by the owner, 24
// December. backup=0: as before.
//  1. One wait of 5 s between two calls (+0x530) and one "how do we fight" (+0x4EC) served all fights together: whoever fought
//      player 1 kept those who fought player 2 from calling. Now every player has his own.
//  2. The target's strength (vtable +0x544: his weapon and his health, 0 without a weapon in hand) was that of one player, also
//      with armed partners beside him. Now players who stand together with a weapon in hand count together, and so do the guards
//      who are after any of them
//     (0x655160 all, 0x6551F0 those who attack; and 0x65597F "may one more join in?", guide: QueryShouldAttack). Together is
//         within 1000 (10 m): ours, the game has no such number.
typedef float(__fastcall* Strength_t)(u8*, void*, u32);
typedef float(__fastcall* Combat_t)(u8*, void*);
typedef int(__fastcall* Balance_t)(u8*, void*, u32, int, u32);
static Combat_t oCombat;

static struct {
    LONG level;
    float at[MAXP + 1];
    int style[MAXP + 1];
} g_backup;

static bool BackupOn() {
    static int on = Ini("backup", 1);
    return on && g_n > 1;
}

static void BackupNew() {
    if (g_backup.level == g_changes) return;
    memset(&g_backup, 0, sizeof g_backup);
    g_backup.level = g_changes;
    for (int& s : g_backup.style) s = 3;
}

static bool Together(int i, int j) {
    if (i == j) return true;
    if (Gone(j) || Gone(i) || oCombat(P[j].geom, 0) <= 0) return false;
    float a[3], b[3], d = 0;
    WorldPos(P[i].geom, a);
    WorldPos(P[j].geom, b);
    for (int k = 0; k < 3; k++) d += (a[k] - b[k]) * (a[k] - b[k]);
    return d < 1000 * 1000;
}

static float SumFor(u32 f, u8* t, u32 ref) {
    int i = BackupOn() ? ByRef(ref) : 0;
    if (!i) return ((Strength_t)f)(t, 0, ref);
    float s = 0;
    for (int j = 1; j <= g_n; j++)
        if (Together(i, j)) s += ((Strength_t)f)(t, 0, P[j].ref);
    return s;
}

static float __fastcall hTotalStr(u8* t, void* e, u32 ref) { return SumFor(0x655160, t, ref); }

static float __fastcall hAttackStr(u8* t, void* e, u32 ref) { return SumFor(0x6551F0, t, ref); }

static float __fastcall hCombat(u8* geom, void* e) {
    u32 from = (u32)_ReturnAddress();
    float s = oCombat(geom, 0);
    int i = BackupOn() && (from == 0x6555B6 || from == 0x65594C) ? IndexOf(geom) : 0;
    if (i)
        for (int j = 1; j <= g_n; j++)
            if (j != i && Together(i, j)) s += oCombat(P[j].geom, 0);
    return s;
}

static int __fastcall hBalance(u8* t, void* e, u32 guard, int channel, u32 target) {
    int i = BackupOn() ? ByRef(target) : 0;
    if (!i) return ((Balance_t)0x655570)(t, 0, guard, channel, target);
    BackupNew();
    float &at = *(float*)(t + 0x530), at1 = at;
    int &style = *(int*)(t + 0x4EC), style1 = style;
    at = g_backup.at[i];
    style = g_backup.style[i];
    float was = at;
    int r = ((Balance_t)0x655570)(t, 0, guard, channel, target);
    if (at != was || style != g_backup.style[i]) {
        static int said;
        if (said++ < 300)
            Log("fight: player %d%s, way of fighting %d -> %d; he and his partners %.1f, guards on them %.1f of %.1f; the shared clock says %.1f, his %.1f -> %.1f",
                i, at != was ? ": the guards call for help" : "", g_backup.style[i], style, hCombat(P[i].geom, 0),
                hAttackStr(t, 0, target), hTotalStr(t, 0, target), at1, was, at);
    }
    g_backup.at[i] = at;
    g_backup.style[i] = style;
    at = max(at1, at);
    style = style1;
    return r;
}

// nobody is after a player any more: the next fight starts afresh, as the game does it when all fights are over (0x655D2E)
static void BackupOver(u8* t) {
    if (!BackupOn()) return;
    BackupNew();
    int n = *(int*)(t + 0x4E8);
    u32 on = 0;
    for (int k = 0; k < min(n, 50); k++) on |= 1u << ByRef(*(u32*)(t + 0x38 + k * 0x18 + 0x10));
    for (int i = 1; i <= g_n; i++)
        if (!(on >> i & 1)) g_backup.style[i] = 3;
}

static void BackupHook() {
    void** f = (void**)(VT_HITMAN + 0x544);
    oCombat = (Combat_t)PatchSlot(f, hCombat);
    bool ok = PatchCall(0x65577D, 0x655570, hBalance) && PatchCall(0x655D62, 0x655570, hBalance) &&
              PatchCall(0x6555BD, 0x6551F0, hAttackStr) && PatchCall(0x6555FA, 0x655160, hTotalStr) &&
              PatchCall(0x65597F, 0x655160, hTotalStr);
    if (!ok) Log("backup: the program looks different");
}
