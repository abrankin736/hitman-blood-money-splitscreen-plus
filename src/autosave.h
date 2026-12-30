// Saves the profile after every mission instead of asking (wish of the owner, 27 December; option "Save after every mission").
// After the results the game loads a scene of its own, "saveandcontinue", whose first window asks "save, continue or quit". That
// window gets another name, and in its place comes the game's own window that saves (guide: gui/menu/elements/loadsave.cpp,
// ZSaveProfile). If saving fails, the game says so as before, and "Cancel" leads to the old question.
// Then the main menu opens at the list of missions, without the hideout (wish of the owner, 27 December). The game can do that
// itself: a mission or the hideout chosen from that list leaves a mark, and the main menu opens the list when it finds it (guide:
// levellist.cpp, ZHM3OpenMenu::ActivateMenu, PC 0x693B8B). After Requiem it stays as it was, the credits belong to it.
// savenext=1: straight on to the next mission.
// The previous profile is kept three times beside it (Profile.bak1 is the newest), because nobody can say "no" any more.
static bool g_autoSaves, g_autoList;

// guide: g_pEngineData->GetGlobalCom()->SetVal("bOpenLevelList", true), PC 0x68AD34
static void OpenMissionList() {
    void* com = ((void*(__fastcall*)(void*, void*))0x45AE00)(Engine(), 0);
    ((void(__fastcall*)(void*, void*, const char*, u32, u32))(*(void***)com)[0x5C / 4])(com, 0, (const char*)0x7A3DFC, 1, 0);
    Log("autosave: the main menu opens at the list of missions");
}

static bool AutoSaveMenu(std::string& s) {
    const std::string ask = "\"SaveOptionsMenu\"", other = "\"SaveAskMenu\"";
    size_t at = s.find("<Window Name=" + ask);
    if (at == s.npos || s.find("ContinueWithoutSavingConfirmation") == s.npos || !Opt(O_AUTOSAVE)) return false;
    if (s.find("SC_SaveErrorProfileMenu2") == s.npos) {
        Log("autosave: the save menu looks different, the game asks as before");
        return false;
    }
    for (size_t p = 0; (p = s.find(ask, p)) != s.npos; p += other.size()) s.replace(p, ask.size(), other);
    // "Cancel" went back to that window; now it has never been open, so it is opened (run as8: nothing happened)
    const std::string back = "Window=" + other + " RollBack=\"True\"";
    for (size_t p = 0; (p = s.find(back, p)) != s.npos;) s.replace(p, back.size(), "Window=" + other);
    u8* link = GameData() + 0xA58;
    int last = *(int*)(link + *(u32*)(link + 0x5C0C) * 0x16F0 + 0x68);  // the mission just finished; 12: Requiem
    g_autoList = !Ini("savenext", 0) && last != 12;
    const std::string to = g_autoList ? "hitmanbloodmoney" : "NextScene";
    s.insert(at, "<Window Name=" + ask +
                     " Template=\"SaveLoadDialog\" PopOnBack=\"False\"><GuiElement Type=\"SaveProfile\" Scene=\"" + to +
                     "\" "
                     "ReplayScene=\"hitmanbloodmoney\" MSL_Scene=\"hitmanbloodmoney\" Template=\"SaveLoadDialogTopLeftPos\" "
                     "ActionMessage=\"SaveLoad/SavingProfile\" CompleteMessage=\"MemoryCard/14\" "
                     "SaveErrorMenu=\"SC_SaveErrorProfileMenu2\" /></Window>\n");
    g_autoSaves = true;
    Log("autosave: the game saves by itself after this mission (%d), then %s", last, to.c_str());
    return true;
}

// PC 0x675600 (guide: IHM3SaveInterface::SaveProfile): writes the whole profile; 2: could not be written
typedef int(__fastcall* SaveProfile_t)(void*, void*, bool);
static SaveProfile_t oSaveProfile;

static bool ProfileFile(void* t, char* folder, char* file, int size) {
    char* dir = 0;
    ((void(__fastcall*)(void*, void*, char**))0x674D70)(t, 0, &dir);  // the profile's folder, as the game writes it
    if (!dir) return false;
    sprintf_s(folder, size, "%s%s", dir, *dir && dir[strlen(dir) - 1] == '\\' ? "" : "\\");
    ((void(__cdecl*)(void*))0x4465E0)(dir);
    char all[MAX_PATH];
    WIN32_FIND_DATAA f;
    sprintf_s(all, "%s*.pro", folder);
    HANDLE h = FindFirstFileA(all, &f);
    if (h == INVALID_HANDLE_VALUE) return false;
    FindClose(h);
    sprintf_s(file, size, "%s%s", folder, f.cFileName);
    return true;
}

static void KeepProfiles(const char* folder, const char* file) {
    char a[MAX_PATH], b[MAX_PATH];
    for (int k = 3; k > 1; k--) {
        sprintf_s(a, "%sProfile.bak%d", folder, k - 1);
        sprintf_s(b, "%sProfile.bak%d", folder, k);
        MoveFileExA(a, b, MOVEFILE_REPLACE_EXISTING);
    }
    sprintf_s(b, "%sProfile.bak1", folder);
    Log("autosave: the profile before it is kept as Profile.bak1: %d", CopyFileA(file, b, FALSE));
}

// The game says "Save Successful" without looking: in run as2 nothing had been written (the file was in use for a moment, it
// seems).
// So the file is read again and compared with what should be in it.
static bool ProfileWritten(void* t, const char* file) {
    static u8 is[0x5E90];
    const u8* want = *(u8**)((u8*)t + 0x20);
    DWORD n = 0;
    HANDLE h = CreateFileA(file, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = ReadFile(h, is, sizeof is, &n, 0) && n == sizeof is && !memcmp(is, want, n);
    CloseHandle(h);
    return ok;
}

static int SaveHonest(void* t, void* e, bool check) {
    char folder[MAX_PATH], file[MAX_PATH];
    if (check || !ProfileFile(t, folder, file, MAX_PATH)) return oSaveProfile(t, e, check);
    bool mine = g_autoSaves;
    g_autoSaves = false;
    if (mine) KeepProfiles(folder, file);
    static int block = Ini("savefail", 0);  // test: the file is in use the first times
    int r = 2, tries = 0;
    bool ok = false;
    while (!ok && tries < 8) {
        if (tries++) Sleep(150);
        HANDLE mark = block-- > 0 ? CreateFileA(file, GENERIC_READ, 0, 0, OPEN_EXISTING, 0, 0) : INVALID_HANDLE_VALUE;
        // the game falls over when it cannot open the file (run as5): so is it free?
        HANDLE h = CreateFileA(file, GENERIC_WRITE, 0, 0, OPEN_EXISTING, 0, 0);
        bool free_ = h != INVALID_HANDLE_VALUE;
        DWORD why = free_ ? 0 : GetLastError();
        if (free_) CloseHandle(h), r = oSaveProfile(t, e, check);
        if (mark != INVALID_HANDLE_VALUE) CloseHandle(mark);
        ok = free_ && r != 2 && ProfileWritten(t, file);
        if (!ok) Log("profile: attempt %d did not reach the file (free %d, %lu, answer %d)", tries, free_, why, r);
    }
    Log("profile: %s%s", ok ? "saved and compared" : "could not be written, the game says so", mine ? ", by itself" : "");
    if (ok && mine && g_autoList) OpenMissionList();
    return ok ? r : 2;
}

// what comes from cheats is left out of the file (cheats.h)
static int __fastcall hSaveProfile(void* t, void* e, bool check) {
    u8* profile = check ? 0 : *(u8**)((u8*)t + 0x20);
    char folder[MAX_PATH], file[MAX_PATH], before[MAX_PATH];
    if (profile && CheatAny() && ProfileFile(t, folder, file, MAX_PATH)) {  // as it was before the first cheat, once
        sprintf_s(before, "%sProfile.beforecheats", folder);
        if (CopyFileA(file, before, TRUE)) Log("cheats: the profile before them is kept as Profile.beforecheats");
    }
    bool any = profile && CheatsOff(profile);
    if (profile) PlusSave();
    int r = SaveHonest(t, e, check);
    if (any) CheatsBack(profile);
    return r;
}

// The newspaper goes on as soon as "Continue" is held (guide: ZStatisticsTest::FrameUpdate; PC 0x65E1B3). The press that ended
// the page before it still counted in its first frame, so nobody ever saw it (owner, 27 December; every run since as1: shown
// for 0 frames). Now the button has to be let go once, and the newspaper stays for a second at least.
static bool __fastcall hNewsGo(void* action, void* e) {
    static LONG of = -1;
    static DWORD at;
    static bool let;
    bool down = ((bool(__fastcall*)(void*, void*))0x44B020)(action, 0);
    if (of != g_changes)
        of = g_changes, at = GetTickCount(), let = g_newsClick = false,
        Log("newspaper: open, 'Continue' is %s", down ? "still held" : "free");
    if (!down) let = true;
    if ((!g_newsClick && (!down || !let)) || GetTickCount() - at < 1000) return false;
    Log("newspaper: on after %lu ms%s", GetTickCount() - at, g_newsClick ? ", clicked" : "");
    g_newsClick = false;
    return true;
}

static SaveProfile_t oLoadProfile, oNewProfile;  // guide: IHM3SaveInterface::LoadProfile, CreateNewProfile; true only asks

static int __fastcall hLoadProfile(void* t, void* e, bool check) {
    const int r = oLoadProfile(t, e, check);
    if (!check) PlusForget(), g_pay.wait = g_pay.shown = false, Log("profile: loaded, our upgrades are read again");
    return r;
}

static int __fastcall hNewProfile(void* t, void* e, bool check) {
    if (!check) PacksNew();  // its name is in the profile's head already (0x675419)
    return oNewProfile(t, e, check);
}

// "Save game" first looks the profile up in a list that is read from the disk once for each level's menu. Not found, the game
// opens a page only the consoles have, and stands still at "Checking Memory Card" (run sv4, in a run of the Randomiser). The list
// is read again then (guide: ZSaveCheck::InitCheck, ZHM3SaveBase::GetProfileInfo; PC table 0x7A188C, slots 34 and 15 (17 is
// SaveGame itself!)).
typedef void*(__fastcall* ProfileInfo_t)(u8*, void*, const char*);
static ProfileInfo_t oProfileInfo;

static void* __fastcall hProfileInfo(u8* t, void* e, const char* name) {
    void* is = oProfileInfo(t, e, name);
    if (is) return is;
    const u32 had = *(u32*)(t + 0xC) - *(u32*)(t + 8);
    const int r = (*(int(__fastcall***)(void*, void*, bool))t)[15](t, 0, false);
    is = oProfileInfo(t, e, name);
    Log("profile: not in the list of %lu bytes, read again (%d): %lu bytes, %s", had, r, *(u32*)(t + 0xC) - *(u32*)(t + 8),
        is ? "found" : "still not there");
    return is;
}

static void AutoSaveHook() {
    if (!PatchCall(0x65E1B3, 0x44B020, (void*)hNewsGo)) Log("newspaper: code differs");
    void** s = (void**)0x7A18C0;
    if ((u32)*s == 0x675600)
        oSaveProfile = (SaveProfile_t)PatchSlot(s, hSaveProfile);
    else
        Log("autosave: the profile is written in another way");
    if ((u32)s[21] == 0x6737D0 && (u32)s[2] == 0x675750)
        oProfileInfo = (ProfileInfo_t)PatchSlot(s + 21, (void*)hProfileInfo);
    else
        Log("profile: looked up in another way");
    if ((u32)s[-1] == 0x675550 && (u32)s[-2] == 0x6753E0) {
        oLoadProfile = (SaveProfile_t)PatchSlot(s - 1, hLoadProfile);
        oNewProfile = (SaveProfile_t)PatchSlot(s - 2, hNewProfile);
    } else
        Log("profile: loaded or made in another way");
}
