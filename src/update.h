// Is there a newer version? Asked once when the game starts, on a thread of its own: GitHub's address ".../releases/latest" leads
// on to the newest release, and the tag in that answer holds the time the build was made (package-2026-12-26-1512, set by
// tools/release.sh). If it is later than our own time, the main menu says so. Nothing is downloaded and nothing about the player
// is sent; without internet nothing happens. Off: Options > Enhancements > "Check for updates".
// Tests never ask, unless update=1. updateold=1: as if this build were very old. updatetest=1: as if there were a newer one.
#include <winhttp.h>

#define OUR_REPO "abrankin736/hitman-blood-money-splitscreen-plus"

static char g_newer[40];  // the day of the newer version, in words
static volatile bool g_newerIs;

// year month day hour minute of a tag "package-2026-12-26-1512", or of Version(); 0: something else
static __int64 StampOf(const char* t, const char* form) {
    int y, m, d, h, n;
    if (sscanf_s(t, form, &y, &m, &d, &h, &n) != 5 || y < 2026 || y > 2999 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    return ((((__int64)y * 100 + m) * 100 + d) * 100 + h) * 100 + n;
}

static void UpdateAnswer(const char* to) {
    const char* tag = strstr(to, "/releases/tag/package-");
    __int64 theirs = tag ? StampOf(tag + 22, "%4d-%2d-%2d-%2d%2d") : 0;
    __int64 ours = Ini("updateold", 0) ? 1 : StampOf(Version(), "%4d-%2d-%2d %2d:%2d");
    Log("update: newest version %s, this one is %s", theirs ? tag + 22 : "unknown", Version());
    if (!theirs || !ours || theirs <= ours) return;
    static const char* const MONTH[] = { "January", "February", "March",     "April",   "May",      "June",
                                         "July",    "August",   "September", "October", "November", "December" };
    sprintf_s(g_newer, "%d %s %d", (int)(theirs / 10000 % 100), MONTH[theirs / 1000000 % 100 - 1], (int)(theirs / 100000000));
    MemoryBarrier();
    g_newerIs = true;
}

static DWORD WINAPI UpdateThread(void*) {
    HMODULE w = LoadLibraryA("winhttp.dll");
    if (!w) return 0;
#define W_(n) auto n = (decltype(&::n))GetProcAddress(w, #n)
    W_(WinHttpOpen);
    W_(WinHttpConnect);
    W_(WinHttpOpenRequest);
    W_(WinHttpSetOption);
    W_(WinHttpSetTimeouts);
    W_(WinHttpSendRequest);
    W_(WinHttpReceiveResponse);
    W_(WinHttpQueryHeaders);
    W_(WinHttpCloseHandle);
#undef W_
    if (!WinHttpOpen || !WinHttpConnect || !WinHttpOpenRequest || !WinHttpSetOption || !WinHttpSetTimeouts ||
        !WinHttpSendRequest || !WinHttpReceiveResponse || !WinHttpQueryHeaders || !WinHttpCloseHandle)
        return 0;
    HINTERNET s = WinHttpOpen(L"SplitScreenPlus", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, 0, 0, 0), c = 0, r = 0;
    if (s) WinHttpSetTimeouts(s, 5000, 5000, 5000, 5000);
    if (s) c = WinHttpConnect(s, L"github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (c)
        r = WinHttpOpenRequest(c, L"HEAD",
                               L"/"
                               L"" OUR_REPO L"/releases/latest",
                               0, 0, 0, WINHTTP_FLAG_SECURE);
    DWORD stay = WINHTTP_DISABLE_REDIRECTS;  // where it leads to is all we want
    if (r && WinHttpSetOption(r, WINHTTP_OPTION_DISABLE_FEATURE, &stay, sizeof stay) && WinHttpSendRequest(r, 0, 0, 0, 0, 0, 0) &&
        WinHttpReceiveResponse(r, 0)) {
        wchar_t to[300] = L"";
        char a[300] = "";
        DWORD n = sizeof to;
        if (WinHttpQueryHeaders(r, WINHTTP_QUERY_LOCATION, 0, to, &n, 0))
            WideCharToMultiByte(CP_ACP, 0, to, -1, a, sizeof a, 0, 0);
        a[sizeof a - 1] = 0;
        UpdateAnswer(a);
    } else
        Log("update: no answer (%lu)", GetLastError());
    if (Ini("updatetest", 0)) UpdateAnswer("/releases/tag/package-2027-01-02-0304");
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    if (s) WinHttpCloseHandle(s);
    return 0;
}

static void UpdateStart() {
    if (!Opt(O_UPDATE) || (Ini("bot", 0) && !Ini("update", 0))) return;
    if (HANDLE h = CreateThread(0, 0, UpdateThread, 0, 0, 0)) CloseHandle(h);
}

static bool UpdateShown() { return g_newerIs && g_n == 0 && !g_naming && strstr(g_scene, "HitmanBloodMoney"); }  // main menu

static void UpdateText(int W, int H) {
    if (!UpdateShown()) return;
    char t[120];
    sprintf_s(t, "New version of Split Screen Plus available (%s)", g_newer);
    const char* u = "github.com/" OUR_REPO "/releases";
    float s = OvScale(H);
    OvLine(F_MENU, W - OvWidth(F_MENU, t, s) - 16 * s, 14 * s, s, t, 0xFFFFFFFF);
    OvLine(F_MENU, W - OvWidth(F_MENU, u, s * 0.9f) - 16 * s, 34 * s, s * 0.9f, u, 0xFFBED4D4);
}
