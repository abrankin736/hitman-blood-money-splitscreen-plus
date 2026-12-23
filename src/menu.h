// The options of the mod, opened from the game's pause menu with X (controller, square on a PlayStation pad) or F8. While it is up the game's own menu gets no input.
static struct { bool open, wait; int at; } g_menu;
static u32 MenuKeys() {      // what is down now, over all controllers and the keyboard
    u32 b = 0; for (int i = 1; i <= g_want; i++) { Pad& q = PadOf(i); if (q.on) { b |= q.now & (P_UP | P_DOWN | P_LEFT | P_RIGHT | P_A | P_B | P_X | P_Y); if (q.ly > 0.6f) b |= P_UP; if (q.ly < -0.6f) b |= P_DOWN; } }
    HWND f = GetForegroundWindow(); DWORD pid = 0; GetWindowThreadProcessId(f, &pid); if (pid != GetCurrentProcessId()) return b; static const struct { int key; u32 b; } K[] = { { VK_UP, P_UP }, { VK_DOWN, P_DOWN }, { VK_LEFT, P_LEFT }, { VK_RIGHT, P_RIGHT }, { VK_RETURN, P_A }, { VK_SPACE, P_A }, { VK_ESCAPE, P_B }, { VK_F8, P_X } };
    for (auto& k : K) if (GetAsyncKeyState(k.key) & 0x8000) b |= k.b; return b; }
static void MenuFrame() {
    static u32 was; bool paused = g_n > 1 && (UiState() & 4); if (!paused && !g_menu.open && !g_menu.wait) { was = ~0u; return; } u32 now = MenuKeys(), tap = now & ~was; was = now; if (g_menu.wait && !now) g_menu.wait = false;
    if (!paused) { g_menu.open = false; return; } if (!g_menu.open) { if (tap & P_X) { g_menu.open = true; g_menu.wait = true; g_menu.at = 0; Log("options menu opened"); } return; }
    if (tap & P_UP) g_menu.at = (g_menu.at + O_N) % (O_N + 1); if (tap & P_DOWN) g_menu.at = (g_menu.at + 1) % (O_N + 1);
    if ((tap & (P_B | P_X | P_Y)) || (g_menu.at == O_N && (tap & P_A))) { g_menu.open = false; g_menu.wait = true; Log("options menu closed"); return; } if (g_menu.at < O_N && (tap & (P_A | P_LEFT | P_RIGHT))) OptSet(g_menu.at, !Opt(g_menu.at)); }
static bool MenuEats() { return g_menu.open || g_menu.wait; }      // wait: until the buttons that closed it are up again
static void MenuDraw(IDirect3DDevice9* d, IDirect3DSurface9* rt, int W, int H) {
    if (g_n < 2 || !(UiState() & 4)) return; if (!g_menu.open) { RECT r = { 0, H * 94 / 100, W, H }; OvText(1, r, "Split screen options: X on a controller, or F8", 0xFFFFFFFF, DT_CENTER | DT_TOP); return; }
    int line = H / 18, h = line * (O_N + 4), top = (H - h) / 2, left = W * 20 / 100, right = W * 80 / 100; OvText(2, { left, top + line / 2, right, top + line * 2 }, "Split screen options", 0xFFFFFFFF, DT_CENTER | DT_TOP);
    for (int k = 0; k <= O_N; k++) { int y = top + line * (2 + k) + line / 4; bool at = k == g_menu.at; RECT r = { left + W / 40, y, right - W / 40, y + line }; OvText(1, r, k < O_N ? g_opt[k].text : "Back", at ? 0xFFFFD060 : 0xFFC0C0C0, DT_LEFT | DT_TOP); if (k < O_N) OvText(1, r, Opt(k) ? "On" : "Off", at ? 0xFFFFD060 : 0xFFC0C0C0, DT_RIGHT | DT_TOP); }
}
static void MenuBox(IDirect3DDevice9* d, IDirect3DSurface9* rt, int W, int H) { if (!g_menu.open) return; int line = H / 18, h = line * (O_N + 4), top = (H - h) / 2; RECT r = { W * 20 / 100, top, W * 80 / 100, top + h }; d->ColorFill(rt, &r, 0xFF26282B); }
static void Overlay(IDirect3DDevice9* d, IDirect3DSurface9* rt, int W, int H) {      // on the finished picture
    if (!d || !rt || g_n < 2) return; bool dying = false; for (int i = 1; i <= g_n; i++) dying |= P[i].geom[0x13F4] != 0; if (!dying && !InvAny() && !(UiState() & 4)) return; if (!OvReady(d, H)) return;
    IDirect3DSurface9 *was = 0, *depth = 0; d->GetRenderTarget(0, &was); d->SetRenderTarget(0, rt); MenuBox(d, rt, W, H); bool mine = SUCCEEDED(d->BeginScene()); static int said; if (said++ < 1) Log("text of our own: first drawn, scene %s", mine ? "ours" : "the game's"); DyingText(W, H); InvText(W, H); MenuDraw(d, rt, W, H); if (mine) d->EndScene(); if (was) { d->SetRenderTarget(0, was); was->Release(); }
}
