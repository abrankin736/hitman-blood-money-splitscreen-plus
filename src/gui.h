// The menus of the game, once for every player.

// The game does not open its menu while its 47 lies dead (guide: ZGui::ClassFrameUpdate asks IsDoingLinkActions 0x5ECB40 and
// IsPauseGameAllowed 0x670D10). With "If everyone dies" that was player 1, and nobody could pause any more.
static bool DeadOne() {
    int i = g_n > 1 ? IndexOf(Current().ptr) : 0;
    return i && Gone(i) && OthersLive(i);
}

typedef bool(__fastcall* Ask_t)(void*, void*);

static bool __fastcall hBusy47(void* t, void* e) { return !DeadOne() && ((Ask_t)0x5ECB40)(t, 0); }

static bool __fastcall hMayPause(void* t, void* e) { return DeadOne() || ((Ask_t)0x670D10)(t, 0); }

static void DeadHook() {
    if (!PatchCall(0x6710D0, 0x5ECB40, (void*)hBusy47) || !PatchCall(0x671122, 0x670D10, (void*)hMayPause))
        Log("pausing while player 1 is dead: the program looks different");
}

// The pause menu opens by itself now and then (report 248): what was pressed when it did
static float GameSeconds();  // gear.h

static void PauseWhence() {
    char t[200] = "";
    for (int i = 1; i <= max(1, g_want); i++) {
        Pad& p = PadOf(i);
        if (p.on) sprintf_s(t + strlen(t), sizeof t - strlen(t), ", controller %d: now %x, just before %x", i, p.now, p.was);
    }
    HWND front = GetForegroundWindow();
    DWORD of = 0;
    if (front) GetWindowThreadProcessId(front, &of);
    Log("pause or briefing opens: Esc %s, F1 %s%s, game %s, mission runs for %.1f s",
        GetAsyncKeyState(VK_ESCAPE) & 0x8001 ? "yes" : "no", GetAsyncKeyState(VK_F1) & 0x8001 ? "yes" : "no", t,
        of == GetCurrentProcessId() ? "in front" : "not in front", GameSeconds());
}

static void FailTick();  // failing.h
static void LockNote(int i, u8* gui);  // locks.h

static void __fastcall hGui(u8* t, void* e) {
    {
        static u32 was;
        u32 now = *(unsigned short*)(t + 0x50) & 0x3F;
        if (now != was) {
            was = now;
            Log("menus open: %s%s%s%s%s", now & 1 ? "inventory " : "", now & 2 ? "pick-up " : "", now & 4 ? "pause " : "",
                now & 8 ? "map " : "",
                now & 0x20 ? "briefing"
                : now      ? ""
                           : "none");
            if (now & 0x24) PauseWhence();
        }
    }
    // a big menu is open, being faded, or the game is paused
    u8* o[6];
    bool busy = g_n < 2 || !g_uiOn || !UiObjs(o) || o[0] != t || (*(unsigned short*)(t + 0x50) & 0x135) || t[0x4C] ||
                *(float*)(t + 0x48) != 0 || *(u8*)(Engine() + 0xBC);
    FailTick();
    if (g_base != 1) {  // he stays the current 47 until his inventory is closed and the game runs again
        static int idle;
        oGui(t, e);
        g_invOpen = *(unsigned short*)(t + 0x50) & 1;
        if (g_invOpen || *(u8*)(Engine() + 0xBC))
            idle = 0;
        else if (++idle > 5) {
            idle = 0;
            Log("player %d closed the inventory", g_base);
            g_base = 1;
            UiSwap(1);
            SwitchTo(1);
            MarksFor(1);
        }
        return;
    }
    if (g_mapAway || (busy && g_mapOf > 1 && g_n > 1)) {
        g_mapAway = false;
        MapClose();
    }
    Extra(
        X_LIVE, [](int b, int) { LiveTick(b != 0); },
        g_n < 2 ? (*(unsigned short*)(t + 0x50) & 0x135) || t[0x4C] || *(float*)(t + 0x48) != 0 : busy);
    if (!busy)
        for (int i = 2; i <= g_n; i++)
            if (UiMake(i)) {
                int was = SwitchTo(i);
                UiSwap(i);
                MarksFor(i);
                g_inTurn = true;
                LockNote(i, t);
                for (int k = 2; k < 5; k++) (*(Frame_t**)o[k])[0x6C / 4](o[k], 0);
                oGui(t, e);
                Lists(i);
                g_inTurn = false;
                if (*(unsigned short*)(t + 0x50) & 1) {
                    g_base = i;
                    g_invOpen = true;
                    Log("player %d opens the inventory", i);
                    return;
                }
                UiSwap(1);
                SwitchTo(was);
                MarksFor(was);
            }
    if (!busy) MarksFor(1), LockNote(1, t);
    oGui(t, e);
    g_invOpen = *(unsigned short*)(t + 0x50) & 1;
    Lists(1);
    for (int i = 1; i <= g_n; i++) {
        void* h = InHand(i);
        if (h) g_hadLast[i] = h;
        if (h == g_inHand[i]) continue;
        g_inHand[i] = h, g_handAt[i] = GetTickCount();
        Log("player %d has in his hand: %s", i, h ? GeomName((u8*)h) : "nothing");
    }
    DropLine(g_hadLast);
}

static void UiDraw(u8* o) {  // before a view is drawn: the symbols and the drop hint are shared, so set them for this player
    static u32 frame;
    static int pass;
    if (frame == g_frame && pass == g_pass) return;
    frame = g_frame;
    pass = g_pass;
    typedef void(__fastcall * Alpha_t)(void*, void*, int);
    for (int k : { 0x1C0, 0x1E8 }) {
        u8* m = *(u8**)(o + k);
        int a = *(int*)(m + 0x60) > 1 ? 254 : 140;
        for (int q : { 0x38, 0x3C, 0x40, 0x44 })
            if (u8* x = *(u8**)(m + q))
                if (q > 0x3C || !m[0x48]) (*(Alpha_t**)x)[0x214 / 4](x, 0, a);
    }
    if (u8* d = *(u8**)(o + 0x1D4))
        if (!d[0x4B]) {
            int& fade = *(int*)0x9B1AE4;
            int keep = fade;
            fade = 0;
            *(u32*)(d + 0xC4) = *(u32*)(d + 0xC8) = 0;
            (*(Frame_t**)d)[0x6C / 4](d, 0);
            fade = keep;
        }
}
