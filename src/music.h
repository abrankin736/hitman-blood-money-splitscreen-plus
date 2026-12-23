// The mission's music (guide: ZMusicController, same fields on PC; level control +0x34, Update 0x6CD6A0 called at 0x6AF34F). Alarm music while the tension (game data +0x6A04) is above 90. Written down whenever something changes.
static void __fastcall hMusic(u8* c, void* e) {
    ((Void1_t)0x6CD6A0)(c, 0); struct M { int mode, state, music, playing, film, talk, leaving, act, acts, place, loud; } n = { *(int*)(c + 0x198), *(int*)(c + 0x170), *(int*)(c + 0x1ABC), c[0x18A], c[0x215], *(int*)(c + 0x218), c[0x1A4], *(int*)(c + 0x1C4), *(int*)(c + 0x1B8), *(int*)(c + 0x1B0), *(float*)(c + 0x210) > .01f };
    static M was; static int said; if (!memcmp(&n, &was, sizeof n) || said > 400) return; was = n; said++; static const char *MODE[] = { "place", "alarm", "event", "idle" }, *STATE[] = { "nothing", "plays", "silence" };
    Log("music: list '%s', %s, piece %d%s, volume %.2f to %.2f, film %d, talk %d, alarm list %d of %d%s, place %d, tension %.0f", MODE[n.mode & 3], STATE[min(2, n.state & 3)], n.music, n.playing ? "" : " (off)", *(float*)(c + 0x200), *(float*)(c + 0x210), n.film, n.talk, n.act, n.acts, n.leaving ? ", ending" : "", n.place, *(float*)(GameData() + 0x6A04));
}
static void MusicHook() { if (!PatchCall(0x6AF34F, 0x6CD6A0, hMusic)) Log("music: code differs"); }
