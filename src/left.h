// The end of a mission for the whole team (decisions of the owner, 24 December).
// 1. Left behind (guide: ZHM3LevelControl::MissionCompleted2, m_iCustomWeaponsStart +0x1B4, GetCustomWeaponsInventoryCount; PC
// 0x6AEC80, 0x6AE000): the game looked at player 1 only. Now all own weapons the players brought along are counted together, so
// one that is handed to a partner is not lost; what a dead player carried
//    is (it stays behind, as in hHome). Own suit: left behind if anybody comes out in other clothes. The rating loses its points
//        once, however many left something (the game's own rule: 5 for weapons, 5 for the suit, only on Professional).
// 2. Whose share of the lost rating is whose. The rating is (100 - noise) x (100 - violence) (guide:
// ZRatingSystem::CalculateRating, PC 0x6CFE80). What each player would have lost with his own deeds alone is worked out with the
// same function, and the team's loss is divided in that proportion, so the figures add up to it.
static int g_gunsStart[MAXP + 1], g_share[MAXP + 1], g_shareAll = -1;
static u32 g_taped;
static char g_shareWhy[60];  // what nobody's part of it is
static LONG g_tapedOf;

static int GunCount(int i) {
    int n = 0;
    void* lc = *(void**)(GameData() + 0xA48);
    AsPlayer(i, [&] { n = (int)((u32(__fastcall*)(void*, void*))0x6AE000)(lc, 0); });
    return n;
}

static bool LocText(const char* path, char* out, int size);  // inv.h

static bool SuitLeft(int i) {
    u8* p = P[i].geom;
    return p && *(void**)(p + 0xFD0) != *(void**)(p + 0xFD4);
}

// with each save; the game brings back its own table, but not who did what
static struct {
    bool on;
    int guns[MAXP + 1], did[MAXP + 1][COUNTERS];
    std::remove_reference<decltype(g_found[0])>::type found[MAXP + 1];
    std::remove_reference<decltype(g_seen[0])>::type seen[512];
    int seenN;
    u32 taped;
    UsedBy arms[MAXP + 1];
} g_deedsKept[8];

static void DeedsKeep(int slot) {
    auto& k = g_deedsKept[slot];
    memset(&k, 0, sizeof k);
    k.on = true;
    memcpy(k.guns, g_gunsStart, sizeof k.guns);
    memcpy(k.did, g_did, sizeof k.did);
    memcpy(k.arms, g_usedBy, sizeof k.arms);
    if (g_foundOf == g_changes) memcpy(k.found, g_found, sizeof k.found);
    if (g_seenOf == g_changes) memcpy(k.seen, g_seen, sizeof k.seen), k.seenN = g_seenN;
    k.taped = g_tapedOf == g_changes ? g_taped : 0;
}

// One player saves: what an earlier save of several had in this slot must not come back when several load this one. Who sleeps
// in the level is noted as always, for they may be several then.
static void KeptAlone(int slot) {
    g_deedsKept[slot].on = false;
    memset(&g_wornKept[slot], 0, sizeof g_wornKept[0]);
    g_armKept[slot].on = false;
    g_lyingKept[slot].n = 0;
    SleepKeep(slot);
}

static void DeedsStart(int slot) {  // everybody is there and has his things; slot: the save this comes from, or -1
    g_shareAll = -1;
    g_tapedOf = g_changes;
    g_taped = 0;
    char b[120] = "";
    if (slot >= 0 && slot < 8 && g_deedsKept[slot].on) {
        auto& k = g_deedsKept[slot];
        memcpy(g_gunsStart, k.guns, sizeof k.guns);
        memcpy(g_did, k.did, sizeof k.did);
        memcpy(g_usedBy, k.arms, sizeof k.arms);
        memcpy(g_found, k.found, sizeof k.found);
        g_foundOf = g_changes;
        memcpy(g_seen, k.seen, sizeof k.seen);
        g_seenN = k.seenN;
        g_seenOf = g_changes;
        g_taped = k.taped;
    } else
        for (int i = 1; i <= g_n; i++) g_gunsStart[i] = GunCount(i);
    for (int i = 1; i <= g_n; i++)
        sprintf_s(b + strlen(b), sizeof b - strlen(b), " p%d %d%s", i, g_gunsStart[i],
                  SuitLeft(i) ? " (not in his own suit)" : "");
    Log("own weapons at the start:%s; the game counted %d for player 1 and the crate", b,
        *(int*)(*(u8**)(GameData() + 0xA48) + 0x1B4));
}

static void Taped(int i) {
    if (g_tapedOf != g_changes) g_tapedOf = g_changes, g_taped = 0;
    if (i && !(g_taped >> i & 1)) {
        g_taped |= 1u << i;
        Log("camera: player %d is on the tape", i);
    }
}

static bool OnTape(int i) { return g_tapedOf == g_changes && (g_taped >> i & 1); }

static float Lost(int* st) { return max(0.0f, 100 - (int)((u32(__fastcall*)(void*, void*, int*))0x6CFE80)(0, 0, st) / 100.0f); }

static bool SuitBehind(int i) {  // whoever started in a disguise has left nothing
    return SuitLeft(i) && !(g_dressedOf == g_changes && (g_dressed >> i & 1));
}

// What would be left behind if the level ended now, for the rank shown meanwhile (report 178): the game writes both into its
// table only at the end (guide: ZHM3LevelControlBase, end of the level; PC 0x6AEEAD), and its rule takes 5 % off for each, on
// Professional only. Weapons: those of the start less what is carried and what lies in the crates (+0x2C4, +0x2C8; 0x656A60).
static void BehindNow(int i, int* st) {
    static const int on = Ini("rankleft", 1);
    u8* lc = GameData() ? *(u8**)(GameData() + 0xA48) : 0;
    st[0xA4 / 4] = st[0xF4 / 4] = 0;
    if (!on || !lc || ContractOn()) return;
    int left = *(int*)(lc + 0x1B4);
    bool his = false;
    for (int k = 1; k <= g_n; k++) {
        const int held = Dead_(P[k].geom) ? 0 : GunCount(k);
        if (k > 1) left += g_gunsStart[k];
        left -= held;
        if (!i || k == i) his |= held < g_gunsStart[k], st[0xA4 / 4] |= SuitBehind(k);
    }
    for (int at : { 0x2C4, 0x2C8 })
        if (void* crate = *(void**)(lc + at)) left -= ((int(__fastcall*)(void*, void*))0x656A60)(crate, 0);
    // The Randomiser and own loadouts hand out weapons after the start: until all are there once, they look like left ones, and
    // the rank began as "Professional" (report 218)
    static LONG of;
    static DWORD began;
    static bool all;
    if (of != g_changes) of = g_changes, began = GetTickCount(), all = false;
    static const int late = Ini("lefttest", 0);  // test: one weapon is handed out so many ms after the start
    if (GetTickCount() - began < (DWORD)late) left++;
    if (left <= 0) all = true;
    static const int wait = Ini("leftwait", 1);  // 0: as before
    if (wait && !all && GetTickCount() - began < 15000) return;
    if (left > 0) st[0xF4 / 4] = i ? his : left;
}

typedef u32(__fastcall* Rate_t)(void*, void*, int*);

static void ArmName(int type, char* t, int size) {
    strcpy_s(t, size, "-");
    if (!type) return;
    char p[200];
    for (const char* how : { "Shortname", "Longname" }) {
        sprintf_s(p, "AllLevels/Items/%s/%s", ItemName(type), how);
        if (LocText(p, t, size)) return;
    }
}

// Rank and weapon are only known while the level is still there. [0]: the weapon most used by all together.
static void ResultsKeep() {
    UsedBy all = {};
    for (int i = 0; i <= g_n; i++)
        for (auto& a : g_usedBy[i].arm)
            for (int k = 0; k < 12 && a.kills; k++)
                if (!all.arm[k].kills || all.arm[k].type == a.type) {
                    all.arm[k].type = a.type;
                    all.arm[k].kills += a.kills;
                    break;
                }
    for (int i = 0; i <= g_n; i++) {
        auto& r = g_result[i];
        auto* best = (i ? g_usedBy[i] : all).arm;
        for (auto& a : (i ? g_usedBy[i] : all).arm)
            if (a.kills > best->kills) best = &a;
        ArmName(best->kills ? best->type : 0, r.arm, sizeof r.arm);
        if (i) strcpy_s(r.rank, RankOf(i));
        for (int k = 0; i && k < g_usedBy[i].suits; k++) {  // the same clothes on two players count once for the team
            bool had = false;
            for (int q = 0; q < all.suits; q++) had |= all.suit[q] == g_usedBy[i].suit[k];
            if (!had && all.suits < 24) all.suit[all.suits++] = g_usedBy[i].suit[k];
        }
        r.suits = g_usedBy[i].suits;
        Log("results: %d: rank '%s', weapon '%s', %d disguises, %d witnesses", i, i ? r.rank : "-", r.arm, r.suits,
            r.st[0x3C / 4]);
    }
    g_result[0].suits = all.suits;
}

static void PurseMission(void* rating);  // purse.h

static u32 __fastcall hRate(void* t, void* e, int* st) {
    g_pay.wait = g_pay.shown = false;
    if (g_n < 2 || !GameData()) {
        // the game knows nothing of a start in other clothes: no 5,000 for a suit that never was in the level (run rs3)
        if (g_n == 1 && GameData() && st[0xA4 / 4] && !SuitBehind(1)) {
            st[0xA4 / 4] = 0;
            Log("left behind: no suit, he started in other clothes");
        }
        return ((Rate_t)0x6CFE80)(t, e, st);
    }
    static int on = Ini("teamleft", 1);
    if (Ini("nobody", 0)) st[0x54 / 4]++;  // test: a policeman hurt by nobody
    int held[MAXP + 1] = {}, left = st[0xF4 / 4] + GunCount(max(1, IndexOf(Current().ptr)));
    bool suit[MAXP + 1] = {}, any = false;
    char b[200] = "";
    for (int i = 1; i <= g_n; i++) {
        held[i] = Dead_(P[i].geom) ? 0 : GunCount(i);
        if (i > 1) left += g_gunsStart[i];
        left -= held[i];
        suit[i] = SuitBehind(i);
        any |= suit[i];
        sprintf_s(b + strlen(b), sizeof b - strlen(b), " | p%d weapons %d of %d%s", i, held[i], g_gunsStart[i],
                  suit[i] ? ", suit left" : "");
    }
    left = max(0, left);
    Log("left behind%s: together %d weapons (the game: %d), suit %d (the game: %d), difficulty %d", b, left, st[0xF4 / 4], any,
        st[0xA4 / 4], *(int*)(GameData() + 0x6664));
    if (on)
        st[0xF4 / 4] = left, st[0xA4 / 4] = any;
    else
        memset(suit, 0, sizeof suit);
    u32 r = ((Rate_t)0x6CFE80)(t, e, st);
    float all = 100 - (int)r / 100.0f, raw[MAXP + 1], sum = 0;
    CountFor(0, 0);
    int rest[0x120 / 4];
    memcpy(rest, st, 0x10C);
    rest[0x3C / 4] = rest[0xF4 / 4] = rest[0xA4 / 4] = 0;
    bool owned = false;
    for (int i = 1; i <= g_n; i++) {
        int own[0x120 / 4];
        memcpy(own, st, 0x10C);
        Deeds(i, own);
        own[0xF4 / 4] = on && left > 0 && held[i] < g_gunsStart[i];
        owned |= own[0xF4 / 4] != 0;
        own[0xA4 / 4] = suit[i];
        for (int k = 0; k < COUNTERS; k++) {
            int& v = rest[COUNTER[k].at / 4];
            v = max(0, v - g_did[i][k]);
        }
        for (int at : { 0xD0, 0xD4, 0xD8 }) {
            int& v = rest[at / 4];
            v = max(0, v - own[at / 4]);
        }
        if (own[0xEC / 4]) rest[0xEC / 4] = 0;
        raw[i] = Lost(own);  // writes noise and violence into the table as well
        memcpy(g_result[i].st, own, 0x10C);
        sum += raw[i];
    }
    // whole numbers that add up: the largest remainders are rounded up
    // A weapon out of the crate belongs to no player: it was missing in everybody's figure, and the team's 5 could not be
    // explained (report 84)
    rest[0xF4 / 4] = on && left > 0 && !owned;
    raw[0] = Lost(rest);
    sum += raw[0];
    g_shareAll = (int)(all + 0.5f);
    int given = 0;
    float part[MAXP + 1];
    for (int i = 0; i <= g_n; i++) {
        part[i] = sum > 0 ? g_shareAll * raw[i] / sum : 0;
        g_share[i] = (int)part[i];
        given += g_share[i];
    }
    while (sum > 0 && given < g_shareAll) {
        int best = 0;
        for (int i = 1; i <= g_n; i++)
            if (part[i] - g_share[i] > part[best] - g_share[best]) best = i;
        g_share[best]++;
        given++;
    }
    *g_shareWhy = 0;
    if (g_share[0]) {
        static const struct {
            int at;
            const char* text;
        } WHY[] = { { 0xF4, "a weapon left behind" }, { 0xEC, "the camera tape" }, { 0xD0, "a body found" },
                    { 0xD8, "a body found" },         { 0x40, "somebody killed" }, { 0x50, "somebody killed" },
                    { 0x58, "somebody killed" },      { 0x48, "somebody hurt" },   { 0x54, "somebody hurt" },
                    { 0x5C, "somebody hurt" },        { 0xC8, "a failed search" }, { 0xDC, "a cover blown" } };

        const char* why = 0;
        for (auto& w : WHY)
            if (rest[w.at / 4] > 0 && !why) why = w.text;
        sprintf_s(g_shareWhy, "%d for the team: %s", g_share[0], why ? why : "nobody's doing");
        Log("rating: %s (enemies hurt %d, police hurt %d, innocents hurt %d, own weapons left %d)", g_shareWhy, rest[0x48 / 4],
            rest[0x54 / 4], rest[0x5C / 4], left);
    }
    *b = 0;
    for (int i = 1; i <= g_n; i++)
        sprintf_s(b + strlen(b), sizeof b - strlen(b), " | p%d %d (alone %.1f)", i, g_share[i], raw[i]);
    Log("rating: %.1f of 100 lost, noise %d, violence %d%s", all, st[4], st[5], b);
    ResultsKeep();
    PurseMission(t);
    return r;
}

static void ShareText(int W, int H) {  // one line more on the results page, in the empty bar at its foot
    if (!StatsShown() || g_shareAll < 0 || ResultsOn()) return;
    float s = UiScale();
    auto put = [&](float right, const char* t) {
        OvLine(1, W / 2 + (right - 320) * s - OvWidth(1, t, s, 0), H / 2 + (160 + 21 * 10.62f - 11 - 240) * s, s, t, 0xFFECECEC,
               0);
    };
    char b[40];
    OvLine(1, W / 2 + (119 - 320) * s, H / 2 + (160 + 21 * 10.62f - 11 - 240) * s, s, "RATING LOST (%)", 0xFFECECEC, 0);
    for (int i = 1; i <= g_statOf; i++) {
        sprintf_s(b, "%d", g_share[i]);
        put(522.0f - 56 * (g_statOf + 1 - i), b);
    }
    sprintf_s(b, "%d", g_shareAll);
    put(522, b);
    if (*g_shareWhy)
        OvLine(1, W / 2 + (119 - 320) * s, H / 2 + (160 + 21 * 10.62f - 26 - 240) * s, s * 0.8f, g_shareWhy, 0xFFB0B0B0, 0);
}

static void LeftHook() {
    if (!PatchCall(0x6AEF0E, 0x6CFE80, hRate)) Log("end of the mission: the rating is asked in another way");
}
