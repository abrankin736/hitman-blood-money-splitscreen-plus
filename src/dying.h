// Dying (guide: ZHitman3::ActivateDeathSequence 0x5F9080, UpdateDeathSequence 0x5F9380, AbortDeathSequence 0x5F9250). At 0 health 47 has a last stand: the whole game runs at a fifth of its speed, he has 2 s of that time (10 s for us), and three head shots save him.
// With several players that slowed everybody down (option O_SLOW). And here a partner can save him (O_REVIVE): press the action button beside him and stay there for three seconds. What saves him is the game's own GiveHealth (0x5FB880), which ends a last stand, as the painkillers do.
// 47: +0x13F4 last stand runs, +0x13F8 since (game time, 1024 = 1 s), +0x1404 speed 0.2, +0x1408 time 2.0, +0x140C head shots, +0x1410 needed 3. Ours, not the game's: 20 s to be saved, 3 s beside him, 150 away, 30 % health.
static const float SAVE_WITHIN = 20, SAVE_TAKES = 3, SAVE_NEAR = 150, SAVE_HEALTH = 0.3f;
static struct { u8* geom; float speed, time; } g_stand[MAXP + 1]; static struct { int by; float done; } g_save[MAXP + 1];
static bool Dying(int i) { return P[i].geom[0x13F4] && !(*(u32*)(P[i].geom + 0x3D8) & 0x40000); }      // 0x40000: dead already
static float DyingLeft(int i) { u8* g = P[i].geom; float speed = *(float*)(g + 0x1404); return (*(int*)(g + 0x13F8) / 1024.0f + *(float*)(g + 0x1408) - *(int*)(*(u8**)0x81F820 + 0x48) / 1024.0f) / (speed > 0 ? speed : 1); }
static bool Fit(int i) { return Health(P[i].geom) > 0 && !P[i].geom[0x13F4] && !(*(u32*)(P[i].geom + 0x3D8) & 0x40000); }
static float Between(int a, int b) { float p[3], q[3]; WorldPos(P[a].geom, p); WorldPos(P[b].geom, q); return sqrtf((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2])); }
static void DyingFrame() {      // once a frame
    static DWORD last; DWORD now = GetTickCount(); float dt = min(0.1f, (now - last) / 1000.0f); last = now; if (g_n < 2) return;
    for (int i = 1; i <= g_n; i++) { u8* g = P[i].geom; float &speed = *(float*)(g + 0x1404), &time = *(float*)(g + 0x1408); auto& own = g_stand[i];
        if (own.geom != g) { own = { g, speed, time }; g_save[i] = { 0, 0 }; if (i == 1 || speed != 0.2f || time != 2) Log("last stand of player %d: speed %.2f, %.1f s", i, speed, time); }
        static bool was[MAXP + 1]; bool is = Dying(i); if (is != was[i]) { was[i] = is; g_save[i] = { 0, 0 }; Log("player %d %s (game speed %.2f)", i, is ? "is dying" : Fit(i) ? "lives on" : "is dead", *(float*)(*(u8**)0x81F820 + 0xB28)); }
        if (!g[0x13F4]) { bool slow = Opt(O_SLOW); speed = slow ? own.speed : 1; time = (Opt(O_REVIVE) ? SAVE_WITHIN : own.speed > 0 ? own.time / own.speed : own.time) * speed; continue; }
        if (!is || !Opt(O_REVIVE) || Paused()) continue; auto& s = g_save[i];
        if (s.by && (!Fit(s.by) || Between(i, s.by) > SAVE_NEAR * 1.3f)) { Log("player %d stops saving player %d", s.by, i); s = { 0, 0 }; }
        for (int j = 1; j <= g_n && !s.by; j++) if (j != i && now - g_acted[j] < 300 && Fit(j) && Between(i, j) < SAVE_NEAR) { s = { j, 0 }; Log("player %d begins to save player %d", j, i); }
        if (s.by && (s.done += dt) >= SAVE_TAKES) { int by = s.by; s = { 0, 0 }; AsPlayer(i, [&] { ((void(__fastcall*)(void*, void*, float, bool))0x5FB880)(P[i].geom, 0, *(float*)(P[i].geom + 0xFA8) * SAVE_HEALTH, false); }); Log("player %d has saved player %d: health %.0f, game speed %.2f", by, i, Health(P[i].geom), *(float*)(*(u8**)0x81F820 + 0xB28)); } } }
static void DyingText(int W, int H) {
    if (g_n < 2 || !Opt(O_REVIVE) || Paused()) return;
    for (int i = 1; i <= g_n; i++) if (Dying(i)) { int left = (int)ceilf(max(0.0f, DyingLeft(i))), by = g_save[i].by, wait = (int)ceilf(SAVE_TAKES - g_save[i].done);
        for (int v = 1; v <= g_n; v++) { if (v != i && !Fit(v)) continue; char t[160]; if (by && v == by) sprintf_s(t, "Saving player %d, stay with him: %d", i, wait); else if (v == i) sprintf_s(t, by ? "Player %d is saving you: %d" : "You are dying. Somebody has to save you: %d", by ? by : left, wait); else sprintf_s(t, by ? "Player %d is being saved by player %d" : "Player %d is dying, %d seconds left\nGo to him and press the action button", i, by ? by : left);
            RECT r = PartOf(v, W, H); r.top += (r.bottom - r.top) * (v == i ? 30 : 14) / 100; OvText(g_two && g_views > 1 ? 0 : 1, r, t, v == i ? 0xFFFF6050 : 0xFFFFD060, DT_CENTER | DT_TOP); } } }
