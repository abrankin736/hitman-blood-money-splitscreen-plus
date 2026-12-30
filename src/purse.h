// Own money for each player (option on the page of the rules, off at first; owner, 29 December). Everybody has a bank of his own
// and gets a whole mission's pay, as if he had played alone. Player 1's bank is the account in the game's profile, so the game's
// own pages show and use it and it stays an ordinary profile; the banks of the others stand in upgrades.txt (plus.h), one per
// difficulty like the account. With the option off they rest and all use the account, as before.
// Hints and bribes are for all: the game takes them out of the account, and the others give player 1 their part of it.

// Banks before anything is bought or paid. account is player 1's; -1: has never had one and begins with as much as player 1.
// Back: what the others give player 1 for something that was taken out of the account for all.
static int PurseLevel(int* purse, int account, int players) {
    int back = 0;
    const int gone = purse[1] - account;
    if (purse[1] >= 0 && gone > 0 && players > 1)
        for (int i = 2; i <= players; i++) {
            if (purse[i] < 0) continue;
            const int part = min(purse[i], gone / players);
            purse[i] -= part, back += part;
        }
    purse[1] = account + back;
    for (int i = 2; i <= players; i++)
        if (purse[i] < 0) purse[i] = purse[1];
    return back;
}

// What one player gets. came: what the game has paid for the team, of it bonus for the team's rating; first: all of it, less the
// team's costs. When a mission is played again the game pays the bonus and of the rest only what is better than last time.
static int PurseOwn(int came, int bonus, int cost, bool first, int ownBonus, int ownCost) {
    if (first) return came - bonus + cost + ownBonus - ownCost;
    return max(0, came - bonus) + ownBonus;
}

static void PurseMove(int sum) {  // guide: ZLevelLinking::IncMoney, stops at 0
    if (sum) ((void(__fastcall*)(void*, void*, int))0x6AFCA0)(GameData() + 0xA58, 0, sum);
}

typedef int(__fastcall* Bonus_t)(void*, void*, int violence, int noise, int special);  // guide: ZRatingSystem::GetRatingMoney
typedef int(__fastcall* Special_t)(void*, void*, int*);  // ZRatingSystem::CalculateSpecialRating
typedef int(__fastcall* Costs_t)(void*, void*, int*);  // ZMoneySystem::CalculateExpenses

static int* PurseNow();

static u32 PurseDone() { return *(u32*)(GameData() + 0xA58 + 0x50 + *(u32*)(GameData() + 0xA58 + 0x5C0C) * 0x16F0); }

static void PurseMission(void* rating) {  // the level is over, the money is not there yet; everybody's own table is made (left.h)
    if (RandShows()) return;
    if (!Opt(O_OWNMONEY)) return;
    PlusLoad();
    if (!PurseNow()) return;
    void* money = *(void**)(GameData() + 0x6984);
    char b[200] = "";
    for (int i = 1; i <= g_n; i++) {
        int st[0x120 / 4] = {};
        memcpy(st, g_result[i].st, 0x10C);
        st[0] = ((Rate_t)0x6CFE80)(rating, 0, st);
        st[3] = ((Special_t)0x6D0130)(rating, 0, st);
        // the table only says that he left some, he pays for each
        if (st[0xF4 / 4]) st[0xF4 / 4] = max(1, g_gunsStart[i] - (Dead_(P[i].geom) ? 0 : GunCount(i)));
        g_pay.bonus[i] = max(0, ((Bonus_t)0x6CFE50)(rating, 0, st[2], st[1], st[3]));
        g_pay.cost[i] = max(0, ((Costs_t)0x6CF300)(money, 0, st));
        sprintf_s(b + strlen(b), sizeof b - strlen(b), " | p%d bonus %d, costs %d", i, g_pay.bonus[i], g_pay.cost[i]);
    }
    g_pay.before = Account(), g_pay.players = g_n, g_pay.wait = true;
    Log("money: each alone%s", b);
}

static void PursePaid(int* p) {  // the first look after it: the team's pay is in player 1's account
    g_pay.wait = false;
    int* team = (int*)0x9B2538;  // the game's own table of the mission, complete by now
    const int came = Account() - g_pay.before, n = g_pay.players;
    void* prices = *(void**)(GameData() + 0x6984);
    const int bonus = ((Bonus_t)0x6CFE50)(0, 0, team[2], team[1], team[3]), cost = ((Costs_t)0x6CF300)(prices, 0, team);
    char b[120] = "";
    for (int i = 1; i <= n; i++) {
        const int own =
            OptNum(O_OWNPAY) ? came : PurseOwn(came, bonus, cost, came == team[0xA0 / 4], g_pay.bonus[i], g_pay.cost[i]);
        if (i == 1) PurseMove(own - came);
        p[i] = i == 1 ? Account() : p[i] < 0 ? -1 : max(0, p[i] + own);
        g_pay.got[i] = own;
        sprintf_s(b + strlen(b), sizeof b - strlen(b), " %d", own);
    }
    g_pay.shown = true, g_pay.came = came, g_pay.done = PurseDone();
    Log("money: the game pays %d (bonus %d, costs %d, in all %d), each gets%s", came, bonus, cost, team[0xA0 / 4], b);
}

// "Restart" on the pages after a mission takes back that it was done, and the team's pay with it (guide:
// ZLoadSceneUncomplete::Click): then everybody gives back what he has got.
static void PurseUndone(int* p) {
    g_pay.shown = false;
    PurseMove(g_pay.came - g_pay.got[1]);
    p[1] = Account();
    for (int i = 2; i <= g_pay.players; i++) p[i] = max(0, p[i] - g_pay.got[i]);
    Log("money: the mission is played again from the results, its pay is taken back");
}

static int* PurseNow() {  // 0: one account for all
    if (RandShows()) return 0;  // the results of a run by lot: nothing of it counts
    if (g_purseRest || !GameData() || !*g_plusOf || strcmp(PackWho(), g_plusOf)) return 0;
    if (CheatOn(O_CMONEY) || Account() >= CHEAT_LINE) return 0;  // there is enough for everybody
    int* p = g_purse[min(3u, *(u32*)(GameData() + 0xA58 + 0x5C0C))];
    if (!Opt(O_OWNMONEY) || g_want < 2) {  // the others' banks rest; what happens to the account now is not their business
        if (p[1] >= 0) p[1] = Account();
        return 0;
    }
    int was[MAXP + 1];
    memcpy(was, p, sizeof was);
    if (g_pay.wait)
        PursePaid(p);
    else if (g_pay.shown && g_pay.done & ~PurseDone())
        PurseUndone(p);
    PurseMove(PurseLevel(p, Account(), min(MAXP, g_want)));
    if (memcmp(was, p, sizeof was)) Log("money: %d in the account, banks now %d %d %d %d", Account(), p[1], p[2], p[3], p[4]);
    return p;
}

static void PurseLook() { PurseNow(); }

static void PurseLeave() {  // a level is left; what came before the pages after a mission is settled when those are left
    const bool after = g_pay.shown;
    PurseNow();
    if (after) g_pay.shown = false;
}

static int Purse(int i) {  // what he can spend
    const int* p = PurseNow();
    return p ? max(0, p[i]) : Account();
}

static void PursePay(int i, int sum) {
    int* p = PurseNow();
    if (!p || i == 1) PurseMove(-sum);
    if (p) p[i] = max(0, p[i] - sum);
}
