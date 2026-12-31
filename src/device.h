// The graphics device: hooks, one surface for each view.

// ---- device hooks (the game recreates its device, so they are re-applied whenever the slot is not ours) ----
typedef HRESULT(STDMETHODCALLTYPE* Present_t)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
typedef HRESULT(STDMETHODCALLTYPE* Reset_t)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
typedef HRESULT(STDMETHODCALLTYPE* Shape_t)(IDirect3DDevice9*, D3DPRIMITIVETYPE, INT, UINT, UINT, UINT, UINT);
static Shape_t oShape;
static HRESULT STDMETHODCALLTYPE hShape(IDirect3DDevice9*, D3DPRIMITIVETYPE, INT, UINT, UINT, UINT, UINT);  // scopes.h
// the game has four player slots, so four is the most
static Present_t oPresent;
static Reset_t oReset;
static bool g_shot;
static const int MAXP = 4;
static IDirect3DSurface9* g_view[MAXP];
static int g_viewN;
static IDirect3DDevice9* g_viewDev;
static void DropKept();

static void DropViews() {
    DropKept();
    for (auto& v : g_view)
        if (v) {
            v->Release();
            v = 0;
        }
    g_viewDev = 0;
}

#include "test/blind.h"

static HRESULT STDMETHODCALLTYPE hPresent(IDirect3DDevice9* d, const RECT* a, const RECT* b, HWND w, const RGNDATA* r) {
    if (g_shot) {
        IDirect3DSurface9* bb = 0;
        if (SUCCEEDED(d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb))) {
            if (!g_saved) SaveSurf(bb, "present");
            bb->Release();
        }
        g_saved = g_shot = false;
        g_shotNo++;
    }
    if (Blind()) return BlindPace(), D3D_OK;
    return oPresent(d, a, b, w, r);
}

typedef HRESULT(STDMETHODCALLTYPE* ScPresent_t)(IDirect3DSwapChain9*, const RECT*, const RECT*, HWND, const RGNDATA*, DWORD);
static ScPresent_t oScPresent;

static HRESULT STDMETHODCALLTYPE hScPresent(IDirect3DSwapChain9* c, const RECT* a, const RECT* b, HWND w, const RGNDATA* r,
                                            DWORD f) {
    static bool once;
    if (!once) {
        once = true;
        Log("first swap chain present");
    }
    if (g_shot) {
        IDirect3DSurface9* bb = 0;
        if (SUCCEEDED(c->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &bb))) {
            if (!g_saved) SaveSurf(bb, "present");
            bb->Release();
        }
        g_saved = g_shot = false;
        g_shotNo++;
    }
    if (Blind()) return BlindPace(), D3D_OK;
    return oScPresent(c, a, b, w, r, f);
}

static void OvDrop(), NightDrop(), CornerDrop(), SideDrop(), PictureDrop(), PortDrop();

static void DeviceDrop() {  // all that belongs to the device, before it is reset or when there is another
    DropViews();
    OvDrop();
    NightDrop();
    CornerDrop();
    PortDrop();
    SideDrop();
    PictureDrop();
}

static HRESULT STDMETHODCALLTYPE hReset(IDirect3DDevice9* d, D3DPRESENT_PARAMETERS* p) {
    DeviceDrop();
    HRESULT h = oReset(d, p);
    Log("device reset: %lx", h);
    return h;
}

// Test runs only (ini background=1): the game stops drawing when its window loses the focus, so it is not told.
static WNDPROC oWnd;
static HWND g_wnd;

static LRESULT CALLBACK hWnd(HWND w, UINT m, WPARAM a, LPARAM b) {
    if ((m == WM_ACTIVATE && LOWORD(a) == WA_INACTIVE) || (m == WM_ACTIVATEAPP && !a) || m == WM_KILLFOCUS) {
        Log("focus lost, game not told (%x)", m);
        return 0;
    }
    return CallWindowProcA(oWnd, w, m, a, b);
}

// portrait.h: 47 alone on the page with the colours. Set while that picture is drawn: everything is emptied to this colour, and
// only what comes from hSuitParts is drawn
static void* g_portCam;
static bool g_portPart;
static int g_portDrew;  // parts of him
typedef HRESULT(__stdcall* Clear_t)(IDirect3DDevice9*, DWORD, const D3DRECT*, DWORD, D3DCOLOR, float, DWORD);
static Clear_t oClear;

static HRESULT __stdcall hClear(IDirect3DDevice9* d, DWORD n, const D3DRECT* r, DWORD what, D3DCOLOR c, float z, DWORD st) {
    return oClear(d, n, r, what, g_portCam ? 0xFF242322 : c, z, st);
}

static void HookDevice(IDirect3DDevice9* d) {
    void** vt = *(void***)d;
    if (vt[17] == hPresent) return;
    D3DDEVICE_CREATION_PARAMETERS cp;
    if (Ini("background", 0) && SUCCEEDED(d->GetCreationParameters(&cp)) && cp.hFocusWindow && cp.hFocusWindow != g_wnd) {
        g_wnd = cp.hFocusWindow;
        oWnd = (WNDPROC)SetWindowLongA(g_wnd, GWL_WNDPROC, (LONG)hWnd);
        Log("window %p keeps running in the background", g_wnd);
    }
    oPresent = (Present_t)PatchSlot(&vt[17], hPresent);
    oReset = (Reset_t)PatchSlot(&vt[16], hReset);
    if (vt[82] != hShape) oShape = (Shape_t)PatchSlot(&vt[82], hShape);  // DrawIndexedPrimitive
    if (vt[43] != hClear) oClear = (Clear_t)PatchSlot(&vt[43], hClear);
    if (Blind()) BlindHook(vt);
    Log("hooked device %p", d);
    static IDirect3DDevice9* last;
    if (last && last != d) DeviceDrop();
    last = d;
    IDirect3DSwapChain9* c = 0;
    if (SUCCEEDED(d->GetSwapChain(0, &c)) && c) {
        void** cv = *(void***)c;
        if (cv[3] != hScPresent) {
            oScPresent = (ScPresent_t)PatchSlot(&cv[3], hScPresent);
            Log("hooked swap chain %p", c);
        }
        c->Release();
    }
}

static bool MakeViews(IDirect3DDevice9* d, const D3DSURFACE_DESC& s, int n) {
    if (g_viewDev == d && g_viewN == n) return true;
    DropViews();
    for (int i = 0; i < n; i++) {
        HRESULT h = d->CreateRenderTarget(s.Width, s.Height, s.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &g_view[i], 0);
        if (FAILED(h)) {
            Log("CreateRenderTarget failed %lx", h);
            DropViews();
            return false;
        }
    }
    g_viewDev = d;
    g_viewN = n;
    Log("%d view surfaces %ux%u format %d, target multisample %d", n, s.Width, s.Height, s.Format, s.MultiSampleType);
    return true;
}

// Whoever draws from memory of his own (DrawPrimitiveUP) in the middle of the game's drawing: that takes the game's buffer away,
// and a state block brings it back without the place in it (DXVK: SetStreamSourceWithoutOffset). The game's next drawing then
// came from the beginning of the buffer: stripes over the scope for one picture (report 239, run ns3). Made before, it puts the
// place back at its end; so the state block has to be applied while it is still there.
struct StreamKeep {
    IDirect3DDevice9* d;
    IDirect3DVertexBuffer9* v;
    UINT off, stride;

    explicit StreamKeep(IDirect3DDevice9* dev) : d(dev), v(0), off(0), stride(0) {
        if (FAILED(d->GetStreamSource(0, &v, &off, &stride))) v = 0;
    }

    ~StreamKeep() {
        if (!v) return;
        d->SetStreamSource(0, v, off, stride);
        v->Release();
    }
};
