// Small questions about people that many parts ask: dead or alive, everybody in the level, what a player carries.

// guide: ZActor::GetActorState
static float Health(u8* p);

static bool Dead_(u8* g) {
    if (int i = IndexOf(g)) return Health(P[i].geom) <= 0;
    return ((int(__fastcall*)(void*, void*))0x501EC0)(g, 0) == 0;
}

// everybody in the level who is not a player (guide: ZActor)
static int People(u8** o, int max) {
    u8* mgr = *(u8**)0x8B90C0;
    u32 top = *(u32*)(*(u8**)(mgr + 0xC) + 8);
    int n = 0;
    for (u32 k = 0; k < top && n < max; k++) {
        u8* b = ((u8 * (__fastcall*)(void*, void*, u32))0x462AD0)(mgr, 0, k + 1);
        if (!Readable(b, 0x64)) continue;
        u8* g = *(u8**)(b + 0x60);
        if (g && !((u32)g & 3) && Readable(g, 8) && *(u32*)g == 0x795334 && *(int*)(g + 0x900) >= 0 && *(int*)(g + 0x900) <= 6)
            o[n++] = g;
    }
    return n;
}

// the item of this type that a player has with him, or 0
static void* Carried(int i, int type) { return ((void*(__fastcall*)(void*, void*, int))0x6177A0)(P[i].geom + 0xB40, 0, type); }
