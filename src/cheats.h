// Cheats (wish of the owner, 27 December): all off at first, page "Cheats". The profile stays honest: money, weapons and missions
// that come from here are taken off whenever the game writes the profile, and put on again afterwards. So that nothing gets mixed
// up, also not in a save made during a mission, the marks lie in the profile itself, in places the game leaves empty:
//   money     while it shows CHEAT_MONEY or thereabouts, the real amount is in the spare bytes at +0x1F and +0x15E1
//   weapons   ours carry a mark in the spare bytes of their entry (+0x1C). Such a weapon brought back from a mission stays ours
//             (AddAvailableItem 0x6B07D0 writes into the entry that is there), so it goes again too.
// Guide: levelcontrol/levellinking.h, sHeader (one per difficulty, 0x16F0 bytes, *0x81F83C +0xA58 +0x48), sSuitcaseItem (0x20).
static const int CHEAT_MONEY = 99999999, CHEAT_LINE = 50000000;
static const u32 CHEAT_MARK = 0x2737345Au;

// the weapons one can collect (guide: ZLevelLinking::IsItemAllowedAvailable)
static const int CHEAT_GUNS[] = { 11, 12, 13, 16, 17, 18, 19, 22, 23, 24, 25, 26, 27, 29, 30, 31, 32, 33, 34, 35, 36 };

static u8* CheatHead(u8* profile, int k) { return profile + 0x40 + k * 0x16F0; }

static u8* CheatItem(u8* h, int k) { return h + 0xDE0 + k * 0x20; }

static int CheatReal(u8* h) { return h[0x1F] | h[0x15E1] << 8 | h[0x15E2] << 16 | h[0x15E3] << 24; }

static void CheatKeep(u8* h, int m) {
    h[0x1F] = (u8)m, h[0x15E1] = (u8)(m >> 8), h[0x15E2] = (u8)(m >> 16), h[0x15E3] = (u8)(m >> 24);
}

static bool CheatStrip(u8* h, bool money, bool guns) {  // what is ours goes; true if there was something
    int &m = *(int*)(h + 0x34), &n = *(int*)(h + 0x30), &in = *(int*)(h + 0x2C);
    bool any = false;
    if (money && m >= CHEAT_LINE) {
        m = CheatReal(h) + max(0, m - CHEAT_MONEY);
        CheatKeep(h, 0);
        any = true;
    }
    if (guns && n >= 0 && n <= 64)
        for (int k = n - 1; k >= 0; k--) {
            u8* it = CheatItem(h, k);
            if (*(u32*)(it + 0x1C) != CHEAT_MARK) continue;
            if (it[0x18] && in > 0) in--;
            memmove(it, it + 0x20, (n - 1 - k) * 0x20);
            n--;
            memset(CheatItem(h, n), 0, 0x20);
            any = true;
        }
    return any;
}

// before the game writes the profile / afterwards (autosave.h)
static u8 g_cheatWas[4 * 0x16F0];

static bool CheatsOff(u8* profile) {
    memcpy(g_cheatWas, CheatHead(profile, 0), sizeof g_cheatWas);
    bool any = false;
    for (int k = 0; k < 4; k++) any |= CheatStrip(CheatHead(profile, k), true, true);
    if (any) Log("cheats: money and weapons of ours are left out of the profile");
    return any;
}

static void CheatsBack(u8* profile) { memcpy(CheatHead(profile, 0), g_cheatWas, sizeof g_cheatWas); }

static bool CheatOn(int k) { return OptNum(k) != 0; }

static bool WackyAny();  // wacky.h

static bool CheatAny() {
    return CheatOn(O_CMONEY) || CheatOn(O_CGUNS) || CheatOn(O_CUPGRADES) || CheatOn(O_CAMMO) || CheatOn(O_CGOD) ||
           CheatOn(O_CQUIET) || CheatOn(O_ZOMBIES) || WackyAny();
}

static void CheatProfile() {
    u8* gd = GameData();
    if (!gd) return;
    u8 *link = gd + 0xA58, *profile = link + 8;
    u32 at = *(u32*)(link + 0x5C0C);
    if (!profile[0] || at > 3) return;
    u8* h = CheatHead(profile, at);
    int &m = *(int*)(h + 0x34), &n = *(int*)(h + 0x30);
    if (n < 0 || n > 64) return;
    if (CheatOn(O_CMONEY)) {
        if (m < CHEAT_LINE) {
            Log("cheats: the real money is %d", m);
            CheatKeep(h, m);
        } else if (m > CHEAT_MONEY)
            CheatKeep(h, CheatReal(h) + m - CHEAT_MONEY),
                Log("cheats: earned %d, the real money is %d", m - CHEAT_MONEY, CheatReal(h));
        else if (m < CHEAT_MONEY)
            Log("cheats: %d spent, not taken off", CHEAT_MONEY - m);
        m = CHEAT_MONEY;
    } else if (m >= CHEAT_LINE) {
        CheatStrip(h, true, false);
        Log("cheats: money off, back to %d", m);
    }
    if (!CheatOn(O_CGUNS)) {
        int was = n;
        if (CheatStrip(h, false, true)) Log("cheats: %d weapons put back", was - n);
        return;
    }
    int put = 0;
    for (int type : CHEAT_GUNS) {
        bool has = false;
        for (int k = 0; k < n; k++) has |= *(int*)CheatItem(h, k) == type;
        if (has || n >= 64) continue;
        u8* it = CheatItem(h, n++);
        memset(it, 0, 0x20);
        *(int*)it = type;
        *(u32*)(it + 8) = 0xFFFFFFFF;  // as the game puts in a weapon that was found (0x6B0920)
        *(u32*)(it + 0x1C) = CHEAT_MARK;
        put++;
    }
    if (put) Log("cheats: %d weapons put into the collection, now %d things", put, n);
}

// With a fully automatic weapon the pull of the trigger notes how many bullets are to follow: all that are in the magazine then
// (guide: ZItemWeapon::FireStart; PC +0x9C, counted down at 0x514100; way of firing +0xA8, 4 = automatic). The magazine stayed
// full, but that count ran out, and he had to pull the trigger again (report 158). burstendless=0: as before.
static void CheatBurst(u8* o) {
    static const int on = Ini("burstendless", 1);
    int& left = *(int*)(o + 0x9C);
    if (on && *(int*)(o + 0xA8) == 4 && left > 0) left = max(left, *(int*)(o + 0x94));  // 0: he has let go
}

// Magazines and spare bullets go up but not down.
static void CheatAmmo() {
    static struct {
        u8* item;
        u32 tmpl;
        int n;
    } was[256];

    static LONG of = -1;
    static DWORD at;
    bool any = CheatOn(O_CAMMO);
    for (int i = 1; i <= g_n; i++) any |= WackyHas(i, W_ENDLESS);
    if (!any || of != g_changes) {
        memset(was, 0, sizeof was);
        of = g_changes;
        return;
    }
    if (GetTickCount() - at < 100) {
        for (int i = 1; i <= g_n; i++) {  // what is being fired just now, in every frame
            u8* const o = CheatOn(O_CAMMO) || WackyHas(i, W_ENDLESS) ? (u8*)InHand(i) : 0;
            if (o && IsKind(o, 0x771B64 + 0x38)) CheatBurst(o);
        }
        return;
    }
    at = GetTickCount();
    EachItem([&](u8* b, u8* o, int who) {
        if (!who || (!CheatOn(O_CAMMO) && !WackyHas(who, W_ENDLESS))) return;
        bool gun = IsKind(o, 0x771B64 + 0x38);
        if (!gun && !IsKind(o, 0x771EA4 + 0x38)) return;
        int& n = *(int*)(o + (gun ? 0x94 : 0x84));
        for (auto& w : was) {
            if (w.item && w.item != o) continue;
            if (w.item != o || w.tmpl != *(u32*)(o + 0x50)) w = { o, *(u32*)(o + 0x50), n };
            if (n < w.n) {
                static int said;
                if (said++ < 8) Log("cheats: player %d, '%s' %d -> %d again", who, GeomName(o), n, w.n);
                n = w.n;
            }
            w.n = n;
            break;
        }
        if (gun) CheatBurst(o);
    });
}

static void CheatFrame() {
    CheatProfile();
    if (g_n < 1) return;
    if (!g_cheated && CheatAny()) {
        g_cheated = true;
        Log("cheats: this mission does not replace a best result");
    }
    CheatAmmo();
}

// "No notoriety": what would be added is left out, what bribes take off is not (guide: ZLevelLinking::IncNotoriety)
typedef void(__fastcall* Notor_t)(void*, void*, int);
static Notor_t oNotor;

static void __fastcall hNotor(void* t, void* e, int n) {
    if (n > 0 && Opt(O_CQUIET)) {
        Log("cheats: %d notoriety left out", n);
        n = 0;
    }
    oNotor(t, e, n);
}

// "Cannot be hurt": the game's own question (guide: ZPlayer::GodMode, 47's table +0x580). Not in contracts.
typedef u8(__fastcall* God_t)(u8*, void*);
static God_t oGod;

static u8 __fastcall hCannotBeHurt(u8* t, void* e) {
    int k = OptNum(O_CGOD);
    if (!k || ContractOn()) return oGod(t, e);
    int i = max(1, IndexOf(t));
    return k == 1 || k - 1 == i ? 1 : oGod(t, e);
}

// The original goes by the money all missions have brought in (guide: ZMoneySystem::GetCurrentTier). Option "All upgrades
// available": or as soon as so many missions are done, the training mission does not count (sHeader, lCompletedLevelsFlags)
static bool AllForSale() {
    static const int AFTER[] = { 99, 8, 6, 4, 2, 0 };
    if (Opt(O_CUPGRADES)) return true;
    const int k = max(0, min(5, OptNum(O_ALLUP)));
    if (!k) return false;
    u8* link = GameData() + 0xA58;
    u32 done = *(u32*)(link + 0x50 + *(u32*)(link + 0x5C0C) * 0x16F0) >> 1 & 0x1FFF;
    int n = 0;
    for (; done; done &= done - 1) n++;
    return n >= AFTER[k];
}

// "All upgrades": the game's own hidden switch UnlockAllUpgrades (guide: weaponupgradeselector.cpp)
static u8 __fastcall hAllUpgrades(void* t, void* e, const char* name, char** to) {
    return AllForSale() ? 1 : ((u8(__fastcall*)(void*, void*, const char*, char**))0x443040)(t, e, name, to);
}

// "All missions": only the list asks us (guide: ZLevelList::Setup), the profile does not change
static u8 __fastcall hAllMissions(void* t, void* e, int level) {
    return Opt(O_CMISSIONS) ? 1 : ((u8(__fastcall*)(void*, void*, int))0x6AF710)(t, e, level);
}

// On a fresh save the difficulty page starts the training mission and never gets to the list (guide: ZSetDifficultyLevel::Click,
// bTrainingCompleted; PC 0x678445, its only question about it). With "All missions" on, the list opens there as well.
static u8 __cdecl hTrained() {
    static int fresh = Ini("fresh", 0);  // test: as if nothing had ever been completed
    const u8 done = fresh ? 0 : GameData()[0xA58 + 0x5C10];
    if (!done && Opt(O_CMISSIONS)) Log("cheats: a fresh save, the list of missions opens all the same");
    return done || Opt(O_CMISSIONS);
}

static bool TrainedHook() {
    static const u8 want[] = { 0x8A, 0x86, 0x10, 0x5C, 0, 0 };  // mov al, [esi+5C10]
    u8* c = (u8*)0x678445;
    if (memcmp(c, want, 6)) return false;
    DWORD o;
    VirtualProtect(c, 6, PAGE_EXECUTE_READWRITE, &o);
    c[0] = 0xE8, *(int*)(c + 1) = (int)&hTrained - (int)(c + 5), c[5] = 0x90;
    VirtualProtect(c, 6, o, &o);
    return true;
}

static void CheatHook() {
    void** god = (void**)(VT_HITMAN + 0x580);
    oGod = (God_t)PatchSlot(god, (void*)hCannotBeHurt);
    bool a = PatchCall(0x67E6D8, 0x443040, (void*)hAllUpgrades) && PatchCall(0x67EAA5, 0x443040, (void*)hAllUpgrades),
         b = PatchCall(0x68AC3D, 0x6AF710, (void*)hAllMissions) && TrainedHook();
    static const u8 add[] = { 0x8B, 0x81, 0x0C, 0x5C, 0, 0, 0x8B, 0x54, 0x24, 0x04 };
    bool c = Detour(0x6AFCF0, add, 10, (void*)hNotor, (void**)&oNotor);
    Log("cheats: upgrades %s, missions %s, notoriety %s", a ? "yes" : "NO", b ? "yes" : "NO", c ? "yes" : "NO");
}
