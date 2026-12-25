// Reported by the first four players: "a visage of another player's view on someone else's screen, like the red screen on death".
// Some filters (dying, drugged) mix the last picture into the new one. The game keeps that picture for one view (guide:
// ZPostFilterPS2, bLastEnabled / MakeDrawBackup / m_bLastFrameOk; PC 0x4AB500: strength
// at +0x18, the kept picture at +0x14C, a quarter of the size, +0x1A0 = there is none yet; a view without the effect sets it).
// With several views in a row the kept picture was that of the player before. Now everybody has his own.
static struct {
    IDirect3DTexture9* tex;
    UINT w, h;
    int none;
} g_lastPic[MAXP + 1];

static void DropKept() {
    for (auto& k : g_lastPic) {
        if (k.tex) k.tex->Release();
        k.tex = 0;
        k.none = 1;
    }
}

static void __fastcall hKept(u8* f, void* e) {
    typedef void(__fastcall * Mix_t)(u8*, void*);
    const Mix_t mix = (Mix_t)0x4AB500;
    static int own = Ini("kept", 1);
    int v = Viewer(), &none = *(int*)(f + 0x1A0);
    IDirect3DTexture9*& tex = *(IDirect3DTexture9**)(f + 0x14C);
    float s = *(float*)(f + 0x18);
    static int mixed[MAXP + 1], wrong[MAXP + 1], last;
    static DWORD at;
    if (s && !none && !own) {
        mixed[v]++;
        if (last != v) wrong[v]++;
    }
    if (!Opt(O_RED)) {
        none = 1;
        if (v) g_lastPic[v].none = 1;
        return;
    }
    if (own && v) {
        auto& k = g_lastPic[v];
        if (!s) {
            k.none = 1;
            return;
        }
        D3DSURFACE_DESC d;
        IDirect3DDevice9* dev = 0;
        if (!tex || FAILED(tex->GetLevelDesc(0, &d))) {
            mix(f, 0);
            return;
        }
        if (k.tex && (k.w != d.Width || k.h != d.Height)) {
            k.tex->Release();
            k.tex = 0;
        }
        if (!k.tex) {
            tex->GetDevice(&dev);
            HRESULT h =
                dev ? dev->CreateTexture(d.Width, d.Height, 1, D3DUSAGE_RENDERTARGET, d.Format, D3DPOOL_DEFAULT, &k.tex, 0)
                    : E_FAIL;
            if (dev) dev->Release();
            k.w = d.Width;
            k.h = d.Height;
            k.none = 1;
            Log("kept picture for the view of player %d: %ux%u, %lx", v, d.Width, d.Height, h);
            if (FAILED(h)) {
                k.tex = 0;
                none = 1;
                mix(f, 0);
                return;
            }
        }
        if (!k.none) mixed[v]++;
        IDirect3DTexture9* t = tex;
        int n = none;
        tex = k.tex;
        none = k.none;
        mix(f, 0);
        k.none = none;
        tex = t;
        none = n;
    } else {
        mix(f, 0);
        if (s) last = v;
    }
    DWORD now = GetTickCount();
    if (now - at > 1000) {
        at = now;
        int sum = 0;
        for (int i = 0; i <= MAXP; i++) sum += mixed[i];
        if (sum)
            Log("last picture mixed in: view 1-4 %d %d %d %d times (one view %d), with that of another player %d %d %d %d; strength now %.2f in view %d",
                mixed[1], mixed[2], mixed[3], mixed[4], mixed[0], wrong[1], wrong[2], wrong[3], wrong[4], s, v);
        memset(mixed, 0, sizeof mixed);
        memset(wrong, 0, sizeof wrong);
    }
}

static void KeepHook() {
    if (!PatchCall(0x4AB91A, 0x4AB500, (void*)hKept)) Log("kept picture call differs");
}
