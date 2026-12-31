// "Unused music" with the game's own sound file, as the game's thread would read it: the title's other openings go over into the
// theme without a seam, whatever the size of the stretches; and which pieces are changed, and when.
static void Unheard() {
    char p[MAX_PATH];
    WIN32_FIND_DATAA f;
    sprintf_s(p, "%s\\..\\..\\game\\pc_*.str", g_dir);
    HANDLE d = FindFirstFileA(p, &f);
    if (d == INVALID_HANDLE_VALUE) {
        printf("unused music: no sound file here, left out\n");
        return;
    }
    FindClose(d);
    sprintf_s(p, "%s\\..\\..\\game\\%s", g_dir, f.cFileName);
    HANDLE h = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    auto& t = g_title;
    g_opt[O_UNHEARD].on = 1;
    strcpy_s(g_scene, "HitmanBloodMoney");
    TitleLook(h);
    Check(t.good, "the theme and its openings are not found");
    const DWORD FRAMES = 44100 * 45, N = FRAMES * 4;
    static short own[FRAMES * 2], in[2][FRAMES * 2], a[FRAMES * 2], b[FRAMES * 2];
    if (t.good) {
        Check(FileAt(h, t.theme, own, N), "the theme cannot be read");
        for (int k = 0; k < 2; k++) FileAt(h, t.at[k], in[k], min(N, t.len[k]));
        // the game's thread: a place, then a stretch; stretches of any size, the first one begins before the theme
        auto play = [&](short* to, DWORD step, int now) {
            static u8 x[0x40000];
            for (DWORD at = 0; at < N;) {
                const DWORD n = min(step, N - at);
                DWORD got = 0;
                SetFilePointer(h, (LONG)(t.theme + at), 0, FILE_BEGIN);
                t.now = now, t.chosen = GetTickCount();
                Check(hStreamRead(h, x, n, &got, 0) && got == n, "read %lu", at);
                Check(SetFilePointer(h, 0, 0, FILE_CURRENT) == t.theme + at + n, "the place afterwards, %lu", at);
                memcpy((u8*)to + at, x, n);
                at += n;
            }
        };
        play(a, 0x8000, 2);
        Check(!memcmp(a, own, N), "its own opening is changed");
        const int LATE[2] = { 1200, 2300 };
        for (int k = 0; k < 2; k++) {
            play(a, 0x8000, k), play(b, 0x3FFFC, k);
            Check(!memcmp(a, b, N), "opening %d depends on the size of the stretches", k + 1);
            const int A = 44100 * 69 / 2, B = 44100 * 36;
            Check(!memcmp(a + 2 * LATE[k], in[k], (A - LATE[k]) * 4), "opening %d is not the recording", k + 1);
            Check(!memcmp(a + 2 * B, own + 2 * B, (FRAMES - B) * 4), "opening %d: the theme is not back", k + 1);
            int jump = 0, most = 0;  // the largest step between two samples around the change, against the recordings' own
            for (int i = A - 44100; i < B + 100; i++)
                jump = max(jump, abs(a[2 * i] - a[2 * i - 2])),
                most =
                    max(most, max(abs(own[2 * i] - own[2 * i - 2]),
                                  i - LATE[k] < (int)(t.len[k] / 4) ? abs(in[k][2 * (i - LATE[k])] - in[k][2 * (i - LATE[k]) - 2])
                                                                    : 0));
            Check(jump <= most * 5 / 4, "opening %d: a click where it changes, %d against %d", k + 1, jump, most);
            if (getenv("DRYWAV")) {
                sprintf_s(p, "%s\\title%d.wav", g_dir, k + 1);
                FILE* w = 0;
                fopen_s(&w, p, "wb");
                const u32 head[11] = { 0x46464952, 36 + N,    0x45564157, 0x20746D66, 16, 0x20001,
                                       44100,      44100 * 4, 0x100004,   0x61746164, N };
                if (w) fwrite(head, 1, 44, w), fwrite(a, 1, N, w), fclose(w);
            }
        }
        // the page "Listen to music": the whole piece, in the right time
        Deck& k = g_deck[T_LISTEN];
        g_rawFile = h;
        k.ring = (float*)malloc(RING * 8), k.raw = t.at[0], k.rawEnd = t.at[0] + t.len[0], k.eof = false;
        LONG all = 0;
        for (int i = 0; i < 2000 && !k.eof; i++) RawFetch(k), all += k.in - k.out, k.out = k.in;
        Check(abs(all - (LONG)(t.len[0] / 4 * 160LL / 147)) < HZ / 5, "listening: %ld frames", all);
        free(k.ring), k = {};
    }
    // switched off: never chosen, and remembered
    char dir[MAX_PATH];
    sprintf_s(dir, "%s\\music", g_dir);
    CreateDirectoryA(dir, 0);
    g_tunesNew = 0;
    for (int i = 0; i < 5; i++) {
        wchar_t n[MAX_PATH];
        swprintf_s(n, L"%hs\\calm\\Tr\x00E4ck %d.mp3", dir, i);
        TuneAdd(n, T_CALM, 0, i == 4 ? 12.5f : 0.0f, 0);
    }
    for (int i = 0; i < UN_N; i++) g_tune[5 + i] = {}, g_tune[5 + i].mood = T_N, g_tune[5 + i].unused = i + 1, g_tunesNew++;
    g_tunes = g_tunesNew;
    auto heard = [] {
        int is = 0;
        for (int i = 0; i < 40; i++) {
            const int k = MineNext(T_CALM);
            if (k >= 0) is |= 1 << k;
        }
        return is;
    };
    Check(heard() == 31, "all five are heard");
    MineNext(T_CALM);  // a list is begun, then two of it go
    TuneSwitch(1, false), TuneSwitch(4, false), TuneSwitch(6, false), TuneSwitch(7, false);
    Check(MineCount(T_CALM) == 3 && heard() == 13, "two are off: %d", heard());
    t.now = 2;
    Check(TitleNext() == 1, "the first title intro is off");
    Check(TitleTurn(2, 4) == TI_MARIA && TitleTurn(TI_MARIA, 4) == 1, "the menu's turns");
    g_titleNext = 2;
    Check(!TitleWhole(36.75f), "the theme's own opening may be left out");
    Check(TitleNext() == 2 && g_titleNext == -1, "what the menu has chosen");
    g_titleNext = 1;
    Check(TitleWhole(36.75f) && !TitleWhole(20), "title intro 2 is played from its start, other sounds as before");
    {
        int is = 0, never = 0;
        for (int i = 0; i < 9; i++) TitleChoose(1) ? is |= 1 << g_titleNext : is |= 8;
        Check(is == 14, "the menu's four, one is off: %d", is);
        for (int k = 0; k < 4; k++) g_unusedOff[UN_TITLE + k] = true;
        for (int i = 0; i < 4; i++) never += TitleChoose(0) != 0 || TitleChoose(5) != 5;
        Check(!never, "all are off: as in the original");
        for (int k = 0; k < 4; k++) g_unusedOff[UN_TITLE + k] = k == 0;
        g_opt[O_UNHEARD].on = 0;
        Check(TitleChoose(0) == 0 && TitleChoose(3) == 3, "the option is off");
        g_opt[O_UNHEARD].on = 1, g_titleNext = -1;
    }
    t = {};
    static u8 none[0x2000];
    *(int*)(none + 0x1ABC) = 31;
    g_changes++;
    for (int i = 0; i < 4; i++) Check(!UnheardFor(none, 31), "the fast sniper loop is off");
    TunesOffSave();
    for (int i = 0; i < g_tunes; i++) TuneSwitch(i, true);
    Check(heard() == 31, "all on again");
    TunesOff(0, g_tunes);
    for (int i = 0; i < g_tunes; i++) Check(g_tune[i].off == (i == 1 || i == 4 || i == 6 || i == 7), "track %d remembered", i);
    Check(!g_unusedOff[0] && g_unusedOff[1] && g_unusedOff[2] && !g_unusedOff[3], "the unused pieces remembered");
    for (int i = 0; i < g_tunes; i++) TuneSwitch(i, false);
    Check(!MineCount(T_CALM) && MineNext(T_CALM) == -1, "all off");
    for (int i = 0; i < g_tunes; i++) TuneSwitch(i, true);
    g_tunes = -1, g_tunesNew = 0;
    CloseHandle(h);
    g_rawFile = INVALID_HANDLE_VALUE;
    t = {};

    // which piece becomes which: a music controller with nothing but these numbers
    static u8 c[0x2000];
    auto now = [&](int piece) { return *(int*)(c + 0x1ABC) = piece, UnheardFor(c, piece); };
    g_changes++;
    int s1 = now(31), s2 = now(31), s3 = now(31);
    Check(!s1 && s2 == 32 && !s3, "the sniper loops take turns: %d %d %d", s1, s2, s3);
    int calm = 0;
    for (int i = 0; i < 6; i++) calm += now(2) == 45;
    Check(calm == 3, "the calm piece every other time: %d of 6", calm);
    int was = now(4);
    PauseOf(c, 4) = 60;
    for (int i = 0; i < 4; i++) Check(now(4) == was, "a piece that goes on stays what it was");
    for (int i = 1; i < 63; i++)
        if (i != 2 && i != 4 && i != 7 && i != 8 && i != 31) Check(!now(i), "piece %d is changed", i);
    *(int*)(c + 0x198) = 1;
    Check(!now(2) && !now(31), "a list of alarms is changed");
    *(int*)(c + 0x198) = 0, g_opt[O_UNHEARD].on = 0;
    for (int i = 0; i < 4; i++) Check(!now(2) && !now(31), "changed though the option is off");
}

// Report 271: how much noise the player adds to quiet music (a tone at the loudness of a calm mission), in dB under it
static void Hiss() {
    Deck& d = g_deck[T_CALM];
    InitializeCriticalSection(&g_deckLock);
    static float out[BLOCK * 2];
    float under[2];
    for (int fine = 0; fine < 2; fine++) {
        d = {};
        d.ring = (float*)malloc(RING * 8);
        for (int i = 0; i < RING * 2; i++) d.ring[i] = 0.1f * (float)sin(i / 2 * 2 * 3.14159265358979 * 440 / HZ);
        d.goal = 1, d.secs = 0.05f, d.gain = 1, d.like = 0.08f, g_mineLoud = 1, g_mineFine = fine != 0;
        double noise = 0, tone = 0;
        for (int b = 0; b < 150; b++) {
            g_mineBeat = GetTickCount();
            d.in = d.out + RING - 1;
            const LONG from = d.out;
            MixBlock(out);
            for (int i = 0; b > 60 && i < BLOCK * 2; i++) {
                const double is = d.ring[((from + i / 2) % RING) * 2 + i % 2] * 0.08,
                             got = fine ? out[i] : ((short*)out)[i] / 32767.0;
                noise += (got - is) * (got - is), tone += is * is;
            }
        }
        under[fine] = (float)(10 * log10(tone / (noise + 1e-30)));
        free(d.ring);
    }
    d = {};
    g_mineFine = true;
    // report 293: nothing is read behind the last row of the table (it is made of nothing but broken numbers here)
    Resample r;
    r.Begin(44100);
    r.w.resize(r.w.size() + 200, sqrtf(-1.0f));
    std::vector<float> in(4096 * 2, 0.5f), to;
    int broken = 0;
    for (int b = 0; b < 1500; b++) {
        to.clear(), r.Run(in, to);
        for (float x : to) broken += !(fabsf(x) < 1);
    }
    Check(!broken, "the change of rate makes %d broken sounds", broken);
    printf("own music: noise %.0f dB under a quiet piece, %.0f dB where Windows only takes 16 bits\n", under[1], under[0]);
    Check(under[1] > 110, "noise in the music: %.0f dB", under[1]);
    Check(under[0] > 45, "noise in the music at 16 bits: %.0f dB", under[0]);
}

// Report 293, beeps in some songs: every file named in the list DRYSONGS (one path in a line) through the whole player as fast as
// it goes, against the file as the decoder gives it. What comes out must be the song, only quieter.
static void Songs() {
    const char* list = getenv("DRYSONGS");
    FILE* f = 0;
    if (!list || fopen_s(&f, list, "rb") || !f) return;
    static bool made;
    if (!made) InitializeCriticalSection(&g_deckLock), made = true;
    char line[600];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        wchar_t w[MAX_PATH];
        MultiByteToWideChar(CP_UTF8, 0, line, -1, w, MAX_PATH);
        for (int fine = 1; fine >= (getenv("DRY16") ? 0 : 1); fine--) {
            Deck& d = g_deck[T_CALM];
            free(d.ring), DeckLetGo(d), d = {};
            Tune& t = g_tune[0];
            t = {};
            wcscpy_s(t.file, w);
            t.mood = T_CALM, t.gain = 1;
            d.tune = 1, d.ask = 1, d.goal = 1, d.secs = 0.05f, d.like = 0.08f;
            g_mineLoud = 1, g_mineDuck = 1, g_mineRate = 1, g_mineHold = false, g_mineFine = fine != 0;
            Piece* p = PieceOpen(w, 0);
            std::vector<float> is;
            size_t at = 0;
            static float out[BLOCK * 2];
            double noise = 0, tone = 0, worst = 0;
            long long n = 0, bad = 0;
            for (int b = 0; p && b < 50 * 600; b++) {
                g_mineBeat = GetTickCount();
                while (d.in - d.out < BLOCK * 2 && !d.eof) DeckFetch(d);
                if (d.over) break;
                MixBlock(out);
                while (is.size() - at < BLOCK * 2 && p->Read()) is.insert(is.end(), p->got.begin(), p->got.end());
                for (int i = 0; i < BLOCK * 2 && at < is.size(); i++, at++) {
                    if (b < 25) continue;  // it fades in
                    const double x = is[at] * 0.08, y = fine ? out[i] : ((short*)out)[i] / 32767.0;
                    if (!(fabs(y) < 1) || !(fabs(x) < 1)) {
                        static int said;
                        if (said++ < 12)
                            printf("song: second %.4f, side %d: from the file %g, out %g\n", n / 2.0 / HZ, i & 1, is[at], y);
                        bad++;
                        continue;
                    }
                    noise += (x - y) * (x - y), tone += x * x, worst = max(worst, fabs(x - y)), n++;
                }
                if (at > 1 << 20) is.erase(is.begin(), is.begin() + at), at = 0;
            }
            delete p;
            const char* name = strrchr(line, '\\');
            printf("song %-44.44s %s: difference %.0f dB under it, worst %.6f, %.0f s, %lld broken\n", name ? name + 1 : line,
                   fine ? "floats" : "16 bits", 10 * log10((tone + 1e-30) / (noise + 1e-30)), worst, n / 2.0 / HZ, bad);
            Check(!bad, "a broken sound in %s", line);
        }
    }
    fclose(f);
    g_mineFine = true;
}
