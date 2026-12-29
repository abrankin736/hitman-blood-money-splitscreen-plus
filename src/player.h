// Plays music files of the players' own (which one and when: mine.h). Windows opens them (Media Foundation: flac, mp3, m4a, aac,
// wma, wav), because the game's engine only knows the pieces packed into its levels. One thread fetches, one mixes and gives the
// sound to Windows, so the game never waits for a slow disk. Four decks, one per mood: a deck that is faded out stands still and
// goes on at the same place later. Test mymusicwav=1: written to mymusic.wav instead of being heard.
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mmsystem.h>
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")

enum { T_CALM, T_ALARM, T_EVENT, T_MENU, T_N, T_LISTEN = T_N, DECKS };  // the last deck: listen.h

static const char* const MOOD[T_N] = { "calm", "alarm", "event", "menu" };
const int HZ = 48000, RING = HZ * 4, BLOCK = HZ / 50, TUNES = 500;

static struct Tune {
    wchar_t file[MAX_PATH];
    char name[64];
    int mood, piece;  // piece: only for this one of the game's (its number), else 0
    float from, to;  // seconds; to 0: until the end
    float gain;  // 0: not measured yet
    volatile bool off;  // left out by the players (listen.h)
    int unused;  // 1 to 4: a piece of "Unused music"
    DWORD raw, rawLen;  // not a file of its own: plain sound at this place in the game's sound file
} g_tune[TUNES];

static volatile LONG g_tunes = -1;  // -1: the folders have not been read to their end yet
static int g_tunesNew;  // so many while they are read

static struct Deck {
    volatile LONG tune, ask, got;  // the game asks, the fetching thread has got it
    volatile LONG over;  // this piece has been played to its end
    volatile float goal, secs;  // how loud, and how long the way from silence to full
    float liked;  // the way there, so that nothing jumps
    volatile float like;  // as loud as the game plays the piece it stands for (MineLike, mine.h); 0: not known yet
    float level, gain, part;  // part: between two frames, while it plays slower
    short* ring;
    volatile LONG in, out;  // frames put in and taken out
    volatile bool eof;
    IMFSourceReader* r;
    LONGLONG left;  // frames until the part ends, -1: no end set
    IMFSample* sample;
    DWORD at;
    DWORD raw, rawEnd;  // plain sound in the game's sound file: the next place
} g_deck[DECKS];

static CRITICAL_SECTION g_deckLock;
static volatile bool g_mineHold;  // the game is paused
static volatile float g_mineLoud = 1, g_mineDuck = 1, g_mineRate = 1;  // rate: how fast it plays (SlowedRate, slowed.h)
static volatile DWORD g_mineBeat;  // the game's last frame: while it loads there is silence
static volatile LONG g_mineRuns, g_mineFault;
static bool g_mineWav;

static HRESULT(WINAPI* pReader)(LPCWSTR, IMFAttributes*, IMFSourceReader**);
static HRESULT(WINAPI* pType)(IMFMediaType**);

static IMFSourceReader* TuneOpen(const Tune& t, float at) {
    IMFSourceReader* r = 0;
    IMFMediaType* m = 0;
    if (FAILED(pReader(t.file, 0, &r)) || !r) return 0;
    const DWORD A = (DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    bool ok = SUCCEEDED(r->SetStreamSelection((DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE)) &&
              SUCCEEDED(r->SetStreamSelection(A, TRUE)) && SUCCEEDED(pType(&m)) && m;
    if (ok) {
        m->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
        m->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
        m->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
        m->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, HZ);
        m->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
        m->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
        m->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, HZ * 4);
        ok = SUCCEEDED(r->SetCurrentMediaType(A, 0, m));
    }
    if (m) m->Release();
    if (ok && at > 0) {
        PROPVARIANT v = {};
        v.vt = VT_I8;
        v.hVal.QuadPart = (LONGLONG)(at * 1e7);
        ok = SUCCEEDED(r->SetCurrentPosition(GUID_NULL, v));
    }
    if (ok) return r;
    r->Release();
    return 0;
}

static IMFSample* TuneRead(IMFSourceReader* r, bool& end) {
    DWORD f = 0;
    IMFSample* s = 0;
    end =
        FAILED(r->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, 0, &f, 0, &s)) || (f & MF_SOURCE_READERF_ENDOFSTREAM);
    return s;
}

// Albums differ in loudness. Six short samples of every piece bring it to that of the game's own (its calm pieces lie at about
// -18.5 dB, the alarm ones at -16.5). Remembered in music\volumes.ini.
static void TuneMeasure(Tune& t) {
    wchar_t ini[MAX_PATH], key[24], was[24];
    WIN32_FILE_ATTRIBUTE_DATA a = {};
    GetFileAttributesExW(t.file, GetFileExInfoStandard, &a);
    u32 h = 2166136261u ^ a.nFileSizeLow ^ (u32)(t.from * 100) * 31 ^ (u32)(t.to * 100) * 131;
    for (const wchar_t* p = wcsrchr(t.file, L'\\'); p && *p; p++) h = (h ^ *p) * 16777619u;
    swprintf_s(ini, L"%hs\\music\\volumes.ini", g_dir);
    swprintf_s(key, L"%08x", h);
    GetPrivateProfileStringW(L"volumes", key, L"", was, 24, ini);
    float db = (float)_wtof(was);
    if (!*was) {
        IMFSourceReader* r = TuneOpen(t, t.from);
        double sum = 0;
        LONGLONG n = 0;
        PROPVARIANT len = {};
        float end = t.to;
        if (r && end <= 0 && SUCCEEDED(r->GetPresentationAttribute((DWORD)MF_SOURCE_READER_MEDIASOURCE, MF_PD_DURATION, &len)))
            end = (float)(len.uhVal.QuadPart / 1e7);
        for (int k = 0; r && k < 6; k++) {
            PROPVARIANT v = {};
            v.vt = VT_I8;
            v.hVal.QuadPart = (LONGLONG)((t.from + (end - t.from) * (k * 2 + 1) / 12.0f) * 1e7);
            if (end > t.from + 12 && FAILED(r->SetCurrentPosition(GUID_NULL, v))) break;
            for (LONGLONG got = 0; got < HZ * 2 * 2;) {
                bool over;
                IMFSample* s = TuneRead(r, over);
                IMFMediaBuffer* b = 0;
                BYTE* p = 0;
                DWORD bytes = 0;
                if (s && SUCCEEDED(s->ConvertToContiguousBuffer(&b)) && SUCCEEDED(b->Lock(&p, 0, &bytes))) {
                    short* x = (short*)p;
                    for (DWORD i = 0; i < bytes / 2; i++) sum += (double)x[i] * x[i];
                    got += bytes / 2;
                    n += bytes / 2;
                    b->Unlock();
                }
                if (b) b->Release();
                if (s) s->Release();
                if (over) break;
            }
        }
        if (r) r->Release();
        db = n ? (float)(10 * log10(sum / n / 1073741824.0 + 1e-9)) : -18.0f;
        swprintf_s(was, L"%.1f", db);
        WritePrivateProfileStringW(L"volumes", key, was, ini);
    }
    float goal = t.mood == T_ALARM ? -16.5f : t.mood == T_MENU ? -20.0f : -18.5f;
    t.gain = powf(10, max(-12.0f, min(8.0f, goal - db)) / 20);
}

static void DeckLetGo(Deck& d) {
    if (d.sample) d.sample->Release();
    if (d.r) d.r->Release();
    d.sample = 0;
    d.r = 0;
    d.at = 0;
    d.raw = 0;
}

static HANDLE g_rawFile = INVALID_HANDLE_VALUE;

// a tenth of a second out of the game's sound file, from 44.1 to 48 kHz
static bool RawFetch(Deck& d) {
    const int N = 4410, TO = HZ / 10;
    static short x[(N + 1) * 2];
    const int have = (int)min((DWORD)N + 1, (d.rawEnd - d.raw) / 4);
    if (have <= N || !FileAt(g_rawFile, d.raw, x, have * 4)) {
        d.eof = true;
        return true;
    }
    for (int i = 0; i < TO; i++) {
        const float f = i * (float)N / TO;
        const int k = (int)f;
        const LONG o = (d.in + i) % RING;
        for (int c = 0; c < 2; c++) d.ring[o * 2 + c] = (short)(x[k * 2 + c] + (x[k * 2 + 2 + c] - x[k * 2 + c]) * (f - k));
    }
    d.raw += N * 4;
    MemoryBarrier();
    d.in += TO;
    return true;
}

// Tracks that the players have switched off stand in music\off.txt, one in a line: the way from the folder "music", for a part of
// a file with the second it begins at. A track that is not in it is on, so new files are always on.
enum { UN_ETHNIC, UN_SNIPER, UN_TITLE, UN_THEME = UN_TITLE + 2, UN_MARIA, UN_N };

static const char* const UNUSED[UN_N] = { "Ethnic Mix 2",  "Sniper loop, fast", "Title intro 1",
                                          "Title intro 2", "Main theme",        "Ave Maria" };
static volatile bool g_unusedOff[UN_N];  // known without the player, which only runs when it is wanted

static void TuneKey(const Tune& t, char (&to)[900]) {
    if (t.unused) {
        sprintf_s(to, "unused\\%s", UNUSED[t.unused - 1]);
        return;
    }
    const wchar_t* p = t.file;
    for (const wchar_t* q = t.file; *q; q++)
        if (!_wcsnicmp(q, L"\\music\\", 7)) p = q + 7;
    WideCharToMultiByte(CP_UTF8, 0, p, -1, to, 800, 0, 0);
    if (t.from > 0) sprintf_s(to + strlen(to), 60, " | %.1f", t.from);
}

static FILE* OffFile(const wchar_t* how) {
    wchar_t p[MAX_PATH];
    FILE* f = 0;
    swprintf_s(p, L"%hs\\music\\off.txt", g_dir);
    _wfopen_s(&f, p, how);
    return f;
}

static void TunesOff(int from, int to) {  // the first time for the unused pieces only (from == to)
    char line[1000], key[900];
    FILE* f = OffFile(L"rb");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        for (int i = 0; i < UN_N; i++)
            if (!strncmp(line, "unused\\", 7) && !strcmp(line + 7, UNUSED[i])) g_unusedOff[i] = true;
        for (int i = from; i < to; i++) {
            TuneKey(g_tune[i], key);
            if (!strcmp(line, key)) g_tune[i].off = true;
        }
    }
    fclose(f);
}

static void TunesOffSave() {
    char key[900];
    FILE* f = OffFile(L"wb");
    if (!f) return;
    for (int i = 0; i < g_tunes; i++)
        if (g_tune[i].off) TuneKey(g_tune[i], key), fprintf(f, "%s\r\n", key);
    fclose(f);
}

static void TuneSwitch(int i, bool on) {
    g_tune[i].off = !on;
    if (g_tune[i].unused) g_unusedOff[g_tune[i].unused - 1] = !on;
}

// the pieces of "Unused music", for the page "Listen to music"
static void TunesUnused() {
    SoundAt s[UN_N] = { { "Ethnic_Mix2.wav" },   { "SniperLoop_Fast.wav" }, { "Title_IntroV1++.wav" },
                        { "Title_IntroV2.wav" }, { "47 Main Theme.wav" },   { "13 Schubert Ave Maria.wav" } };
    char p[MAX_PATH];
    WIN32_FIND_DATAA f;
    sprintf_s(p, "%s\\pc_*.str", g_dir);
    HANDLE h = FindFirstFileA(p, &f);
    if (h == INVALID_HANDLE_VALUE) return;
    FindClose(h);
    sprintf_s(p, "%s\\%s", g_dir, f.cFileName);
    g_rawFile = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    if (g_rawFile == INVALID_HANDLE_VALUE) return;
    Log("own music: %d of %d pieces of the game found in %s", SoundsFind(g_rawFile, s, UN_N), UN_N, f.cFileName);
    for (int i = 0; i < UN_N && g_tunesNew < TUNES; i++) {
        if (!s[i].len) continue;
        Tune& t = g_tune[g_tunesNew++];
        t = {};
        strcpy_s(t.name, UNUSED[i]);
        t.unused = i + 1;
        t.mood = T_N, t.gain = 1, t.raw = s[i].at, t.rawLen = s[i].len;
    }
}

// one piece of work for a deck; false: nothing to do
static bool DeckFetch(Deck& d) {
    LONG ask = d.ask;
    if (ask != d.got) {
        if (d.level > 0 && !d.over) return false;  // the piece before is still fading out
        int k = d.tune - 1;
        DeckLetGo(d);
        if (!d.ring) d.ring = (short*)malloc(RING * 4);
        if (k >= 0 && d.ring) {
            Tune& t = g_tune[k];
            if (t.gain <= 0) TuneMeasure(t);
            d.raw = t.raw, d.rawEnd = t.raw + t.rawLen;
            if (!t.raw) d.r = TuneOpen(t, t.from);
            if (!d.r && !t.raw) Log("own music: '%s' cannot be opened", t.name);
            d.left = t.to > t.from ? (LONGLONG)((t.to - t.from) * HZ) : -1;
        }
        EnterCriticalSection(&g_deckLock);
        d.in = d.out = 0;
        d.eof = !d.r && !d.raw;
        d.gain = k >= 0 ? g_tune[k].gain : 1;
        d.over = 0;
        d.level = 0;
        d.got = ask;
        LeaveCriticalSection(&g_deckLock);
        return true;
    }
    if ((!d.r && !d.raw) || d.eof || d.in - d.out > RING - HZ / 2) return false;
    if (d.raw) return RawFetch(d);
    if (!d.sample) {
        bool end;
        d.sample = TuneRead(d.r, end);
        d.at = 0;
        if (end) {
            if (d.sample) d.sample->Release();
            d.sample = 0;
            d.eof = true;
        }
        if (!d.sample) return true;
    }
    IMFMediaBuffer* b = 0;
    BYTE* p = 0;
    DWORD bytes = 0;
    bool done = true;
    if (SUCCEEDED(d.sample->ConvertToContiguousBuffer(&b)) && SUCCEEDED(b->Lock(&p, 0, &bytes))) {
        int n = min((int)(bytes / 4 - d.at), (int)(RING - (d.in - d.out)));
        if (d.left >= 0 && n > d.left) n = (int)d.left;
        const short* x = (const short*)p + d.at * 2;
        for (int i = 0; i < n; i++) {
            float f = d.left >= 0 && d.left - i < HZ * 3 / 2 ? (d.left - i) / (HZ * 1.5f) : 1.0f;  // a part ends softly
            LONG o = (d.in + i) % RING;
            d.ring[o * 2] = (short)(x[i * 2] * f);
            d.ring[o * 2 + 1] = (short)(x[i * 2 + 1] * f);
        }
        d.at += n;
        done = d.at >= bytes / 4;
        MemoryBarrier();
        d.in += n;
        if (d.left >= 0 && !(d.left -= n)) d.eof = done = true;
        b->Unlock();
    }
    if (b) b->Release();
    if (done) {
        d.sample->Release();
        d.sample = 0;
    }
    return true;
}

static const char* TuneName(int k) { return k >= 0 && k < g_tunes ? g_tune[k].name : "-"; }

static bool TuneAdd(const wchar_t* file, int mood, int piece, float from, float to) {
    const int n = g_tunesNew;
    if (n >= TUNES) return false;
    Tune& t = g_tune[n];
    memset(&t, 0, sizeof t);
    wcscpy_s(t.file, file);
    const wchar_t* q = wcsrchr(file, L'\\');
    WideCharToMultiByte(CP_UTF8, 0, q ? q + 1 : file, -1, t.name, sizeof t.name - 1, 0, 0);
    t.mood = mood;
    t.piece = piece;
    t.from = from;
    t.to = to;
    g_tunesNew = n + 1;
    return true;
}

static bool TuneFile(const wchar_t* n) {
    const wchar_t* e = wcsrchr(n, L'.');
    if (!e) return false;
    for (auto x : { L".flac", L".mp3", L".m4a", L".aac", L".wma", L".wav" })
        if (!_wcsicmp(e, x)) return true;
    return false;
}

static float TuneTime(const char* s) {  // "5:44", "5:44.5" or "344"
    float m = 0, v = 0;
    if (sscanf_s(s, " %f:%f", &m, &v) == 2) return m * 60 + v;
    return (float)atof(s);
}

// music\parts.txt: file | from | to | folder. Many albums join several pieces of a game into one file, calm and fight in a row.
// A file that is named there is only played in the parts given.
static int TuneParts(const wchar_t* dir, wchar_t (*named)[MAX_PATH], int room) {
    wchar_t p[MAX_PATH];
    swprintf_s(p, L"%s\\parts.txt", dir);
    FILE* f = 0;
    int n = 0, line = 0;
    if (_wfopen_s(&f, p, L"rb") || !f) return 0;
    char l[600];
    while (fgets(l, sizeof l, f)) {
        line++;
        char* s = l;
        if (!strncmp(s, "\xEF\xBB\xBF", 3)) s += 3;
        char* c[4] = { s };
        int k = 1;
        for (char* q = s; *q && k < 4; q++)
            if (*q == '|') *q = 0, c[k++] = q + 1;
        for (int i = 0; i < k; i++) {
            while (*c[i] == ' ' || *c[i] == '\t') c[i]++;
            for (size_t z = strlen(c[i]); z && strchr(" \t\r\n", c[i][z - 1]);) c[i][--z] = 0;
        }
        if (!*c[0] || *c[0] == '#') continue;
        int mood = -1;
        if (k == 4)
            for (int m = 0; m < T_N; m++)
                if (!_stricmp(c[3], MOOD[m])) mood = m;
        wchar_t w[MAX_PATH], full[MAX_PATH];
        bool found = false;
        if (mood >= 0 && MultiByteToWideChar(CP_UTF8, 0, c[0], -1, w, MAX_PATH) && !wcsstr(w, L"..") && !wcschr(w, L'\\') &&
            !wcschr(w, L'/'))
            for (int m = -1; m < T_N && !found; m++) {
                if (m < 0)
                    swprintf_s(full, L"%s\\%s", dir, w);
                else
                    swprintf_s(full, L"%s\\%hs\\%s", dir, MOOD[m], w);
                found = GetFileAttributesW(full) != INVALID_FILE_ATTRIBUTES;
            }
        float from = k > 1 ? TuneTime(c[1]) : 0, to = k > 2 ? TuneTime(c[2]) : 0;
        if (!found || !TuneFile(w) || (to > 0 && to <= from)) {
            Log("own music: parts.txt, line %d is not understood or the file is missing", line);
            continue;
        }
        TuneAdd(full, mood, 0, from, to);
        bool known = false;
        for (int i = 0; i < n; i++) known |= !_wcsicmp(named[i], w);
        if (!known && n < room) wcscpy_s(named[n++], w);
    }
    fclose(f);
    return n;
}

static int PieceOf(const wchar_t* name);  // mine.h: a file named after a piece of the game

static void TunesRead() {
    wchar_t dir[MAX_PATH], p[MAX_PATH];
    static wchar_t named[64][MAX_PATH];
    swprintf_s(dir, L"%hs\\music", g_dir);
    CreateDirectoryW(dir, 0);
    int n = TuneParts(dir, named, 64), of[T_N + 1] = {};
    for (int m = -1; m < T_N; m++) {
        WIN32_FIND_DATAW f;
        wchar_t in[MAX_PATH];
        if (m < 0)
            wcscpy_s(in, dir);
        else
            swprintf_s(in, L"%s\\%hs", dir, MOOD[m]), CreateDirectoryW(in, 0);
        swprintf_s(p, L"%s\\*", in);
        HANDLE h = FindFirstFileW(p, &f);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !TuneFile(f.cFileName)) continue;
            bool skip = false;
            for (int i = 0; i < n; i++) skip |= !_wcsicmp(named[i], f.cFileName);
            int piece = PieceOf(f.cFileName);
            if (skip || (m < 0 && !piece) || wcslen(in) + wcslen(f.cFileName) + 2 > MAX_PATH) continue;
            swprintf_s(p, L"%s\\%s", in, f.cFileName);
            TuneAdd(p, max(m, 0), piece, 0, 0);
        } while (FindNextFileW(h, &f));
        FindClose(h);
    }
    for (int i = 0; i < g_tunesNew; i++) of[g_tune[i].piece ? T_N : g_tune[i].mood]++;
    Log("own music: %d calm, %d alarm, %d event, %d menu, %d for one piece of the game", of[0], of[1], of[2], of[3], of[4]);
    TunesUnused();
    TunesOff(0, g_tunesNew);
    MemoryBarrier();
    g_tunes = g_tunesNew;  // now it counts, all at once
}

static void FetchWork() {
    HMODULE a = LoadLibraryA("mfplat.dll"), b = LoadLibraryA("mfreadwrite.dll");
    auto start = a ? (HRESULT(WINAPI*)(ULONG, DWORD))GetProcAddress(a, "MFStartup") : 0;
    if (a) *(void**)&pType = (void*)GetProcAddress(a, "MFCreateMediaType");
    if (b) *(void**)&pReader = (void*)GetProcAddress(b, "MFCreateSourceReaderFromURL");
    CoInitializeEx(0, COINIT_MULTITHREADED);
    if (!start || !pType || !pReader || FAILED(start(MF_VERSION, MFSTARTUP_LITE))) {
        Log("own music: this Windows cannot open music files (its media features are missing)");
        g_mineFault = 1;
        return;
    }
    TunesRead();
    for (int next = 0;;) {
        bool work = false;
        for (auto& d : g_deck) work |= DeckFetch(d);
        if (work) continue;
        while (next < g_tunes && g_tune[next].gain > 0) next++;
        if (next < g_tunes && g_mineBeat) {
            TuneMeasure(g_tune[next]);
            Sleep(60);
        } else
            Sleep(15);
    }
}

static float LikeOf(const Deck& d) { return d.like > 0 ? d.like : 0.4f; }

static void MixBlock(short* to) {
    float sum[BLOCK * 2] = {};
    static float duck = 1, loud = 0, rate = 1;
    float speed[BLOCK];
    for (float& v : speed) v = rate += max(-4.0f / HZ, min(4.0f / HZ, g_mineRate - rate));
    const bool off = GetTickCount() - g_mineBeat > 700;
    EnterCriticalSection(&g_deckLock);
    for (auto& d : g_deck) {
        const bool still = off || (g_mineHold && &d != g_deck + T_LISTEN);
        bool fresh = d.ask != d.got;
        float goal = still || fresh ? 0 : d.goal, step = 1.0f / (HZ * (still ? 0.15f : fresh ? 0.4f : max(0.05f, d.secs)));
        if (!d.ring || (d.level <= 0 && goal <= 0)) continue;
        LONG have = d.in - d.out;
        if (!have && d.eof && !fresh) {
            d.over = 1;
            d.level = 0;
        }
        const float like = d.liked =
            d.liked > 0 && d.level > 0 ? d.liked + max(-.02f, min(.02f, LikeOf(d) - d.liked)) : LikeOf(d);
        LONG n = 0;
        int i = 0;
        for (; i < BLOCK && n < have; i++) {
            d.level = d.level < goal ? min(goal, d.level + step) : max(goal, d.level - step);
            LONG o = (d.out + n) % RING, next = n + 1 < have ? (o + 1) % RING : o;
            float v = d.level * d.level * d.gain * like;  // the ear hears an even fade this way
            for (int c = 0; c < 2; c++) sum[i * 2 + c] += (d.ring[o * 2 + c] * (1 - d.part) + d.ring[next * 2 + c] * d.part) * v;
            if (speed[i] == 1) {
                d.part = 0;
                n++;
            } else {
                d.part += speed[i];
                while (d.part >= 1) d.part -= 1, n++;
            }
        }
        if (i < BLOCK && fresh) d.level = 0;
        d.out += min(n, have);
    }
    LeaveCriticalSection(&g_deckLock);
    for (int i = 0; i < BLOCK; i++) {
        duck += max(-1.0f / HZ, min(0.4f / HZ, g_mineDuck - duck));
        loud += max(-8.0f / HZ, min(8.0f / HZ, g_mineLoud - loud));
        for (int c = 0; c < 2; c++) {
            float x = sum[i * 2 + c] * duck * loud / 32768, a = fabsf(x);
            if (a > 0.8f) x = (x < 0 ? -1 : 1) * (0.8f + 0.2f * tanhf((a - 0.8f) / 0.2f));  // never harsh when it gets too loud
            to[i * 2 + c] = (short)(x * 32767);
        }
    }
}

static void MixWork() {
    HMODULE m = 0;
    char sys[MAX_PATH];
    GetSystemDirectoryA(sys, MAX_PATH - 20);
    strcat_s(sys, "\\winmm.dll");  // by its full name: the mod itself may be called winmm.dll
    m = LoadLibraryA(sys);
#define WAVE(f) auto p##f = m ? (decltype(&f))GetProcAddress(m, #f) : 0
    WAVE(waveOutOpen);
    WAVE(waveOutClose);
    WAVE(waveOutReset);
    WAVE(waveOutWrite);
    WAVE(waveOutPrepareHeader);
    WAVE(waveOutUnprepareHeader);
    if (!pwaveOutOpen || !pwaveOutClose || !pwaveOutReset || !pwaveOutWrite || !pwaveOutPrepareHeader ||
        !pwaveOutUnprepareHeader) {
        g_mineFault = 1;
        return;
    }
    const int N = 7;
    static short buf[N][BLOCK * 2];
    static WAVEHDR h[N];
    HANDLE ev = CreateEventA(0, FALSE, FALSE, 0);
    HWAVEOUT w = 0;
    FILE* f = 0;
    DWORD quiet = 0, tried = 0, t0 = GetTickCount(), blocks = 0;
    if (g_mineWav) {
        char p[MAX_PATH];
        sprintf_s(p, "%s\\mymusic.wav", g_dir);
        fopen_s(&f, p, "wb");
        const u32 head[11] = { 0x46464952, 0x7FFFFFFF, 0x45564157, 0x20746D66, 16,        0x20001,
                               HZ,         HZ * 4,     0x100004,   0x61746164, 0x7FFFFF00 };
        if (f) fwrite(head, 1, 44, f);
    }
    for (;;) {
        bool any = false;
        for (auto& d : g_deck) any |= d.level > 0 || (d.goal > 0 && (!g_mineHold || &d == g_deck + T_LISTEN) && !d.over);
        DWORD now = GetTickCount();
        if (any) quiet = now;
        if (g_mineWav) {  // in the pace of the clock, silence too
            if ((now - t0) / 20 <= blocks) {
                Sleep(5);
                continue;
            }
            MixBlock(buf[0]);
            blocks++;
            if (f) fwrite(buf[0], 4, BLOCK, f), fflush(f);
            continue;
        }
        if (w && now - quiet > 3000) {  // nothing to play: Windows gets its device back
            pwaveOutReset(w);
            for (auto& x : h) pwaveOutUnprepareHeader(w, &x, sizeof x);
            pwaveOutClose(w);
            w = 0;
        }
        if (!w) {
            if (!any || now - tried < 2000) {
                Sleep(20);
                continue;
            }
            WAVEFORMATEX x = { WAVE_FORMAT_PCM, 2, (DWORD)HZ, (DWORD)HZ * 4, 4, 16, 0 };
            if (pwaveOutOpen(&w, WAVE_MAPPER, &x, (DWORD_PTR)ev, 0, CALLBACK_EVENT)) {
                w = 0;
                tried = now;
                static bool said;
                if (!said) Log("own music: no sound device"), said = true;
                continue;
            }
            for (int i = 0; i < N; i++) {
                h[i] = {};
                h[i].lpData = (LPSTR)buf[i];
                h[i].dwBufferLength = sizeof buf[i];
                pwaveOutPrepareHeader(w, &h[i], sizeof h[i]);
                h[i].dwFlags |= WHDR_DONE;
            }
        }
        bool bad = false;
        for (int i = 0; i < N && !bad; i++)
            if (h[i].dwFlags & WHDR_DONE) {
                MixBlock(buf[i]);
                h[i].dwFlags &= ~WHDR_DONE;
                bad = pwaveOutWrite(w, &h[i], sizeof h[i]) != 0;
            }
        if (bad) {  // headphones pulled out: once more with the device Windows has now
            pwaveOutReset(w);
            pwaveOutClose(w);
            w = 0;
            tried = now;
        }
        WaitForSingleObject(ev, 50);
    }
}

static DWORD WINAPI PlayerThread(void* what) {
    __try {
        what ? MixWork() : FetchWork();
    } __except (1) {
        g_mineFault = 1;
        Log("own music: the player failed and stays off");
    }
    return 0;
}

static bool PlayerOn() {
    if (g_mineRuns) return !g_mineFault && g_tunes >= 0;
    g_mineRuns = 1;
    g_mineWav = Ini("mymusicwav", 0) != 0;
    InitializeCriticalSection(&g_deckLock);
    HANDLE a = CreateThread(0, 0, PlayerThread, 0, 0, 0), b = CreateThread(0, 0, PlayerThread, (void*)1, 0, 0);
    if (b) SetThreadPriority(b, THREAD_PRIORITY_HIGHEST);
    if (a) CloseHandle(a);
    if (b) CloseHandle(b);
    if (!a || !b) g_mineFault = 1;
    return false;
}

static void DeckPlay(int m, int tune) {
    Deck& d = g_deck[m];
    EnterCriticalSection(&g_deckLock);
    d.tune = tune + 1;
    if (!d.over || d.ask == d.got) d.ask++;
    LeaveCriticalSection(&g_deckLock);
}

static void DeckTo(int m, float goal, float secs) {
    g_deck[m].secs = secs;
    g_deck[m].goal = goal;
}

static bool DeckOver(int m) { return g_deck[m].over && g_deck[m].ask == g_deck[m].got; }
