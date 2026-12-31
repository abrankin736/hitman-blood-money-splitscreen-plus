// Sticks and buttons for whoever's turn it is, pause.

// One player with keyboard and mouse: the game reads its own input. With a controller he is treated like the players of a split
// screen, because the PC version knows only a few old ones by itself (report 118). Also when the random bot plays.
static bool OnePad() { return g_want == 1 && PadOf(1).on; }

static bool Alone() { return g_n < 2 && !(g_n == 1 && (g_bot >= 3 || OnePad())); }

static bool PadMenus() { return g_want > 1 || g_bot == 11 || OnePad(); }  // our controllers work the menus too

// whose turn it is with the map (0: nobody has it open), it is to be put away, more than one had it open, the map object (maps.h)
static int g_mapOf;
static bool g_mapAway, g_mapMany, g_mapQuiet;
static bool g_mapMute;  // the live map opens or closes just now: nobody holds it (livemap.h)
static u8* g_map;
static int g_mapTurn;  // our own map asks (ownmap.h): 1 the window gets its numbers from us, 2 it is to close
static DWORD g_mapEsc;  // Esc closed it just now: that is not meant for the pause menu
static float MapAxis(const char* n);

static struct MapOf {
    bool open;
    bool hint;  // opened at what has just changed on it
    int legend;
    u8 keep[0xA8];
    float cam[12], size;
} g_maps[MAXP + 1];

static const char* g_later;
static LONG g_laterAt;

static void MenuLater(const char* n) {
    g_later = !strcmp(n, "Briefing") ? "Briefing" : "IngameMenu";
    g_laterAt = g_frame;
    g_mapAway = true;
}

static bool HasMap(int i) { return g_mapMany ? g_maps[i].open : g_mapOf == i; }

static int Maps() {
    int n = 0;
    for (auto& m : g_maps) n += m.open;
    return n;
}

// 0x44B0D0: value of a named action, handle = { name, .. }
typedef float(__fastcall* Axis_t)(void*, void*);
static Axis_t oAxis;
typedef bool(__fastcall* Button_t)(void*, void*);
static Button_t oButton;  // 0x44B020: is a named action happening

// The game's windows (names "ZW_.." and "Analog_..") ask whenever they are open: the inventory belongs to the player who opened
// it, all others listen to every pad.
static int PauseLeads();  // pause.h
static u32 PauseBits();

// The pause menu and the briefing listen to the one who opened them (report 284); pauselead=0: to everybody, as before
static bool PadMay(int i) {
    static const bool on = Ini("pauselead", 1) != 0;
    const int lead = on && PauseBits() ? PauseLeads() : 0;
    return !lead || i == lead;
}

template<class F> static bool AnyPad(F ask) {
    for (int i = 1; i <= g_want; i++)
        if ((!g_invOpen || i == g_base) && PadMay(i)) {
            Pad& q = PadOf(i);
            if (q.on && ask(q)) return true;
        }
    return false;
}

// Stat..: the newspaper after a mission (guide: ZStatisticsTest)
static bool WindowName(const char* n) {
    return !strncmp(n, "DropCut", 7) || !strcmp(n, "DropVideo") || !strncmp(n, "ZW_", 3) || !strncmp(n, "Analog_", 7) ||
           (!strncmp(n, "Stat", 4) && n[4] >= 'A' && n[4] <= 'Z');
}

// which menus are open (guide: ZGui::m_sUIState): 1 inventory, 2 pick-up, 4 pause menu, 8 map, 0x20 briefing, 0x40 action
static u32 UiState() {
    u8* g = GameData();
    u8* gui = g_n && g ? *(u8**)(g + 0xA50) : 0;
    return gui ? *(unsigned short*)(gui + 0x50) : 0;
}

// buttons that were already down when the window came up: they were meant for the game, not for the menu
static u32 g_stale[MAXP + 1];

static bool WindowsUp() {
    static int early = Ini("early", 0);
    bool up =
        g_n < 2 && !(g_n == 1 && OnePad()) ? !g_bot || early || g_bot == 11 || g_bot == 3 : g_invOpen || g_frame - g_lastUpd > 3;
    static bool was;
    static LONG at;
    if (up && at != g_frame) {
        at = g_frame;
        for (int i = 1; i <= g_want; i++) {
            Pad& q = PadOf(i);
            g_stale[i] = was ? g_stale[i] & q.now : q.now;
        }
    }
    was = up;
    return up;
}

static bool WinAccepts();  // windows.h
static bool Paused();

// A menu lies over the whole picture. Paused() only answers for several players (report 278: alone, the marks of our scopes were
// drawn over the pause menu)
static bool Covered() { return Paused() || (g_n == 1 && UiState() & 0x2C); }

// Start also closes the pause menu (with the keyboard Esc does both), but on a page with "Accept" it accepts
static bool WindowButton(Pad& q, const char* w) {
    Pad fresh = q;
    u32 old = g_stale[&q - g_pad];
    fresh.now &= ~old;
    fresh.tap &= ~old;
    return PadButton(fresh, w) ||
           (!strcmp(w, "ZW_CANCEL") && (UiState() & 4) && (fresh.tap & XINPUT_GAMEPAD_START) && !WinAccepts());
}

// Last mission (guide: ZHM3MovementOnTable, state 24; ZHM3LevelControlM13::FrameUpdate): 47 lies on the table and wakes up when
// his stick changes direction often enough. The others appear when he is up.
static int State(u8* p);

static bool OnTable() {
    u8* now = (u8*)Current().ptr;
    return now && Readable(now, 4) && WordAt(now) == VT_HITMAN && State(now) == 24;
}

// What counts is a jump by more than half from one frame to the next (guide: ZHM3LevelControlM13::FrameUpdate). A key does that,
// a stick at 60 frames a second never does (report 296): so here it is either still or pushed all the way.
static float Shaken(float v) {
    static const bool tell = Ini("tablelog", 0) != 0;
    static LONG said;
    if (tell && OnTable() && g_frame - said >= 5) {
        const u8* p = (u8*)Current().ptr;
        said = g_frame;
        Log("table: stick %.2f, he goes %.2f %.2f %.2f, life %.1f of %.1f", v, *(float*)(p + 0x79C), *(float*)(p + 0x7A0),
            *(float*)(p + 0x7A4), *(float*)(p + 0xFA4), *(float*)(p + 0xFA8));
    }
    static const bool on = Ini("tablestick", 1) != 0;
    return !on || !OnTable() ? v : v > 0.5f ? 1.0f : v < -0.5f ? -1.0f : 0.0f;
}

static DWORD g_acted[MAXP + 1];  // when each player last pressed the action button (dying.h)
static bool InvKey(const char*, bool);

// The map (guide: CIngameMap) is moved with "gc", the first controller the game finds, whoever holds it; the same one opens the
// legend and the list of maps, and with either open the floor cannot be changed. (Players: "seemingly being moved by another
// player", "couldn't change floor".) So these are only read from the owner's pad.
static bool AnyPadsMap(const char* n) {
    return (!strncmp(n, "MapCamera", 9) || !strcmp(n, "MapLegend") || !strcmp(n, "MapSelect"));
}

// Walking in first person (read at 0x62C41F and 0x62C42B; third person has a place of its own). The PC's step only knows "to the
// side" and "forward", as with keys: the least slant of a stick became a full step to the side, so nobody could walk straight
// ahead (report 58).
// The original with a controller leaves the side out up to 22.5 degrees from straight, and forward up to 22.5 degrees from
// sideways (guide: ZHitman3ControlConsoleStrafe::UpdateMovement). fpstraight=0: as before; 2: only for players 2 and 4 (to
// compare).
// The same on pipes, ladders and fences, along ledges and with the back to a wall: there the third person's step works like that
// too (0x62C600, while 47 +0x784 +0x3C is set). The original with a controller: to the side from 35 degrees on, up and down as
// far as 55 (ZHitman3ControlConsole::SetHitmanMovementStatusStrafe).
static float Straight(Pad& p, const char* n, float v, u32 from) {
    static int on = Ini("fpstraight", 1);
    if (!on || (on == 2 && (&p - g_pad) % 2)) return v;
    bool first = from == 0x62C424 || from == 0x62C430;
    if (!first) {
        u8* me = (from == 0x62D049 || from == 0x62D056) ? (u8*)Current().ptr : 0;
        if (!me || !me[0x7C0]) return v;
    }
    float a = fabsf(p.lx), b = fabsf(p.ly), side = first ? 0.41421356f : 0.70020754f, up = first ? 2.41421356f : 1.42814801f;
    return !strcmp(n, "MoveHor") ? (a < b * side ? 0 : v) : !strcmp(n, "MoveVer") ? (a > b * up ? 0 : v) : v;
}

static bool g_gridPads;  // the controllers write a profile's name (windows.h): the page only gets "back" from them
static int g_wheel;  // notches of the mouse's wheel for our own pages, up is positive

static int WheelTurn() {  // one notch
    const int w = g_wheel > 0 ? 1 : g_wheel < 0 ? -1 : 0;
    g_wheel -= w;
    return w;
}

static void WheelRead(void* h, void* e) {  // the wheel comes as two buttons (guide: ZWinInput); the page gets no buttons else
    const char* w = *(const char**)h;
    if (!Readable((void*)w, 14) || strncmp(w, "ZW_MWHEEL", 9)) return;
    if (oButton(h, e)) g_wheel = max(-6, min(6, g_wheel + (w[9] == 'U' ? 1 : -1)));
}

static bool LeanStill(int i);  // lean.h

static bool OwnUp();  // ownmenu.h

static float __fastcall hAxis(void* h, void* e) {
    u32 from = (u32)_ReturnAddress();
    if (g_naming || OwnUp() || g_mapQuiet) return 0;
    const char* w = *(const char**)h;
    if (g_mapTurn && Readable((void*)w, 4) && !strncmp(w, "Map", 3)) return MapAxis(w);
    if (PadMenus() && Readable((void*)w, 8) && WindowName(w)) {
        float v = 0;
        if (WindowsUp() && !g_gridPads && AnyPad([&](Pad& q) { return PadAxis(q, w, &v) && v != 0; })) return v;
        return oAxis(h, e);
    }
    if (g_n && Opt(O_LEAN) && Readable((void*)w, 8) && (!strcmp(w, "MoveHor") || !strcmp(w, "MoveVer")) &&
        LeanStill(Alone() ? 1 : g_player))
        return 0;
    // last mission: everybody's stick helps to wake him up
    if (Alone()) {
        float v = oAxis(h, e), a;
        if ((g_want > 1 || g_bot > 1) && Readable((void*)w, 8) && !strncmp(w, "Move", 4) && OnTable())
            for (int i = 1; i <= g_want; i++) {
                Pad& q = PadOf(i);
                if (q.on && PadAxis(q, w, &a) && fabsf(a = Shaken(a)) > fabsf(v)) v = a;
            }
        return v;
    }
    const char* n = *(const char**)h;
    Pad& p = PadOf(g_player);
    float v = 0;
    // the game would let any pad drive player 1
    if (g_player == 1 && g_bot < 2) {
        v = oAxis(h, e);
        if (!strncmp(n, "Stick", 5) || AnyPadsMap(n)) v = 0;
    }
    float q;
    if (!strncmp(n, "Move", 4) && p.on && PadAxis(p, n, &q) && OnTable()) return fabsf(q = Shaken(q)) > fabsf(v) ? q : v;
    return p.on && PadAxis(p, n, &q) && (q = Straight(p, n, q, from)) != 0 ? q : v;
}

// Everybody may open the pause menu; the picture says who did (wish of the players)
static LONG g_pressBy[2];
static int g_pauseBy;

static u32 PauseBits() {
    u8* g = GameData();
    g = g ? *(u8**)(g + 0xA50) : 0;
    return g && Readable(g, 0x54) ? *(unsigned short*)(g + 0x50) & 0x24 : 0;
}

static void PauseBy(int i) {
    if (PauseBits()) return;
    g_pressBy[0] = i;
    g_pressBy[1] = g_frame;
}

static bool PauseShown() {
    static u32 was;
    u32 now = g_n > 1 ? PauseBits() : 0;
    if (now && !was) {
        g_pauseBy = g_frame - g_pressBy[1] < 60 ? g_pressBy[0] : 0;
        if (g_pauseBy) Log("player %d has paused the game", g_pauseBy);
    }
    if (!now) g_pauseBy = 0;
    was = now;
    return g_pauseBy != 0;
}

static bool FilmButton(void* h, void* e, bool& down), OwnCloses(const char* w, bool& down), InMove(int i), MineKey(int i);
static int g_skipFilms;

static bool __fastcall hButton(void* h, void* e) {
    static int films = Ini("films", 0);
    g_skipFilms = OptNum(O_FILMS) && !(films && g_mission && g_n >= g_want);  // films=1 (test): only until all players are there
    if (g_naming < 0) WheelRead(h, e);
    // OwnUp: a page of ours just closed and the one under it is not back yet; that same press went to the game, which went back
    // too
    if (g_naming || OwnUp() || g_mapQuiet) return false;
    if (g_mapTurn || GetTickCount() - g_mapEsc < 600) {
        const char* q = *(const char**)h;
        if (Readable((void*)q, 5) && !strncmp(q, "Map", 3) && q[3] && g_mapTurn) return false;  // list, legend, floors: ours
        if (g_mapTurn == 2 && Readable((void*)q, 5) && (!strcmp(q, "Menu") || !strcmp(q, "Map"))) return true;
        if (GetTickCount() - g_mapEsc < 600 && Readable((void*)q, 11) && !strcmp(q, "IngameMenu") &&
            !(PadOf(1).on && PadOf(1).now))
            return false;
    }
    {
        bool his;
        if (FilmButton(h, e, his)) return his;
    }
    const char* w = *(const char**)h;
    {
        bool down;
        if (Readable((void*)w, 8) && OwnCloses(w, down)) return down;
    }
    if (PadMenus() && Readable((void*)w, 8) && WindowName(w) && !(g_skipFilms && !strncmp(w, "Drop", 4)))
        return (WindowsUp() && (!g_gridPads || !strcmp(w, "ZW_CANCEL")) && AnyPad([&](Pad& q) { return WindowButton(q, w); })) ||
               oButton(h, e);
    if (g_n < 2 && OptNum(O_FILMS) && Readable((void*)w, 16) && (!strncmp(w, "DropCutSequence", 15) || !strcmp(w, "DropVideo")))
        return GetTickCount() / 200 & 1;
    if (Alone()) {
        const char* c = *(const char**)h;
        static int solo = Ini("fp", 0) & 1;
        if (g_n == 1 && solo && GetTickCount() - g_botStart > 2000 && !strcmp(c, "ToggleCamera")) {
            solo = 0;
            Log("test: player 1 presses the camera button");
            return true;
        }
        if (InMove(1) && Readable(c, 16) && (!strcmp(c, "IngameMenu") || !strcmp(c, "Briefing"))) return false;  // smith.h
        const bool v = oButton(h, e);
        return v && !(Readable(c, 13) && !strcmp(c, "ReloadWeapon") && MineKey(1));
    }
    const char* n = *(const char**)h;
    Pad& p = PadOf(g_player);
    static int fp = Ini("fp", 0), fps = Ini("fpat", 2);
    if (fp & (1 << (g_player - 1)) && !strcmp(n, "ToggleCamera") && (int)(GetTickCount() - g_botStart) > fps * 1000) {
        fp &= ~(1 << (g_player - 1));
        Log("test: player %d presses the camera button", g_player);
        return true;
    }
    // opened through player 1; the list of floors is one for all (the D-pad still changes the floor)
    bool common = !strcmp(n, "IngameMenu") || !strcmp(n, "Briefing");
    if (g_player != 1 && common) return false;
    if (!common && g_n > 1 && g_frame - g_lastUpd <= 3 && Gone(g_player) && OthersLive(g_player)) return false;
    if (g_mapMany && !strcmp(n, "MapSelect")) return false;
    bool v = g_player == 1 && g_bot < 2 && !AnyPadsMap(n) && !(common && InMove(1)) ? oButton(h, e) : false;
    if (g_player == 1 && !g_invOpen &&
        (common || (g_frame - g_lastUpd > 3 &&
                    (!strncmp(n, "Menu", 4) || !strcmp(n, "Accept") || !strcmp(n, "Enter") || !strcmp(n, "Back")))))
        for (int i = 2; i <= g_n; i++) {
            Pad& q = PadOf(i);
            bool his = q.on && !(common && (HasMap(i) || InMove(i))) && PadButton(q, n);
            if (his && common) PauseBy(i);
            v = v || his;
        }
    v = v || (p.on && !(HasMap(g_player) && !strcmp(n, "Back")) && !(common && InMove(g_player)) &&
              PadButton(p, n)); /* Y is the legend there, not "back": the map closed again at once */
    if (common && g_mapMany && HasMap(1)) v = v && !(p.on && PadButton(p, n));
    if (common && v && g_pressBy[1] != g_frame) PauseBy(1);
    // somebody reads the map: it is put away first, the menu opens a moment later
    if (common) {
        if (v && g_mapOf) {
            v = false;
            if (g_mapOf != 1 || g_mapMany) MenuLater(n);
        } else if (g_later && !strcmp(g_later, n) && !g_mapOf) {
            v = g_frame - g_laterAt < 30;
            g_later = 0;
        }
    }
    if (v && (!strcmp(n, "UseAction") || !strcmp(n, "ActionMenuFast") ||
              !strcmp(n, "ActionMenuOpen") /* held: whoever wants to revive somebody does not only tap */))
        g_acted[g_player] = GetTickCount();
    if (v && !strcmp(n, "ReloadWeapon") && MineKey(g_player)) return false;  // minekinds.h
    return InvKey(n, v);
}
