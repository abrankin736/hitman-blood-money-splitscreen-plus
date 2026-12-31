// Music of the players' own beside the game's (wish of the owner, 27 December): "Game only", "Mixed" (chance decides between a
// piece of the game and one of the folder whenever music begins, for calm places, alarms, events and the menu alike) or "Mine
// only".
// The game's piece always goes on, only silent: missions wait for its end or ask which one plays (guide: StoppedCallback,
// GetCurrentMusic). Every sound has two volumes that are multiplied (+0xE8, guide: m_fVolumeAttenuation[2]); the music's fades
// use the first, nobody the second, so that one is ours. Music that belongs to the place stays: the opera, radios, bars, clubs.
static const char* const PIECE[63] = { "Silence",
                                       "C02_Lounge",
                                       "Exploration",
                                       "Action3End",
                                       "AmbZone",
                                       "ClubHeaven",
                                       "ClubHell",
                                       "AmbientLight",
                                       "AmbientDark",
                                       "Apocalypse",
                                       "BeforeTheStorm",
                                       "Hunter",
                                       "HunterIntro",
                                       "Scary",
                                       "ScaryIntro",
                                       "ScaryNoIntro",
                                       "ScaryShort1",
                                       "ScaryShort2",
                                       "ScaryShort3",
                                       "Tosca",
                                       "MainTheme",
                                       "OperaPlayBackLong",
                                       "OperaSingerLong",
                                       "SecretInvasion",
                                       "SalsaShort",
                                       "M06PartySalsa",
                                       "M06PartyBlues",
                                       "M06PartyRock",
                                       "AmbientBeats",
                                       "SuspenseFast",
                                       "SuspenseSlow",
                                       "SniperSlow",
                                       "SniperFast",
                                       "HarpEnd",
                                       "HarpLoop",
                                       "HarpMixed",
                                       "M09_BallRoom",
                                       "M06SalsaRadio",
                                       "M06BluesRadio",
                                       "M06RockRadio",
                                       "ThemeInGame",
                                       "TomorrowNeverDies_Mix",
                                       "TomorrowNeverDies_Vocal",
                                       "TomorrowNeverDies_Music",
                                       "Funeral",
                                       "Ethnic_Mix2",
                                       "Elevator_EQ",
                                       "ClubHeavenMaster44Mix",
                                       "DeathSound",
                                       "Choir5",
                                       "Choir3",
                                       "Cello",
                                       "Ave_Maria",
                                       "Action3endElectronics",
                                       "Action5",
                                       "Action4",
                                       "Action3",
                                       "Action2",
                                       "Action1",
                                       "47MenuBounce",
                                       "SecretInvasionSuspense",
                                       "SecretInvasionSuspenseEnd",
                                       "Credits" };

static int PieceOf(const wchar_t* name) {
    char n[MAX_PATH];
    WideCharToMultiByte(CP_UTF8, 0, name, -1, n, sizeof n, 0, 0);
    if (char* dot = strrchr(n, '.')) *dot = 0;
    for (int i = 1; i < 63; i++)
        if (!_stricmp(n, PIECE[i])) return i;
    return 0;
}

static bool OfThePlace(int piece) {
    static const u8 IS[] = { 5, 6, 19, 21, 22, 24, 25, 26, 27, 36, 37, 38, 39, 41, 42, 43, 44, 46, 47, 48, 51, 52 };
    return memchr(IS, piece, sizeof IS) != 0;
}

// Most missions start their ordinary music as "events" too, so only the short pieces and the fast ones count as one here.
static int MoodOf(u32 flags, int piece) {
    static const u8 EVENT[] = { 3, 16, 17, 18, 35, 49, 50, 53, 54, 55, 56, 57, 58, 60, 61 };
    if (flags & 0x10000000) return T_ALARM;
    return (flags & 0x20000000) && memchr(EVENT, piece, sizeof EVENT) ? T_EVENT : T_CALM;
}

static int TuneFor(int piece) {  // a file named after this piece of the game
    for (int i = 0; i < g_tunes && piece; i++)
        if (g_tune[i].piece == piece && !g_tune[i].off) return i;
    return -1;
}

static bool Listening();  // listen.h
static void ListenSound();

static struct Mine {
    bool on[T_N];  // ours plays for this mood
    int tune[T_N];
    u32 sound, menu;  // the game's piece we have decided about
    u32 last;  // the one whose volume was set
    u32 hush;  // the one that is silent; it stays so while it fades out after its time
    bool alarm;
    bool tail;  // the alarm is over, its song still plays to its end
    float gain;  // of the game's own piece
    DWORD seen, at;  // the last frame with a mission's music; the last look
    DWORD from;  // when the level began
    LONG level;
    int said;
} g_mine = { {}, {}, 0, 0, 0, 0, false, 1 };

static u32 MineRand() {
    static u32 s;
    if (!s) s = Ini("mymusicseed", 0), s = s ? s : GetTickCount() | 1;
    s ^= s << 13, s ^= s >> 17, s ^= s << 5;
    return s;
}

static int MineCount(int mood) {
    int n = 0;
    for (int i = 0; i < g_tunes; i++) n += g_tune[i].mood == mood && !g_tune[i].piece && !g_tune[i].off;
    return n;
}

// "Play songs to the end": the part that follows this one in the same file, with the same mood (parts.txt), or -1
static int MineFollows(int tune) {
    const Tune& a = g_tune[tune];
    for (int i = 0; a.to > 0 && !a.raw && i < g_tunes; i++) {
        const Tune& b = g_tune[i];
        if (b.mood == a.mood && !b.piece && !b.off && !b.raw && fabsf(b.from - a.to) < 0.5f && !_wcsicmp(b.file, a.file))
            return i;
    }
    return -1;
}

// Shuffle: every track once before one comes again, and never the same twice in a row.
static int MineNext(int mood) {
    static short bag[T_N][TUNES];
    static int left[T_N], last[T_N] = { -1, -1, -1, -1 };
    while (left[mood] > 0 && g_tune[bag[mood][left[mood] - 1]].off) left[mood]--;  // switched off since they were shuffled
    if (left[mood] <= 0) {
        int n = 0;
        for (int i = 0; i < g_tunes; i++)
            if (g_tune[i].mood == mood && !g_tune[i].piece && !g_tune[i].off) bag[mood][n++] = (short)i;
        if (!n) return -1;
        for (int i = n - 1; i > 0; i--) {
            int j = MineRand() % (i + 1);
            short x = bag[mood][i];
            bag[mood][i] = bag[mood][j], bag[mood][j] = x;
        }
        if (n > 1 && bag[mood][n - 1] == last[mood]) bag[mood][n - 1] = bag[mood][0], bag[mood][0] = (short)last[mood];
        left[mood] = n;
    }
    return last[mood] = bag[mood][--left[mood]];
}

static bool MineCoin(int mood) {  // Mixed: even chances, but never three times the same
    static int row[T_N];
    bool ours = MineRand() >> 7 & 1;
    if (row[mood] >= 2) ours = false;
    if (row[mood] <= -2) ours = true;
    row[mood] = ours ? max(1, row[mood] + 1) : min(-1, row[mood] - 1);
    return ours;
}

// Something of this mood begins: ours or the game's?
static void MineChoose(int mood, int piece, int after = -1) {
    auto& g = g_mine;
    int how = OptNum(O_MUSIC), t = after >= 0 ? after : TuneFor(piece);
    if (t < 0 && !MineCount(mood)) {
        g.on[mood] = false;
        return;
    }
    g.on[mood] = how == 2 || after >= 0 || MineCoin(mood);
    if (g.on[mood]) DeckPlay(mood, g.tune[mood] = t >= 0 ? t : MineNext(mood));
    if (g.said++ < 300)
        Log("own music: %s, %s%s%s, instead of piece %d %s", MOOD[mood], g.on[mood] ? "'" : "the game's",
            g.on[mood] ? TuneName(g.tune[mood]) : "", g.on[mood] ? "'" : "", piece, piece > 0 && piece < 63 ? PIECE[piece] : "-");
}

static void MineLoud() {  // the volume of the game's menu, and ours on top
    u8* sys = Sys();
    static LONG at;
    if (g_frame - at < 15 && at) return;
    at = g_frame;
    float v = 100;
    __try {
        void* c = ((void*(__fastcall*)(void*, void*))(*(void***)sys)[0x5C / 4])(sys, 0);
        if (c)
            v = ((float(__fastcall*)(void*, void*, const char*, float))(*(void***)c)[0x40 / 4])(c, 0, "Audio_Volume_Music",
                                                                                                100.0f);
    } __except (1) { v = 100; }
    u8* s = *(u8**)(sys + 0xB0C);
    float all = s && Readable(s + 0x50B4, 4) && !g_mineWav ? *(float*)(s + 0x50B4) : 1;
    g_mineLoud = max(0.0f, min(100.0f, v)) / 100 * max(0.0f, min(1.0f, all)) * OptNum(O_MUSICLOUD) / 100;
}

// Report 286: a piece of the game was heard for up to two seconds before ours took its place. Whatever the game plays goes
// through
// 0x4C7160, which says how loud a sound is, just before it is heard. So there a piece of music that has just begun stays silent
// until
// it is decided whether it is ours or the game's (BeganKnown). What nobody decides about (the sound of a room) is heard after a
// moment. In a mission this is not needed: MineMission comes right after the piece has begun. minesource=0: as before. Test
// heardlog=1: how long each
// piece of the game's was heard in its first six seconds.
typedef float(__fastcall* Loudness_t)(u8*, void*);
static Loudness_t oLoudness;

static struct Began {
    u8* s;
    DWORD from, last;
    volatile bool known;
    float heard, held, both;  // both: while one of ours was heard
    bool said;
} g_began[24];

static u8* g_missionPiece;  // what the mission's music plays now
static volatile LONG g_beganNew;  // counts the pieces that have begun

static Began* BeganAt(u8* s) {
    for (auto& b : g_began)
        if (b.s == s) return &b;
    return 0;
}

static void BeganKnown(u8* s) {
    if (Began* b = s ? BeganAt(s) : 0) b->known = true;
}

static bool MineWants() { return OptNum(O_MUSIC) && !g_mineFault && (!g_mineRuns || g_tunes != 0); }

static float __fastcall hLoudness(u8* s, void* e) {
    const float v = oLoudness(s, e);
    static const int on = Ini("minesource", 1), log = Ini("heardlog", 0);
    if ((!on || g_mission) && !log) return v;
    if (g_mission && s != g_missionPiece) return v;
    const DWORD now = GetTickCount();
    Began* b = BeganAt(s);
    // long, and heard the same everywhere: music, or the sound of a room
    if (*(float*)(s + 0xD8) < (g_mission ? 2 : 15) && (!b || now - b->last > 400)) return v;
    if (!b || now - b->last > 400) {  // new, or another one in the same place
        if (!b) {
            b = g_began;
            for (auto& x : g_began)
                if (x.last < b->last) b = &x;
        }
        *b = { s, now, now };
        InterlockedIncrement(&g_beganNew);
        if (log)
            Log("heard: music %p begins: volume %d, factors %.2f %.2f, %.1f s", s, *(signed char*)(s + 0x12C),
                *(float*)(s + 0xE8), *(float*)(s + 0xEC), *(float*)(s + 0xD8));
    }
    const DWORD wait = g_mineRuns && g_tunes >= 0 ? 400 : 4000;
    const bool hold = on && !g_mission && !b->known && MineWants() && now - b->from < wait;
    const DWORD step = now - b->last;
    b->last = now;
    if (now - b->from < 6000) {
        if (hold)
            b->held += step;
        else if (v > 0.02f)
            b->heard += step;
    } else if (log && !b->said) {
        b->said = true;
        Log("heard: music %p was heard for %.0f ms of its first 6 s, held back for %.0f ms", s, b->heard, b->held);
    }
    if (log && !hold && v > 0.02f) {
        bool ours = false;
        for (int m = 0; m < T_N; m++) ours |= g_deck[m].level > 0.05f;
        const int was = (int)(b->both / 500);
        if (ours) b->both += step;
        if ((int)(b->both / 500) != was)
            Log("heard: music %p (volume %d) and ours together, %.1f s so far", s, *(signed char*)(s + 0x12C), b->both / 1000);
    }
    return hold ? 0 : v;
}

static void MineSourceHook() {
    static const u8 m[] = { 0x51, 0xD9, 0x81, 0xEC, 0, 0, 0 };
    if (!Detour(0x4C7160, m, 7, (void*)hLoudness, (void**)&oLoudness)) Log("own music: the loudness differs");
}

static void MineGain(u8* sound, float goal, float secs) {
    auto& g = g_mine;
    float step = min(0.1f, (GetTickCount() - g.at) / 1000.0f) / secs;
    g.at = GetTickCount();
    g.gain = g.gain < goal ? min(goal, g.gain + step) : max(goal, g.gain - step);
    if (!sound) return;
    *(float*)(sound + 0xEC) = g.gain;
    BeganKnown(sound);
}

static bool MineReady() {
    if (g_mineRuns ? g_mineFault != 0 : !OptNum(O_MUSIC) && g_naming != LISTEN) return false;
    return PlayerOn();
}

// How loud the game plays this piece of its own: every sound has a volume (+0x12C, 0 to 100), measured as what it really plays at
// (run mp2: 0x4C7160 gives 8 for a piece of volume 8, once its fade is over). So ours go down as well.
static void MineLike(int mood, const u8* sound) {
    const float v = min(100, (int)*(const signed char*)(sound + 0x12C)) / 100.0f;
    if (v > 0) g_deck[mood].like = v;
}

static void MineLetGo(float secs) {
    for (int m = 0; m < T_N; m++) {
        DeckTo(m, 0, secs);
        g_mine.on[m] = false;
    }
}

// after every step of the mission's music
static void MineMission(u8* c) {
    auto& g = g_mine;
    LoudPiece(c, PIECE);
    g.seen = GetTickCount();
    {
        const u32 of = *(int*)(c + 0x170) == 1 && *(int*)(c + 0x1ABC) ? *(u32*)(c + 0x160) : 0;
        g_missionPiece = of ? MusicSound(c) : 0;
    }
    if (!MineReady()) return;
    const int mode = *(int*)(c + 0x198), piece = *(int*)(c + 0x1ABC), how = OptNum(O_MUSIC);
    const u32 ref = *(u32*)(c + 0x160), flags = *(u32*)(c + 0x1A94);
    const bool plays = *(int*)(c + 0x170) == 1 && c[0x18A] && piece;
    u8* s = plays ? MusicSound(c) : 0;
    if (g.level != g_changes) {
        g.level = g_changes;
        MineLetGo(1.5f);
        g.sound = g.hush = g.last = 0;
        g.alarm = g.tail = false;
        g.gain = 1;
        g.from = GetTickCount();
    }
    if (!how) {
        MineLetGo(1);
        g.tail = false;
        g.sound = g.hush = 0;
        MineGain(s, 1, 1);
        return;
    }
    const bool place = plays && ((flags & 0x2000) || OfThePlace(piece));
    const int mood = MoodOf(flags, piece);
    if (s && !place) MineLike(mood, s);
    // test: alarmfrom=6 alarmto=10: an alarm for the music between these seconds of the level
    static const u32 from = Ini("alarmfrom", 0) * 1000, to = Ini("alarmto", 0) * 1000;
    const bool alarm = mode == 1 || (to && g.seen - g.from >= from && g.seen - g.from < to);
    if (alarm != g.alarm) {
        g.alarm = alarm;
        if (alarm) {
            if (!g.tail || !g.on[T_ALARM] || DeckOver(T_ALARM)) MineChoose(T_ALARM, 0);  // else the song just goes on
            g.tail = false;
        } else if (Opt(O_MUSICEND) && g.on[T_ALARM] && !DeckOver(T_ALARM)) {
            g.tail = true;
            Log("own music: the alarm is over, '%s' plays to its end", TuneName(g.tune[T_ALARM]));
        } else {
            g.on[T_ALARM] = false;
        }
    }
    // to its end, unless music of the place (a bar, the opera) takes over
    if (g.tail && (DeckOver(T_ALARM) || place || !Opt(O_MUSICEND) || g_tune[g.tune[T_ALARM]].off)) {
        Log("own music: the song of the alarm %s", DeckOver(T_ALARM) ? "is at its end" : "makes room");
        g.tail = g.on[T_ALARM] = false;
        g.sound = g.hush = 0;  // whatever the game plays by now is decided about anew
    }
    if (plays && ref != g.sound && !g.tail) {  // a piece of the game begins
        g.sound = ref;
        bool again = mood == T_EVENT || (mood == T_CALM && (!g.on[T_CALM] || DeckOver(T_CALM)));
        if (!place && (again || TuneFor(piece) >= 0)) MineChoose(mood, piece);
    }
    const bool event = plays && !place && mood == T_EVENT && !alarm && !g.tail;
    if (!event) g.on[T_EVENT] = false;
    // the end of one of ours: the next one, or in "Mixed" the game's piece comes back if it still runs
    const int now = alarm || g.tail ? T_ALARM : event ? T_EVENT : T_CALM;
    if (g.on[now] && (DeckOver(now) || g_tune[g.tune[now]].off)) {
        g.on[now] = false;
        g.hush = 0;
        const int next = Opt(O_MUSICEND) ? MineFollows(g.tune[now]) : -1;
        if (how == 2 || now == T_ALARM || next >= 0) MineChoose(now, 0, next);
    }
    if (how == 2 && now == T_CALM && !place && !g.on[T_CALM] && (plays || (!c[0x215] && g.seen - g.from > 8000)))
        MineChoose(T_CALM, 0);
    DeckTo(T_CALM, g.on[T_CALM] && now == T_CALM && !place ? 1.0f : 0.0f, alarm ? 0.5f : 2.0f);
    DeckTo(T_ALARM, g.on[T_ALARM] ? 1.0f : 0.0f, alarm ? 0.3f : 3.0f);
    DeckTo(T_EVENT, g.on[T_EVENT] ? 1.0f : 0.0f, 1.0f);
    DeckTo(T_MENU, 0, 1);
    if (plays && !place && (g.on[mood] || g.tail)) g.hush = ref;
    bool ours = plays && g.hush == ref;
    if (s && ref != g.last) g.last = ref, g.gain = ours ? 0.0f : 1.0f;  // a new piece starts right away the way it goes on
    MineGain(s, ours ? 0.0f : 1.0f, alarm ? 0.3f : 1.5f);
    g_mineDuck = c[0x215] ? 0.5f : 1.0f;  // somebody talks: half, as the game does it
}

// The one piece of music that a menu has (guide: ZXMLGUISystem::UnPauseSpecificAudio, which lets it go on while a page stops all
// other sounds): "TitleMusic" in the main menu, "PremissionAmbient" in the briefing and the loadout. The results have the main
// theme on an object of their own level, whose name is all there is to find it by.
static u8* MenuPiece(u8* com, const char** what) {
    static const char* const NAME[] = { "TitleMusic", "PremissionAmbient" };
    for (auto n : NAME) {
        u32 ref = 0;
        ((void(__fastcall*)(void*, void*, const char*, u32*))(*(void***)com)[0x7C / 4])(com, 0, n, &ref);
        if (u8* geom = GeomOf(ref)) return *what = n, geom;
    }
    static u8* theme;
    static int of = -1, tries;
    static DWORD next;
    static LONG begun;
    if (of != g_changes) of = g_changes, tries = 0, theme = 0, next = 0;
    if (!theme && begun != g_beganNew) next = 0;  // a piece has just begun: at once
    begun = g_beganNew;
    if (!theme && tries < 10 && GetTickCount() >= next && SceneIs("ostmission")) {
        tries++, next = GetTickCount() + 500;
        const u32 top = Entities();
        for (u32 k = 0; k < top && !theme; k++) {
            u8* b = EntityAt(k + 1);
            u8* g = Readable(b, 0x64) ? *(u8**)(b + 0x60) : 0;
            if (g && !((u32)g & 3) && Readable(g, 8) && *(u8**)(g + 4) == b && !strcmp(GeomName(g), "TEMP_MUSIC_OBJECT"))
                theme = g;
        }
    }
    *what = "results";
    return theme;
}

// In the menus, the briefing, the loadout and the results: a track of ours in place of that piece, or not, as chance has it.
// The voice of the briefing (scene value "MissionBriefing", guide: ZBriefingControl) belongs to the mission and always stays;
// while it speaks our track goes down to an eighth, what the game does with its title music when a menu speaks (guide:
// ZTextBlockSpeech).
static void MineMenu() {
    auto& g = g_mine;
    u8* com = ((u8 * (__fastcall*)(void*, void*))0x45AE10)(Engine(), 0);
    const char* what = "";
    u8* geom = com ? MenuPiece(com, &what) : 0;
    u8* s = geom ? ((u8 * (__fastcall*)(void*, void*))0x4F9160)(geom, 0) : 0;
    if (Listening()) {
        for (int m = 0; m < T_N; m++) DeckTo(m, 0, 0.5f);
        MineGain(s, 0, 0.3f);
        return;
    }
    const int how = OptNum(O_MUSIC);
    const bool film = g_filmAt && GetTickCount() - g_filmAt < 700;
    const bool plays = s && !(*(u32*)(s + 0x84) & 0x40) && !film;
    const u32 id = geom ? (u32)geom ^ (u32)g_changes : 0;
    static int howWas;
    if (!s || how != howWas) g.menu = 0;  // "Mine only" after "Mixed" had taken the game's: chosen again
    howWas = how;
    if (plays && how && g.menu != id) {
        g.menu = id;
        MineLike(T_MENU, s);
        if (g.said < 300)
            Log("own music: in the place of '%s' (%.2f, volume %d)", what, *(float*)(s + 0xE8), *(signed char*)(s + 0x12C));
        if (!g.on[T_MENU] || DeckOver(T_MENU)) MineChoose(T_MENU, 0);
        if (Ini("minesource", 1)) g.gain = g.on[T_MENU] ? 0.0f : 1.0f;  // from its first moment on
    }
    if (g.on[T_MENU] && (DeckOver(T_MENU) || g_tune[g.tune[T_MENU]].off)) {
        g.on[T_MENU] = false;
        MineChoose(T_MENU, 0);
    }
    if (!how) g.on[T_MENU] = false, g.menu = 0;
    u32 ref = 0;
    if (com) ((void(__fastcall*)(void*, void*, const char*, u32*))(*(void***)com)[0x7C / 4])(com, 0, "MissionBriefing", &ref);
    u8* v = ref ? ((u8 * (__stdcall*)(u32))0x45B1C0)(ref) : 0;
    const bool speaks = v && Readable(v + 0x84, 4) && !(*(u32*)(v + 0x84) & 0x40);
    static bool was;
    if (speaks != was) was = speaks, Log("own music: the voice of the briefing %s", speaks ? "speaks" : "is silent");
    // the title fades by itself, and ours with it
    const float full = plays && *what == 'T' ? max(0.0f, min(1.0f, *(float*)(s + 0xE8))) : 1.0f;
    DeckTo(T_CALM, 0, 1.5f), DeckTo(T_ALARM, 0, 1.5f), DeckTo(T_EVENT, 0, 1.5f);
    DeckTo(T_MENU, g.on[T_MENU] && plays ? full : 0.0f, 1.0f);
    if (plays || !how) MineGain(s, g.on[T_MENU] ? 0.0f : 1.0f, 0.5f);
    g_mineDuck = speaks ? 0.125f : 1.0f;
}

// Report 269: in the main menu the theme begins again when it is over; Ave Maria has no such mark (SOUNDCON_Looping) and was
// followed by silence. In every frame, because starting the sound clears the mark and opening its stream looks at it.
// titleloop=0: as the original. Test titleend=9: counts as over after 9 s.
static void TitleLoop() {
    static const int loop = Ini("titleloop", 1), end = Ini("titleend", 0);
    static u8* looks;
    static float left;
    if (!InMainMenu()) {
        looks = 0;
        return;
    }
    u8* com = ((u8 * (__fastcall*)(void*, void*))0x45AE10)(Engine(), 0);
    u32 ref = 0;
    if (com) ((void(__fastcall*)(void*, void*, const char*, u32*))(*(void***)com)[0x7C / 4])(com, 0, "TitleMusic", &ref);
    u8 *geom = ref ? GeomOf(ref) : 0, *s = geom ? ((u8 * (__fastcall*)(void*, void*))0x4F9160)(geom, 0) : 0;
    if (s && s == looks && *(float*)(s + 0xD8) > left + 5) Log("menu music: from its beginning");
    left = s ? *(float*)(s + 0xD8) : 0;
    static float told = -99;
    if (Ini("streamlog", 0) && s && left < 12 && fabsf(left - told) > 1)
        Log("menu music: %.1f s left, loudness %.1f", told = left, ((float(__fastcall*)(void*, void*))0x4C7160)(s, 0));
    if (s != looks) {
        looks = s;
        if (s)
            Log("menu music: %.0f s, marks %lx", left, *(u32*)(s + 0x84));
        else
            Log("menu music: over");
        static const int from = Ini("titlefrom", 0);  // test: begins at this second
        if (s && from) ((void(__fastcall*)(void*, void*, float))0x5A9610)(s, 0, (float)from);
        if (s && end) left = *(float*)(s + 0xD8) = (float)end;
    }
    if (s && loop && !(*(u32*)(s + 0x84) & 8)) {
        *(u32*)(s + 0x84) |= 8;
        Log("menu music: begins again when it is over");
    }
}

// once a frame, in menus as well
static void MineFrame(int, int) {
    TitleLoop();
    if (!MineReady()) return;
    DWORD now = GetTickCount();
    g_mineBeat = now;
    const float rate = SlowedRate();
    static float said = 1;
    if (g_slowLog && fabsf(rate - said) > 0.1f) Log("own music: speed %.2f", said = rate);
    g_mineRate = rate;
    u8* t = *(u8**)(Sys() + 0xB0C);
    g_mineHold = t && Readable(t + 0x509A, 1) && t[0x509A] != 0;
    // some pages of the menus stop all sounds but their music (MenuPiece): there its own mark decides
    if (!g_mission) g_mineHold = false;
    MineLoud();
    if (now - g_mine.seen > (g_mission || !Ini("minesource", 1) ? 1000u : 100u) && !g_mineHold) {
        if (!g_mission)
            MineMenu();
        else if (g_mine.on[T_MENU])
            g_mine.on[T_MENU] = false, DeckTo(T_MENU, 0, 2);
    }
    ListenSound();
    static DWORD at;
    if (Ini("mymusiclog", 0) && now - at > 2000) {
        at = now;
        char l[300];
        int k = 0;
        for (int m = 0; m < T_N; m++) {
            Deck& d = g_deck[m];
            if (d.tune)
                k += sprintf_s(l + k, sizeof l - k, " %s '%.20s' %.2f of %.2f, %.0f s;", MOOD[m], TuneName(d.tune - 1), d.level,
                               d.goal, d.out / (float)HZ);
        }
        if (k)
            Log("own music now:%s the game's at %.2f, volume %.2f, half %.1f%s", l, g_mine.gain, g_mineLoud, g_mineDuck,
                g_mineHold ? ", paused" : "");
    }
}
