// Changing the program in memory: a call, the start of a function.

static bool Detour(u32 at, const u8* want, int n, void* to, void** old) {  // whole instructions without relative jumps only
    u8* f = (u8*)at;
    if (memcmp(f, want, n)) return false;
    u8* tr = (u8*)VirtualAlloc(0, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(tr, f, n);
    tr[n] = 0xE9;
    *(u32*)(tr + n + 1) = (u32)f + n - (u32)(tr + n + 5);
    *old = tr;
    DWORD o;
    VirtualProtect(f, n, PAGE_EXECUTE_READWRITE, &o);
    f[0] = 0xE9;
    *(u32*)(f + 1) = (u32)to - at - 5;
    memset(f + 5, 0x90, n - 5);
    VirtualProtect(f, n, o, &o);
    FlushInstructionCache(GetCurrentProcess(), f, n);
    return true;
}

// One of the game's own checks ("this cannot happen", int3) is taken out where the mod takes care of the case it warns of.
static void NoCheck(u32 at) {
    u8* c = (u8*)at;
    if (*c != 0xCC) return Log("no check of the game at %x", at);
    DWORD o;
    VirtualProtect(c, 1, PAGE_EXECUTE_READWRITE, &o);
    *c = 0x90;
    VirtualProtect(c, 1, o, &o);
    FlushInstructionCache(GetCurrentProcess(), c, 1);
}

static bool PatchCall(u32 at, u32 want, void* to) {
    u8* c = (u8*)at;
    if (c[0] != 0xE8 || *(int*)(c + 1) + at + 5 != want) return false;
    DWORD o;
    VirtualProtect(c, 5, PAGE_EXECUTE_READWRITE, &o);
    *(int*)(c + 1) = (int)to - (int)(at + 5);
    VirtualProtect(c, 5, o, &o);
    FlushInstructionCache(GetCurrentProcess(), c, 5);
    return true;
}
