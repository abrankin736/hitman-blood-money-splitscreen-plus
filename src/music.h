// The mission's music (guide: ZMusicController, same fields on PC; level control +0x34, Update 0x6CD6A0 called at 0x6AF34F). Alarm music while the tension (game data +0x6A04) is above 90. Written down whenever something changes.
// A mission has one or two alarm pieces and plays each once, then it is silent for as long as somebody is alarmed (guide: levelcontrolm03.cpp MusicInit; GetNextEntry). With four players that was six minutes without a break in M03: "music stopped working".
// The game's own default for all missions lets the alarm piece run on (levelcontrolbase.cpp: PLF_Loop); so with several players the list starts again while the alarm lasts. alarmloop=0: as the missions have it. Test musicleft=5: a piece is over after five seconds.
static u8* MusicSound(u8* c) { return ((u8*(__stdcall*)(u32))0x45B1C0)(*(u32*)(c + 0x160)); }
// Test soundclock=1: how fast do the pieces run down compared with the clock on the wall?
static void SoundClock(u8* c) { static int on = Ini("soundclock", 0); static u8* of; static float from; static DWORD at; static LONG f; if (!on) return; DWORD now = GetTickCount(); u8* s = *(int*)(c + 0x170) == 1 ? MusicSound(c) : 0; float left = s ? *(float*)(s + 0xD8) : 0;
    if (s != of) { of = s; from = left; at = now; f = g_frame; return; } if (s && now - at >= 3000) { Log("sound clock: %.2f s of the piece in %.2f s, %ld frames, %.0f s left", from - left, (now - at) / 1000.0f, g_frame - f, left); from = left; at = now; f = g_frame; } }
static void MusicAgain(u8* c) {
    static int on = Ini("alarmloop", 1), left = Ini("musicleft", 0); static int piece; if (left && *(int*)(c + 0x170) == 1) { u8* s = MusicSound(c); if (s && *(float*)(s + 0xD8) > left) *(float*)(s + 0xD8) = (float)left; }
    if (!on || g_n < 2 || *(int*)(c + 0x198) != 1 || *(int*)(c + 0x170) || c[0x1A4] || c[0x215] || c[0x1C44] || *(int*)(c + 0x1B8) < 1 || *(int*)(c + 0x1C4) < *(int*)(c + 0x1B8) || *(float*)(GameData() + 0x6A04) <= 90) return;
    *(int*)(c + 0x1C4) = 0; if (piece++ < 100) Log("music: the alarm goes on, the alarm list starts again"); }
static void __fastcall hMusic(u8* c, void* e) {
    ((Void1_t)0x6CD6A0)(c, 0); MusicAgain(c); SoundClock(c); struct M { int mode, state, music, playing, film, talk, leaving, act, acts, place, loud; } n = { *(int*)(c + 0x198), *(int*)(c + 0x170), *(int*)(c + 0x1ABC), c[0x18A], c[0x215], *(int*)(c + 0x218), c[0x1A4], *(int*)(c + 0x1C4), *(int*)(c + 0x1B8), *(int*)(c + 0x1B0), *(float*)(c + 0x210) > .01f };
    static M was; static int said; if (!memcmp(&n, &was, sizeof n) || said > 400) return; was = n; said++; static const char *MODE[] = { "place", "alarm", "event", "idle" }, *STATE[] = { "nothing", "plays", "silence" };
    Log("music: list '%s', %s, piece %d%s, volume %.2f to %.2f, film %d, talk %d, alarm list %d of %d%s, place %d, tension %.0f, %.0f s left", MODE[n.mode & 3], STATE[min(2, n.state & 3)], n.music, n.playing ? "" : " (off)", *(float*)(c + 0x200), *(float*)(c + 0x210), n.film, n.talk, n.act, n.acts, n.leaving ? ", ending" : "", n.place, *(float*)(GameData() + 0x6A04), n.state == 1 && MusicSound(c) ? *(float*)(MusicSound(c) + 0xD8) : 0);
}
static void MusicHook() { if (!PatchCall(0x6AF34F, 0x6CD6A0, hMusic)) Log("music: code differs"); }
// The tension (guide: ZOSD::SetTension / ReleaseTension, PC 0x6601B0 / 0x660330, only called by the people's scripts through 0x6A4AD0 / 0x6A4BB0): display +0x170[6] counts how many people hold which level, +0x168 is the goal, +0x16C "may fall".
// It only falls when nobody holds a level any more. Test tenselog=1: who holds what, and whether he is still alive.
typedef void(__cdecl* Tense_t)(u32 ref, int level); static Tense_t oTense, oRelease; static struct Held { u32 ref; int n[6]; bool told; } g_held[256]; static int g_tenseLog;
static Held* HeldOf(u32 ref) { for (auto& h : g_held) if (h.ref == ref) return &h; for (auto& h : g_held) if (!h.ref) { h = {}; h.ref = ref; return &h; } return 0; }
static void __cdecl hTense(u32 ref, int level) { if (level > 1 && level < 6) if (Held* h = HeldOf(ref)) h->n[level]++; oTense(ref, level); }
static void __cdecl hRelease(u32 ref, int level) { if (level > 1 && level < 6) if (Held* h = HeldOf(ref)) h->n[level]--; oRelease(ref, level); }
static void TenseLine() {
    static DWORD at; DWORD now = GetTickCount(); if (!g_tenseLog || now - at < 1000) return; at = now; u8* o = *(u8**)(GameData() + 0xA4C); if (!o || !Readable(o, 0x190)) return; int* c = (int*)(o + 0x170); int live = 0, dead = 0, less = 0;
    for (auto& h : g_held) if (h.ref) { int n = h.n[2] + h.n[3] + h.n[4] + h.n[5]; if (n < 0) less++; if (n <= 0) continue; u8* g = GeomOf(h.ref); bool gone = !g || Dead_(g); if (gone) { dead++; if (!h.told) { h.told = true; Log("tension: '%s' %p is dead and still holds %d %d %d %d", g ? GeomName(g) : "gone", g, h.n[2], h.n[3], h.n[4], h.n[5]); } } else live++; }
    static char was[200]; char t[200]; sprintf_s(t, "goal %.0f, falls %d, counts %d %d %d %d; held by %d living, %d dead, %d below zero", *(float*)(o + 0x168), o[0x16C], c[2], c[3], c[4], c[5], live, dead, less); if (strcmp(t, was)) { strcpy_s(was, t); Log("tension: %s", t); } }
static void TenseHook() { g_tenseLog = Ini("tenselog", 0); if (!g_tenseLog) return; static const u8 b[] = { 0x8B, 0x44, 0x24, 0x04, 0x56, 0x50 }; if (!Detour(0x6A4AD0, b, 6, hTense, (void**)&oTense) || !Detour(0x6A4BB0, b, 6, hRelease, (void**)&oRelease)) { Log("tension: code differs"); g_tenseLog = 0; } }
