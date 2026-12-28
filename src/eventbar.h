// The bar beside the small extra picture (a body is found, a bomb ...), drawn anew (draft approved on 28 December): black, with
// a thin light line on each side. The picture itself stays the game's: a third of the view along its right side or lower edge.
// Guide: ZHM3CameraEventCameraClass, SetViewPort; the game's own bar takes the first twentieth of that strip, ours lies on it.
static LONG g_pipSeen[MAXP + 1];

static bool PipThere() {
    u8* g = GameData();
    u8* c = g ? *(u8**)(g + 0x6974) : 0;
    return c && Readable(c, 0x698) && c[0x1BC] && !c[0x691];
}

static void PipNote(int side) {  // while his view is drawn: is it in there? (PipView, audit26.h)
    if (side >= 1 && side <= MAXP && !g_liveView) g_pipSeen[side] = PipThere() ? g_frame : -9;
}

static RECT EventStrip(int v, int W, int H) {  // where it is on the screen; empty: it is not there
    const float* p = g_pipAt;  // parts of the view, also of two that share the screen (hPipPlace)
    if (Paused() || FilmAll() || (g_n < 2 ? !PipThere() : g_frame - g_pipSeen[v] > 1)) return { 0, 0, 0, 0 };
    if (p[2] - p[0] < .02f || p[3] - p[1] < .02f || p[0] > .99f || p[1] > .99f) return { 0, 0, 0, 0 };
    const RECT r = PartOf(v, W, H);
    const float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top);
    return { r.left + (LONG)(p[0] * w), r.top + (LONG)(p[1] * h), r.left + (LONG)(min(1.0f, p[2]) * w),
             r.top + (LONG)(min(1.0f, p[3]) * h) };
}

static bool EventsSeen() {
    if (!HudNew()) return false;
    if (g_n < 2) return PipThere();
    for (int v = 1; v <= g_n; v++)
        if (g_frame - g_pipSeen[v] <= 1) return true;
    return false;
}

static void EventBar(int W, int H) {
    if (!HudNew() || (g_n > 1 && !g_two)) return;
    for (int v = 1; v <= g_n; v++) {
        const RECT s = EventStrip(v, W, H);
        if (s.right <= s.left) continue;
        const RECT r = PartOf(v, W, H);
        const float dot = (r.bottom - r.top) / 480.0f, one = max(1.0f, floorf(dot * .8f + .5f)), w = (float)(s.right - s.left),
                    h = (float)(s.bottom - s.top), x = (float)s.left, y = (float)s.top;
        const bool side = s.left > r.left + 2;  // along the right side; else along the lower edge
        const float b = ceilf(max(10 * dot * (Stacked() ? 1.5f : 1), (side ? w : h) * .05f));
        if (side) {
            OvBox(x, y, b, h, 0xFF090909);
            OvBox(x + one, y, one, h, 0xFF737373), OvBox(x + b - 2 * one, y, one, h, 0xFF9E9E9E);
        } else {
            OvBox(x, y, w, b, 0xFF090909);
            OvBox(x, y + one, w, one, 0xFF737373), OvBox(x, y + b - 2 * one, w, one, 0xFF9E9E9E);
        }
    }
}
