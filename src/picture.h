// Brightness, contrast, saturation and sharpness (wish of the owner, 30 December, report 192): the same for all players.
// The game has nothing for it on the PC, its filter only mixes the colours a mission asks for. So the finished view is drawn over
// itself once more through a small program of our own (picture.hlsl), right after the game's filter and before the display.
// Everything at its original value: nothing is done at all.
static IDirect3DTexture9* g_picCopy;
static IDirect3DPixelShader9* g_picProg;
static IDirect3DDevice9* g_picDev;
static u32 g_picW, g_picH;
static bool g_picBad;

static void PictureDrop() {  // before the device is reset
    if (g_picCopy) g_picCopy->Release(), g_picCopy = 0;
    if (g_picProg) g_picProg->Release(), g_picProg = 0;
    g_picDev = 0;
}

static bool PictureMake(IDirect3DDevice9* d, const D3DSURFACE_DESC& s) {
    static const DWORD PROG[] = {
#include "picture.inc"
    };

    if (g_picDev == d && g_picW == s.Width && g_picH == s.Height) return true;
    PictureDrop();
    HRESULT h = d->CreateTexture(s.Width, s.Height, 1, D3DUSAGE_RENDERTARGET, s.Format, D3DPOOL_DEFAULT, &g_picCopy, 0);
    if (SUCCEEDED(h)) h = d->CreatePixelShader(PROG, &g_picProg);
    Log("picture controls: %ux%u format %d, %lx", s.Width, s.Height, s.Format, h);
    if (FAILED(h)) {
        PictureDrop();
        g_picBad = true;  // not tried again in every view
        return false;
    }
    g_picDev = d, g_picW = s.Width, g_picH = s.Height;
    return true;
}

static void PictureDraw() {  // effects.h, once for every view
    static const float SHARP[] = { 0, .5f, 1, 1.75f };
    const int bright = OptNum(O_BRIGHT), contrast = OptNum(O_CONTRAST), colour = OptNum(O_COLOUR),
              sharp = max(0, min(3, OptNum(O_SHARPER)));
    if (g_picBad || (bright == 100 && contrast == 100 && colour == 100 && !sharp) || bright < 1) return;
    IDirect3DDevice9* const d = Device();
    IDirect3DSurface9 *rt = 0, *to = 0;
    if (!d || FAILED(d->GetRenderTarget(0, &rt)) || !rt) return;
    D3DSURFACE_DESC s;
    rt->GetDesc(&s);
    if (PictureMake(d, s) && SUCCEEDED(g_picCopy->GetSurfaceLevel(0, &to))) {
        const HRESULT h = d->StretchRect(rt, 0, to, 0, D3DTEXF_NONE);
        to->Release();
        static HRESULT said = 1;
        if (h != said) said = h, Log("picture controls: %d %d %d %d, copy %lx", bright, contrast, colour, sharp, h);
        if (SUCCEEDED(h) && OvBegin(d, false)) {
            const D3DVIEWPORT9 all = { 0, 0, s.Width, s.Height, 0, 1 };
            // three and four views are made half as large afterwards
            const float far1 = g_views > 2 ? 2.0f : 1.0f;
            const float c[2][4] = { { far1 / s.Width, far1 / s.Height, SHARP[sharp], 0 },
                                    { 100.0f / bright, contrast / 100.0f, colour / 100.0f, 0 } };
            d->SetViewport(&all);
            d->SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
            d->SetRenderState(D3DRS_COLORWRITEENABLE, 7);
            d->SetPixelShader(g_picProg);
            d->SetPixelShaderConstantF(0, c[0], 2);
            OvTex(g_picCopy);
            OvQuad(0, 0, (float)s.Width, (float)s.Height, 0, 0, 1, 1, 0xFFFFFFFF);
            OvEnd();
        }
    }
    rt->Release();
}
