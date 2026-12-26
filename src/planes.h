// What lies inside the picture, per view.

// What lies inside the picture is found with six planes kept in the camera (guide: ZCAMERA::SetCam6ClipPlanes; PC 0x4E3830, table
// entry 0x234), worked out from its viewing angle and the shape of its picture. The game does that once a frame (0x4B16BD),
// before anything is drawn: for player 1.
// Reported: "weird culling" in first person (a wider angle than his: walls and ceilings missing along the edges, white behind),
// and in Flatline "the ceiling goes white whenever another player is in the cutscene" (black bars make a flat picture: the others
// lost what is above and below it).
// So the planes are worked out again for every view. viewplanes=0: the old fault back.
typedef void(__fastcall* Planes_t)(u8*, void*, float, float, float, int, int, float);
static Planes_t oPlanes;
static int g_planeW, g_planeH;
static float g_planeP;

static void __fastcall hPlanes(u8* c, void* e, float fov, float nr, float fr, int w, int h, float px) {
    oPlanes(c, e, fov, nr, fr, w, h, px);
    u8* solo = SoloCam();
    if (solo ? c == *(u8**)(solo + 0x24) : g_cam && c == CamGeom()) {
        g_planeW = w;
        g_planeH = h;
        g_planeP = px;
    }
}

static void Planes(u8* c) {
    static int on = Ini("viewplanes", 1);
    if (on && oPlanes && g_planeW && c)
        ((Planes_t)0x4E3830)(c, 0, *(float*)(c + 0x40), *(float*)(c + 0x4C), *(float*)(c + 0x50), g_planeW, g_planeH, g_planeP);
}

static void ViewPlanes() {
    if (!g_cam) return;
    Planes(CamGeom());
    u8* c = ScopeCam();
    if (c && *(u32*)(c + 0x2C) & 0x20) Planes(c);
    if (g_shot)
        Log("  planes in view %d: angle %.3f, shape %.3f", g_side, *(float*)(CamGeom() + 0x40), *(float*)(CamGeom() + 0x174));
}
