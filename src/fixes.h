// Faults of the original game that can be put right (wish of the owner, 26 December): Options > Enhancements > Game fixes. Only
// what is plainly not what its authors meant, each one checked in the PC program. They count for one player as well.

// 47 falls through the floor. Climbing switches his collision off and on again with a counter (guide: ZPlayer::DisableCollision,
// EnableCollision; PC 0x526F90 and 0x526FA0: +0x748 how often off, +0x745 on). A window climbed only half way takes one off that
// was never put on (guide: ZHM3MovementClimbThroughWindow::RemoveControl). The counter is at -1 then, the next climb ends at -1
// again and not at 0: the collision stays off for good. Found by the makers of the mod Requiem; the reason was read in the
// guide.
static void(__fastcall* oCollisionOn)(u8*, void*);

static void __fastcall hCollisionOn(u8* t, void* e) {
    int& off = *(int*)(t + 0x748);
    if (off > 0 || !Opt(O_FIXFLOOR)) {
        oCollisionOn(t, e);
        return;
    }
    static int said;
    if (said++ < 20) Log("fix: collision of player %d was to be switched on once too often (%d)", IndexOf(t), off);
    off = 0;
    t[0x745] = 1;
}

// The best lock pick does nothing for whoever has bought the cheaper one before: a door asks for the cheaper one first (guide:
// CDoorBase::RequestPickLock; PC 0x5B58D5: bit 0x4 takes a quarter off the time, only without it bit 0x100 takes half), and
// buying never takes a bit away. So the door is told of the better one only.
static bool __fastcall hLockPick(void* t, void* e, int type, u32* item) {
    bool r = ((bool(__fastcall*)(void*, void*, int, u32*))0x6AF8F0)(t, 0, type, item);
    if (r && item[2] & 0x100 && Opt(O_FIXPICK)) item[2] &= ~4u;
    return r;
}

static void FixHook() {
    static const u8 on[] = { 0xFF, 0x89, 0x48, 0x07, 0, 0 };
    bool a = Detour(0x526FA0, on, 6, (void*)hCollisionOn, (void**)&oCollisionOn),
         b = PatchCall(0x5B58C6, 0x6AF8F0, (void*)hLockPick);
    Log("fixes of the game: floor %s, lock pick %s", a ? "yes" : "NO", b ? "yes" : "NO");
}
