// Controls and menus of a player are locked and freed together (guide: ZHitman3::DisableControls, EnableControls; PC 0x5EEEC0,
// 0x5EEEF0): the lock is counted in the 47, but "menus off" goes to the one interface there is (0x670C80, 0x670CA0: ZGui +0x4D,
// the
// small menus +0x4B). Scripts run with the player they are about as the current 47 (About), and then the interface of somebody
// else is loaded, mostly player 1's: he could not use doors, things, people, inventory and weapons while another one was in a
// scene, and whoever was loaded at the end was freed instead (report 88, Amendment XXV). Now both go to the 47 they are called
// for. lockown=0: as before.
typedef void(__fastcall* LockIt_t)(void*, void*, u32);
static LockIt_t oLockIt;
static Void1_t oFreeIt;

static bool Fit(int i);  // dying.h

static int LockOther(void* p) {
    static int on = Ini("lockown", 1);
    int i = on && g_n > 1 ? IndexOf(p) : 0;
    if (!i || (g_camOf == i && g_uiOf == i)) return 0;
    static int said;
    if (said++ < 100) Log("controls of player %d in the turn of %d (menus of %d)", i, g_player, g_uiOf);
    return i;
}

static void __fastcall hLockIt(void* p, void* e, u32 but) {
    if (int i = LockOther(p))
        AsPlayer(i, [&] { oLockIt(p, 0, but); });
    else
        oLockIt(p, 0, but);
}

static void __fastcall hFreeIt(void* p, void* e) {
    if (int i = LockOther(p))
        AsPlayer(i, [&] { oFreeIt(p, 0); });
    else
        oFreeIt(p, 0);
}

// Whether a player's menus are off although his controls are free, noted in his turn of the interface (gui.h). Only looking
// through something explains that (camera modes other than 1 and 2). After three seconds he gets them back. lockcheck=0: off.
static void LockNote(int i, u8* gui) {
    static struct {
        int is;
        DWORD since;
    } n[MAXP + 1];

    static int on = Ini("lockcheck", 1);
    u8* p = P[i].geom;
    int count = *(int*)(p + 0x5A0), is = count * 4 | (gui[0x4D] ? 2 : 0) | (gui[0x4E] ? 1 : 0);
    DWORD now = GetTickCount();
    if (is != n[i].is) {
        n[i] = { is, now };
        static int said;
        if (said++ < 400)
            Log("player %d: controls locked %d times, menus %s, inventory %s", i, count, is & 2 ? "off" : "on",
                is & 1 ? "off" : "on");
    }
    if (!on || count || !(is & 2) || now - n[i].since < 3000 || !g_cam || !Fit(i)) return;
    int look = i == g_camOf ? *(int*)(g_cam + 0xD0) : 0;
    if (look != 1 && look != 2) return;
    Log("player %d: his menus stayed off, on again", i);
    ((void(__fastcall*)(void*, void*))0x670CA0)(gui, 0);
    n[i].since = now;
}

static void LocksHook() {
    if (*(u32*)(VT_HITMAN + 0x314) != 0x5EEEF0) {
        Log("locking the controls: the program looks different");
        return;
    }
    oLockIt = (LockIt_t)PatchSlot((void**)(VT_HITMAN + 0x650), hLockIt);
    oFreeIt = (Void1_t)PatchSlot((void**)(VT_HITMAN + 0x314), hFreeIt);
}
