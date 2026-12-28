// Controllers through SDL 3 (https://github.com/libsdl-org/SDL, zlib licence), if its official 32-bit SDL3.dll lies beside this
// DLL: it knows the layout of nearly every brand and notices plugging in and out.
// Without the file (or with sdl=0) the pads are read as before, see pads.h. Included there; everything here runs on the pad
// thread. Pads read this way have the numbers 12-19.
// SDL_VirtualJoystickDesc
struct SdlDesc {
    u32 version;
    unsigned short type, pad, vendor, product, axes, buttons, balls, hats, touch, sensors, pad2[2];
    u32 buttonMask, axisMask;
    const char* name;
    const void *touches, *sensorList;
    void *user, *fn[8];
};

static struct {
    bool on;
    bool(__cdecl* Init)(u32);
    bool(__cdecl* SetHint)(const char*, const char*);
    void(__cdecl* SetMainReady)();
    const char*(__cdecl* GetError)();
    void(__cdecl* free)(void*);
    u32*(__cdecl* GetGamepads)(int*);
    void*(__cdecl* OpenGamepad)(u32);
    void(__cdecl* CloseGamepad)(void*);
    const char*(__cdecl* GetGamepadName)(void*);
    const char*(__cdecl* GetGamepadPath)(void*);
    const char*(__cdecl* GetGamepadSerial)(void*);
    const char*(__cdecl* GetJoystickNameForID)(u32);
    unsigned short(__cdecl* GetGamepadVendor)(void*);
    unsigned short(__cdecl* GetGamepadProduct)(void*);
    bool(__cdecl* GamepadConnected)(void*);
    void(__cdecl* UpdateGamepads)();
    short(__cdecl* GetGamepadAxis)(void*, int);
    bool(__cdecl* GetGamepadButton)(void*, int);
    u32(__cdecl* AttachVirtualJoystick)(const SdlDesc*);
    bool(__cdecl* DetachVirtualJoystick)(u32);
    void*(__cdecl* OpenJoystick)(u32);
    bool(__cdecl* SetJoystickVirtualAxis)(void*, int, short);
    bool(__cdecl* SetJoystickVirtualButton)(void*, int, bool);
} SDL;

static struct {
    void* pad;
    u32 id;
    WORD vid, pid;
    char mark[200];  // which one of its make it is: serial number and where it is plugged in
} g_sdl[8];

static bool(__cdecl* SdlRumble)(void*, unsigned short, unsigned short, u32);

static bool SdlStart() {
    // Steam puts nearly every make there (445, all Xbox pads) as soon as it runs, and SDL then does not show them. If Steam hands
    // over a copy of its own as well, that is a twin (pads.h). steamlist=1: leave it (test)
    if (!Ini("sdl", 1)) return false;
    if (Ini("steamlist", 0) == 0)
        SetEnvironmentVariableA("SDL_GAMECONTROLLER_IGNORE_DEVICES", 0),
            SetEnvironmentVariableA("SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT", 0);
    char p[MAX_PATH];
    sprintf_s(p, "%s\\SDL3.dll", g_dir);
    HMODULE m = LoadLibraryA(p);
    if (!m) {
        Log("controllers: no SDL3.dll here, Windows' own ways are used");
        return false;
    }
    bool all = true;
#define GET(f) all &= (*(void**)& SDL.f = (void*)GetProcAddress(m, "SDL_" #f)) != 0
    GET(Init);
    GET(SetHint);
    GET(SetMainReady);
    GET(GetError);
    GET(free);
    GET(GetGamepads);
    GET(OpenGamepad);
    GET(CloseGamepad);
    GET(GetGamepadName);
    GET(GetGamepadVendor);
    GET(GetGamepadProduct);
    GET(GamepadConnected);
    GET(UpdateGamepads);
    GET(GetGamepadAxis);
    GET(GetGamepadButton);
    GET(AttachVirtualJoystick);
    GET(DetachVirtualJoystick);
    GET(OpenJoystick);
    GET(SetJoystickVirtualAxis);
    GET(SetJoystickVirtualButton);
#undef GET
    *(void**)&SdlRumble = (void*)GetProcAddress(m, "SDL_RumbleGamepad");
    *(void**)&SDL.GetGamepadPath = (void*)GetProcAddress(m, "SDL_GetGamepadPath");
    *(void**)&SDL.GetGamepadSerial = (void*)GetProcAddress(m, "SDL_GetGamepadSerial");
    *(void**)&SDL.GetJoystickNameForID = (void*)GetProcAddress(m, "SDL_GetJoystickNameForID");
    if (!all) {
        Log("controllers: this SDL3.dll is another version, Windows' own ways are used");
        return false;
    }
    // it has no window of its own here
    SDL.SetMainReady();
    SDL.SetHint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1");
    SDL.SetHint("SDL_JOYSTICK_THREAD", "1");
    SDL.SetHint("SDL_NO_SIGNAL_HANDLERS", "1");
    if (!SDL.Init(0x2000)) {
        Log("controllers: SDL does not start (%s), Windows' own ways are used", SDL.GetError());
        return false;
    }
    SDL.on = true;
    Log("controllers: SDL ready");
    return true;
}

// Two controllers of the same make that go to sleep and come back in the other order would change hands without this.
static void SdlMark(void* pad, u32 id, char* to, size_t size) {
    // both: a DualSense on a cable says "1.0" as its number, every one of them
    const char *s = SDL.GetGamepadSerial ? SDL.GetGamepadSerial(pad) : 0, *at = SDL.GetGamepadPath ? SDL.GetGamepadPath(pad) : 0;
    if (!at || !*at) at = SDL.GetJoystickNameForID ? SDL.GetJoystickNameForID(id) : 0;
    _snprintf_s(to, size, _TRUNCATE, "%s|%s", s ? s : "", at ? at : "");
}

static bool SdlHas(WORD vid, WORD pid) {
    for (auto& s : g_sdl)
        if (s.pad && s.vid == vid && s.pid == pid) return true;
    return false;
}

static void SdlTest();
static u8* Gui();

static bool PadKept(int d);  // swap.h

static void SdlRead(DWORD t) {
    // SDL_GamepadButton: by place on the pad, so a Nintendo B is the A here
    static const u32 B[15] = { XINPUT_GAMEPAD_A,
                               XINPUT_GAMEPAD_B,
                               XINPUT_GAMEPAD_X,
                               XINPUT_GAMEPAD_Y,
                               XINPUT_GAMEPAD_BACK,
                               0,
                               XINPUT_GAMEPAD_START,
                               XINPUT_GAMEPAD_LEFT_THUMB,
                               XINPUT_GAMEPAD_RIGHT_THUMB,
                               XINPUT_GAMEPAD_LEFT_SHOULDER,
                               XINPUT_GAMEPAD_RIGHT_SHOULDER,
                               XINPUT_GAMEPAD_DPAD_UP,
                               XINPUT_GAMEPAD_DPAD_DOWN,
                               XINPUT_GAMEPAD_DPAD_LEFT,
                               XINPUT_GAMEPAD_DPAD_RIGHT };
    SdlTest();
    SDL.UpdateGamepads();
    static DWORD looked;
    if (t - looked > 200) {
        looked = t;
        int n = 0;
        u32* ids = SDL.GetGamepads(&n);
        for (int k = 0; ids && k < n; k++) {
            bool known = false;
            for (auto& s : g_sdl) known |= s.pad && s.id == ids[k];
            if (known) continue;
            void* pad = SDL.OpenGamepad(ids[k]);
            if (!pad) continue;
            // the same one that comes back gets the number it had, and so its player. Any other one, also of the same make, gets
            // a
            // number nobody has, and whoever wants it presses a button
            const WORD vid = SDL.GetGamepadVendor(pad), pid = SDL.GetGamepadProduct(pad);
            char mark[200];
            SdlMark(pad, ids[k], mark, sizeof mark);
            int to = -1, same = -1;
            for (int j = 7; j >= 0; j--) {
                auto& s = g_sdl[j];
                if (s.pad) continue;
                bool owned = false;
                for (int d : g_dev) owned |= d == 12 + j;
                owned |= PadKept(12 + j);
                if ((vid || pid) && s.vid == vid && s.pid == pid && !strcmp(s.mark, mark)) same = j;
                if (!owned) to = j;
            }
            if (same >= 0) to = same;
            if (to < 0) {
                SDL.CloseGamepad(pad);
                continue;
            }
            auto& now = g_sdl[to];
            now.pad = pad, now.id = ids[k], now.vid = vid, now.pid = pid;
            strcpy_s(now.mark, mark);
            g_twin[12 + to] = -1;
            g_make[12 + to] = vid == 0x054C ? 1 : vid == 0x057E ? 2 : 0;
            const char* name = SDL.GetGamepadName(pad);
            Log("controller %d: %s (%04x:%04x)%s%s", 12 + to, name ? name : "?", vid, pid, same >= 0 ? ", back again" : "",
                Ini("sdltest", 0) ? mark : "");
        }
        if (ids) SDL.free(ids);
    }
    for (int j = 0; j < 8; j++) {
        auto& s = g_sdl[j];
        Raw r = {};
        if (s.pad && !SDL.GamepadConnected(s.pad)) {
            SDL.CloseGamepad(s.pad);
            s.pad = 0;
            Log("controller %d: unplugged", 12 + j);
        }
        if (s.pad) {
            r.ok = true;
            auto ax = [&](int k) { return SDL.GetGamepadAxis(s.pad, k) / 32767.0f; };
            r.lx = ax(0);
            r.ly = -ax(1);
            r.rx = ax(2);
            r.ry = -ax(3);
            DeadZone(r.lx, r.ly);
            DeadZone(r.rx, r.ry);
            for (int k = 0; k < 15; k++)
                if (SDL.GetGamepadButton(s.pad, k)) r.b |= B[k];
            if (SDL.GetGamepadAxis(s.pad, 4) > 7700) r.b |= B_LT;
            if (SDL.GetGamepadAxis(s.pad, 5) > 7700) r.b |= B_RT;
            r.raw = r.b;
        }
        EnterCriticalSection(&g_rawLock);
        g_raw[12 + j] = r;
        LeaveCriticalSection(&g_rawLock);
    }
}

// Test (sdltest=1, bot=0, pad1=1): SDL makes four pretend controllers. Each presses A once, then all walk. Pad 2 is unplugged
// from second 9 to 13 while walking; pad 3 for good at 16, and another make is plugged in at 19.
static bool __cdecl SdlFelt(void* p, unsigned short l, unsigned short r) {
    static int said;
    if (said++ < 300) Log("sdltest: pad %d shakes %.2f %.2f", (int)p, l / 65535.0f, r / 65535.0f);
    return true;
}

// sdltest=5: one player, one pad. In the main menu it goes one line down every 2 s; in the mission it walks (3 to 6), opens the
// pause menu (8), goes down twice, leaves with B (13), opens the inventory (15 to 18) and walks again (20)
static void SdlAlone() {
    static void* j;
    static DWORD from;
    if (!from) from = GetTickCount();
    if (!j) {
        SdlDesc d = {};
        d.version = sizeof d;
        d.type = 1, d.vendor = 0x1234, d.product = 0x101, d.axes = 6, d.buttons = 15, d.name = "Pretend pad one";
        d.fn[2] = (void*)SdlFelt;
        const u32 id = SDL.AttachVirtualJoystick(&d);
        j = id ? SDL.OpenJoystick(id) : 0;
        Log("sdltest: the only pad plugged in: %s", j ? "good" : SDL.GetError());
        if (!j) return;
        for (int k = 4; k < 6; k++) SDL.SetJoystickVirtualAxis(j, k, -32768);
    }
    const bool play = g_mission && g_n == 1;
    const float t = (GetTickCount() - (play ? g_botStart : from)) / 1000.0f;
    auto at = [&](float a, float l) { return play && t > a && t < a + l; };
    const bool down = play ? at(10, .15f) || at(11, .15f) : t > 8 && fmodf(t, 2) < .15f;
    const int walk = at(3, 3) || at(20, 3) ? -32767 : 0;
    SDL.SetJoystickVirtualButton(j, 6, at(8, .15f));
    SDL.SetJoystickVirtualButton(j, 1, at(13, .15f));
    SDL.SetJoystickVirtualButton(j, 9, at(15, 3));
    SDL.SetJoystickVirtualButton(j, 12, down);
    SDL.SetJoystickVirtualAxis(j, 1, walk);
    static float said = 0;
    if (play && t > said + 1) {
        float x[3];
        WorldPos(P[1].geom, x);
        Log("sdltest: %.0f s, player 1 at %.0f %.0f %.0f, menus %X", said = t, x[0], x[1], x[2],
            *(unsigned short*)(Gui() + 0x50));
    }
}

// sdltest=6: four of the same make. 2 and 3 fall asleep at 9 and come back in the other order (12, 14). 4 is gone for good at 15.
// At 16 a copy of pad 2 appears (as Steam makes them), 20 ms late with every press (17, 19); at 21 it is pressed by itself: only
// then it is a controller for player 4. sdltest=7, one player: two pads, now one, now the other (3, 6, 9)
static void SdlTest() {
    static int on = Ini("sdltest", 0);
    if (on == 5) SdlAlone();
    if (!on || on == 5 || g_n < g_want) return;
    float t = (GetTickCount() - g_botStart) / 1000.0f;

    static struct {
        u32 id;
        void* j;
    } v[5];

    static bool in[5];
    auto plug = [&](int p, bool want, WORD vid, const char* name) {
        if (want == in[p]) return;
        in[p] = want;
        if (!want) {
            SDL.DetachVirtualJoystick(v[p].id);
            v[p] = {};
            Log("sdltest: pad %d unplugged", p);
            return;
        }
        SdlDesc d = {};
        d.version = sizeof d;
        d.type = 1;
        d.vendor = vid;
        d.product = vid == 0x045E ? 0x0B13 : (WORD)(0x100 + p);
        d.axes = 6;
        d.buttons = 15;
        d.name = name;
        d.fn[2] = (void*)SdlFelt;
        d.user = (void*)p;
        v[p].id = SDL.AttachVirtualJoystick(&d);
        v[p].j = v[p].id ? SDL.OpenJoystick(v[p].id) : 0;
        Log("sdltest: pad %d plugged in: %s", p, v[p].j ? "good" : SDL.GetError());
        if (v[p].j)
            for (int k = 4; k < 6; k++) SDL.SetJoystickVirtualAxis(v[p].j, k, -32768);
    };
    // sdltest=1, later: at 26 pad 4 asks for the controllers anew, they are given in the order 4, 1, another make, 2; at 37 pad 2
    // is taken away for good, at 41 a new pad 3 comes and presses at 44. sdltest=2: all four press in the same moment, then one
    // after the other. sdltest=3: pad 2 is pad 1 once more, 20 ms late. sdltest=4: as 1 to 4 one after the other, but Xbox pads
    // by their numbers, which stand on Steam's list.
    if (on == 6 || on == 7) {
        static const char* const NAME[] = { "Copy", "Same make, one", "Same make, two", "Same make, three", "Same make, four" };
        static DWORD from;
        if (!from) from = GetTickCount();
        t = (GetTickCount() - from) / 1000.0f;
        auto in_ = [&](float a) { return t > a && t < a + .4f; };
        for (int p = 0; p <= (on == 7 ? 2 : 4); p++) {
            const bool here = on == 7  ? p > 0
                              : p == 0 ? t > 16
                              : p == 2 ? t < 9 || t > 14
                              : p == 3 ? t < 9 || t > 12
                                       : p == 1 || t < 15;
            plug(p, here, 0x045E, NAME[p]);
            if (!v[p].j) continue;
            const bool a = on == 7  ? p == 1 ? in_(3) || in_(9) : in_(6)
                            : p == 0 ? in_(17.02f) || in_(19.02f) || in_(21)
                           : p == 2 ? in_(4) || in_(17) || in_(19)
                                    : in_(3 + p * .5f);
            SDL.SetJoystickVirtualButton(v[p].j, 0, a);
            SDL.SetJoystickVirtualAxis(v[p].j, 1, on == 7 && t > 3 + p * 3 && t < 5 + p * 3 ? -32767 : 0);
        }
        return;
    }
    // sdltest=8: four pads that nobody has. The fourth opens the screen for giving them out (View and Menu), then each presses
    // Start, one after the other: as the players did on 28 December
    if (on == 8) {
        static DWORD open, from;
        if (!from) from = GetTickCount();
        if (!open && g_naming == -3) open = GetTickCount() + 1500;
        const bool ask = GetTickCount() - from > 1000 && GetTickCount() - from < 2300;
        const float o = open ? (int)(GetTickCount() - open) / 1000.0f : -1;
        for (int p = 1; p <= 4; p++) {
            plug(p, true, 0x1234, "Pretend pad");
            if (!v[p].j) continue;
            SDL.SetJoystickVirtualButton(v[p].j, 4, p == 4 && ask);
            SDL.SetJoystickVirtualButton(v[p].j, 6, (p == 4 && ask) || (o > p * 1.2f && o < p * 1.2f + .2f));
        }
        return;
    }
    if (on > 1) {
        for (int p = 1; p <= (on == 3 ? 2 : 4); p++) {
            plug(p, true, on == 4 ? 0x045E : 0x1234, "Pretend pad");
            if (!v[p].j) continue;
            auto in_ = [&](float a) { return t > a && t < a + .15f; };
            bool a = on != 3  ? (on == 2 && in_(2)) || in_(4 + p)
                     : p == 1 ? in_(2) || in_(5) || in_(8) || in_(11)
                              : in_(2.02f) || in_(5.02f) || in_(8.02f) || in_(11.02f);
            SDL.SetJoystickVirtualButton(v[p].j, 0, a);
            SDL.SetJoystickVirtualAxis(v[p].j, 1, on != 3 && t > 12 ? -32767 : 0);
        }
        return;
    }
    plug(1, true, 0x1234, "Pretend pad one");
    plug(2, t < 9 || t > 13 && t < 37, 0x1234, "Pretend pad two");
    plug(3, t < 16 || t > 41, 0x1234, "Pretend pad three");
    plug(4, true, 0x1234, "Pretend pad four");
    plug(0, t > 19, 0x4321, "Another make");
    // a shot, a shotgun, an explosion, a fall from high up: each on his own pad
    static bool felt;
    if (!felt && t > 7) {
        felt = true;
        for (int p = 1; p <= 4; p++) Shake(p, p == 1 ? 1 : p == 2 ? 3 : p == 3 ? 7 : 12);
    }
    for (int p = 0; p < 5; p++)
        if (v[p].j) {
            float a = p ? 2 + p * .5f : 21;
            float again = p == 4 ? 30 : p == 1 ? 31 : p == 0 ? 32 : p == 2 ? 33 : 44;
            bool menus = p == 4 && t > 26 && t < 27.4f;
            SDL.SetJoystickVirtualButton(v[p].j, 0, (t > a && t < a + .15f) || (t > again && t < again + .15f));
            SDL.SetJoystickVirtualButton(v[p].j, 4, menus);
            SDL.SetJoystickVirtualButton(v[p].j, 6, menus);
            SDL.SetJoystickVirtualAxis(v[p].j, 1, t > (p ? 5 : 22) && (t < 25 || t > 36) ? -32767 : 0);
        }
}
