// Cheat "Zombies" (wish of the owner, 27 December): the Easter egg of Death on the Mississippi, in any mission and at any time.
// It is not part of that mission: every person of every mission has it in his script (guide: Alllevels_Human_on_cheatzombie,
// states
// Zombie, DrunkStand, PunchTarget, ZombieRise). Only what sets it off is there: its level control sends everybody the message
// CheatZombie (0x952; guide: ZHM3LevelControlM08::Command, PC 0x6C0CC0), and that is all that is done here.
// What they do is the original's: let go of what they hold, stagger towards a 47 who is less than 10 m away and hit him; shot
// down
// they get up again after some seconds, unless it was the head. They neither see nor hear, so nobody raises an alarm any more,
// and
// what the mission wanted of them no longer happens. There is no way back but a restart.
// Ours: with several players each of them goes for the nearest one.
static struct {
    LONG of;
    DWORD at, listed, said;
    std::vector<u8*> all;
} g_zombies = { -1 };

static bool Zombies() { return Opt(O_ZOMBIES) || (ContractOn() && Special(SR_ZOMBIES)); }

static bool IsZombie(u8* g) {
    auto& z = g_zombies;
    return z.of == g_changes && std::find(z.all.begin(), z.all.end(), g) != z.all.end();
}

static void MakeZombie(u8* g) {  // one by himself (wackyhits.h); from then on he is treated like the others
    auto& z = g_zombies;
    if (z.of != g_changes) z.of = g_changes, z.all.clear(), z.at = z.listed = 0;
    if (!IsZombie(g)) z.all.push_back(g);
    (*(int(__fastcall***)(void*, void*, u32, void*, void*))g)[0x120 / 4](g, 0, 0x952, 0, 0);
}

static void ZombieFrame() {
    auto& z = g_zombies;
    if (z.of != g_changes) {
        z.of = g_changes;
        z.all.clear();
        z.at = z.listed = 0;
    }
    DWORD now = GetTickCount();
    if (g_n < 1 || !g_mission || Paused() || now - z.at < 500) return;
    if (!Zombies() && z.all.empty()) return;
    z.at = now;
    if (Zombies() && now - z.listed > 3000) {  // also whoever comes in later
        z.listed = now;
        static u8* one[900];
        int n = Everybody(one, 900), sent = 0;
        for (int k = 0; k < n; k++) {
            u8* g = one[k];
            if (Dead_(g) || NotHere(g) || std::find(z.all.begin(), z.all.end(), g) != z.all.end()) continue;
            z.all.push_back(g);
            (*(int(__fastcall***)(void*, void*, u32, void*, void*))g)[0x120 / 4](g, 0, 0x952, 0, 0);
            sent++;
        }
        if (sent) Log("zombies: %d more, %d of %d people in the mission", sent, (int)z.all.size(), n);
    }
    int near_ = 0, alive = 0;
    for (u8* t : z.all) {
        if (!Readable(t, 0xA40) || *(u32*)t != 0x795334 || Dead_(t) || NotHere(t)) continue;
        alive++;
        Guard* g = GuardOf(t);
        if (!g) continue;
        int best = 0;
        float least = 1e9f;
        for (int i = 1; i <= g_n; i++) {
            if (!Fit(i)) continue;
            float d = Away(g, i);
            if (d < least) least = d, best = i;
        }
        near_ += least < 1000;
        if (g_n > 1 && best && best != g->who && (!Fit(g->who) || least < Away(g, g->who) * 0.6f)) Turn2(g, best, 0);
    }
    if (now - z.said > 10000) {
        z.said = now;
        Log("zombies: %d on their feet or getting up, %d within 10 m of a player", alive, near_);
    }
}
