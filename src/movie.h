// The films that end a mission (M01, M03, M11: Movies\M01_esca.bik and so on). Report 82, three players: "the first frame stuck
// but the audio played on". While a film plays, the game draws nothing itself, only the film player does (guide:
// ZVideoPlayer::FrameUpdate, ZPS2Video::ShowNextFrame; PC table 0x7847AC, slot 7 = 0x599F80). It leaves out every picture while
// the mark "the graphics device was lost" (0x909F04) is set. The mark is only taken back by the code that shows a finished
// picture (window +0x50, 0x48BC70), and the film player does not get that far any more: lost for a moment means a still picture
// for the whole film, and the sound, which Bink plays by itself, goes on.
// And that code only takes the mark back after a reset. A device that is well again by itself (it said "lost" once, the next
// question
// was answered with "fine") keeps the mark for good; the game then runs, but no film moves any more.
// So here: a device that says it is fine loses the mark, for any other the game's code is called until it is back.
// Derived from the program; what sets the mark in their game is not known, so what the player does is written into the log.
// moviefix=0: only the log.
typedef void(__fastcall* MovieShow_t)(u8*, void*);
static MovieShow_t oMovieShow;

static struct {
    u8* of;
    int shown, lost;
    DWORD from, said, tried;
} g_movie;

static void MovieSays(const char* when) {
    Log("film: %s, %lu ms, %d pictures, %d left out because the graphics device was lost", when, GetTickCount() - g_movie.from,
        g_movie.shown, g_movie.lost);
}

// test: the film is not among the usual pictures, so it is saved just before it goes to the screen
static bool g_movieIn;
typedef void(__fastcall* FilmPresent_t)(u8*, void*);
static FilmPresent_t oFilmPresent;

static void __fastcall hFilmPresent(u8* win, void* e) {
    IDirect3DSwapChain9* chain = *(IDirect3DSwapChain9**)(win + 0x16A0);
    IDirect3DSurface9* back = 0;
    if (g_movieIn && chain && g_movie.shown % 45 == 1 && SUCCEEDED(chain->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &back))) {
        SaveSurf(back, "film"), g_shotNo++;
        back->Release();
    }
    static DWORD last;
    if (g_loader.of && chain && GetTickCount() - last > 900 &&
        SUCCEEDED(chain->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &back))) {
        last = GetTickCount();
        SaveSurf(back, "loading"), g_shotNo++;
        back->Release();
    }
    oFilmPresent(win, e);
}

static void __fastcall hMovieShow(u8* t, void* e) {
    static int fix = Ini("moviefix", 1);
    DWORD now = GetTickCount();
    bool& lost = *(bool*)0x909F04;
    if (!t[0x1B0]) return oMovieShow(t, e);  // nothing was opened
    if (g_movie.of != t || now - g_movie.said > 5000) {
        g_movie = { t, 0, 0, now, now, 0 };
        MovieSays("begins");
    }
    // test, 1: the mark alone, 2: with a real reset
    if (Ini("movielose", 0) && g_movie.shown == 30 && !g_movie.lost) lost = true, *(bool*)0x909F05 = Ini("movielose", 0) == 2;
    if (lost) {
        if (!g_movie.lost++) MovieSays("the graphics device is lost");
        if (fix && now - g_movie.tried > 100) {
            g_movie.tried = now;
            HRESULT state = ((HRESULT(__fastcall*)(void*, void*))0x48F560)(*(void**)0x909F0C, 0);  // TestCooperativeLevel
            if (state == D3D_OK && !*(bool*)0x909F05) {
                lost = false;
            } else {
                u8* win = *(u8**)(*(u8**)0x81F820 + 0x97C);
                ((void(__fastcall*)(void*, void*))(*(void***)win)[0x50 / 4])(win, 0);
            }
            if (g_movie.lost < 4 || !lost) Log("film: the device says %lx", state);
            if (!lost) MovieSays("the graphics device is back");
        }
    }
    if (!lost) g_movie.shown++;
    g_filmAt = now;
    g_movieIn = true;
    oMovieShow(t, e);
    g_movieIn = false;
    if (now - g_movie.said > 2000) g_movie.said = now, MovieSays("plays");
}

// "Skip cutscenes": a film is not even begun (owner, 27 December: "any way to skip them entirely?"). Until then the button that
// ends it was pressed as soon as it ran, so the first pictures were seen. A film whose file is missing counts as over at once
// (0x599DE0: mark +0x1B2), and whatever comes after it comes as always: the next level, the message at its end. So nothing is
// opened, whatever the file.
typedef void(__fastcall* MovieOpen_t)(u8*, void*);
static MovieOpen_t oMovieOpen;

static void __fastcall hMovieOpen(u8* t, void* e) {
    // the logos and the intro have an option of their own; the level of the main menu has only these two films
    const bool start =
        OptNum(O_STARTUP) && (strstr((const char*)t + 0xAC, "gfxlogo") || strstr((const char*)t + 0xAC, "Intro_bi"));
    if (!OptNum(O_FILMS) && !start) return oMovieOpen(t, e);
    *(u8**)0x9ABB40 = t;  // as the original notes it down before it looks for the file
    t[0x1B2] = 1;
    Log("film: '%.100s' is left out", (const char*)t + 0xAC);
}

static void MovieHook() {
    void** open = (void**)(0x7847AC + 4 * 4);
    if ((u32)*open == 0x599DE0)
        oMovieOpen = (MovieOpen_t)PatchSlot(open, hMovieOpen);
    else
        Log("film: the program looks different, films are ended after they begin");
    if (g_shotMs) oFilmPresent = (FilmPresent_t)PatchSlot((void**)(0x7628EC + 0x50), hFilmPresent);
    void** s = (void**)(0x7847AC + 7 * 4);
    if ((u32)*s == 0x599F80)
        oMovieShow = (MovieShow_t)PatchSlot(s, hMovieShow);
    else
        Log("film: the program looks different");
}
