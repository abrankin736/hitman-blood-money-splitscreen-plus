// Blood marks (guide: ZProjectMarks and its children, engine/geomsbase/zprojectmarks.cpp; the marks themselves: ZGeometryDecal).
// Tables: splashes 0x76CE14, pools 0x76D00C, trails 0x76CC04; slot 0x15C every frame, 0x1E4 RemoveMark.
//  this: +0x10 how many never fade (16 splashes, 24 pools), +0x14 room (32), +0x20 seconds until one of the others fades (300),
//      +0x3C/+0x40 next to be written / oldest. With 32 of a kind there the oldest goes at once (0x4F4390 calls RemoveMark, back
//      at 0x4F43D7): four players in a fight fill that in half a minute (run war5).
// Option "More blood marks": then the oldest is only let go of by the list and stays where it is, as long as the store for all
// marks (bullet holes too; PC: 128 of them, 256 pieces on walls, draw base +0x12C) has room left for what is new. After that ours
// go first, the oldest before the others.
// The draw base: table slots 0x50 add, 0x58 remove. bloodlog=1: how many there are.
typedef void(__fastcall* Marks_t)(u8*, void*);
static Marks_t oSplatFrame, oPoolFrame;
typedef void(__fastcall* Unmark_t)(void*, void*, u32);
static Unmark_t oUnmark[3], oDrawUnmark;
static bool g_bloodKeep;
static u32 g_bloodOld[128];
static int g_bloodN;

static u8* BloodDraw() { return ((u8 * (__cdecl*)())0x4682D0)(); }

static int BloodMarks(u8* d) { return *(unsigned short*)(d + 0x12C + 0x5E0C); }

static int BloodPieces(u8* d) { return *(unsigned short*)(d + 0x12C + 0x7E10); }

static void __fastcall hDrawUnmark(void* d, void* e, u32 mark) {
    if (g_bloodKeep && mark && g_bloodN < 128) {
        g_bloodOld[g_bloodN++] = mark;
        return;
    }
    oDrawUnmark(d, e, mark);
}

static void BloodDrop(int n) {
    n = min(n, g_bloodN);
    u8* d = n ? BloodDraw() : 0;
    for (int k = 0; k < n; k++) oDrawUnmark(d, 0, g_bloodOld[k]);
    memmove(g_bloodOld, g_bloodOld + n, (g_bloodN - n) * 4);
    g_bloodN -= n;
}

static void BloodForget() {
    if (g_bloodN) Log("blood: %d older marks let go", g_bloodN);
    BloodDrop(g_bloodN);
}

template<int K> static void __fastcall hUnmark(void* t, void* e, u32 index) {
    bool full = (u32)_ReturnAddress() == 0x4F43D7 && Opt(O_BLOOD);
    if (full && !oDrawUnmark) {
        void** v = *(void***)BloodDraw();
        if ((u32)v[0x58 / 4] == 0x473920) oDrawUnmark = (Unmark_t)PatchSlot(v + 0x58 / 4, hDrawUnmark);
    }
    g_bloodKeep = full && oDrawUnmark;
    oUnmark[K](t, e, index);
    g_bloodKeep = false;
}

static void BloodTell(u8* t, const char* what) {
    static int on = Ini("bloodlog", 0);
    if (!on) return;
    static u8* seen[8];
    static DWORD at[8];
    int k = 0;
    while (k < 7 && seen[k] && seen[k] != t) k++;
    if (seen[k] == t && GetTickCount() - at[k] < 5000) return;
    seen[k] = t;
    at[k] = GetTickCount();
    u8* d = BloodDraw();
    Log("blood %s: stay %u, room %u, written %u, oldest %u; %d older ones kept; all marks %d of 128, pieces %d of 256", what,
        *(u32*)(t + 0x10), *(u32*)(t + 0x14), *(u32*)(t + 0x3C), *(u32*)(t + 0x40), g_bloodN, BloodMarks(d), BloodPieces(d));
}

static void BloodFrame(u8* t, u32 usual) {
    u32& stay = *(u32*)(t + 0x10);
    if (stay == usual || stay == 31) stay = Opt(O_BLOOD) ? 31 : usual;
    if (!g_bloodN) return;
    u8* d = BloodDraw();
    if (!Opt(O_BLOOD))
        BloodDrop(g_bloodN);
    else if (BloodMarks(d) > 104 || BloodPieces(d) > 208)
        BloodDrop(2);
}

static void __fastcall hSplatFrame(u8* t, void* e) {
    BloodFrame(t, 16);
    oSplatFrame(t, e);
    BloodTell(t, "splashes");
}

// Every fourth splash on a wall runs down: 0x4F4630 (guide: ZBloodSplatters::CallBack) pulls its picture longer in every frame. A
// splash that lies on several things (wall and door frame) has a piece on each, and the original takes the next smaller step
// already for the next piece: the pieces grow by different amounts
// and no longer fit together, a hard edge. Here all pieces of a splash take the same step (off: bloodrun=0). data: +0 how many
// pieces, +4 the pieces, 12 bytes each; how much is left to run: this +0xE4.
typedef void(__fastcall* Run_t)(u8*, void*, u32*, u32);
static Run_t oRun;

static void __fastcall hRun(u8* t, void* e, u32* data, u32 index) {
    static int on = Ini("bloodrun", 1);
    u32 n = data[0], first = data[1];
    if (!on || n < 2 || n > 8 || index > 31) {
        oRun(t, e, data, index);
        return;
    }
    float &left = *(float*)(t + 0xE4 + index * 4), before = left, after = left;
    for (u32 k = 0; k < n; k++) {
        if (!*(u32*)(first + k * 12 + 8)) continue;
        left = before;
        data[0] = 1;
        data[1] = first + k * 12;
        oRun(t, e, data, index);
        after = left;
    }
    left = after;
    data[0] = n;
    data[1] = first;
}

static void __fastcall hPoolFrame(u8* t, void* e) {
    BloodFrame(t, 24);
    oPoolFrame(t, e);
    BloodTell(t, "pools");
}

// The trail of blood behind a body that is dragged (guide: ZTrailControl; one for the level, game data +0x6A28): five trails of
// five drops. Each 47 counts his own five, but the place in the trail is one for all, and the game lets it reach 5 (guide:
// NextElement; PC 0x5DBE10). Two players dragging at once
// then wrote behind the trail; behind the last one lies no drop but something else, which was used as one: a crash (0x5DBE78), on
// every fifth body. Now it ends at the fifth drop (4). trailend=0: as before.
static void TrailEnd() {
    u8* c = (u8*)0x5DBE16;
    if (!Ini("trailend", 1)) return;
    bool ok = c[0] == 0x83 && c[1] == 0xF8 && c[2] == 5;
    if (ok) {
        DWORD o;
        VirtualProtect(c, 3, PAGE_EXECUTE_READWRITE, &o);
        c[2] = 4;
        VirtualProtect(c, 3, o, &o);
        FlushInstructionCache(GetCurrentProcess(), c, 3);
    }
    Log("blood trail: ends at its fifth drop: %s", ok ? "yes" : "NO");
}

static void BloodHook() {
    TrailEnd();
    void **a = (void**)0x76CE14, **b = (void**)0x76D00C, **c = (void**)0x76CC04;
    if ((u32)a[0x15C / 4] != 0x4F6090 || (u32)b[0x15C / 4] != 0x4F6380 || (u32)a[0x1E4 / 4] != 0x4F4F40 ||
        (u32)b[0x1E4 / 4] != 0x4F4FB0 || (u32)c[0x1E4 / 4] != 0x4F4A70) {
        Log("blood: the program looks different");
        return;
    }
    oSplatFrame = (Marks_t)PatchSlot(a + 0x15C / 4, hSplatFrame);
    oPoolFrame = (Marks_t)PatchSlot(b + 0x15C / 4, hPoolFrame);
    if ((u32)a[0x1DC / 4] == 0x4F4630) oRun = (Run_t)PatchSlot(a + 0x1DC / 4, hRun);
    oUnmark[0] = (Unmark_t)PatchSlot(a + 0x1E4 / 4, hUnmark<0>);
    oUnmark[1] = (Unmark_t)PatchSlot(b + 0x1E4 / 4, hUnmark<1>);
    oUnmark[2] = (Unmark_t)PatchSlot(c + 0x1E4 / 4, hUnmark<2>);
}

// "Sharp distant surfaces": floors and walls seen at a flat angle. The PC version can do it (settings file: MaxAnisotropy, read
// at 0x48B10C into 0x7F5F34, which every surface looks at when it is drawn, 0x4964AB), but it stands at 1 = off and no menu shows
// it. The same number is set here; what the settings file says is never lowered.
static void SharpFrame() {
    static u32 own;
    u32& n = *(u32*)0x7F5F34;
    if (!own) {
        if (!n || n > 16) return;
        own = n;
        Log("surfaces: sharpness %lu in the game's own settings", own);
    }
    static u32 most;
    IDirect3DDevice9* d = most ? 0 : Device();
    if (d) {
        D3DCAPS9 c;
        if (SUCCEEDED(d->GetDeviceCaps(&c)))
            most = max(1u, min(16u, c.MaxAnisotropy));
        else
            most = 1;
        Log("surfaces: this graphics card can do %lu", most);
    }
    u32 want = Opt(O_SHARP) && most ? max(own, most) : own;
    if (n != want) {
        n = want;
        Log("surfaces: sharpness %lu", want);
    }
}
