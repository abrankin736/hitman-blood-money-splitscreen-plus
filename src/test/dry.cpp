// Checks without the game (tools/dry.sh, a few seconds): the whole mod as an ordinary program, and the game's own program laid
// into the memory at its usual address without being started. So our rules can be called, and those functions of the game that
// only calculate. Whatever needs a running mission (films, scenes, guards, pictures) is NOT shown by this.
#include "../split.cpp"
#include <map>
#include <set>

static int g_bad, g_good;

static void Check(bool ok, const char* f, ...) {
    (ok ? g_good : g_bad)++;
    if (ok || g_bad > 40) return;
    va_list a;
    va_start(a, f);
    printf("  WRONG: ");
    vprintf(f, a);
    printf("\n");
    va_end(a);
}

const DWORD GAME_AT = 0x400000, GAME_SIZE = 0x5C8000;

// Windows may put something of its own at the game's address. So this program starts itself a second time and takes the place
// there before anything runs in it; if it is taken, the next try gets other addresses.
static int Again(char** argv) {
    char self[MAX_PATH], line[3 * MAX_PATH];
    GetModuleFileNameA(0, self, MAX_PATH);
    sprintf_s(line, "\"%s\" \"%s\" \"%s\" laid", self, argv[1], argv[2]);
    for (int n = 0; n < 40; n++) {
        STARTUPINFOA si = { sizeof si };
        PROCESS_INFORMATION pi;
        if (!CreateProcessA(self, line, 0, 0, TRUE, CREATE_SUSPENDED, 0, 0, &si, &pi)) break;
        DWORD code = 1;
        bool ok = VirtualAllocEx(pi.hProcess, (void*)GAME_AT, GAME_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE) != 0;
        if (ok) {
            ResumeThread(pi.hThread);
            if (WaitForSingleObject(pi.hProcess, 60000) == WAIT_TIMEOUT) printf("DRY FAILED: still running after a minute\n"), ok = false;
        }
        if (!ok) TerminateProcess(pi.hProcess, 1);
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
        if (ok) return code;
    }
    printf("DRY FAILED: no room at the game's address\n");
    return 1;
}

static bool Image(const char* file) {
    FILE* f = fopen(file, "rb");
    size_t n = f ? fread((void*)GAME_AT, 1, GAME_SIZE, f) : 0;
    if (f) fclose(f);
    return n > 0x500000;
}

// ---- names of people and rooms ----
static void Names() {
    static const char* const SAY[][2] = { { "PoliceMale#04", "Police Male" },
                                          { "GuestFemaleHellDance_01#05", "Guest Female Hell Dance" },
                                          { "Room2Boyfriend", "Room Boyfriend" },
                                          { "TVCrewMale_02_reporter", "TV Crew Male Reporter" },
                                          { "Guard_06", "Guard" },
                                          { "YardReception_01a", "Yard Reception" },
                                          { "AssassinFemale_01", "Assassin Female" } };
    for (auto& s : SAY) {
        std::string is = Joined(Words(s[0]));
        Check(is == s[1], "name '%s' is '%s', not '%s'", s[0], is.c_str(), s[1]);
    }
    // everybody seen in the logs so far (dry.sh collects them; not in the repository)
    char p[MAX_PATH], line[256], out[64];
    sprintf_s(p, "%s\\people.txt", g_dir);
    FILE* f = fopen(p, "r");
    while (f && fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        Person(line, out, sizeof out);
        bool odd = strpbrk(out, "0123456789#_-!.") || strstr(out, "  ") || !strcmp(out, "Unknown") || strlen(out) < 3;
        Check(!odd, "'%s' is called '%s'", line, out);
    }
    if (f) fclose(f);
}

// ---- the option pages ----
static void Options() {
    std::set<std::string> keys;
    int rows[PG_N] = {};
    for (int k = 0; k < O_N; k++) {
        const Option& o = g_opt[k];
        Check(o.key && o.text, "option %d is empty", k);
        if (!o.key || !o.text) continue;
        Check(keys.insert(o.key).second, "two options are called '%s'", o.key);
        Check(HelpOf(k) != 0, "'%s' (%s) has no line of help", o.key, o.text);
        Check(o.page >= 0 && o.page < PG_N, "'%s' is on no page", o.key);
        rows[o.page]++;
        int steps = 0;
        while (steps < 60 && OptWord(o, steps) != -1) steps++;
        if (!Row(o) && o.steps && *o.steps) Check(steps > 1, "'%s' has %d steps", o.key, steps);
    }
    for (int p = 0; p < PG_N; p++)
        if (UNDER[p] >= 0) rows[UNDER[p]]++;  // a page may hold only pages
    for (int p = 0; p < PG_N; p++) Check(rows[p] > 0, "page '%s' is empty", PAGE[p]);
}

// ---- which special round comes when ----
static void Specials() {
    static const int EVERY[] = { 0, 0, 1, 2, 3, 5 };
    g_want = 4;
    g_opt[O_CONTRACT].on = 1;
    for (int how = 0; how <= 5; how++) {
        memset(&g_sp, 0, sizeof g_sp);
        g_opt[O_SPECIAL].on = how;
        std::map<int, int> seen;
        int last = 0, gap = 0, most = 0;
        for (int round = 1; round <= 3000; round++) {
            SpecialDraw();
            int k = g_sp.kind;
            if (k) {
                Check(k != last, "mode %d: '%s' twice in a row", how, SPECIAL[k].name);
                last = k, seen[k]++, most = max(most, gap), gap = 0;
            } else
                gap++;
            if (how != 1) Check((k != 0) == (how && round % EVERY[how] == 0), "mode %d: round %d gives %d", how, round, k);
        }
        Check((int)seen.size() == (how ? SR_N - 1 : 0), "mode %d: only %d kinds came", how, (int)seen.size());
        if (how == 1) Check(most <= 3, "random: %d ordinary rounds in a row", most);
    }
    g_opt[O_SPECIAL].on = 2;
    for (int off = 1; off < SR_N; off++) {  // one alone, then all but one
        for (int k = 1; k < SR_N; k++) g_opt[O_SP + k - 1].on = k == off;
        for (int n = 0; n < 20; n++) SpecialDraw(), Check(g_sp.kind == off, "only '%s' is on, but %d came", SPECIAL[off].name, g_sp.kind);
        for (int k = 1; k < SR_N; k++) g_opt[O_SP + k - 1].on = k != off;
        for (int n = 0; n < 200; n++) SpecialDraw(), Check(g_sp.kind != off, "'%s' is off and came", SPECIAL[off].name);
    }
    for (int k = 1; k < SR_N; k++) g_opt[O_SP + k - 1].on = 0;
    SpecialDraw();
    Check(!g_sp.kind, "all kinds are off, but %d came", g_sp.kind);
    for (int k = 1; k < SR_N; k++) g_opt[O_SP + k - 1].on = 1;
    g_sp.kind = SR_DOUBLE;
    Check(Twice(2) == 4 && Twice(-1) == -1 && Twice(0) == 0, "double points: %d %d %d", Twice(2), Twice(-1), Twice(0));
    g_sp.kind = SR_BLADES;
    Check(AnyWay() && SpecialNo(1, true, 1) && !SpecialNo(1, false, 1), "no guns");
    g_opt[O_CONTRACT].on = 0;
    Check(!SpecialNow() && Twice(2) == 2, "a special round without contracts");
    g_sp.kind = 0;
}

// ---- random loadouts ----
static void Kit_() {
    struct {
        const char* name;
        const Kinds* k;
    } all[] = { { "SMG", &ALL_SMG },       { "rifles", &ALL_RIFLE },   { "shotguns", &ALL_SHOTGUN }, { "snipers", &ALL_SNIPER },
                { "pistols", &ALL_SMALL }, { "close range", &ALL_CLOSE }, { "small SMG", &KIT_SMG },   { "small pistols", &KIT_SMALL } };
    for (auto& a : all) {
        std::set<int> came;
        for (int n = 0; n < 2000; n++) {
            KitDeal(*a.k, &Kit::gun);
            std::set<int> now;
            for (int i = 1; i <= 4; i++) now.insert(g_kit[i].gun), came.insert(g_kit[i].gun);
            Check(now.size() == min((size_t)4, a.k->size()), "%s: only %d different ones for four", a.name, (int)now.size());
        }
        Check(came.size() == a.k->size(), "%s: %d of %d ever come", a.name, (int)came.size(), (int)a.k->size());
    }
}

// ---- the rank, worked out by the game itself, and the reason we show for it ----
static float Rate(int* st) { return ((u32(__fastcall*)(void*, void*, int*))0x6CFE80)(0, 0, st) / 100.0f; }

static void Ranks() {
    static u8 data[0x10000];  // of the game's data only the difficulty is asked
    *(u8**)0x81F83C = data;
    *(double(__cdecl**)(double))0x751218 = ceil;  // from the library of the game, which is not loaded here
    static const char* const LEVEL[] = { "Rookie", "Normal", "Expert", "Professional" };
    for (int level = 0; level < 4; level++) {
        *(int*)(data + 0x6664) = level;
        int none[0x120 / 4] = {}, st[0x120 / 4];
        memcpy(st, none, sizeof st);
        float best = Rate(st);
        Check(best == 100 && !strcmp(RANK[st[2]][st[1]], "Silent Assassin"), "nothing done: %.0f, %s", best, RANK[st[2]][st[1]]);
        char why[80];
        std::multimap<float, std::string> cost;
        for (int at = 0x0C; at < 0x10C; at += 4) {
            memcpy(st, none, sizeof st);
            st[at / 4] = 1;
            float r = Rate(st);
            if (r >= best) continue;
            memset(st, 0, 12);  // the first three are the answer
            RankWhy(none, st, why, sizeof why, false);
            cost.insert({ r - best, why });
            Check(*why != 0, "+%02x costs %.0f, but there is no reason to show", at, best - r);
        }
        printf("    %s:", LEVEL[level]);
        for (auto& c : cost) printf(" %s %.0f;", c.second.c_str(), c.first);
        printf("\n");
        // two things at once: the dearer one is named first
        for (int a = 0x0C; a < 0x10C; a += 4)
            for (int b = 0x0C; b < 0x10C; b += 4) {
                int one[0x120 / 4] = {}, two[0x120 / 4] = {};
                one[a / 4] = 1, two[b / 4] = 1;
                float ra = Rate(one), rb = Rate(two);
                if (ra >= rb || rb >= best) continue;
                memset(st, 0, sizeof st), st[a / 4] = st[b / 4] = 1;
                RankWhy(none, st, why, sizeof why, false);
                char first[80];
                memset(one, 0, 12), RankWhy(none, one, first, sizeof first, false);
                Check(!strncmp(why, first, strlen(first)), "'%s' although '%s' costs more", why, first);
            }
    }
}

static void Purses() {  // own money (purse.h)
    int p[MAXP + 1];
    auto is = [&](const char* what, int account, int n, int back, int a, int b, int c, int d) {
        const int got = PurseLevel(p, account, n);
        Check(got == back && p[1] == a && p[2] == b && p[3] == c && p[4] == d, "%s: %d back, banks %d %d %d %d", what, got, p[1],
              p[2], p[3], p[4]);
    };
    memset(p, -1, sizeof p);
    is("a new profile, two players", 75000, 2, 0, 75000, 75000, -1, -1);
    p[2] -= 50000;
    is("player 2 has bought", 75000, 2, 0, 75000, 25000, -1, -1);
    is("a hint", 71500, 2, 1750, 73250, 23250, -1, -1);
    is("a third one joins", 73250, 3, 0, 73250, 23250, 73250, -1);
    is("a bribe for more than player 2 has", 1250, 3, 47250, 48500, 0, 49250, -1);
    is("player 1 got something", 60000, 4, 0, 60000, 0, 49250, 60000);
    auto own = [&](const char* what, int is, int should) { Check(is == should, "%s: %d, not %d", what, is, should); };
    // the team: objectives 200000, bonus 75000, costs 15000
    own("clean", PurseOwn(260000, 75000, 15000, true, 150000, 0), 350000);
    own("the one with the costs", PurseOwn(260000, 75000, 15000, true, 75000, 15000), 260000);
    own("no bonus, costs", PurseOwn(260000, 75000, 15000, true, 0, 15000), 185000);
    own("played again, nothing better", PurseOwn(75000, 75000, 15000, false, 150000, 5000), 150000);
    own("played again, better", PurseOwn(95000, 75000, 15000, false, 50000, 5000), 70000);
}

static void Lists() {  // own upgrades (bought.h)
    u64 one = 0b0011, two = 0b0101;
    u64* of[MAXP] = { &one, &two };
    BoughtShare(0b1111, of, MAXP, false);  // bit 3 is new and nobody's: for both; the others stay whose they are
    Check(one == 0b1011 && two == 0b1101, "parts: %llx %llx", one, two);
    BoughtShare(0b1111, of, MAXP, false);
    Check(one == 0b1011 && two == 0b1101, "parts, once more: %llx %llx", one, two);
    one = PlusWith(PlusWith(0, 0, 2), 1, 1), two = PlusWith(0, 0, 1);
    const u64 all = PlusWith(PlusWith(PlusWith(0, 0, 3), 1, 1), 2, 2);  // kind 0 a step higher than anybody has, kind 2 new
    BoughtShare(all, of, MAXP, true);
    Check(one == all, "steps of the first: %llx", one);
    Check(two == PlusWith(PlusWith(0, 0, 3), 2, 2), "steps of the second: %llx", two);
}

#include "dry_scopes.h"
#include "dry_music.h"

static char g_where[160];

// Report 306: a number inside a thing looks like an address, its page was there a moment ago and is given back before it is read
static void Gone() {
    static u32 thing[0x40], ev[0x20];
    thing[0] = 0x12345678;  // no person
    ev[0x24 / 4] = (u32)thing;
    int hit = 0;
    for (int k = 0; k < 40; k++) {
        u8* page = (u8*)VirtualAlloc(0, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        thing[0x60 / 4] = (u32)page;
        const DWORD t = GetTickCount();
        while (GetTickCount() == t) {}
        const bool yes = Readable(page, 4);
        VirtualFree(page, 0, MEM_RELEASE);
        const bool still = Readable(page, 4);
        Check(WhoseScript(ev) == 0, "a page given back is taken for a person");
        hit += yes && still;
    }
    Check(hit > 30, "the page was hardly ever still taken for readable (%d of 40): this proves nothing", hit);
}

static int Where(EXCEPTION_POINTERS* e) {
    auto r = e->ExceptionRecord;
    sprintf_s(g_where, "%lx at %p, address %lx, called from %lx %lx", r->ExceptionCode, r->ExceptionAddress,
              r->NumberParameters > 1 ? (DWORD)r->ExceptionInformation[1] : 0, ((DWORD*)e->ContextRecord->Esp)[0],
              ((DWORD*)e->ContextRecord->Esp)[1]);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(int argc, char** argv) {
    setvbuf(stdout, 0, _IONBF, 0);
    if (argc < 3) return printf("dry.exe <the game's program> <folder>\n"), 1;
    if (argc < 4) return Again(argv);
    strcpy_s(g_dir, argv[2]);
    bool game = Image(argv[1]);
    static const struct {
        const char* name;
        void (*f)();
        bool game;
    } ALL[] = { { "names", Names, false },       { "option pages", Options, false }, { "special rounds", Specials, false },
                { "random loadout", Kit_, false }, { "ranks", Ranks, true }, { "own money", Purses, false }, { "own upgrades", Lists, false },
                { "scopes", Scopes, false }, { "unused music", Unheard, false }, { "noise", Hiss, false }, { "memory given back", Gone, false } };
    if (getenv("DRYSONGS")) return Songs(), 0;  // nothing but that
    for (auto& a : ALL) {
        int bad = g_bad, good = g_good;
        if (a.game && !game) {
            printf("%s: LEFT OUT, the game's program is not there\n", a.name);
            g_bad++;
            continue;
        }
        __try {
            a.f();
        } __except (Where(GetExceptionInformation())) {
            Check(false, "%s crashed: %s", a.name, g_where);
        }
        printf("%s: %d right, %d wrong\n", a.name, g_good - good, g_bad - bad);
    }
    printf(g_bad ? "DRY FAILED (%d)\n" : "DRY OK\n", g_bad);
    return g_bad != 0;
}
