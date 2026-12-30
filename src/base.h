// Log, version, settings of the tests.

#define WIN32_LEAN_AND_MEAN
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <psapi.h>
#include <d3d9.h>
#include <intrin.h>
#include <stdio.h>
#include <share.h>
#include <stdarg.h>
#include <math.h>
#include <initializer_list>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#include <vector>
#include <set>
#include <type_traits>
typedef unsigned char u8;
typedef DWORD u32;
typedef unsigned long long u64;

static int g_slot0;
static volatile bool g_loading;
static HMODULE g_self;
static char g_dir[MAX_PATH];
static FILE* g_log;
static DWORD g_t0;
static int g_mode, g_shotMs, g_logFrames;
static DWORD g_shotFrom;  // test: no pictures before that moment
static DWORD g_filmAt;  // when a film of the game last showed a picture; nothing else is drawn then (movie.h)
static volatile LONG g_frame;
static DWORD g_lastShot;
static int g_shotNo;
// Which build this is: when it was made and from which commit ("+": with changes that were not committed). tools/build.bat gives
// the commit. First line of every log, on our pages in the menu (VersionText), and in the name of what tools/package.sh keeps.
#ifndef MOD_REV
#define MOD_REV unknown
#endif
#define TEXTOF2(x) #x
#define TEXTOF(x) TEXTOF2(x)

static const char* Version() {
    static char t[60];
    if (!*t) {
        static const char M[] = "JanFebMarAprMayJunJulAugSepOctNovDec", D[] = __DATE__;
        char m[4] = { D[0], D[1], D[2], 0 };
        sprintf_s(t, "%s-%02d-%02d %.5s (%s)", D + 7, (int)(strstr(M, m) - M) / 3 + 1, atoi(D + 4), __TIME__, TEXTOF(MOD_REV));
    }
    return t;
}

// The log of the last start is not thrown away: the last ten lie in "older logs", named by the time they ended. (Until 25
// December only one was kept, as splitscreen_before.log; two restarts, and what had happened was lost.)
static const char OLDER[] = "older logs";

static void LogOpen() {
    static int tried;
    if (tried++ >= 3) return;
    char p[MAX_PATH], o[MAX_PATH];
    static char have[200][24];
    int n = 0;
    sprintf_s(o, "%s\\%s", g_dir, OLDER);
    for (const char* f : { "splitscreen_before.log", "splitscreen.log" }) {
        WIN32_FILE_ATTRIBUTE_DATA a;
        FILETIME l;
        SYSTEMTIME t;
        sprintf_s(p, "%s\\%s", g_dir, f);
        if (!GetFileAttributesExA(p, GetFileExInfoStandard, &a) || !FileTimeToLocalFileTime(&a.ftLastWriteTime, &l) ||
            !FileTimeToSystemTime(&l, &t))
            continue;
        CreateDirectoryA(o, 0);
        char to[MAX_PATH];
        sprintf_s(to, "%s\\%04d-%02d-%02d %02d.%02d.%02d.log", o, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        MoveFileExA(p, to, MOVEFILE_REPLACE_EXISTING);
    }
    // only files with such a name are ever deleted
    WIN32_FIND_DATAA d;
    sprintf_s(p, "%s\\*.log", o);
    HANDLE h = FindFirstFileA(p, &d);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            int v[6];
            char rest[8];
            if (strlen(d.cFileName) == 23 &&
                sscanf_s(d.cFileName, "%4d-%2d-%2d %2d.%2d.%2d%7s", v, v + 1, v + 2, v + 3, v + 4, v + 5, rest, 8) == 7 &&
                !strcmp(rest, ".log") && n < 200)
                strcpy_s(have[n++], d.cFileName);
        } while (FindNextFileA(h, &d));
        FindClose(h);
    }
    qsort(have, n, sizeof *have, [](const void* a, const void* b) { return strcmp((const char*)a, (const char*)b); });
    for (int i = 0; i < n - 10; i++) {
        sprintf_s(p, "%s\\%s", o, have[i]);
        DeleteFileA(p);
    }
    sprintf_s(p, "%s\\splitscreen.log", g_dir);
    g_log = _fsopen(p, "w", _SH_DENYNO);
    if (!g_log) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    fprintf(g_log, "Split Screen Plus, version %s, started %04d-%02d-%02d %02d:%02d:%02d, %d older logs\n", Version(), t.wYear,
            t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, min(n, 10));
}

static void Log(const char* f, ...) {
    if (!g_log) {
        LogOpen();
        if (!g_log) return;
    }
    va_list a;
    va_start(a, f);
    fprintf(g_log, "[%7lu f%ld] ", GetTickCount() - g_t0, g_frame);
    vfprintf(g_log, f, a);
    fputc('\n', g_log);
    fflush(g_log);
    va_end(a);
}

// Every setting is read from the disk once and then remembered: some places ask in every frame.
static int Ini(const char* k, int d) {
    static struct {
        char key[28];
        int v;
    } got[400];

    static volatile int n;
    static SRWLOCK lock = SRWLOCK_INIT;
    const int NONE = 0x7FFFFF11;
    int m = n;
    for (int i = 0; i < m; i++)
        if (!strcmp(got[i].key, k)) return got[i].v == NONE ? d : got[i].v;
    char p[MAX_PATH];
    sprintf_s(p, "%s\\splitscreen.ini", g_dir);
    int v = GetPrivateProfileIntA("test", k, NONE, p);
    AcquireSRWLockExclusive(&lock);
    if (n < 400 && strlen(k) < 28) {
        strcpy_s(got[n].key, k);
        got[n].v = v;
        MemoryBarrier();
        n = n + 1;
    }
    ReleaseSRWLockExclusive(&lock);
    return v == NONE ? d : v;
}

// spawn=: after how many frames of play the others appear (0 = never, test). One place for it: with two defaults the players 2-4
// never came when there was no settings file.
static int SpawnAfter() { return Ini("spawn", 60); }
