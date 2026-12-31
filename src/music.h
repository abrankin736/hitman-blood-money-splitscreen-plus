// The mission's music (guide: ZMusicController, same fields on PC; level control +0x34, Update 0x6CD6A0 called at 0x6AF34F).
// Alarm music while the tension (game data +0x6A04) is above 90. Written down whenever something changes.
// A mission has one or two alarm pieces and plays each once, then it is silent for as long as somebody is alarmed (guide:
// levelcontrolm03.cpp MusicInit; GetNextEntry). With four players that was six minutes without a break in M03: "music stopped
// working".
// The game's own default for all missions lets the alarm piece run on (levelcontrolbase.cpp: PLF_Loop); so with several players
// the list starts again while the alarm lasts. alarmloop=0: as the missions have it. Test musicleft=5: a piece is over after five
// seconds.
static u8* MusicSound(u8* c) { return ((u8 * (__stdcall*)(u32))0x45B1C0)(*(u32*)(c + 0x160)); }

// Test soundclock=1: how fast do the pieces run down compared with the clock on the wall?
static void SoundClock(u8* c) {
    static int on = Ini("soundclock", 0);
    static u8* of;
    static float from;
    static DWORD at;
    static LONG f;
    if (!on) return;
    DWORD now = GetTickCount();
    u8* s = *(int*)(c + 0x170) == 1 ? MusicSound(c) : 0;
    float left = s ? *(float*)(s + 0xD8) : 0;
    if (s != of) {
        of = s;
        from = left;
        at = now;
        f = g_frame;
        return;
    }
    if (s && now - at >= 3000) {
        Log("sound clock: %.2f s of the piece in %.2f s, %ld frames, %.0f s left", from - left, (now - at) / 1000.0f, g_frame - f,
            left);
        from = left;
        at = now;
        f = g_frame;
    }
}

static void MusicAgain(u8* c) {
    static int left = Ini("musicleft", 0);
    static int piece;
    if (left && *(int*)(c + 0x170) == 1) {
        u8* s = MusicSound(c);
        if (s && *(float*)(s + 0xD8) > left) *(float*)(s + 0xD8) = (float)left;
    }
    if (g_n < 2 || *(int*)(c + 0x198) != 1 || *(int*)(c + 0x170) || c[0x1A4] || c[0x215] || c[0x1C44] || *(int*)(c + 0x1B8) < 1 ||
        *(int*)(c + 0x1C4) < *(int*)(c + 0x1B8) || *(float*)(GameData() + 0x6A04) <= 90)
        return;
    *(int*)(c + 0x1C4) = 0;
    if (piece++ < 100) Log("music: the alarm goes on, the alarm list starts again");
}

// The music of a place (guide: ZMusicController::Update, LocationSelect; every room has a number, ZROOM +0x10C on PC): the game
// asks for the room of one 47 only (+0x184), so the casino, the cellar or a piece that belongs to one door were only for player
// 1. Now it follows whoever was the last to walk into another place.
// The missions also ask about the clothes and the case of "the" 47 there (guide: MusicCallBackLocation02, 04, 05, 06, 09, 10,
// 12), so it runs as that player. musicall=0: player 1 only, as before.
static int g_musicOf = 1;

static u32 MusicRoom(u8* geom) {
    u8* b = geom && Readable(geom + 4, 4) ? *(u8**)(geom + 4) : 0;
    if (!b || !Readable(b + 0x3C, 4)) return ~0u;
    u8* room = ((u8 * (__fastcall*)(void*, void*))0x432900)(b, 0);
    return !room || room == RootGroup() ? ~0u : *(u32*)(room + 0x10C);
}

static u8* MusicFollows(u8* c) {  // whose room counts; 0: leave it
    static int said;
    static u32 at[MAXP + 1];
    static u8* of[MAXP + 1];
    if (g_n < 2 || *(u8**)(c + 0x184) != P[1].geom) {
        g_musicOf = 1;
        memset(of, 0, sizeof of);
        return 0;
    }
    int was = g_musicOf;
    for (int i = 1; i <= g_n; i++) {
        u32 r = Dead_(P[i].geom) ? ~0u : MusicRoom(P[i].geom);
        if (r == ~0u) continue;
        if (of[i] != P[i].geom) {
            of[i] = P[i].geom;
            at[i] = r;
            continue;
        }
        if (r != at[i]) {
            at[i] = r;
            g_musicOf = i;
            if (said++ < 200) Log("music: player %d walks into place %lu", i, r);
        }
    }
    if (g_musicOf > g_n || Dead_(P[g_musicOf].geom)) g_musicOf = 1;
    if (was != g_musicOf && said < 200) Log("music: follows player %d", g_musicOf);
    return g_musicOf > 1 ? P[g_musicOf].geom : 0;
}

static void MineMission(u8* c);  // mine.h
static void UnheardMission(u8* c), UnheardHook();  // unheard.h
static void MineSourceHook();  // mine.h
static u8* g_music;  // for the tests

static void __fastcall hMusic(u8* c, void* e) {
    g_music = c;
    u8 *own = *(u8**)(c + 0x184), *who = MusicFollows(c);
    if (who) {
        *(u8**)(c + 0x184) = who;
        About as(g_musicOf);
        ((Void1_t)0x6CD6A0)(c, 0);
    } else
        ((Void1_t)0x6CD6A0)(c, 0);
    if (who) *(u8**)(c + 0x184) = own;
    MusicAgain(c);
    MineMission(c);
    UnheardMission(c);
    SoundClock(c);

    struct M {
        int mode, state, music, playing, film, talk, leaving, act, acts, place, loud;
    } n = { *(int*)(c + 0x198),         *(int*)(c + 0x170), *(int*)(c + 0x1ABC), c[0x18A],           c[0x215],
            *(int*)(c + 0x218),         c[0x1A4],           *(int*)(c + 0x1C4),  *(int*)(c + 0x1B8), *(int*)(c + 0x1B0),
            *(float*)(c + 0x210) > .01f };

    static M was;
    static int said;
    if (!memcmp(&n, &was, sizeof n) || said > 400) return;
    was = n;
    said++;
    static const char *MODE[] = { "place", "alarm", "event", "idle" }, *STATE[] = { "nothing", "plays", "silence" };
    Log("music: list '%s', %s, piece %d%s, volume %.2f to %.2f, film %d, talk %d, alarm list %d of %d%s, place %d, tension %.0f, %.0f s left",
        MODE[n.mode & 3], STATE[min(2, n.state & 3)], n.music, n.playing ? "" : " (off)", *(float*)(c + 0x200),
        *(float*)(c + 0x210), n.film, n.talk, n.act, n.acts, n.leaving ? ", ending" : "", n.place, *(float*)(GameData() + 0x6A04),
        n.state == 1 && MusicSound(c) ? *(float*)(MusicSound(c) + 0xD8) : 0);
}

// The Murder of Crows: while a piece of the mission plays (the targets' own, for example), the three bars have no music of their
// own, and in the rock bar no alarm music is allowed. The makers changed both in the new edition of 2024 (guide:
// docs/development/ reprisal-differences/gameplay-rules.md, FixM06BarMusicPriority; here the same way, only the piece starts
// from its beginning again). The guide says the piece is lost in the bar: not so on the PC, it plays on (run mus0). Callback
// for the places of the mission: 0x6BFBF0. Option "Bars keep their music".
typedef int(__cdecl* Place06_t)(u8*, u32);
static Place06_t oPlace06;

static int __cdecl hPlace06(u8* c, u32 place) {
    static u8 kept[0x3C];
    static LONG of = -1;  // the level it was kept in
    if (!Opt(O_FIXMUSIC)) return oPlace06(c, place);
    u8* now = c + 0x1A88;  // the entry that plays: +4 fade in, +8 fade out, +0xC flags, +0x20 delay, +0x34 piece
    u32 flags = *(u32*)(now + 0xC);
    bool bar = place >= 1 && place <= 3, have = of == g_changes;
    if (bar && !have && c[0x18A] && (flags & 0x20000000)) {
        memcpy(kept, now, sizeof kept);
        of = g_changes;
        Log("fix: bar %lu, the piece %d of the mission waits", place, *(int*)(kept + 0x34));
        ((void(__fastcall*)(u8*, void*, float, float, float, float))0x6CA030)(c, 0, 0, 0, 0.8f, *(float*)now);
        c[0x1A6] = 1;
    } else if (!bar && have && (flags & 0x40000000)) {
        ((void(__fastcall*)(u8*, void*, int))0x6C9F40)(c, 0, 0);
        u8* e = ((u8 * (__fastcall*)(u8*, void*, int, int, int, float, float, float))0x6CC400)(
            c, 0, 2, *(int*)(kept + 0x34), 0, *(float*)(kept + 4), *(float*)(kept + 8), *(float*)(kept + 0x20));
        of = -1;
        Log("fix: out of the bar, the piece %d of the mission comes back: %d", *(int*)(kept + 0x34), e != 0);
        if (e) {
            *(u32*)(e + 0xC) |= 0x1001;
            ((void(__fastcall*)(u8*, void*, float))0x6CA4B0)(c, 0, 0.5f);
            return 0;
        }
    }
    int r = oPlace06(c, place);
    if (place == 2) ((void(__fastcall*)(u8*, void*, int))0x6C9F40)(c, 0, 0);
    return r;
}

static void MusicHook() {
    static const u8 b[] = { 0x56, 0x8B, 0x74, 0x24, 0x0C };
    if (!Detour(0x6BFBF0, b, 5, (void*)hPlace06, (void**)&oPlace06)) Log("music: the bars of M06 differ");
    if (!PatchCall(0x6AF34F, 0x6CD6A0, hMusic)) Log("music: code differs");
    UnheardHook();
    MineSourceHook();
}

// The tension (guide: ZOSD::SetTension / ReleaseTension, PC 0x6601B0 / 0x660330, only called by the people's scripts through
// 0x6A4AD0 / 0x6A4BB0): display +0x170[6] counts how many people hold which level, +0x168 is the goal, +0x16C "may fall".
// It only falls when nobody holds a level any more. Test tenselog=1: who holds what, and whether he is still alive.
typedef void(__cdecl* Tense_t)(u32 ref, int level);
static Tense_t oTense, oRelease;

static struct Held {
    u32 ref;
    int n[6];
    bool told;
} g_held[256];

static int g_tenseLog;

static Held* HeldOf(u32 ref) {
    for (auto& h : g_held)
        if (h.ref == ref) return &h;
    for (auto& h : g_held)
        if (!h.ref) {
            h = {};
            h.ref = ref;
            return &h;
        }
    return 0;
}

static void __cdecl hTense(u32 ref, int level) {
    if (level > 1 && level < 6)
        if (Held* h = HeldOf(ref)) h->n[level]++;
    oTense(ref, level);
}

static void __cdecl hRelease(u32 ref, int level) {
    if (level > 1 && level < 6)
        if (Held* h = HeldOf(ref)) h->n[level]--;
    oRelease(ref, level);
}

static void TenseLine() {
    static DWORD at;
    DWORD now = GetTickCount();
    if (!g_tenseLog || now - at < 1000) return;
    at = now;
    u8* o = *(u8**)(GameData() + 0xA4C);
    if (!o || !Readable(o, 0x190)) return;
    int* c = (int*)(o + 0x170);
    int live = 0, dead = 0, less = 0;
    for (auto& h : g_held)
        if (h.ref) {
            int n = h.n[2] + h.n[3] + h.n[4] + h.n[5];
            if (n < 0) less++;
            if (n <= 0) continue;
            u8* g = GeomOf(h.ref);
            bool gone = !g || Dead_(g);
            if (gone) {
                dead++;
                if (!h.told) {
                    h.told = true;
                    Log("tension: '%s' %p is dead and still holds %d %d %d %d", g ? GeomName(g) : "gone", g, h.n[2], h.n[3],
                        h.n[4], h.n[5]);
                }
            } else
                live++;
        }
    static char was[200];
    char t[200];
    sprintf_s(t, "goal %.0f, falls %d, counts %d %d %d %d; held by %d living, %d dead, %d below zero", *(float*)(o + 0x168),
              o[0x16C], c[2], c[3], c[4], c[5], live, dead, less);
    if (strcmp(t, was)) {
        strcpy_s(was, t);
        Log("tension: %s", t);
    }
}

static void TenseHook() {
    g_tenseLog = Ini("tenselog", 0);
    if (!g_tenseLog) return;
    static const u8 b[] = { 0x8B, 0x44, 0x24, 0x04, 0x56, 0x50 };
    if (!Detour(0x6A4AD0, b, 6, hTense, (void**)&oTense) || !Detour(0x6A4BB0, b, 6, hRelease, (void**)&oRelease)) {
        Log("tension: code differs");
        g_tenseLog = 0;
    }
}
