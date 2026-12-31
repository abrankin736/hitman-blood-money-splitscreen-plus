// All hooks for guards, input, display.

static void GuardHooks() {
    {
        static const u8 out[] = { 0x8B, 0x91, 0xE8, 0x04, 0x00, 0x00 };
        if (!Detour(0x654EF0, out, 6, (void*)hFightOut, (void**)&oFightOut)) Log("fight list: the program looks different");
    }
    static const u8 vis[] = { 0x8B, 0x44, 0x24, 0x04, 0x83, 0xEC, 0x0C };
    void **send = (void**)(0x795334 + 0x120), **upd = (void**)(0x795334 + 0x15C), **sch = (void**)0x77B2B0;
    g_memory = Ini("memory", 1) != 0;
    g_guardFix = Ini("guards", 1);
    if ((u32)*send != 0x4E6C50 || (u32)*upd != 0x63DA70 || (u32)*sch != 0x549A30 ||
        !Detour(0x52DA30, vis, 7, hVisible, (void**)&oVisible)) {
        g_guardFix = 0;
        Log("guard code differs, guards left alone");
        return;
    }
    static const u8 rd[] = { 0x56, 0x8B, 0xF1, 0x8B, 0x46, 0x04 }, ht[] = { 0x83, 0xEC, 0x5C, 0x53, 0x56 };
    if (!Detour(0x62DDE0, rd, 6, hRound, (void**)&oRound) || !Detour(0x63CE60, ht, 5, hHit, (void**)&oHit))
        Log("shot or hit function differs");
    oBlast = (Round_t)0x63E630;
    if (!PatchCall(0x63EA35, 0x63E630, hBlast)) Log("explosion code differs, their kills are nobody's");
    if (!PatchCall(0x60F153, 0x63E630, hMelee) || !PatchCall(0x60F2C0, 0x63E630, hMelee)) Log("close combat code differs");
    // "The one hit is an ordinary person": a player may be hit too (hMelee). Before the blow every mission is asked and says yes
    // without looking (0x501AA0); then the game only reads whether he sits and is awake; the special attack is for the nearest
    // enemy alone, and that is never a player.
    NoCheck(0x6153BB), NoCheck(0x60F14A);
    oSend = (Send_t)PatchSlot(send, hSend);
    oGuardUpdate = (Update_t)PatchSlot(upd, hGuardUpdate);
    oSched = (Sched_t)PatchSlot(sch, hSched);
    void** sm = (void**)(0x77B22C + 0x70);
    if ((u32)*sm == 0x549E50)
        oScriptMsg = (Command_t)PatchSlot(sm, hScriptMsg);
    else
        Log("script messages differ, left alone");
    static const u8 ins[] = { 0x8B, 0x0D, 0x3C, 0xF8, 0x81, 0x00 };
    void **cl = (void**)(0x7887CC + 0x6C), **gt = (void**)(0x78A074 + 0x15C), **gm = (void**)(0x78A074 + 0x164);
    if ((u32)*cl != 0x5BD0B0 || !Detour(0x5EBC00, ins, 6, hInspect<0>, (void**)&oInspect[0]) ||
        !Detour(0x5EBC50, ins, 6, hInspect<1>, (void**)&oInspect[1]) ||
        !Detour(0x5EBCA0, ins, 6, hInspect<2>, (void**)&oInspect[2]))
        Log("clothes code differs");
    else
        oCloth = (Void1_t)PatchSlot(cl, hCloth);
    if ((u32)*gt != 0x5CFD70 || (u32)*gm != 0x5CF8B0)
        Log("gate code differs");
    else {
        oGate = (Void1_t)PatchSlot(gt, hGate);
        oGateMsg = (Command_t)PatchSlot(gm, hGateMsg);
    }
    static const u8 p6[] = { 0x53, 0x56, 0x8B, 0x74, 0x24, 0x0C }, p5[] = { 0x53, 0x56, 0x57, 0x8B, 0xD9 };
    if (memcmp((void*)0x5CE1D0, p6, 6) || memcmp((void*)0x5CE310, p6, 6) || memcmp((void*)0x5CE390, p6, 6) ||
        memcmp((void*)0x5CE250, p5, 5))
        Log("gate notes differ, left alone");
    else {
        Detour(0x5CE1D0, p6, 6, hMay, (void**)&oMay);
        Detour(0x5CE310, p6, 6, hUnpass, (void**)&oUnpass);
        Detour(0x5CE390, p6, 6, hPass, (void**)&oPass);
        Detour(0x5CE250, p5, 5, hDeny, (void**)&oDeny);
    }
}

static void PartHook();
static void KeepHook();
static void EffectHook();

static bool HookInput() {
    static const u8 ax[] = { 0x51, 0x56, 0x57, 0x8B, 0xF9 },
                    bt[] = { 0x56, 0x57, 0x8B, 0xF9, 0x8B, 0x0D, 0xC4, 0xBA, 0x8A, 0x00 };
    void **slot = (void**)(VT_HITMAN + 0x15C), **cam = (void**)(0x78C99C + 0x6C);
    if ((u32)*slot != 0x6044B0 || (u32)*cam != 0x5DE990) return false;
    PadsInit();
    if (!Detour(0x44B0D0, ax, 5, hAxis, (void**)&oAxis) || !Detour(0x44B020, bt, 10, hButton, (void**)&oButton)) return false;
    void **sc = (void**)(0x75FD34 + 0x98), **cmd = (void**)(VT_HITMAN + 0x164), **hud = (void**)(0x79EFE4 + 0xE0);
    if ((u32)*sc == 0x45E320 && (u32)*cmd == 0x600760 && (u32)*hud == 0x661BB0) {
        oSceneChange = (Void1_t)PatchSlot(sc, hSceneChange);
        GuardHooks();
        ShakeHooks();
        PoolHook();
        BigHook();
        EventRamHook();
        MapMarkHook();
        KeepHook();
        EffectHook();
        DeadHook();
        RestHook();
        FilmHook();
        CutHook();
        MovieHook();
        LevelHook();
        CardHook();
        Audit26Hook();
        SuitsHook();
        PortHook();
        BundleHook();
        ClimbHook();
        SleepHook();
        ColourHook();
        FlowHook();
        LaserHook();
        MapHook();
        LiveHook();
        LocksHook();
        SaveHooks();
        StatsHooks();
        ResHook();
        EarsHook();
        SlowedHook();
        ZonesHook();
        TalkHook();
        LightsHook();
        PartHook();
        VbHook();
        ExitHook();
        BombHook();
        DisarmHook();
        ContractHooks();
        LeftHook();
        FellHook();
        EverybodyHook();
        DanceHook();
        BackupHook();
        BloodHook();
        RainHook();
        Any47Hook();
        FourHook();
        AutoSaveHook();
        NewsHook();
        CheatHook();
        RandHook();
        LikeHook();
        KindsHook();
        ObjHook();
        VoicesHook();
        NoisesHook();
        KitHook();
        oCommand = (Command_t)PatchSlot(cmd, hCommand);
        oHud = (Hud_t)PatchSlot(hud, hHud);
    } else
        Log("level change, message or display function differs");
    // ZDrawBufferSimple
    {
        void** v = (void**)0x7619AC;
        if ((u32)v[4] == 0x4751D0)
            oSprites = (Sprites_t)PatchSlot(v + 4, hSprites);
        else
            Log("draw buffer differs: interface not scaled");
    }
    GrainHook();
    LoadScreenHook();
    {
        static const u8 mo[] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8, 0x83, 0xEC, 0x7C };
        if (!Detour(0x551C80, mo, sizeof mo, hMouse, (void**)&oMouse)) Log("mouse pointer differs");
        MouseHook();
    }
    static const u8 dr[] = { 0x8B, 0x01, 0x33, 0xD2, 0x8A, 0x91, 0x83, 0, 0, 0 };
    static const u8 cp[] = { 0x83, 0xEC, 0x48, 0x53, 0x55, 0x56, 0x57 };
    if (!Detour(0x661140, cp, 7, hCompass, (void**)&oCompass)) Log("compass: the program looks different");
    InvHook();
    if (!Detour(0x54E6B0, dr, 10, hDraw, (void**)&oDraw)) Log("shared draw function differs");
    static const u8 si[] = { 0x64, 0xA1, 0, 0, 0, 0 };
    if (!Detour(0x66FB80, si, 6, hSetItem, (void**)&oSetItem)) Log("weapon box function differs");
    // cold missions: a supply of breath clouds that is too small for four stops the game's own check; one of them goes without
    // (guide: AllocBreathEmitter)
    {
        u8* c = (u8*)0x604A4D;
        static const u8 was[] = { 0x75, 0x01, 0xCC, 0x8B, 0xCE, 0xE8 };
        if (memcmp(c - 2, was, 6))
            Log("breath check differs");
        else {
            DWORD o;
            VirtualProtect(c, 1, PAGE_EXECUTE_READWRITE, &o);
            *c = 0x90;
            VirtualProtect(c, 1, o, &o);
            FlushInstructionCache(GetCurrentProcess(), c, 1);
        }
    }
    static const u8 rng[] = { 0x83, 0xEC, 0x08, 0x8B, 0x44, 0x24, 0x0C };
    if (1 && !Detour(0x52BDA0, rng, 7, hRange, (void**)&oRange)) Log("range check differs");
    void** mask = (void**)0x78D610;
    if ((u32)*mask == 0x5E2F20)
        oMaskUpdate = (MaskUpdate_t)PatchSlot(mask, hMaskUpdate);
    else
        Log("mask camera differs");
    {
        u8* c = (u8*)0x5E28BC;
        static const u8 was[] = { 0xFF, 0x92, 0x9C, 0, 0, 0 };
        if (memcmp(c, was, 6))
            Log("mask camera removal differs");
        else {
            DWORD o;
            VirtualProtect(c, 6, PAGE_EXECUTE_READWRITE, &o);
            c[0] = 0xE8;
            *(u32*)(c + 1) = (u32)hMaskOut - (u32)(c + 5);
            c[5] = 0x90;
            VirtualProtect(c, 6, o, &o);
            FlushInstructionCache(GetCurrentProcess(), c, 6);
        }
    }
    {
        void** m = (void**)0x79F8E4;
        if ((u32)m[0xB8 / 4] == 0x667C60 && (u32)m[0xBC / 4] == 0x6647E0 && (u32)m[0x6C / 4] == 0x6677A0) {
            oMapOpen = (Win_t)PatchSlot(m + 0xB8 / 4, hMapOpen);
            oMapDone = (Win_t)PatchSlot(m + 0xBC / 4, hMapDone);
            oMapFrame = (Void1_t)PatchSlot(m + 0x6C / 4, hMapFrame);
            OwnMapHook();
        } else
            Log("map differs");
    }
    void** gui = (void**)0x7A0BB0;
    if ((u32)*gui == 0x670FC0) {
        g_uiMade[1] = true;
        g_uiOn = Ini("menus", 1);
        oGui = (Void1_t)PatchSlot(gui, hGui);
    } else
        Log("interface update differs");
    if (!PatchCall(0x661474, 0x65F8D0, hBar)) Log("suspicion bar call differs");
    static const u8 fc[] = { 0x51, 0x56, 0x8B, 0xF1, 0x8B, 0x86, 0xE8, 0x04, 0x00, 0x00 };
    if (!Detour(0x655D20, fc, 10, hFight, (void**)&oFight)) Log("fight code differs");
    if (!PatchCall(0x661ED7, 0x66A850, hMenu<0x66A850>) || !PatchCall(0x661EF0, 0x66A850, hMenu<0x66A850>) ||
        !PatchCall(0x661F09, 0x668D30, hMenu<0x668D30>) || !PatchCall(0x662074, 0x66AF60, hMenu<0x66AF60>))
        Log("menu draw calls not found: function differs");
    oUpdate = (Update_t)PatchSlot(slot, hUpdate);
    oCamUpdate = (Update_t)PatchSlot(cam, hCamUpdate);
    return true;
}
