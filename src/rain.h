// Rain (and everything else that falls from a "particle box") was only to be seen in one view (report 89). Guide:
// engine/geomsbase/zparticlebox.cpp, ZParticleBox::GetUnusedSpriteArrayBox: a box has four lists of drops per frame (this +0x14
// how many are taken, +0x18 in which frame, +0xCC the lists, 0xA4 each). The first view takes them all, the others got none. PC:
// 0x4F0BC0 (slot 0xE0 of the box, table 0x76B6FC) and 0x4F1330 (of the grid of boxes, 0x76B51C, its box: +0x44).
// Now every view counts anew. The picture is drawn later than the views are prepared, so each list, with its planes (+0x14, 0x64
// bytes, in the grid), is handed on as a copy. rainall=0: as before.
typedef bool(__fastcall* Rain_t)(u8*, void*, void*, void*);
static Rain_t oRain[2];

static bool RainView(u8* t, u8* box, int kind, void* buf, void* cam) {
    static struct {
        u8* box;
        LONG frame;
        int pass;
    } last[32];

    static int on = Ini("rainall", 1), at;
    if (!on || g_n < 2 || !box || !Readable(box, 0x20)) return oRain[kind](t, 0, buf, cam);
    auto* l = last;
    while (l < last + 32 && l->box != box) l++;
    if (l == last + 32) l = &last[at++ % 32], *l = { box, 0, -1 };
    if (l->frame != g_frame || l->pass != g_pass) {
        *l = { box, g_frame, g_pass };
        --*(u32*)(box + 0x18);  // "that was another frame"
        static int said;
        if (said++ < 8) Log("rain: box %p in view %d", box, g_pass);
    }
    g_rain = true;
    bool r = oRain[kind](t, 0, buf, cam);
    g_rain = false;
    return r;
}

static bool __fastcall hRainBox(u8* t, void* e, void* buf, void* cam) { return RainView(t, t, 0, buf, cam); }

static bool __fastcall hRainGrid(u8* t, void* e, void* buf, void* cam) {
    return RainView(t, GeomOf(*(u32*)(t + 0x44)), 1, buf, cam);
}

static void RainHook() {
    void **box = (void**)(0x76B6FC + 0xE0), **grid = (void**)(0x76B51C + 0xE0);
    if ((u32)*box != 0x4F0BC0 || (u32)*grid != 0x4F1330) {
        Log("rain: the program looks different");
        return;
    }
    oRain[0] = (Rain_t)PatchSlot(box, hRainBox);
    oRain[1] = (Rain_t)PatchSlot(grid, hRainGrid);
}
