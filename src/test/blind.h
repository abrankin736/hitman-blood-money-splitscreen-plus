// Test runs without a picture (blind=1 in splitscreen.ini; wish of the owner, 27 December: to spare the PC). The game works out
// everything as always, every view, guard and script. Only what it orders the graphics card to draw is dropped, and nothing is
// shown. What the card used to do besides, holding the game at 60 pictures a second, is done here (blindfps=, 0: as fast as it
// goes).
#include <mmsystem.h>

static int Blind() {
    static const int on = Ini("blind", 0);
    return on;
}

static void BlindPace() {
    static const int fps = Ini("blindfps", 60);
    static LARGE_INTEGER per, next;
    if (fps < 1) return;
    LARGE_INTEGER now;
    if (!per.QuadPart) {
        QueryPerformanceFrequency(&per);
        timeBeginPeriod(1);
        QueryPerformanceCounter(&next);
    }
    next.QuadPart += per.QuadPart / fps;
    QueryPerformanceCounter(&now);
    if (now.QuadPart - next.QuadPart > per.QuadPart / 4) next = now;  // it was away for longer (loading): nothing is caught up
    while (now.QuadPart < next.QuadPart) {
        const LONGLONG ms = (next.QuadPart - now.QuadPart) * 1000 / per.QuadPart;
        Sleep(ms > 1 ? (DWORD)ms - 1 : ms > 0 ? 1 : 0);
        QueryPerformanceCounter(&now);
    }
}

static HRESULT STDMETHODCALLTYPE bPrimitive(IDirect3DDevice9*, D3DPRIMITIVETYPE, UINT, UINT) { return D3D_OK; }

static HRESULT STDMETHODCALLTYPE bIndexed(IDirect3DDevice9*, D3DPRIMITIVETYPE, INT, UINT, UINT, UINT, UINT) { return D3D_OK; }

static HRESULT STDMETHODCALLTYPE bPrimitiveUP(IDirect3DDevice9*, D3DPRIMITIVETYPE, UINT, const void*, UINT) { return D3D_OK; }

static HRESULT STDMETHODCALLTYPE bIndexedUP(IDirect3DDevice9*, D3DPRIMITIVETYPE, UINT, UINT, UINT, const void*, D3DFORMAT,
                                            const void*, UINT) {
    return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE bClear(IDirect3DDevice9*, DWORD, const D3DRECT*, DWORD, D3DCOLOR, float, DWORD) {
    return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE bStretch(IDirect3DDevice9*, IDirect3DSurface9*, const RECT*, IDirect3DSurface9*, const RECT*,
                                          D3DTEXTUREFILTERTYPE) {
    return D3D_OK;
}

static HRESULT STDMETHODCALLTYPE bFill(IDirect3DDevice9*, IDirect3DSurface9*, const RECT*, D3DCOLOR) { return D3D_OK; }

static void BlindHook(void** vt) {  // places in IDirect3DDevice9
    PatchSlot(&vt[34], (void*)bStretch), PatchSlot(&vt[35], (void*)bFill), PatchSlot(&vt[43], (void*)bClear);
    PatchSlot(&vt[81], (void*)bPrimitive), PatchSlot(&vt[82], (void*)bIndexed), PatchSlot(&vt[83], (void*)bPrimitiveUP);
    PatchSlot(&vt[84], (void*)bIndexedUP);
    Log("no picture: what is drawn is dropped");
}
