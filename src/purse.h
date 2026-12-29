// Own money for each player (option on the page of the rules, off at first; owner, 29 December). The profile keeps its one
// account
// and everybody has a share of it: the shares together are always what is really there, so nothing gets lost when the option is
// switched off, and all the places where the game pays or takes money (a mission's pay, hints, bribes) stay as they are. Whatever
// has changed in the account since the last look is shared out evenly among those who play. Only what somebody buys on the
// loadout
// page is his own business. The account is one per difficulty, so the shares are too. They stand in upgrades.txt (plus.h).

// So that they add up to all; -1: has never had any and gets an even part of what the others have
static void PurseShare(int* purse, int all, int players) {
    int with = 0;
    for (int i = 1; i <= MAXP; i++) with += purse[i] >= 0;
    if (!with) purse[1] = 0;
    for (int i = 1; i <= players; i++) {
        if (purse[i] >= 0) continue;
        int others = 0, got = 0;
        for (int k = 1; k <= players; k++) others += k != i && purse[k] >= 0;
        for (int k = 1; k <= players; k++) {
            if (k == i || purse[k] < 0) continue;
            const int part = purse[k] / (others + 1);
            purse[k] -= part, got += part;
        }
        purse[i] = got;
    }
    int sum = 0;
    for (int i = 1; i <= MAXP; i++) sum += max(0, purse[i]);
    int more = max(0, all) - sum;
    if (more > 0) {
        for (int i = 1; i <= players; i++) purse[i] += more / players + (i <= more % players);
        return;
    }
    // less than before: evenly, but nobody below nothing; those who are not playing only if it is not enough
    for (int who = players; more < 0; who = MAXP) {
        for (int left = who; more < 0 && left;) {
            left = 0;
            for (int i = 1; i <= who; i++) left += purse[i] > 0;
            if (!left) break;
            const int part = max(1, -more / left);
            for (int i = 1; i <= who && more < 0; i++) {
                const int part1 = min(min(part, -more), max(0, purse[i]));
                purse[i] -= part1, more += part1;
            }
        }
        if (who == MAXP) break;
    }
}

static int* PurseNow() {  // 0: one account for all
    if (!Opt(O_OWNMONEY) || !*g_plusOf || strcmp(PackWho(), g_plusOf)) return 0;
    if (CheatOn(O_CMONEY) || Account() >= CHEAT_LINE) return 0;  // there is enough for everybody
    int* p = g_purse[min(3u, *(u32*)(GameData() + 0xA58 + 0x5C0C))];
    int was[MAXP + 1];
    memcpy(was, p, sizeof was);
    PurseShare(p, Account(), max(1, min(MAXP, g_want)));
    if (memcmp(was, p, sizeof was)) Log("money: %d in the account, shares now %d %d %d %d", Account(), p[1], p[2], p[3], p[4]);
    return p;
}

static void PurseLook() { PurseNow(); }

static int Purse(int i) {  // what he can spend
    const int* p = PurseNow();
    return p ? max(0, p[i]) : Account();
}

static void PursePay(int i, int sum) {
    int* p = PurseNow();
    ((void(__fastcall*)(void*, void*, int))0x6AFCA0)(GameData() + 0xA58, 0, -sum);
    if (p) p[i] = max(0, p[i] - sum);
}
