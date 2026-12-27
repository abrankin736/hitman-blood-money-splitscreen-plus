// The long wait before the first picture (report 120: 34 s on the owner's PC). While it sets up its sound the original counts how
// many channels Windows gives it (0x4D3B60): it makes up to 64 of them one after the other (0x4D2C00, called at 0x4D3C6A) and
// throws them all away again. Windows can take 0.3 s for each. The number is written to 0x960E3C and never read by anybody, so
// one
// is enough. soundcount=1 (test): as the original does it.
typedef u8*(__fastcall* Channel_t)(u8*, void*);

static u8* __fastcall hCountChannel(u8* t, void* e) {
    static int n;
    static DWORD from;
    if (!n++) from = GetTickCount();
    if (n > 1 && !Ini("soundcount", 0)) {
        Log("sound: one channel tried in %lu ms, the other 63 left out", GetTickCount() - from);
        return 0;
    }
    u8* c = ((Channel_t)0x4D2C00)(t, 0);
    if (n == 64) Log("sound: 64 channels counted in %lu ms", GetTickCount() - from);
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
    if (!oMakeChannel || !PatchCall(0x4D3C6A, 0x4D2C00, (void*)hCountChannel)) Log("sound: code differs, slow start");
}
