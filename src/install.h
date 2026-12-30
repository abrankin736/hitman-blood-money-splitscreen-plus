// The start: checks the game's build, sets the hooks.

// ini sample=ms: where the main thread is, every so many ms until the first level loads (or for sample2 ms afterwards)
static DWORD WINAPI Sampler(void*) {
    HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, g_mainThread);
    int ms = Ini("sample", 0);
    static u32 st[3000];
    char b[400];
    while (!g_loading) {
        Sleep(ms);
        CONTEXT c = {};
        c.ContextFlags = CONTEXT_CONTROL;
        if (SuspendThread(t) == (DWORD)-1) break;
        GetThreadContext(t, &c);
        int n = 0;
        __try {
            for (; n < 3000; n++) st[n] = ((u32*)c.Esp)[n];
        } __except (1) {}
        ResumeThread(t);
        int k = sprintf_s(b, "at %lx, called from", c.Eip);
        for (int i = 0, f = 0; i < n && f < 14; i++) {
            u32 v = st[i];
            if (v < 0x401010 || v >= 0x750000) continue;
            u8* p = (u8*)v;
            if (p[-5] == 0xE8 || (p[-2] == 0xFF && (p[-1] & 0xF8) == 0xD0) || (p[-3] == 0xFF && (p[-2] & 0xF8) == 0x50) ||
                (p[-6] == 0xFF && (p[-5] == 0x15 || (p[-5] & 0xF8) == 0x90))) {
                k += sprintf_s(b + k, sizeof b - k, " %lx", v);
                f++;
            }
        }
        Log("sample: %s", b);
    }
    return 0;
}

static void Install() {
    static bool done;
    if (done) return;
    done = true;
    if (!OnlyCopy()) return;
    g_t0 = GetTickCount();
    if (g_caught >= 0) Log("loaded as %s", g_ownName);
    if (!Readable(BUILD, 32) || strncmp(BUILD, "blood-build3-20060601-26089", 27)) {
        Log("unknown game build, standing down");
        return;
    }
    if ((u32)*VT_DrawFrame != 0x4B0030 || (u32)*VT_SetViewport != 0x488B00) {
        Log("unexpected function tables %p %p, standing down", *VT_DrawFrame, *VT_SetViewport);
        return;
    }
    OptLoad();
    g_mode = Ini("mode", 1);
    g_shotMs = Ini("shotMs", 0);
    g_shotFrom = GetTickCount() + Ini("shotfrom", 0) * 1000;
    g_logFrames = Ini("detail", 0);
    g_ab = Ini("ab", 0);
    g_spawnAt = SpawnAfter();
    g_want = max(1, min(MAXP, OptNum(O_PLAYERS)));
    for (auto& p : P) p.seen[0] = p.seen[1] = 99;
    AddVectoredExceptionHandler(1, Recorder);
    g_yaw = Ini("yaw", 0) * 0.0174533f;
    Log("build ok, mode %d, %d players wanted", g_mode, g_want);
    MenuHooks();
    SoundStartHook();
    WackyHook();
    FixHook();
    QuickHook();
    TurnHook();
    UpgradesHook();
    MusicHook();
    AmbientHook();
    TenseHook();
    ProfileStart();
    HeapHook();
    CrashStart();
    UpdateStart();
    if (Ini("sample", 0)) CloseHandle(CreateThread(0, 0, Sampler, 0, 0, 0));
    if (!HookGetXf()) {
        Log("camera helper differs, standing down");
        return;
    }
    if ((u32)*VT_RenderFrame != 0x468AC0) {
        Log("frame function differs, standing down");
        return;
    }
    if (Ini("sync", 1) && !PatchCall(0x4B5951, 0x4B4110, hPasses)) Log("shadow pass call not found");
    if (!PatchCall(0x470677, 0x46E0B0, hBend) || !PatchCall(0x4B13FF, 0x46E0B0, hBend) ||
        !PatchCall(0x475983, 0x46EEB0, hAnimDone) || !PatchCall(0x4761FE, 0x475F90, hAnimate))
        Log("first person bone calls not found: function differs");
    g_slot0 = Ini("slot0", 1);
    g_compare = Ini("compare", 0);
    g_who = Ini("who", 0);
    g_askAll = Ini("askall", 0) != 0;
    g_viewPics = Ini("viewpics", g_compare);
    g_bot = Ini("bot", 0);
    if (!HookInput()) Log("input functions differ, input left alone");
    oRenderFrame = (RenderFrame_t)PatchSlot(VT_RenderFrame, hRenderFrame);
    if (Ini("hidelog", 0)) {
        oHide = (Hide_t)PatchSlot((void**)(VT_HITMAN + 0xE8), hHide);
        PatchCall(0x4B1A04, 0x476840, hParts);
        oLevel = (Level_t)PatchSlot((void**)(0x7651FC + 0x3C), hLevel);
    }
    {
        void** f = (void**)(VT_HITMAN + 0x540);
        if ((u32)*f == 0x5F1030)
            oFirst = (First_t)PatchSlot(f, hFirst);
        else
            Log("first person question differs");
    }
    {
        void** c = (void**)(0x764F14 + 0xB8);
        if ((u32)*c == 0x475DA0)
            oCleanup = (Void1_t)PatchSlot(c, hCleanup);
        else
            Log("record clean-up function differs");
    }
    if (*(u32*)0x79074C == 0x60DF70 && *(u32*)0x790750 == 0x605DE0) {
        oShove = (Shove_t)PatchSlot((void**)0x79074C, hShove);
        oShoveCall = (Shove_t)PatchSlot((void**)0x790750, hShoveCall);
    } else
        Log("shove table differs");
    if (*(u32*)0x78D190 == 0x4E3830)
        oPlanes = (Planes_t)PatchSlot((void**)0x78D190, hPlanes);
    else
        Log("camera table differs");
    oSetViewport = (SetViewport_t)PatchSlot(VT_SetViewport, hSetViewport);
    oDrawFrame = (DrawFrame_t)PatchSlot(VT_DrawFrame, hDrawFrame);
}

extern "C" HRESULT WINAPI Proxy_DirectInput8Create(HINSTANCE h, DWORD v, REFIID r, void** o, IUnknown* u) {
    static InputCreate_t f;
    if (!f) f = (InputCreate_t)WindowsOwn("DirectInput8Create");
    Install();
    return f(h, v, r, o, u);
}
