// Controllers. The game asks for its controls by name ("Run", "FireWeapon"), so a pad is just an answer to those names, one per
// player.
#include <xinput.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

struct Pad {
    bool on, run;
    float lx, ly, rx, ry;
    u32 now, was;
    DWORD since[18];
    u32 fast, held, rel, tap;
};

enum { B_LT = 0x10000, B_RT = 0x20000 };

static Pad g_pad[5];
static bool g_wants[5];  // [player]: may he use a pad? (pad1..pad4 in the ini; 0 = none)

// Every pad the PC shows: 0-3 are Xbox-type pads (XInput), 4-11 anything else Windows lists as a joystick and whose layout is
// known here, 12-19 what SDL finds (sdl.h; then 0-3 are not read, and of 4-11 only what SDL does not know).
// A player gets a pad by pressing a button on it. All pads are read on a thread of their own, because asking for an absent one
// can take long.
// whose letters are on its buttons: 0 Xbox, 1 PlayStation, 2 Nintendo
struct Raw {
    bool ok;
    float lx, ly, rx, ry;
    u32 b, raw;
};

static const int DEVS = 20;
static Raw g_raw[DEVS];
static CRITICAL_SECTION g_rawLock;
static int g_dev[5] = { -1, -1, -1, -1, -1 }, g_twin[DEVS];
static DWORD g_claimed[DEVS];
static u8 g_make[DEVS];

typedef DWORD(WINAPI* XGet_t)(DWORD, XINPUT_STATE*);
static XGet_t XGet;

// Around the middle a stick counts as let go. Measured over both directions together, as the game does (guide:
// ZGameControlDevice::ApplyDeadZone); for each direction by itself a slanting push was bent towards the nearest axis. The size is
// Microsoft's for these controllers (7849 of 32767).
static void DeadZone(float& x, float& y) {
    const float z = 0.24f;
    float l = sqrtf(x * x + y * y);
    if (l < z) {
        x = y = 0;
        return;
    }
    float f = l < 1 ? (l - z) / ((1 - z) * l) : 1 / l;
    x *= f;
    y *= f;
}

enum Layout { L_NONE, L_SWITCH2, L_SONY };

static Layout LayoutOf(WORD vid, WORD pid) {
    if (vid == 0x057E && pid == 0x2069) return L_SWITCH2;
    if (vid == 0x054C && (pid == 0x0CE6 || pid == 0x0DF2 || pid == 0x05C4 || pid == 0x09CC)) return L_SONY;
    return L_NONE;
}

// Button numbers -> the Xbox button in the same place on the pad.
// B A Y X R ZR + right stick
static const u32 BTN_SWITCH2[21] = { XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X, XINPUT_GAMEPAD_Y,
                                     XINPUT_GAMEPAD_RIGHT_SHOULDER, B_RT, XINPUT_GAMEPAD_START, XINPUT_GAMEPAD_RIGHT_THUMB,
                                     // ... L ZL - left stick, home, capture, GR, GL, C
                                     XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_RIGHT, XINPUT_GAMEPAD_DPAD_LEFT,
                                     XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_LEFT_SHOULDER, B_LT, XINPUT_GAMEPAD_BACK,
                                     XINPUT_GAMEPAD_LEFT_THUMB, 0, 0, 0, 0, 0 };
static const u32 BTN_SONY[12] = { XINPUT_GAMEPAD_X,
                                  XINPUT_GAMEPAD_A,
                                  XINPUT_GAMEPAD_B,
                                  XINPUT_GAMEPAD_Y,
                                  XINPUT_GAMEPAD_LEFT_SHOULDER,
                                  XINPUT_GAMEPAD_RIGHT_SHOULDER,
                                  B_LT,
                                  B_RT,
                                  XINPUT_GAMEPAD_BACK,
                                  XINPUT_GAMEPAD_START,
                                  XINPUT_GAMEPAD_LEFT_THUMB,
                                  XINPUT_GAMEPAD_RIGHT_THUMB };
#include "sdl.h"
#include "shake.h"
static void SteamPads(const char* when);

// The older way (4-11). Windows takes about 25 ms to say that a joystick is not there, so this has a thread of its own and asks
// for one at a time: on the thread above it stopped everybody's controller for 0.19 s every three seconds (seen in run swap3).
// Xbox pads the direct way (0-3). With SDL only as long as Windows has more of them than SDL shows, whatever the reason; a pad
// that then comes twice is a twin (ClaimPads).
static void XRead(DWORD t, bool sdl) {
    static DWORD retry[4], less, look;
    static bool on, has[4];
    if (sdl && !on) {
        if ((int)(t - look) < 0) return;
        look = t + 1000;
    }
    int have = 0, shown = 0;
    for (int i = 0; i < 4; i++) {
        if ((int)(t - retry[i]) < 0) continue;
        Raw r = {};
        XINPUT_STATE s;
        has[i] = XGet && !XGet(i, &s);
        if (!has[i])
            retry[i] = t + 2000;
        else {
            r.ok = true;
            r.lx = s.Gamepad.sThumbLX / 32767.0f;
            r.ly = s.Gamepad.sThumbLY / 32767.0f;
            r.rx = s.Gamepad.sThumbRX / 32767.0f;
            r.ry = s.Gamepad.sThumbRY / 32767.0f;
            DeadZone(r.lx, r.ly);
            DeadZone(r.rx, r.ry);
            r.raw = s.Gamepad.wButtons;
            r.b = s.Gamepad.wButtons | (s.Gamepad.bLeftTrigger > 60 ? B_LT : 0) | (s.Gamepad.bRightTrigger > 60 ? B_RT : 0);
        }
        if (sdl && !on) r = {};
        EnterCriticalSection(&g_rawLock);
        g_raw[i] = r;
        LeaveCriticalSection(&g_rawLock);
    }
    if (!sdl || on) return;
    for (bool h : has) have += h;
    for (int j = 0; j < 8; j++) shown += g_sdl[j].pad && !g_make[12 + j];
    if (have <= shown)
        less = 0;
    else if (!less)
        less = t;
    else if (t - less > 3000) {
        on = true;
        Log("controllers: Windows has %d Xbox pads, SDL shows %d: they are read the direct way too", have, shown);
    }
}

static DWORD WINAPI JoyThread(void* p) {
    bool sdl = p != 0;
    static DWORD retry[DEVS];
    static Layout lay[DEVS];
    static float reach[DEVS][4];
    static int fails[DEVS];
    DWORD rescan = GetTickCount() + 3000, asked = 0;
    for (;; Sleep(4)) {
        DWORD t = GetTickCount();
        bool any = false;
        for (int i = 4; i < 12; i++) any |= lay[i] != L_NONE;
        if ((int)(t - rescan) >= 0) {
            rescan = t + 5000;
            if (!any) joyConfigChanged(0);
        }
        XRead(t, sdl);
        for (int i = 4; i < 12; i++) {
            if ((int)(t - retry[i]) < 0) continue;
            if (!lay[i]) {
                if (t - asked < 300) continue;
                asked = t;
            }
            Raw r = {};
            {
                int j = i - 4;
                if (!lay[i]) {
                    JOYCAPSA c;
                    if (joyGetDevCapsA(j, &c, sizeof c) || (sdl && SdlHas(c.wMid, c.wPid)) ||
                        !(lay[i] = LayoutOf(c.wMid, c.wPid))) {
                        retry[i] = t + 8000;
                        continue;
                    }
                    for (float& f : reach[i]) f = 0.62f;
                    fails[i] = 0;
                    g_make[i] = lay[i] == L_SWITCH2 ? 2 : 1;
                    Log("controller %d: %s", i, lay[i] == L_SWITCH2 ? "Nintendo Switch 2 Pro" : "PlayStation type");
                }
                JOYINFOEX q = { sizeof q, JOY_RETURNALL };
                if (joyGetPosEx(j, &q)) {
                    retry[i] = t + 500;
                    if (++fails[i] > 4) lay[i] = L_NONE;
                } else {
                    r.ok = true;
                    fails[i] = 0;
                    r.raw = q.dwButtons;
                    bool sw = lay[i] == L_SWITCH2;
                    const u32* map = sw ? BTN_SWITCH2 : BTN_SONY;
                    for (int k = 0; k < (sw ? 21 : 12); k++)
                        if (q.dwButtons & (1u << k)) r.b |= map[k];
                    if (!sw && q.dwPOV != JOY_POVCENTERED) {
                        DWORD a = q.dwPOV;
                        if (a >= 31500 || a <= 4500) r.b |= XINPUT_GAMEPAD_DPAD_UP;
                        if (a >= 4500 && a <= 13500) r.b |= XINPUT_GAMEPAD_DPAD_RIGHT;
                        if (a >= 13500 && a <= 22500) r.b |= XINPUT_GAMEPAD_DPAD_DOWN;
                        if (a >= 22500 && a <= 31500) r.b |= XINPUT_GAMEPAD_DPAD_LEFT;
                    }
                    // a Nintendo stick does not use the whole range
                    DWORD ax[4] = { q.dwXpos, q.dwYpos, sw ? q.dwUpos : q.dwZpos, q.dwRpos };
                    float v[4];
                    for (int k = 0; k < 4; k++) {
                        v[k] = ((float)ax[k] - 32767.0f) / 32767.0f;
                        if (sw) {
                            float m = fabsf(v[k]);
                            if (m > reach[i][k]) reach[i][k] = m;
                            v[k] /= reach[i][k];
                        }
                    }
                    DeadZone(v[0], v[1]);
                    DeadZone(v[2], v[3]);
                    r.lx = v[0];
                    r.ly = sw ? v[1] : -v[1];
                    r.rx = v[2];
                    r.ry = sw ? v[3] : -v[3];
                }
            }
            EnterCriticalSection(&g_rawLock);
            g_raw[i] = r;
            LeaveCriticalSection(&g_rawLock);
        }
    }
}

static DWORD WINAPI PadThread(void*) {
    SteamPads("before SDL");
    bool sdl = SdlStart();
    int slow = 0;
    DWORD before = GetTickCount();
    CloseHandle(CreateThread(0, 0, JoyThread, (void*)sdl, 0, 0));
    for (;; Sleep(4)) {
        DWORD t = GetTickCount();
        if (t - before > 80 && slow++ < 40) Log("controllers: not read for %lu ms", t - before);
        before = t;
        if (sdl) SdlRead(t);
        ShakeOut(t);
    }
}

// who may take a controller: at the start and when the page changes it. Who no longer may gives his back
static void PadsWant() {
    for (int p = 1; p <= MAXP; p++) {
        char k[8];
        sprintf_s(k, "pad%d", p);
        bool may = p <= max(g_want, OptNum(O_PLAYERS)) && (p == 1 ? Opt(O_PAD1) : Ini(k, 1) != 0), was = g_wants[p];
        static bool said[MAXP + 1];
        g_wants[p] = may;
        if (!may && g_dev[p] >= 0) {
            g_claimed[g_dev[p]] = 0;
            g_dev[p] = -1;
            memset(&g_pad[p], 0, sizeof g_pad[p]);
        }
        if (may != was || (!said[p] && p <= g_want)) {
            said[p] = true;
            Log("player %d: %s", p, may ? "may take a controller" : p == 1 ? "keyboard and mouse" : "no controller");
        }
    }
}

// Steam tells every game which controllers it wants to hand over itself (Steam Input): a list in the process's environment, which
// SDL obeys. What stands there does not reach the mod.
static void SteamPads(const char* when) {
    static char v[32768];
    *v = 0;
    DWORD n = GetEnvironmentVariableA("SDL_GAMECONTROLLER_IGNORE_DEVICES", v, sizeof v);
    int k = 0;
    for (char* p = v; *p; p++) k += *p == ',';
    Log("controllers, %s: Steam's overlay %s, on Steam's list %d (%lu characters)%s", when,
        GetModuleHandleA("gameoverlayrenderer.dll") ? "is here" : "is not here", n ? k + 1 : 0, n, Ini("padlist", 0) ? ":" : "");
    if (n && Ini("padlist", 0))
        for (DWORD i = 0; i < n && i < sizeof v; i += 900) Log("  %.900s", v + i);
    else if (n)
        Log("  Xbox 360 %d, Xbox One %d, DualShock 4 %d, DualSense %d, Switch Pro %d, Steam's own %d",
            strstr(v, "045e/0x028e") || strstr(v, "045E/0x028E") || strstr(v, "45e/0x28e"),
            strstr(v, "/0x02ff") || strstr(v, "/0x02FF") || strstr(v, "/0x0b13"), strstr(v, "/0x09cc") || strstr(v, "/0x09CC"),
            strstr(v, "/0x0ce6") || strstr(v, "/0x0CE6"), strstr(v, "/0x2009") != 0, strstr(v, "/0x11ff") != 0);
}

static void PadsInit() {
    HMODULE m = 0;
    for (const char* n : { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" })
        if (!m) m = LoadLibraryA(n);
    if (m) XGet = (XGet_t)GetProcAddress(m, "XInputGetState"), XSet = (XSet_t)GetProcAddress(m, "XInputSetState");
    InitializeCriticalSection(&g_rawLock);
    for (int& t : g_twin) t = -1;
    PadsWant();
    Log("controllers: Xbox type %s", XGet ? "ready" : "not available");
    SteamPads("at the start");
    if (!Ini("bot", 0)) CloseHandle(CreateThread(0, 0, PadThread, 0, 0, 0));
}

static Raw RawOf(int i) {
    EnterCriticalSection(&g_rawLock);
    Raw r = g_raw[i];
    LeaveCriticalSection(&g_rawLock);
    return r;
}

// once a frame: a button pressed on a free pad gives it to the first player who may have one and has none
static void ClaimPads() {
    static LONG at = -1;
    if (at == g_frame) return;
    at = g_frame;
    DWORD t = GetTickCount();
    static u32 seen[DEVS];
    static DWORD lost[5];
    // whose pad has been away for three seconds may take another
    for (int p = 1; p < 5; p++)
        if (g_dev[p] < 0 || RawOf(g_dev[p]).ok)
            lost[p] = 0;
        else if (!lost[p])
            lost[p] = t;
    for (int i = 0; i < DEVS; i++) {
        Raw r = RawOf(i);
        u32 fresh = r.raw & ~seen[i];
        if (fresh) {
            seen[i] |= fresh;
            Log("controller %d: buttons seen so far %lx (now %lx = %lx here), sticks %.2f %.2f / %.2f %.2f", i, seen[i], r.raw,
                r.b, r.lx, r.ly, r.rx, r.ry);
        }
        // two people had pressed in the same moment
        static DWORD lone[DEVS];
        if (g_twin[i] >= 0) {
            if (r.ok && (r.b & ~(B_LT | B_RT)) && !RawOf(g_twin[i]).b) {
                if (!lone[i])
                    lone[i] = t;
                else if (t - lone[i] > 70) {
                    Log("controller %d is not controller %d again: it was pressed alone", i, g_twin[i]);
                    g_twin[i] = -1;
                    lone[i] = 0;
                }
            } else
                lone[i] = 0;
        }
        if (!r.ok || !r.b || g_twin[i] >= 0 || g_naming == -3) continue;
        bool used = false;
        for (int p = 1; p < 5; p++) used |= g_dev[p] == i;
        if (used) continue;
        // one real pad can show up twice (itself and a converter's copy): a press that arrives together with another pad's is not
        // a second pad
        int twin = -1;
        for (int k = 0; k < DEVS; k++)
            if (k != i && g_claimed[k] && t - g_claimed[k] < 250) twin = k;
        if (twin >= 0) {
            g_twin[i] = twin;
            Log("controller %d is controller %d again, ignored", i, twin);
            continue;
        }
        for (int p = 1; p < 5; p++)
            if (g_wants[p] && (g_dev[p] < 0 || (lost[p] && t - lost[p] > 3000))) {
                if (g_dev[p] >= 0) g_claimed[g_dev[p]] = 0;
                lost[p] = 0;
                g_dev[p] = i;
                g_claimed[i] = t;
                Log("player %d takes controller %d", p, i);
                break;
            }
    }
}

// Test driver (bot=2): every player is driven through a pretend controller, all at the same time but each at a different step, so
// mixed-up controls show at once.
static const struct {
    float lx, ly, rx, ry;
    u32 b;
    const char* name;
} BOT[] = { { 0, 0, 0.6f, 0, 0, "turn right" }, { 0, .6f, 0, 0, 0, "walk" },
            { .6f, 0, 0, 0, 0, "step right" },  { 0, 0, 0, 0.6f, 0, "look up" },
            { 0, 1, 0, 0, 0, "run" },           { 0, 0, 0, -0.6f, 0, "look down" },
            { 0, .6f, 0, 0, B_LT, "sneak" },    { 0, 0, 0, 0, B_RT, "attack" },
            { 0, -.6f, 0, 0, 0, "walk back" },  { 0, 0, 0, 0, XINPUT_GAMEPAD_RIGHT_SHOULDER, "reload" },
            { 0, 0, 0, 0, 0, "nothing" } };

static const int BOTN = sizeof BOT / sizeof *BOT;
static const float BOTSTEP = 2;

// twice through the list, everybody starting at a different step
static int BotIndex(int player) {
    float t = (GetTickCount() - g_botStart) / 1000.0f;
    int s = (int)(t / BOTSTEP);
    return s < 2 * BOTN ? (s + 3 * (player - 1)) % BOTN : BOTN - 1;
}

static const char* BotStep() { return g_bot != 2 || g_n < 2 ? "-" : BOT[BotIndex(1)].name; }

// Random masher (bot=3): 2.5 s of a random button and direction, then 2.5 s of plain walking that must move him; three failures
// in a row = stuck.
static const struct {
    u32 b;
    const char* name;
} MASH[] = { { B_RT, "attack" },
             { XINPUT_GAMEPAD_DPAD_LEFT, "attack 2" },
             { XINPUT_GAMEPAD_RIGHT_SHOULDER, "reload" },
             { XINPUT_GAMEPAD_A, "use" },
             { XINPUT_GAMEPAD_Y, "drop" },
             { XINPUT_GAMEPAD_B, "pick up" },
             { B_LT, "sneak" },
             { XINPUT_GAMEPAD_RIGHT_THUMB, "camera" },
             { XINPUT_GAMEPAD_LEFT_THUMB, "throw" },
             { XINPUT_GAMEPAD_X, "holster" },
             { XINPUT_GAMEPAD_X, "inventory" },
             { XINPUT_GAMEPAD_LEFT_SHOULDER, "map" },
             { XINPUT_GAMEPAD_START, "pause menu" },
             { XINPUT_GAMEPAD_BACK, "briefing" } };

static struct {
    int phase, pick, fails, stuck, tries;
    float hold, dx, dy, from[3];
} g_mash[5];

static void MashPos(int player, float* pos);
static int MashState(int player);
static bool MapMine(int player);
static bool Offered(int player, char* what);
static u32 ErrandPad(int player);
static void HuntPad(Pad& p, int player, u32& b), FightPad(Pad& p, int player, u32& b), PlayPad(Pad& p, int player, u32& b);

static void Mash(Pad& p, int player, float t, u32& b) {
    auto& m = g_mash[player];
    static u32 seed = Ini("seed", 1) * 7919 + 1;
    auto rnd = [&]() {
        seed = seed * 1103515245 + 12345;
        return (seed >> 16) & 0x7FFF;
    };
    int phase = (int)(t / 2.5f);
    float in = t - phase * 2.5f;
    if (phase != m.phase) {
        bool was = m.phase & 1;
        m.phase = phase;
        float now[3];
        MashPos(player, now);
        if (was) {
            float d = sqrtf((now[0] - m.from[0]) * (now[0] - m.from[0]) + (now[2] - m.from[2]) * (now[2] - m.from[2]));
            m.tries++;
            m.fails = d < 20 && MashState(player) != 19 && !Paused() ? m.fails + 1 : 0;
            Log("mash p%d %-10s %.1fs then walked %.0f, state %d%s", player, MASH[m.pick].name, m.hold, d, MashState(player),
                m.fails >= 3 ? " STUCK" : "");
            if (m.fails == 3) m.stuck++;
        }
        if (phase & 1)
            memcpy(m.from, now, 12);
        else {
            m.pick = rnd() % (sizeof MASH / sizeof *MASH);
            m.hold = 0.1f + rnd() % 15 * 0.1f;
            m.dx = rnd() % 3 - 1.0f;
            m.dy = rnd() % 3 - 1.0f;
        }
    }
    // grab=1: whatever he can do he does at once ("use"), at most every five seconds
    static int grab = Ini("grab", 0);

    static struct {
        float at;
        bool told;
        char what[120];
    } g[5];

    auto& q = g[player];
    if (grab) {
        char w[120];
        if (t - q.at > 5 && Offered(player, w)) {
            q.at = t;
            q.told = false;
            strcpy_s(q.what, w);
            Log("grab p%d: %s", player, w);
        }
        if (q.at && t - q.at < 1.6f) {
            p.lx = p.ly = p.rx = 0;
            b = t - q.at < 0.1f ? XINPUT_GAMEPAD_A : 0;
            if (t - q.at > 1.5f && !q.told) {
                q.told = true;
                if (!Offered(player, w)) strcpy_s(w, "nothing");
                Log("grab p%d: after %s: state %d, now %s", player, q.what, MashState(player), w);
            }
            return;
        }
    }
    if ((phase & 1) && in > 0.2f && in < 0.3f && MapMine(player)) b = XINPUT_GAMEPAD_B;  // still reading the map: put it away
    if (phase & 1) {
        p.rx = in < 0.5f ? 0.8f : 0;
        p.ly = in < 0.5f ? 0 : 0.6f;
    } else {
        p.lx = m.dx;
        p.ly = m.dy;
        if (in > 0.3f && in < 0.3f + m.hold) b = MASH[m.pick].b;
        // some items further on, then taken
        const char* w = MASH[m.pick].name;
        if (!strcmp(w, "inventory")) {
            b = in > 0.3f && in < 1.9f ? XINPUT_GAMEPAD_X : 0;
            int k = (int)(m.hold * 10) % 6;
            for (int j = 0; j < k; j++)
                if (in > 0.8f + j * .2f && in < 0.88f + j * .2f) b |= XINPUT_GAMEPAD_DPAD_RIGHT;
        }
        // opened and closed again
        if (MASH[m.pick].b & (XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK))
            b = (in > 0.3f && in < 0.4f) || (in > 1.6f && in < 1.7f) ? MASH[m.pick].b : 0;
    }
}

// bot=11: a list of button presses for player 1 (keys= in the ini), also in the main menu. U D L R A B X Y, S = start, K = back,
// a digit = wait that many seconds, * = wait until all players are in a level, / = wait for the next level change, ! = press A
// every three seconds until the level changes, P = pack a weapon (pack=). Q = player leaver= takes the way out of the level
// (play.h: leave). After the last one play= goes on, if there is one
static volatile LONG g_changes;

static LONG LevelNo() { return g_changes; }

static bool g_keysDone, g_leaveKey;
static void Packed();

static u32 KeyList() {
    static char k[200];
    static int at = -1, seen;
    static DWORD next, down;
    static u32 b;
    DWORD t = GetTickCount();
    if (at < 0) {
        char f[MAX_PATH];
        sprintf_s(f, "%s\\splitscreen.ini", g_dir);
        GetPrivateProfileStringA("test", "keys", "", k, sizeof k, f);
        at = 0;
        next = t + 2000;
    }
    if ((int)(down - t) > 0) return b;
    if ((int)(next - t) > 0) return 0;
    if (!k[at]) {
        g_keysDone = true;
        return 0;
    }
    char c = k[at];
    if (c == 'P') {
        Packed();
        at++;
        return 0;
    }
    if (c == 'Q') {
        g_leaveKey = true;
        at++;
        Log("keys: 'Q'");
        return 0;
    }
    if (c == '*' && g_n < g_want) return 0;
    if (c == '/') {
        if (g_changes == seen) return 0;
    }
    if (c == '!' && g_changes == seen) {
        b = XINPUT_GAMEPAD_A;
        down = t + 100;
        next = t + 3000;
        return b;
    }
    seen = g_changes;
    at++;

    static const struct {
        char c;
        u32 b;
    } K[] = { { 'U', XINPUT_GAMEPAD_DPAD_UP },    { 'D', XINPUT_GAMEPAD_DPAD_DOWN }, { 'L', XINPUT_GAMEPAD_DPAD_LEFT },
              { 'R', XINPUT_GAMEPAD_DPAD_RIGHT }, { 'A', XINPUT_GAMEPAD_A },         { 'B', XINPUT_GAMEPAD_B },
              { 'X', XINPUT_GAMEPAD_X },          { 'Y', XINPUT_GAMEPAD_Y },         { 'S', XINPUT_GAMEPAD_START },
              { 'K', XINPUT_GAMEPAD_BACK } };

    b = 0;
    for (auto& q : K)
        if (q.c == c) b = q.b;
    next = t + (c >= '0' && c <= '9' ? (c - '0') * 1000 : 900);
    if (b) down = t + 100;
    Log("keys: '%c' (%d of %d)%s", c, at, (int)strlen(k), k[at] ? "" : ", that was the last");
    return b;
}

static bool OnTable();

static void ReadPad(Pad& p, int player) {
    u32 b = 0;
    p.lx = p.ly = p.rx = p.ry = 0;
    if (g_bot) {
        // the training mission starts with a text box that somebody has to confirm
        p.on = true;
        float t = (GetTickCount() - g_botStart) / 1000.0f;
        if (g_bot == 2) {
            auto& s = BOT[BotIndex(player)];
            p.lx = s.lx;
            p.ly = s.ly;
            p.rx = s.rx;
            p.ry = s.ry;
            b = s.b;
        }
        if (g_bot == 3 && g_n >= player)
            Mash(p, player, t, b);
        else if (g_bot == 3 && player == 1) {
            int k = (int)(t * 2);
            b = t * 2 - k < 0.2f ? k & 1 ? XINPUT_GAMEPAD_B : XINPUT_GAMEPAD_A : 0;
        }
        // last mission: player 2 shakes player 1 awake
        if (player == (g_want > 1 ? 2 : 1) && OnTable()) p.lx = GetTickCount() / 80 & 1 ? 1.0f : -1.0f;
        if (g_bot == 12) HuntPad(p, player, b);
        if (g_bot == 15) {
            FightPad(p, player, b);
            PlayPad(p, player, b);
        }
        if (g_bot == 10) b = ErrandPad(player);
        if (g_bot == 11) b = (player == 1 ? KeyList() : 0) | ErrandPad(player);
        if (g_bot == 11 && (g_keysDone || Ini("playon", 0) == 2)) FightPad(p, player, b), PlayPad(p, player, b);
        // bot=4: one player (attacker=) hits out once a second from the third second on, the others stand still: whom do the
        // guards go for?
        if (g_bot == 4) {
            static int who = Ini("attacker", 2);
            if (player == who && t > 3 && t - (int)t < 0.25f) b = B_RT;
        }
        // bot=6: inventory. One player after the other (six seconds each) holds the holster button, goes one or two items on and
        // lets go; then all once more.
        if (g_bot == 6) {
            float mine = t - 5 - (player - 1) * 6;
            if (mine > 6 * g_want) mine -= 6 * g_want;
            static bool said[5];
            bool in = mine >= 0 && mine < 3;
            if (in) {
                b = XINPUT_GAMEPAD_X;
                static int rights = Ini("rights", 0);
                for (int k = 0; k < (rights ? rights : player); k++)
                    if (mine > 1 + k * .4f && mine < 1.1f + k * .4f) b |= XINPUT_GAMEPAD_DPAD_RIGHT;
            }
            if (in != said[player]) {
                said[player] = in;
                Log("bot p%d: %s", player, in ? "holds the inventory button" : "lets go");
            }
            // then the last player opens the pause menu, goes down twice and closes it
            if (player == g_want) {
                float m = t - 5 - 12 * g_want;
                b = m > 1 && m < 1.1f || m > 5 && m < 5.1f   ? XINPUT_GAMEPAD_START
                    : m > 2 && m < 2.1f || m > 3 && m < 3.1f ? XINPUT_GAMEPAD_DPAD_DOWN
                                                             : b;
                static bool did;
                if (m > 1 && !did) {
                    did = true;
                    Log("bot p%d: opens the pause menu", player);
                }
            }
        }
        // bot=8: restart with a pad: player 2 opens the pause menu, goes down to "Restart" and presses A until the level changes;
        // afterwards everybody walks.
        if (g_bot == 8) {
            static const struct {
                float at;
                u32 b;
            } L[] = { { 5, XINPUT_GAMEPAD_START }, { 6, XINPUT_GAMEPAD_DPAD_DOWN }, { 6.6f, XINPUT_GAMEPAD_DPAD_DOWN },
                      { 7.6f, XINPUT_GAMEPAD_A },  { 9, XINPUT_GAMEPAD_DPAD_LEFT }, { 10, XINPUT_GAMEPAD_A } };

            for (int k = 0; k < sizeof L / sizeof *L; k++)
                if (player == (g_want > 1 ? 2 : 1) && t >= L[k].at && t < L[k].at + .1f) {
                    b = L[k].b;
                    static int said;
                    if (said != k + 1) {
                        said = k + 1;
                        Log("bot p%d: step %d of the restart", player, k + 1);
                    }
                }
            if (t > 25) {
                p.ly = .7f;
                p.rx = .1f * player;
            }
        }
        // bot=9 (with give=2): sniper rifles. One player after the other draws his; then one after the other: scope, zoom in, a
        // shot, scope away.
        if (g_bot == 9) {
            static const struct {
                float at;
                u32 b;
                const char* name;
            } L[] = { { 5, XINPUT_GAMEPAD_X, "draw" },
                      { 11, XINPUT_GAMEPAD_DPAD_LEFT, "scope" },
                      { 14, XINPUT_GAMEPAD_DPAD_UP, "zoom in" },
                      { 16, B_RT, "fire" },
                      { 21, XINPUT_GAMEPAD_DPAD_LEFT, "scope away" } };

            static int said[5];
            float mine = t - (player - 1) * 1.5f;
            if (mine > 8 && mine < 8.4f) p.ry = .8f;
            for (int k = 0; k < sizeof L / sizeof *L; k++)
                if (mine >= L[k].at && mine < L[k].at + .1f) {
                    b = L[k].b;
                    if (said[player] != k + 1) {
                        said[player] = k + 1;
                        Log("bot p%d: %s", player, L[k].name);
                    }
                }
        }
        // bot=7: the big menus. One player after the other (nine seconds each): pause menu, down, down, closed with the same
        // button; map, closed; briefing, closed.
        if (g_bot == 7) {
            static const struct {
                float at;
                u32 b;
                const char* name;
            } L[] = { { 0, XINPUT_GAMEPAD_START, "pause menu" },  { 1, XINPUT_GAMEPAD_DPAD_DOWN, "down" },
                      { 1.6f, XINPUT_GAMEPAD_DPAD_DOWN, "down" }, { 2.6f, XINPUT_GAMEPAD_START, "closes it" },
                      { 4, XINPUT_GAMEPAD_LEFT_SHOULDER, "map" }, { 5.4f, XINPUT_GAMEPAD_LEFT_SHOULDER, "closes it" },
                      { 6.6f, XINPUT_GAMEPAD_BACK, "briefing" },  { 7.8f, XINPUT_GAMEPAD_BACK, "closes it" } };

            static int said[5];
            float mine = t - 5 - (player - 1) * 9;
            if (mine > 4.5f && mine < 5) {
                p.lx = .8f;
                p.ry = .8f;
            }
            for (int k = 0; k < sizeof L / sizeof *L; k++)
                if (mine >= L[k].at && mine < L[k].at + .1f) {
                    b = L[k].b;
                    if (said[player] != k + 1) {
                        said[player] = k + 1;
                        Log("bot p%d: %s", player, L[k].name);
                    }
                }
        }
        // map and pause menu in the same instant
        if (g_bot == 7) {
            float z = t - 5 - 9 * g_want;
            if (z >= 0 && z < .1f) b = player == g_want ? XINPUT_GAMEPAD_LEFT_SHOULDER : player == 1 ? XINPUT_GAMEPAD_START : 0;
            if (z >= 2 && z < 2.1f && player == 1) b = XINPUT_GAMEPAD_START;
        }
        // bot=5: weapons and menus. Everybody does the same list, each a second after the one before him, so a button that
        // reaches the wrong player shows.
        if (g_bot == 5) {
            static const struct {
                float at, len;
                u32 b;
                const char* name;
                float ly;
            } L[] = { { 5, .1f, XINPUT_GAMEPAD_X, "draw" },        { 9, .1f, XINPUT_GAMEPAD_X, "holster" },
                      { 13, .1f, XINPUT_GAMEPAD_X, "draw again" }, { 17, .1f, XINPUT_GAMEPAD_Y, "drop" },
                      { 21, .1f, XINPUT_GAMEPAD_B, "pick up" },    { 25, .1f, XINPUT_GAMEPAD_Y, "drop again" },
                      { 29, 3, XINPUT_GAMEPAD_B, "pick-up list" }, { 34, .1f, XINPUT_GAMEPAD_X, "holster" },
                      { 38, .1f, XINPUT_GAMEPAD_A, "action" } };

            static int said[5];
            float mine = t - (player - 1);
            for (int k = 0; k < sizeof L / sizeof *L; k++)
                if (mine >= L[k].at && mine < L[k].at + L[k].len) {
                    b = L[k].b;
                    p.ly = L[k].ly;
                    if (said[player] != k + 1) {
                        said[player] = k + 1;
                        Log("bot p%d: %s", player, L[k].name);
                    }
                }
        }
    } else {
        ClaimPads();
        int i = g_dev[player];
        p.on = false;
        if (i >= 0) {
            Raw r = RawOf(i);
            if (r.ok) {
                p.on = true;
                p.lx = r.lx;
                p.ly = r.ly;
                p.rx = r.rx;
                p.ry = r.ry;
                b = r.b;
            }
        }
        static bool said[5];
        if (p.on != said[player]) {
            said[player] = p.on;
            Log("player %d's controller %s", player, p.on ? "connected" : "gone");
        }
    }
    // Test early=1: real people do not wait until everybody is in the level. From the first moment of a level until 2 s after the
    // others have appeared player 1 (early=2: everybody) walks and keeps pressing something, another thing after every restart;
    // every eighth time a bit of everything.
    {
        static int early = Ini("early", 0);
        static LONG level = -1;
        static DWORD since;
        if (early && (player == 1 || early > 1)) {
            if (g_n < max(g_want, 1)) since = GetTickCount();
            if (GetTickCount() - since < 2000) {
                static const u32 WHAT[] = { 0,
                                            XINPUT_GAMEPAD_X,
                                            XINPUT_GAMEPAD_LEFT_SHOULDER,
                                            XINPUT_GAMEPAD_START,
                                            XINPUT_GAMEPAD_A,
                                            XINPUT_GAMEPAD_Y,
                                            XINPUT_GAMEPAD_BACK,
                                            XINPUT_GAMEPAD_RIGHT_SHOULDER };
                DWORD t = GetTickCount();
                int k = (g_changes + Ini("earlyfrom", 0)) % 9;
                u32 w = k < 8 ? WHAT[k] : WHAT[t / 200 % 8];
                if (level != g_changes) {
                    level = g_changes;
                    Log("test: player %d is busy before the others are there, kind %d", player, k);
                }
                p.ly = 1;
                p.lx = (t / 700 & 1) ? 0.5f : -0.5f;
                p.rx = (t / 900 & 1) ? 0.6f : 0;
                if (t % 200 < 90) b |= w;
                if (k == 0 || k == 8) b |= B_RT;
            }
        }
    }
    // test: players 2 to 4 draw what they used last
    {
        static int at = Ini("draw", 0);
        float t = (GetTickCount() - g_botStart) / 1000.0f;
        if (at && g_n >= g_want && player > 1 && t > at + player && t < at + player + .12f) b |= XINPUT_GAMEPAD_X;
    }
    // test: that player holds both sticks in
    {
        static int at = Ini("sticks", 0), of = Ini("sticksof", 3);
        float t = (GetTickCount() - g_botStart) / 1000.0f;
        if (at && g_n >= of && player == of && t > at && t < at + 1.4f)
            b |= XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB;
    }
    // rescue button, see gather.h
    static DWORD both[5];
    static bool called[5];
    const u32 STICKS = XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB;
    if ((b & STICKS) == STICKS) {
        DWORD t = GetTickCount();
        if (!both[player])
            both[player] = t;
        else if (t - both[player] > 1000 && !called[player]) {
            called[player] = true;
            g_call = player;
        }
        b &= ~STICKS;
    } else
        both[player] = 0, called[player] = false;
    // asks for the controllers, see swap.h
    {
        const u32 MENUS = XINPUT_GAMEPAD_START | XINPUT_GAMEPAD_BACK;
        if ((b & MENUS) == MENUS) b &= ~MENUS;
    }
    // direction from the stick, walk or run from how far
    float push = sqrtf(p.lx * p.lx + p.ly * p.ly);
    p.run = push > 0.85f;
    if (push > 0) {
        p.lx /= push;
        p.ly /= push;
    }
    p.was = p.now;
    p.now = b;
    p.tap = b & ~p.was;
    p.rel = p.was & ~b;
    p.fast = p.held = 0;
    DWORD t = GetTickCount();
    for (int k = 0; k < 18; k++) {
        u32 m = 1u << k;
        if (p.tap & m) p.since[k] = t;
        DWORD d = t - p.since[k];
        if ((p.rel & m) && d < 250) p.fast |= m;
        static DWORD fired[5][18];
        if ((b & m) && d >= 250 && fired[player][k] != p.since[k]) {
            fired[player][k] = p.since[k];
            p.held |= m;
        }
    }
}

static Pad& PadOf(int player) {
    static LONG at[5] = { -1, -1, -1, -1, -1 };
    Pad& p = g_pad[player];
    if (at[player] != g_frame) {
        at[player] = g_frame;
        ReadPad(p, player);
    }
    return p;
}

static bool PadAxis(Pad& p, const char* n, float* v) {
    static LONG at = -1;
    static float dt = 1;
    static LARGE_INTEGER last;
    if (at != g_frame) {
        at = g_frame;
        LARGE_INTEGER q, f;
        QueryPerformanceCounter(&q);
        QueryPerformanceFrequency(&f);
        dt = (float)((q.QuadPart - last.QuadPart) * 60.0 / f.QuadPart);
        last = q;
        if (dt > 3) dt = 3;
    }
    if (!strcmp(n, "MoveVer"))
        *v = p.ly;
    else if (!strcmp(n, "MoveHor"))
        *v = p.lx;
    else if (!strcmp(n, "Stick1v"))
        *v = -p.ly;
    else if (!strcmp(n, "Stick1h"))
        *v = p.lx;
    else if (!strcmp(n, "Analog_Horizontal"))
        *v = p.lx;
    else if (!strcmp(n, "Analog_Vertical"))
        *v = -p.ly;
    else if (!strcmp(n, "StatUp"))
        *v = p.ry;
    else if (!strcmp(n, "StatLeft"))
        *v = p.rx;
    else if (!strcmp(n, "StatInA"))
        *v = p.ly;
    else if (!strncmp(n, "MapC", 4) || !strncmp(n, "MapM", 4)) {
        float x = !strcmp(n, "MapCameraRight")  ? p.lx
                  : !strcmp(n, "MapCameraLeft") ? -p.lx
                  : !strcmp(n, "MapCameraUp")   ? p.ly
                  : !strcmp(n, "MapCameraDown") ? -p.ly
                  : !strcmp(n, "MapMoveUp")     ? p.ry
                  : !strcmp(n, "MapMoveDown")   ? -p.ry
                                                : 0;
        *v = x > 0 ? x * dt : 0;
    } else if (!strcmp(n, "TurnHor"))
        *v = p.rx * fabsf(p.rx) * 14 * OptNum(O_TURN + max(1, g_player) - 1) / 100.0f * dt;
    else if (!strcmp(n, "TurnVer"))
        *v = -p.ry * fabsf(p.ry) * 9 * OptNum(O_TURN + max(1, g_player) - 1) / 100.0f *
             (Opt(O_INVERT + max(1, g_player) - 1) ? -1 : 1) * dt;
    else
        return false;
    // the game takes them for the mouse: its speed and "invert" (PC 0x62C2B1) are player 1's and not meant for the controllers,
    // which have settings of their own
    if (n[0] == 'T') {
        float s = *(float*)0x8ABA98;
        if (s > 0.05f) *v /= s;
        if (*(u8*)(n[4] == 'H' ? 0x8ABA8C : 0x8ABA90)) *v = -*v;
    }
    return true;  // these two are mouse steps per frame
}

// LONGPRESS: once, after a quarter of a second. HELD: from then on until it is let go (guide: actions_new.cpp, eHOLDDOWN)
enum Kind { HOLD, TAP, FAST, LONGPRESS, RELEASE, HELD };

// The original console layout (Open Blood Money, pcpadbindings.cpp) on an Xbox pad, with bumpers and triggers changed over so
// that the right trigger fires.
// cross = A, circle = B, square = X, triangle = Y. Running has no button: push the stick all the way.
static const u32 P_A = XINPUT_GAMEPAD_A, P_B = XINPUT_GAMEPAD_B, P_X = XINPUT_GAMEPAD_X, P_Y = XINPUT_GAMEPAD_Y,
                 P_LS = XINPUT_GAMEPAD_LEFT_THUMB, P_RS = XINPUT_GAMEPAD_RIGHT_THUMB, P_LB = XINPUT_GAMEPAD_LEFT_SHOULDER,
                 P_RB = XINPUT_GAMEPAD_RIGHT_SHOULDER, P_UP = XINPUT_GAMEPAD_DPAD_UP, P_DOWN = XINPUT_GAMEPAD_DPAD_DOWN,
                 P_LEFT = XINPUT_GAMEPAD_DPAD_LEFT, P_RIGHT = XINPUT_GAMEPAD_DPAD_RIGHT;

static const struct {
    const char* name;
    u32 b;
    Kind k;
} MAP[] = {
    { "FireWeapon", B_RT, HOLD },
    { "FireWeapon2", P_LEFT | P_RIGHT, HOLD },
    { "ReloadWeapon", P_RB, TAP },
    { "CrouchSneak", B_LT, HOLD },
    { "CancelExit", P_Y, TAP },
    { "UseAction", P_A, FAST },
    { "PickupItem", P_B, FAST },
    { "DropItem", P_Y, TAP },
    { "DropBody", P_Y, TAP },
    { "ThrowItem", P_LS, HELD },
    { "ToggleCamera", P_RS, TAP },
    { "CameraZoomIn", P_UP, TAP },
    { "CameraZoomOut", P_DOWN, TAP },
    // read by the menus and the HUD, which only ask on player 1's behalf for now
    { "Holster", P_X, FAST },
    { "InventoryMenuOpen", P_X, LONGPRESS },
    { "InventoryMenuClose", P_X, RELEASE },
    { "ScopeHolster", P_X, TAP },
    { "PickupFast", P_B, FAST },
    { "PickupMenuOpen", P_B, LONGPRESS },
    { "PickupMenuClose", P_B, RELEASE },
    { "ActionMenuFast", P_A, FAST },
    { "ActionMenuOpen", P_A, LONGPRESS },
    { "ActionMenuClose", P_A, RELEASE },
    { "ContainerMenuClose", P_A, RELEASE },
    { "IngameMenu", XINPUT_GAMEPAD_START, TAP },
    { "Briefing", XINPUT_GAMEPAD_BACK, TAP },
    { "Map", P_LB, FAST },
    { "MenuRight", P_RIGHT, TAP },
    { "MenuLeft", P_LEFT, TAP },
    { "MenuUp", P_UP, TAP },
    { "MenuDown", P_DOWN, TAP },
    { "Accept", P_A, TAP },
    { "Enter", P_A, TAP },
    { "Back", P_Y, FAST },
    // the game's windows: main menu, pause menu, briefing, inventory (guide: wininput.cpp)
    { "ZW_UP", P_UP, HOLD },
    { "ZW_DOWN", P_DOWN, HOLD },
    { "ZW_LEFT", P_LEFT, HOLD },
    { "ZW_RIGHT", P_RIGHT, HOLD },
    { "ZW_SELECT", P_A, HOLD },
    { "ZW_CANCEL", P_B | P_Y, HOLD },
    { "ZW_START", XINPUT_GAMEPAD_START, TAP },
    { "ZW_L1", P_LB, TAP },
    { "ZW_R1", P_RB, TAP },
    { "StatContinue", P_A, TAP },
    { "StatIn", P_UP, TAP },
    { "StatOut", P_DOWN, TAP },  // the newspaper, as on the consoles
    // cut scenes and films, as on the consoles (guide: CutSequenceActionMap, VideoActionMap)
    { "DropCutSequence", P_A | XINPUT_GAMEPAD_START, TAP },
    { "DropCutSequence11", P_A, TAP },
    { "DropCutSequence22", XINPUT_GAMEPAD_START, TAP },
    { "DropVideo", P_A | XINPUT_GAMEPAD_START, TAP },
    // the map (guide: CIngameMap): B or the left bumper closes it, D-pad = floors, A = list of maps, Y = legend; moving and
    // zooming with the sticks (PadAxis)
    { "Menu", P_B | XINPUT_GAMEPAD_START, TAP },
    { "MapPrev", P_LEFT | P_UP, TAP },
    { "MapNext", P_RIGHT | P_DOWN, TAP },
    { "MapSelect", P_A, TAP },
    { "MapLegend", P_Y, TAP }
};

// the buttons that can change places, and which one each player uses instead (buttons.h)
static const int BTN_N = 10;
static const u32 BTN[BTN_N] = { B_RT, P_RB, B_LT, P_LB, P_A, P_B, P_X, P_Y, P_LS, P_RS };
static u8 g_btn[5][BTN_N];

static u32 Mine(Pad& p, u32 b) {
    const u8* m = g_btn[&p - g_pad < 5 && &p >= g_pad ? &p - g_pad : 0];
    u32 r = b;
    for (int k = 0; k < BTN_N; k++) r &= ~BTN[k];
    for (int k = 0; k < BTN_N; k++)
        if (b & BTN[k]) r |= BTN[m[k]];
    return r;
}

static bool PadButton(Pad& p, const char* n) {
    if (g_bot == 2 && g_player == 1 && !strcmp(n, "IngameMenu")) {
        static int fired, when = Ini("menu", 0);
        int t = (GetTickCount() - g_botStart) / 1000;
        if (when && t >= when && t < when + 3 && fired == 0) {
            fired = 1;
            Log("bot opens the menu");
            return true;
        }
    }
    if (!strcmp(n, "Run")) return p.run;
    static const int PLAY = [] {
        int k = 0;
        while (strcmp(MAP[k].name, "Map")) k++;
        return k;
    }();
    for (auto& m : MAP)
        if (!strcmp(n, m.name)) {
            const u32 b = &m - MAP <= PLAY ? Mine(p, m.b) : m.b;
            switch (m.k) {
            case HOLD:
                return (p.now & b) != 0;
            case TAP:
                return (p.tap & b) != 0;
            case FAST:
                return (p.fast & b) != 0;
            case LONGPRESS:
                return (p.held & b) != 0;
            case RELEASE:
                return (p.rel & b) != 0;
            case HELD: {
                DWORD t = GetTickCount();
                for (int k = 0; k < 18; k++)
                    if ((p.now & b & 1u << k) && t - p.since[k] >= 250) return true;
                return false;
            }
            }
        }
    return false;
}
