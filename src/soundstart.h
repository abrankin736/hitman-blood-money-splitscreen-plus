// The long wait before the first picture (report 120: 34 s on the owner's PC). While it sets up its sound the original counts how
// many channels Windows gives it (0x4D3B60): it makes up to 64 of them one after the other (0x4D2C00, called at 0x4D3C6A) and
// throws them all away again. Windows can take 0.3 s for each. Here one is tried, and if it works the count is 64: the channels
// are
// mixed by the program, not by the sound card, so there is no smaller limit. The count matters: it stands in the record of the
// sound device (0x960D78, +0xC4) and the game makes that many voices, less 4 (0x4D758C). soundcount=1 (test): as the original.
typedef u8*(__fastcall* Channel_t)(u8*, void*);
static const int ALL_CHANNELS = 64;
static int g_tried;  // the original's own count goes here instead (0x4D3C82)

static u8* __fastcall hCountChannel(u8* t, void* e) {
    static int n;
    static DWORD from;
    int& count = *(int*)0x960E3C;
    if (!n++) from = GetTickCount();
    if (n > 1 && !Ini("soundcount", 0)) {
        Log("sound: one channel tried in %lu ms, counted as %d", GetTickCount() - from, count);
        return 0;
    }
    u8* c = ((Channel_t)0x4D2C00)(t, 0);
    if (n == 1) count = c ? ALL_CHANNELS : 0;
    if (Ini("soundcount", 0)) {
        count = c ? n : n - 1;
        if (!c || n == ALL_CHANNELS) Log("sound: %d channels counted in %lu ms", count, GetTickCount() - from);
    }
    return c;
}

// one channel is made (slot 2 of 0x76666C): those that keep the game waiting are noted
typedef u32(__fastcall* MakeChannel_t)(u8*, void*, void*, u32);
static MakeChannel_t oMakeChannel;

static u32 __fastcall hMakeChannel(u8* t, void* e, void* format, u32 kind) {
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    const u32 r = oMakeChannel(t, 0, format, kind);
    QueryPerformanceCounter(&b);
    const float ms = (b.QuadPart - a.QuadPart) * 1000.0f / f.QuadPart;
    static int n, slow;
    static float all;
    n++, all += ms;
    if (ms > 30 && slow++ < 40) Log("sound: a new channel took %.0f ms (%d so far, %.0f ms in all)", ms, n, all);
    return r;
}

static void SoundStartHook() {
    void** s = (void**)0x766674;
    if ((u32)*s == 0x4D2940) oMakeChannel = (MakeChannel_t)PatchSlot(s, hMakeChannel);
    if (*(u32*)0x4D3C84 != 0x960E3C || !oMakeChannel || !PatchCall(0x4D3C6A, 0x4D2C00, (void*)hCountChannel)) {
        Log("sound: code differs, slow start");
        return;
    }
    DWORD o;
    VirtualProtect((void*)0x4D3C84, 4, PAGE_EXECUTE_READWRITE, &o);
    *(u32*)0x4D3C84 = (u32)&g_tried;
    VirtualProtect((void*)0x4D3C84, 4, o, &o);
}
