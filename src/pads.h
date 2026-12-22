// Controllers. The game asks for its controls by name ("Run", "FireWeapon"), so a pad is just an answer to those names, one per player.
#include <xinput.h>
struct Pad { bool on, run; float lx, ly, rx, ry; u32 now, was; DWORD since[18]; u32 fast, held, rel, tap; };
enum { B_LT = 0x10000, B_RT = 0x20000 };
static Pad g_pad[5]; static int g_padOf[5] = { 0, -1, 0, 1, 2 };      // [player] = controller number, -1 = keyboard and mouse only
typedef DWORD(WINAPI* XGet_t)(DWORD, XINPUT_STATE*); static XGet_t XGet; static float g_turnSpeed;
static void PadsInit() {
    HMODULE m = LoadLibraryA("xinput1_3.dll"); if (m) XGet = (XGet_t)GetProcAddress(m, "XInputGetState");
    g_padOf[1] = Ini("pad1", 0) - 1; g_padOf[2] = Ini("pad2", 1) - 1; g_turnSpeed = Ini("turn", 100) / 100.0f; Log("controllers %s: player 1 %d, player 2 %d (-1 = none)", XGet ? "ready" : "not available", g_padOf[1], g_padOf[2]);
}
static float Dead(SHORT v) { float f = v / 32767.0f, a = fabsf(f); return a < 0.24f ? 0 : (f < 0 ? -1 : 1) * (a > 1 ? 1 : (a - 0.24f) / 0.76f); }
// Test driver (bot=2): both players are driven through pretend controllers, so the same mapping is tested.
static const struct { int from, to, who; float lx, ly, rx; u32 b; const char* name; } BOT[] = {
    { 0, 3, 2, 0, 0, 0.5f, 0, "p2 turns" }, { 3, 6, 2, 0, .5f, 0, 0, "p2 walks" }, { 6, 9, 1, 0, 0, 0.5f, 0, "p1 turns" }, { 9, 12, 1, 0, .5f, 0, 0, "p1 walks" },
    { 12, 15, 2, 0, 1, 0, 0, "p2 runs" }, { 15, 18, 2, 0, .5f, 0, B_LT, "p2 sneaks" }, { 18, 21, 1, 0, 1, 0, 0, "p1 runs" }, { 21, 24, 1, 0, .5f, 0, B_LT, "p1 sneaks" },
    { 25, 26, 2, 0, 0, 0, B_RT, "p2 attack" }, { 28, 29, 1, 0, 0, 0, B_RT, "p1 attack" }, { 31, 32, 2, 0, 0, 0, XINPUT_GAMEPAD_RIGHT_SHOULDER, "p2 reload" }, { 34, 36, 1, 0, -.5f, 0, 0, "p1 walks back" }, { 36, 38, 2, 0, -.5f, 0, 0, "p2 walks back" } };
static const char* BotStep() { if (g_bot != 2 || !g_p2) return "-"; int t = (GetTickCount() - g_botStart) / 1000; for (auto& s : BOT) if (t >= s.from && t < s.to) return s.name; return "nobody"; }
// Random masher (bot=3): 2.5 s of a random button and direction, then 2.5 s of plain walking that must move him; three failures in a row = stuck.
static const struct { u32 b; const char* name; } MASH[] = { { B_RT, "attack" }, { XINPUT_GAMEPAD_DPAD_LEFT, "attack 2" }, { XINPUT_GAMEPAD_RIGHT_SHOULDER, "reload" }, { XINPUT_GAMEPAD_A, "use" }, { XINPUT_GAMEPAD_Y, "drop" }, { XINPUT_GAMEPAD_B, "pick up" },
    { B_LT, "sneak" }, { XINPUT_GAMEPAD_RIGHT_THUMB, "camera" }, { XINPUT_GAMEPAD_LEFT_THUMB, "throw" }, { XINPUT_GAMEPAD_X, "holster" } };
static struct { int phase, pick, fails, stuck, tries; float hold, dx, dy, from[3]; } g_mash[5];
static void MashPos(int player, float* pos); static int MashState(int player);
static void Mash(Pad& p, int player, float t, u32& b) {
    auto& m = g_mash[player]; static u32 seed = Ini("seed", 1) * 7919 + 1; auto rnd = [&]() { seed = seed * 1103515245 + 12345; return (seed >> 16) & 0x7FFF; }; int phase = (int)(t / 2.5f); float in = t - phase * 2.5f;
    if (phase != m.phase) { bool was = m.phase & 1; m.phase = phase; float now[3]; MashPos(player, now);
        if (was) { float d = sqrtf((now[0] - m.from[0]) * (now[0] - m.from[0]) + (now[2] - m.from[2]) * (now[2] - m.from[2])); m.tries++; m.fails = d < 20 ? m.fails + 1 : 0; Log("mash p%d %-10s %.1fs then walked %.0f, state %d%s", player, MASH[m.pick].name, m.hold, d, MashState(player), m.fails >= 3 ? " STUCK" : ""); if (m.fails == 3) m.stuck++; }
        if (phase & 1) memcpy(m.from, now, 12); else { m.pick = rnd() % (sizeof MASH / sizeof *MASH); m.hold = 0.1f + rnd() % 15 * 0.1f; m.dx = rnd() % 3 - 1.0f; m.dy = rnd() % 3 - 1.0f; } }
    if (phase & 1) { p.rx = in < 0.5f ? 0.8f : 0; p.ly = in < 0.5f ? 0 : 0.6f; } else { p.lx = m.dx; p.ly = m.dy; if (in > 0.3f && in < 0.3f + m.hold) b = MASH[m.pick].b; }
}
static void ReadPad(Pad& p, int player) {
    u32 b = 0; p.lx = p.ly = p.rx = p.ry = 0;
    if (g_bot) {
        p.on = true; float t = (GetTickCount() - g_botStart) / 1000.0f; if (g_bot == 2) for (auto& s : BOT) if (s.who == player && t >= s.from && t < s.to) { p.lx = s.lx; p.ly = s.ly; p.rx = s.rx; b = s.b; } if (g_bot == 3) Mash(p, player, t, b);
    } else {
        int i = g_padOf[player]; static DWORD retry[4]; p.on = false; XINPUT_STATE s; DWORD t = GetTickCount();
        if (XGet && i >= 0 && i < 4 && (int)(t - retry[i]) >= 0) { if (XGet(i, &s)) retry[i] = t + 2000; else { p.on = true; p.lx = Dead(s.Gamepad.sThumbLX); p.ly = Dead(s.Gamepad.sThumbLY); p.rx = Dead(s.Gamepad.sThumbRX); p.ry = Dead(s.Gamepad.sThumbRY);
            b = s.Gamepad.wButtons | (s.Gamepad.bLeftTrigger > 60 ? B_LT : 0) | (s.Gamepad.bRightTrigger > 60 ? B_RT : 0); } }
        static bool said[5]; if (p.on != said[player]) { said[player] = p.on; Log("player %d's controller %s", player, p.on ? "connected" : "gone"); }
    }
    float push = sqrtf(p.lx * p.lx + p.ly * p.ly); p.run = push > 0.85f; if (push > 0) { p.lx /= push; p.ly /= push; }      // direction from the stick, walk or run from how far
    p.was = p.now; p.now = b; p.tap = b & ~p.was; p.rel = p.was & ~b; p.fast = p.held = 0; DWORD t = GetTickCount();
    for (int k = 0; k < 18; k++) { u32 m = 1u << k; if (p.tap & m) p.since[k] = t; DWORD d = t - p.since[k]; if ((p.rel & m) && d < 250) p.fast |= m; static DWORD fired[5][18]; if ((b & m) && d >= 250 && fired[player][k] != p.since[k]) { fired[player][k] = p.since[k]; p.held |= m; } }
}
static Pad& PadOf(int player) { static LONG at[5] = { -1, -1, -1, -1, -1 }; Pad& p = g_pad[player]; if (at[player] != g_frame) { at[player] = g_frame; ReadPad(p, player); } return p; }
static bool PadAxis(Pad& p, const char* n, float* v) {
    static LONG at = -1; static float dt = 1; static LARGE_INTEGER last; if (at != g_frame) { at = g_frame; LARGE_INTEGER q, f; QueryPerformanceCounter(&q); QueryPerformanceFrequency(&f); dt = (float)((q.QuadPart - last.QuadPart) * 60.0 / f.QuadPart); last = q; if (dt > 3) dt = 3; }
    if (!strcmp(n, "MoveVer")) *v = p.ly; else if (!strcmp(n, "MoveHor")) *v = -p.lx; else if (!strcmp(n, "Stick1v")) *v = -p.ly; else if (!strcmp(n, "Stick1h")) *v = p.lx;
    else if (!strcmp(n, "TurnHor")) *v = p.rx * fabsf(p.rx) * 14 * g_turnSpeed * dt; else if (!strcmp(n, "TurnVer")) *v = -p.ry * fabsf(p.ry) * 9 * g_turnSpeed * dt; else return false; return true;      // these two are mouse steps per frame
}
enum Kind { HOLD, TAP, FAST, LONGPRESS, RELEASE };
// The original console layout (Open Blood Money, pcpadbindings.cpp) on an Xbox pad, with bumpers and triggers changed over so that the right trigger fires.
// cross = A, circle = B, square = X, triangle = Y. Running has no button: push the stick all the way.
static const u32 P_A = XINPUT_GAMEPAD_A, P_B = XINPUT_GAMEPAD_B, P_X = XINPUT_GAMEPAD_X, P_Y = XINPUT_GAMEPAD_Y, P_LS = XINPUT_GAMEPAD_LEFT_THUMB, P_RS = XINPUT_GAMEPAD_RIGHT_THUMB, P_LB = XINPUT_GAMEPAD_LEFT_SHOULDER, P_RB = XINPUT_GAMEPAD_RIGHT_SHOULDER,
    P_UP = XINPUT_GAMEPAD_DPAD_UP, P_DOWN = XINPUT_GAMEPAD_DPAD_DOWN, P_LEFT = XINPUT_GAMEPAD_DPAD_LEFT, P_RIGHT = XINPUT_GAMEPAD_DPAD_RIGHT;
static const struct { const char* name; u32 b; Kind k; } MAP[] = {
    { "FireWeapon", B_RT, HOLD }, { "FireWeapon2", P_LEFT | P_RIGHT, HOLD }, { "ReloadWeapon", P_RB, TAP }, { "CrouchSneak", B_LT, HOLD }, { "CancelExit", P_Y, TAP }, { "UseAction", P_A, FAST }, { "PickupItem", P_B, FAST },
    { "DropItem", P_Y, TAP }, { "DropBody", P_Y, TAP }, { "ThrowItem", P_LS, LONGPRESS }, { "ToggleCamera", P_RS, TAP }, { "CameraZoomIn", P_UP, TAP }, { "CameraZoomOut", P_DOWN, TAP },
    // read by the menus and the HUD, which only ask on player 1's behalf for now
    { "Holster", P_X, FAST }, { "InventoryMenuOpen", P_X, LONGPRESS }, { "InventoryMenuClose", P_X, RELEASE }, { "PickupFast", P_B, FAST }, { "PickupMenuOpen", P_B, LONGPRESS }, { "PickupMenuClose", P_B, RELEASE },
    { "ActionMenuFast", P_A, FAST }, { "ActionMenuOpen", P_A, LONGPRESS }, { "ActionMenuClose", P_A, RELEASE }, { "ContainerMenuClose", P_A, RELEASE }, { "IngameMenu", XINPUT_GAMEPAD_START, TAP }, { "Briefing", XINPUT_GAMEPAD_BACK, TAP }, { "Map", P_LB, TAP },
    { "MenuRight", P_RIGHT, TAP }, { "MenuLeft", P_LEFT, TAP }, { "MenuUp", P_UP, TAP }, { "MenuDown", P_DOWN, TAP }, { "Accept", P_A, TAP }, { "Enter", P_A, TAP }, { "Back", P_Y, FAST } };
static bool PadButton(Pad& p, const char* n) {
    if (g_bot == 2 && g_player == 1 && !strcmp(n, "IngameMenu")) { static int fired; int t = (GetTickCount() - g_botStart) / 1000; if (t >= 40 && t < 43 && fired == 0) { fired = 1; Log("bot opens the menu"); return true; } }
    if (!strcmp(n, "Run")) return p.run; for (auto& m : MAP) if (!strcmp(n, m.name)) switch (m.k) { case HOLD: return (p.now & m.b) != 0; case TAP: return (p.tap & m.b) != 0; case FAST: return (p.fast & m.b) != 0; case LONGPRESS: return (p.held & m.b) != 0; case RELEASE: return (p.rel & m.b) != 0; }
    return false;
}
