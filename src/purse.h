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

// all in parts by weight, whole numbers that add up; without any weight evenly
static void PurseParts(int all, const int* weight, int players, int* part) {
    double sum = 0;
    for (int i = 1; i <= players; i++) sum += weight ? weight[i] : 0;
    int left = all;
    for (int i = 1; i <= players; i++) left -= part[i] = (int)(sum > 0 ? all * (weight[i] / sum) : all / (double)players);
    for (int i = 1; left; i = i % players + 1) {
        if (sum > 0 && !weight[i]) continue;
        const int one = left > 0 ? 1 : -1;
        part[i] += one, left -= one;
    }
}

// How: 0 evenly, 1 the bonus by each one's own rating, 2 the rest too. sum is what has really come into the account: when a
// mission is played again, the game pays the bonus and of the rest only what is better than last time.
static void PursePart(int how, int sum, int bonus, int money, int cost, const int* bonusOf, const int* costOf, const int* points,
                      int players, int* got) {
    int part[MAXP + 1];
    if (!how) return PurseParts(sum, 0, players, got);
    bonus = max(0, min(bonus, sum + cost));
    if (sum != money) cost = 0, bonus = max(0, min(bonus, sum));
    PurseParts(bonus, bonusOf, players, got);
    PurseParts(sum - bonus + cost, how == 2 ? points : 0, players, part);
    for (int i = 1; i <= players; i++) got[i] += part[i];
    PurseParts(cost, costOf, players, part);
    for (int i = 1; i <= players; i++) got[i] -= part[i];
}

typedef int(__fastcall* Bonus_t)(void*, void*, int violence, int noise, int special);  // guide: ZRatingSystem::GetRatingMoney
typedef int(__fastcall* Special_t)(void*, void*, int*);  // ZRatingSystem::CalculateSpecialRating
typedef int(__fastcall* Costs_t)(void*, void*, int*);  // ZMoneySystem::CalculateExpenses

static int* PurseNow();

static void PurseMission(void* rating) {  // the level is over, the money is not there yet; everybody's own table is made (left.h)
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
        g_pay.points[i] = max(0, st[0] / 100);
        g_pay.bonus[i] = max(0, ((Bonus_t)0x6CFE50)(rating, 0, st[2], st[1], st[3]));
        // the table only says that he left some, he pays for each
        if (st[0xF4 / 4]) st[0xF4 / 4] = max(1, g_gunsStart[i] - (Dead_(P[i].geom) ? 0 : GunCount(i)));
        g_pay.cost[i] = max(0, ((Costs_t)0x6CF300)(money, 0, st));
        sprintf_s(b + strlen(b), sizeof b - strlen(b), " | p%d %d points, bonus %d, costs %d", i, g_pay.points[i], g_pay.bonus[i],
                  g_pay.cost[i]);
    }
    g_pay.before = Account(), g_pay.players = g_n, g_pay.wait = true;
    Log("money: each alone%s", b);
}

static void PursePaid(int* p) {  // the first look after it
    g_pay.wait = false;
    int* team = (int*)0x9B2538;  // the game's own table of the mission, complete by now
    const int sum = Account() - g_pay.before, n = g_pay.players;
    void* prices = *(void**)(GameData() + 0x6984);
    const int bonus = ((Bonus_t)0x6CFE50)(0, 0, team[2], team[1], team[3]), cost = ((Costs_t)0x6CF300)(prices, 0, team);
    PursePart(OptNum(O_OWNPAY), sum, bonus, team[0xA0 / 4], cost, g_pay.bonus, g_pay.cost, g_pay.points, n, g_pay.got);
    char b[120] = "";
    for (int i = 1; i <= n; i++) {
        p[i] = max(0, max(0, p[i]) + g_pay.got[i]);  // what is missing then, PurseShare takes from all
        sprintf_s(b + strlen(b), sizeof b - strlen(b), " %d", g_pay.got[i]);
    }
    g_pay.shown = true;
    Log("money: the mission pays %d (bonus %d, costs %d, in all %d), way %d:%s", sum, bonus, cost, team[0xA0 / 4],
        OptNum(O_OWNPAY), b);
}

static int* PurseNow() {  // 0: one account for all
    if (!GameData() || !Opt(O_OWNMONEY) || !*g_plusOf || strcmp(PackWho(), g_plusOf)) return 0;
    if (CheatOn(O_CMONEY) || Account() >= CHEAT_LINE) return 0;  // there is enough for everybody
    int* p = g_purse[min(3u, *(u32*)(GameData() + 0xA58 + 0x5C0C))];
    int was[MAXP + 1];
    memcpy(was, p, sizeof was);
    if (g_pay.wait) PursePaid(p);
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
