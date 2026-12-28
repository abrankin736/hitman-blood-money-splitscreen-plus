// Our pictures and letters are made ready before they are needed (report 120): a thread of its own, below the game in priority,
// unpacks and draws them in memory while the game starts or a level loads. The game itself only copies the finished dots into a
// texture, which takes a few ms instead of up to 600. What is not ready when it is needed is waited for, or the game's own
// letters
// stay until then.
// hitchlog=1 (test): every frame that took longer than 60 ms is written down
#include <wincodec.h>
#include <functional>
#include <memory>
#include <deque>
#pragma comment(lib, "ole32.lib")

struct Pixels {
    int w = 0, h = 0;
    std::vector<u32> at;  // blue in the lowest byte, as D3DFMT_A8R8G8B8
};

struct Task {
    std::function<void()> work;
    HANDLE done = CreateEventA(0, TRUE, FALSE, 0);

    ~Task() { CloseHandle(done); }
};

typedef std::shared_ptr<Task> Later;

static CRITICAL_SECTION g_aheadLock;
static std::deque<Later> g_aheadList;
static HANDLE g_aheadThread, g_aheadBell;
static IWICImagingFactory* g_wic;
static void AheadIdle();  // letters.h: nothing left to do

static DWORD WINAPI AheadRun(void*) {
    CoInitializeEx(0, COINIT_MULTITHREADED);
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory1, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&g_wic)))) g_wic = 0;
    if (!g_wic) Log("ahead: Windows cannot unpack pictures for us");
    for (;;) {
        Later t;
        EnterCriticalSection(&g_aheadLock);
        if (!g_aheadList.empty()) t = g_aheadList.front(), g_aheadList.pop_front();
        LeaveCriticalSection(&g_aheadLock);
        if (!t) {
            AheadIdle();
            WaitForSingleObject(g_aheadBell, INFINITE);
            continue;
        }
        try {
            t->work();
        } catch (...) { Log("ahead: a picture failed"); }
        t->work = nullptr;
        SetEvent(t->done);
    }
}

static Later Soon(std::function<void()> work) {
    if (!g_aheadThread) {
        InitializeCriticalSection(&g_aheadLock);
        g_aheadBell = CreateEventA(0, FALSE, FALSE, 0);
        g_aheadThread = CreateThread(0, 0, AheadRun, 0, 0, 0);
        SetThreadPriority(g_aheadThread, THREAD_PRIORITY_BELOW_NORMAL);
    }
    Later t = std::make_shared<Task>();
    t->work = std::move(work);
    EnterCriticalSection(&g_aheadLock);
    g_aheadList.push_back(t);
    LeaveCriticalSection(&g_aheadLock);
    SetEvent(g_aheadBell);
    return t;
}

static bool Ready(const Later& t) { return t && WaitForSingleObject(t->done, 0) == WAIT_OBJECT_0; }

static void WaitFor(const Later& t) {  // next in the line, and as fast as the game itself
    if (!t || Ready(t)) return;
    const DWORD from = GetTickCount();
    EnterCriticalSection(&g_aheadLock);
    auto at = std::find(g_aheadList.begin(), g_aheadList.end(), t);
    if (at != g_aheadList.end()) g_aheadList.erase(at), g_aheadList.push_front(t);
    LeaveCriticalSection(&g_aheadLock);
    SetThreadPriority(g_aheadThread, THREAD_PRIORITY_NORMAL);
    WaitForSingleObject(t->done, 10000);
    SetThreadPriority(g_aheadThread, THREAD_PRIORITY_BELOW_NORMAL);
    Log("ahead: waited %lu ms for a picture", GetTickCount() - from);
}

// A picture of pics.rc, only in the thread. w, h: at most this large, 0: its own size
static bool Unpack(int id, int w, int h, Pixels& to) {
    HRSRC r = FindResourceA(g_self, MAKEINTRESOURCEA(id), (LPCSTR)RT_RCDATA);
    HGLOBAL g = r ? LoadResource(g_self, r) : 0;
    if (!g || !g_wic) return false;
    IWICStream* file = 0;
    IWICBitmapDecoder* all = 0;
    IWICBitmapFrameDecode* one = 0;
    IWICBitmapScaler* small_ = 0;
    IWICFormatConverter* plain = 0;
    UINT fw = 0, fh = 0;
    bool ok = SUCCEEDED(g_wic->CreateStream(&file)) &&
              SUCCEEDED(file->InitializeFromMemory((BYTE*)LockResource(g), SizeofResource(g_self, r))) &&
              SUCCEEDED(g_wic->CreateDecoderFromStream(file, 0, WICDecodeMetadataCacheOnDemand, &all)) &&
              SUCCEEDED(all->GetFrame(0, &one)) && SUCCEEDED(one->GetSize(&fw, &fh)) &&
              SUCCEEDED(g_wic->CreateFormatConverter(&plain)) &&
              SUCCEEDED(plain->Initialize(one, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, 0, 0,
                                          WICBitmapPaletteTypeCustom));
    if (ok) {
        IWICBitmapSource* from = plain;
        to.w = w ? min(w, (int)fw) : fw;
        to.h = h ? min(h, (int)fh) : fh;
        if (to.w != (int)fw || to.h != (int)fh) {
            ok = SUCCEEDED(g_wic->CreateBitmapScaler(&small_)) &&
                 SUCCEEDED(small_->Initialize(plain, to.w, to.h, WICBitmapInterpolationModeLinear));
            from = small_;
        }
        if (ok) {
            to.at.resize((size_t)to.w * to.h);
            ok = SUCCEEDED(from->CopyPixels(0, to.w * 4, to.w * to.h * 4, (BYTE*)to.at.data()));
        }
    }
    for (IUnknown* u : { (IUnknown*)small_, (IUnknown*)plain, (IUnknown*)one, (IUnknown*)all, (IUnknown*)file })
        if (u) u->Release();
    if (!ok) to = {};
    return ok;
}

// half the size, each dot the mean of four
static Pixels Half(const Pixels& a) {
    Pixels b;
    b.w = max(1, a.w / 2), b.h = max(1, a.h / 2);
    b.at.resize((size_t)b.w * b.h);
    for (int y = 0; y < b.h; y++)
        for (int x = 0; x < b.w; x++) {
            const int x1 = min(a.w - 1, 2 * x + 1), y0 = 2 * y * a.w, y1 = min(a.h - 1, 2 * y + 1) * a.w;
            const u32 q[4] = { a.at[y0 + 2 * x], a.at[y0 + x1], a.at[y1 + 2 * x], a.at[y1 + x1] };
            u32 v = 0;
            for (int s = 0; s < 32; s += 8)
                v |= (((q[0] >> s & 255) + (q[1] >> s & 255) + (q[2] >> s & 255) + (q[3] >> s & 255) + 2) >> 2) << s;
            b.at[y * b.w + x] = v;
        }
    return b;
}

// a texture with these dots in it; further ones are its smaller copies
static IDirect3DTexture9* DotsTex(IDirect3DDevice9* dev, const std::vector<Pixels>& all, D3DFORMAT form = D3DFMT_A8R8G8B8) {
    IDirect3DTexture9* t = 0;
    if (!dev || all.empty() || all[0].at.empty() ||
        FAILED(dev->CreateTexture(all[0].w, all[0].h, (UINT)all.size(), 0, form, D3DPOOL_MANAGED, &t, 0)))
        return 0;
    for (u32 k = 0; k < all.size(); k++) {
        D3DLOCKED_RECT r;
        if (FAILED(t->LockRect(k, &r, 0, 0))) {
            t->Release();
            return 0;
        }
        for (int y = 0; y < all[k].h; y++) memcpy((u8*)r.pBits + y * r.Pitch, &all[k].at[(size_t)y * all[k].w], all[k].w * 4);
        t->UnlockRect(k);
    }
    return t;
}

// The signs (301 to the last): unpacked while the level with the pages for weapons loads, let go when it is left
static const int SIGN_1 = 301, SIGN_N = 128;
static bool g_newsClick;  // "continue" beside the newspaper was clicked (news.h, autosave.h)
static const int LOGO_PIC = 418;  // only for the main menu (brief.h)
static bool HudWants(int id);  // brief.h: still needed for the display

static struct {
    Later job;
    std::vector<Pixels> all;
    bool made;  // the texture of the whole picture is there and stays (loadout.h, Sign)
} g_signDots[SIGN_N];

static void SignAsk(int id) {
    auto& s = g_signDots[id - SIGN_1];
    if (s.job) return;
    s.job = Soon([&s, id] {
        Pixels d;
        if (!Unpack(id, 0, 0, d)) return;
        s.all.push_back(std::move(d));
        while (s.all.back().w > 1 || s.all.back().h > 1) s.all.push_back(Half(s.all.back()));
    });
}

static void SignsAhead() {
    for (int id = SIGN_1; id < SIGN_1 + SIGN_N; id++) {
        if (id == LOGO_PIC || g_signDots[id - SIGN_1].made || !FindResourceA(g_self, MAKEINTRESOURCEA(id), (LPCSTR)RT_RCDATA))
            continue;
        SignAsk(id);
    }
}

static const std::vector<Pixels>* SignDots(int id) {
    if (id < SIGN_1 || id >= SIGN_1 + SIGN_N) return 0;
    auto& s = g_signDots[id - SIGN_1];
    SignAsk(id);
    WaitFor(s.job);
    return Ready(s.job) && !s.all.empty() ? &s.all : 0;
}

static void SignsRest() {
    for (int k = 0; k < SIGN_N; k++) {
        auto& s = g_signDots[k];
        if (Ready(s.job) && !HudWants(SIGN_1 + k)) s.job = 0, std::vector<Pixels>().swap(s.all);
    }
}

// where time is lost, for the tests: called once a frame
static void HitchFrame() {
    static bool on = Ini("hitchlog", 0) != 0;
    static LARGE_INTEGER was, f;
    if (!on) return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    const float ms = was.QuadPart ? (now.QuadPart - was.QuadPart) * 1000.0f / f.QuadPart : 0;
    was = now;
    if (ms > 60) Log("hitch: a frame of %.0f ms", ms);
}
