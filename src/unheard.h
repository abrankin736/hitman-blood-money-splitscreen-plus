// Music that lies in the game's files and that the game never plays (wish of the owner, 29 December). Option "Unused music".
// Nothing of it comes with the mod: every note is read from the player's own copy.
//   1. "Ethnic Mix 2" and the fast sniper loop: numbers 45 and 32 of the music (guide: EType). Every mission has them in its list
//      and nobody asks for them. StartMusic (0x6CBEB0, called at 0x6CDBD3) looks up the sound of the piece's number, so for this
//      one call the entry holds the other sound. For the mission it stays the piece it asked for: when a sound ends, the game
//      looks up its number (FindMusicType 0x6C9EF0), and is told that one.
//   2. "Title_IntroV1++" and "Title_IntroV2": two other openings of the main theme, in the same time as its own to a few
//      hundredths of a second, in no level's list. The theme is plain sound in the big sound file; what the game's thread has
//          read
//      of its first 36 seconds (0x4D03A1) becomes the other opening, which goes over into the theme before the orchestra begins.
static const int ETHNIC = 45, SNIPER_SLOW = 31, SNIPER_FAST = 32;

typedef int(__fastcall* FindMusic_t)(u8*, void*, u32);
static FindMusic_t oFindMusic;

static struct Unheard {
    LONG level;
    bool ours[63];  // this piece is the other one, until it has been played to its end
    bool last, fast, begun, turn;
    int said;
} g_unheard;

static float& PauseOf(u8* c, int piece) { return *(float*)(c + 0xA98 + 0x40 * piece); }  // where it stopped

static bool SomebodyAims() {
    for (int i = 1; i <= g_n; i++)
        if (!Dead_(P[i].geom) && CamMode(i) == 3) return true;
    return false;
}

// Randomiser, "Music" (wish of the owner, 30 December): in a run the calm pieces have changed places with each other, and so
// have those of the alarm; the title music is among the calm ones. "Anything": all in one pot. The same way for the whole
// mission, by the run's number. What belongs to a place or to the story stays
// (OfThePlace in mine.h), and so do the short pieces for an event. For the mission each stays the piece it asked for.
static int RandTune(u8* c, int piece) {  // 0: as it is
    static LONG level;
    static u32 run;
    static u8 other[63];
    if (!RandBox(O_RMUSIC)) return 0;
    if (level != g_changes || run != RandRun()) {
        level = g_changes, run = RandRun();
        memset(other, 0, sizeof other);
        static const u8 CALM[] = { 2, 4, 7, 8, 10, 12, 13, 14, 15, 23, 28, 30, 33, 34, 45, 59 },
                        // the main theme, and as it is in the game
            ALARM[] = { 9, 11, 29, 54, 55, 56, 57, 58 }, TITLE[] = { 20, 40 };
        const bool any = OptNum(O_RMUSIC) == 2;
        u32 seed = run * 7919 + 5;
        u8 has[40], to[40];
        int k = 0, n = 0, titles = 0;
        auto add = [&](const u8* list, int many) {  // those this mission has loaded
            n += many;
            for (int i = 0; i < many; i++)
                if (*(u32*)(c + 0xA8C + 0x40 * list[i])) has[k++] = list[i];
        };
        auto shuffle = [&] {
            memcpy(to, has, sizeof to);
            for (int i = k - 1; i > 0; i--) {  // Sattolo: nobody keeps his place
                seed = seed * 1664525 + 1013904223;
                const int at = (seed >> 16) % i;
                const u8 t = to[i];
                to[i] = to[at], to[at] = t;
            }
            for (int i = 0; i < k; i++) other[has[i]] = to[i];
            Log("randomiser: %d of %d pieces of music change places, %d of them the title's", k, n, titles);
            k = n = titles = 0;
        };
        add(CALM, sizeof CALM);
        titles = -k, add(TITLE, sizeof TITLE), titles += k;
        if (!any) shuffle();
        add(ALARM, sizeof ALARM);
        shuffle();
        for (int t : TITLE) other[t] = 0;  // where the title itself is asked for it stays
    }
    return *(u32*)(c + 0x1A94) & 0x2000 ? 0 : other[piece];  // from an object in the level: left alone
}

static u32 g_tuneNow;  // the sound that stands for the piece the mission asked for

static int __fastcall hFindMusic(u8* c, void*, u32 sound) {
    int piece = oFindMusic(c, 0, sound);
    if (sound && sound == g_tuneNow) return *(int*)(c + 0x1ABC);
    return piece == ETHNIC || piece == SNIPER_FAST ? *(int*)(c + 0x1ABC) : piece;
}

static int UnheardFor(u8* c, int piece) {
    auto& g = g_unheard;
    if (g.level != g_changes) g = {}, g.level = g_changes;
    // a list of alarms, a piece with a place of its own to begin at, or one from an object in the level: left alone
    if (!Opt(O_UNHEARD) || *(int*)(c + 0x198) == 1 || *(float*)(c + 0x1AAC) || *(u32*)(c + 0x1A94) & 0x2000) return 0;
    if (piece == SNIPER_SLOW && g_unusedOff[UN_SNIPER]) return g.fast = false, 0;
    if (piece == SNIPER_SLOW) {  // the fast one while somebody aims, otherwise they take turns, the slow one first
        bool was = g.fast;
        g.fast = SomebodyAims() || (g.last = !g.last, !g.last);
        if (g.fast != was) PauseOf(c, piece) = 0;
        return g.fast ? SNIPER_FAST : 0;
    }
    // the calm pieces that are longer than this one, so that a place to go on at is there in both
    if (piece != 2 && piece != 4 && piece != 7 && piece != 8) return 0;
    if (PauseOf(c, piece) == 0) {
        if (!g.begun) g.begun = true, g.turn = MineRand() >> 9 & 1;  // chance for the first, then every other time
        g.ours[piece] = g.turn, g.turn = !g.turn;
    }
    return g.ours[piece] && !g_unusedOff[UN_ETHNIC] ? ETHNIC : 0;
}

static void __fastcall hStartMusic(u8* c, void*) {
    const int piece = *(int*)(c + 0x1ABC);
    const bool one = piece > 0 && piece < 63;
    const int drawn = one ? RandTune(c, piece) : 0, other = drawn ? drawn : one ? UnheardFor(c, piece) : 0;
    u32 *is = (u32*)(c + 0xA8C + 0x40 * piece), *to = (u32*)(c + 0xA8C + 0x40 * other), was = *is;
    const bool swap = other && *to && was;
    float &from = *(float*)(c + 0x1AAC), start = from;
    if (swap) *is = *to;
    // places to begin at belong to the piece that was asked for: this one may not even be as long
    if (swap && drawn) from = 0, *(int*)(c + 0x198) == 1 ? PauseOf(c, piece) = 0 : 0;
    ((Void1_t)0x6CBEB0)(c, 0);
    if (swap) *is = was, from = start;
    g_tuneNow = swap && drawn ? *to : 0;
    if (piece > 0 && piece < 63 && g_unheard.said++ < 200 && (other || g_unheard.said < 20))
        Log("%s: %s%s%s (sounds %lu, %lu)", drawn ? "randomiser: music" : "unused music", PIECE[piece], swap ? " becomes " : "",
            swap ? PIECE[other] : " stays", was, other ? *to : 0);
}

// The slow sniper loop plays and somebody looks through his scope: over to the fast one.
static void UnheardMission(u8* c) {
    static DWORD since;
    u8* s = *(int*)(c + 0x170) == 1 && c[0x18A] ? MusicSound(c) : 0;
    if (!Opt(O_UNHEARD) || g_unusedOff[UN_SNIPER] || !s || *(int*)(c + 0x1ABC) != SNIPER_SLOW || g_unheard.fast ||
        *(int*)(c + 0x198) != 0 || c[0x1A6] || *(float*)(s + 0xD8) < 6 || !SomebodyAims()) {
        since = 0;
        return;
    }
    if (!since) since = GetTickCount();
    if (GetTickCount() - since < 700) return;
    since = 0;
    // guide: StopCurrentMusic, SetupFade to 0 and "delete afterwards". The list of the place (its next entry: +0x1C8) goes back
    // by one, otherwise it is over
    ((void(__fastcall*)(u8*, void*, float, float, float, float))0x6CA030)(c, 0, 0, 0, 1.0f, *(float*)(c + 0x1A88));
    c[0x1A6] = 1;
    if (*(int*)(c + 0x1C8) > 0) --*(int*)(c + 0x1C8);
    Log("unused music: somebody aims, the slow sniper loop ends");
}

// ---- the title

static struct Title {
    bool looked, good;
    DWORD theme, at[2], len[2];  // places in the sound file; plain sound, 44.1 kHz, two channels
    int now;  // 0, 1: this opening, 2: the theme's own
    DWORD chosen;
} g_title;

static void TitleLook(HANDLE h) {
    auto& t = g_title;
    t.looked = true;
    SoundAt s[3] = { { "Title_IntroV1++.wav" }, { "Title_IntroV2.wav" }, { "47 Main Theme.wav" } };
    t.good = SoundsFind(h, s, 3) == 3;
    for (int i = 0; i < 2; i++) t.at[i] = s[i].at, t.len[i] = s[i].len;
    t.theme = s[2].at;
    Log("unused music: the main theme and its two other openings %s", t.good ? "found" : "not found in this sound file");
}

// from: of the theme, in bytes; what the game has just read of it
static void TitleMix(HANDLE h, short* s, DWORD from, DWORD bytes) {
    auto& t = g_title;
    // the other opening is this much earlier than the theme's own (measured, samples); it goes over from 34.5 to 36 s, where both
    // are at their quietest
    static const int LATE[2] = { 1200, 2300 };
    const int A = 44100 * 69 / 2, B = 44100 * 36;
    static short other[0x10000];
    int f = from / 4, n = bytes / 4;
    if (f >= B) return;
    n = min(n, B - f);
    while (n > 0) {
        int m = min(n, (int)(sizeof other / 4)), o = f - LATE[t.now], skip = max(0, min(m, -o));
        memset(other, 0, sizeof other);
        DWORD at = (DWORD)max(0, o) * 4, want = (DWORD)(m - skip) * 4;
        if (at + want > t.len[t.now]) return;
        if (want && !FileAt(h, (u64)t.at[t.now] + at, other + 2 * skip, want)) return;
        for (int k = 0; k < m; k++) {
            float own = f + k <= A ? 0.0f : (f + k - A) / (float)(B - A);
            for (int ch = 0; ch < 2; ch++) s[2 * k + ch] = (short)(s[2 * k + ch] * own + other[2 * k + ch] * (1 - own));
        }
        s += 2 * m, f += m, n -= m;
    }
}

// The main menu has two pieces: Ave Maria until the first mission is done and whenever the game has just been started, else the
// main theme (guide: CMainMenu::SetCurrentLevel; the camera decides, 0 is the church). With the option these take turns: the
// theme with one of three openings, and Ave Maria (wish of the owner, 29 December). What comes first is chance.
enum { TI_OWN = 2, TI_MARIA };

static volatile LONG g_titleNext = -1;  // chosen when the menu opens, for the thread that reads

static bool TitleOff(int k) { return g_unusedOff[k == TI_MARIA ? UN_MARIA : UN_TITLE + k]; }

static int TitleTurn(int last, int kinds) {  // after `last`, what is on; -1: all are off
    for (int i = 1; i <= kinds; i++)
        if (!TitleOff((last + i) % kinds)) return (last + i) % kinds;
    return -1;
}

static int __cdecl TitleChoose(int camera) {  // 0: Ave Maria, else the theme
    static int last = -1;
    if (!Opt(O_UNHEARD)) return camera;
    if (last < 0) last = GetTickCount() >> 4 & 3;
    const int k = TitleTurn(last, 4);
    if (k < 0) return camera;
    last = k, g_titleNext = k;
    Log("unused music: the main menu gets %s", k == TI_MARIA ? "Ave Maria" : UNUSED[UN_TITLE + k]);
    return k != TI_MARIA;
}

static __declspec(naked) void TitleStub() {  // at 0x6742AC: mov eax, [esp+0x14]; xor edi, edi; cmp eax, edi
    __asm {
        mov eax, [esp + 0x18]
        push eax
        call TitleChoose
        add esp, 4
        xor edi, edi
        cmp eax, edi
        ret
    }
}

// Half of the time the game leaves the theme's opening out and starts at 36.75 s (a rule in the menu's sound list; guide:
// ZAudioControllerTypes::RandomStartOffset, vtable 0x7855B8). Not when another opening is to be heard.
static void(__fastcall* oLater)(void* c);

static bool TitleWhole(float from) { return Opt(O_UNHEARD) && from == 36.75f && g_titleNext >= 0 && g_titleNext < TI_OWN; }

static void __fastcall hLater(void* c) {
    if (TitleWhole(*(float*)(*(u8**)((u8*)c + 8) + 4)))
        Log("unused music: the main theme starts at its opening");
    else
        oLater(c);
}

static int TitleNext() {  // the theme begins: what the menu has chosen, or it comes round again
    const LONG k = InterlockedExchange(&g_titleNext, -1);
    if (k >= 0 && k <= TI_OWN) return k;
    const int n = TitleTurn(g_title.now, 3);
    return n < 0 ? TI_OWN : n;
}

// The game's thread for long sounds reads one stretch after the other and sets the place anew every time.
static BOOL WINAPI hStreamRead(HANDLE h, void* to, DWORD n, DWORD* got, OVERLAPPED* o) {
    auto& t = g_title;
    static int tell = Ini("streamlog", 0);
    const DWORD at = !o && (tell > 0 || Opt(O_UNHEARD)) ? SetFilePointer(h, 0, 0, FILE_CURRENT) : INVALID_SET_FILE_POINTER;
    BOOL ok = ReadFile(h, to, n, got, o);
    if (at == INVALID_SET_FILE_POINTER || !ok || !got || !*got) return ok;
    const DWORD end = at + *got;
    if (!t.looked) TitleLook(h);
    static const DWORD after = Ini("streamafter", 0) * 1000, born = GetTickCount();  // the first eight, then from that second on
    static int first;
    if (tell > 0 && (first++ < 8 || GetTickCount() - born >= after))
        tell--, Log("stream: %lx, %lx bytes; the theme lies at %lx", at, *got, t.theme);
    if (Opt(O_UNHEARD) && t.good && end > t.theme && at < t.theme + 44100 * 36 * 4 && !(at - t.theme & 3)) {
        if (at <= t.theme && (!t.chosen || GetTickCount() - t.chosen > 5000)) {
            // the results play the theme too, with its own opening
            t.now = SceneIs("HitmanBloodMoney") ? TitleNext() : 2;
            t.chosen = GetTickCount();
            Log("unused music: the main theme begins with %s", t.now == 2 ? "its own opening"
                                                               : t.now    ? "title intro 2"
                                                                          : "title intro 1");
        }
        const DWORD skip = at < t.theme ? t.theme - at : 0;
        if (t.now < 2) TitleMix(h, (short*)((u8*)to + skip), at + skip - t.theme, *got - skip & ~3u);
    }
    SetFilePointer(h, (LONG)end, 0, FILE_BEGIN);
    return ok;
}

static void UnheardHook() {
    TunesOff(0, 0);
    static const u8 m[] = { 0x8B, 0x44, 0x24, 0x14, 0x33, 0xFF, 0x3B, 0xC7 };
    u8* c = (u8*)0x6742AC;
    if (!memcmp(c, m, 8)) {
        DWORD o;
        VirtualProtect(c, 8, PAGE_EXECUTE_READWRITE, &o);
        c[0] = 0xE8, *(int*)(c + 1) = (int)(void*)TitleStub - (int)(c + 5), c[5] = c[6] = c[7] = 0x90;
        VirtualProtect(c, 8, o, &o);
    } else
        Log("unused music: the menu's choice differs");
    if (*(u32*)0x7855C0 == 0x5A9F50)
        oLater = (void(__fastcall*)(void*))PatchSlot((void**)0x7855C0, (void*)hLater);
    else
        Log("unused music: the later start differs");
    static void* read = (void*)hStreamRead;
    static const u8 f[] = { 0x56, 0x8B, 0x74, 0x24, 0x08, 0x33, 0xC0 }, r[] = { 0xFF, 0x15, 0x28, 0x11, 0x75, 0x00 };
    if (!Detour(0x6C9EF0, f, 7, (void*)hFindMusic, (void**)&oFindMusic) || !PatchCall(0x6CDBD3, 0x6CBEB0, hStartMusic))
        Log("unused music: code differs");
    if (memcmp((void*)0x4D03A1, r, 6)) {
        Log("unused music: the reading of sounds differs");
        return;
    }
    PatchSlot((void**)0x4D03A3, &read);
}
