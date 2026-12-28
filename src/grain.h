// The view of a security camera. The game lays 64 dots of coloured noise over it, one for each dot of the screen: on a large one
// they are too fine to be seen, and the same 64 dots stand side by side (guide: ZOSD::UpdateSecOverlay). Ours has the same
// colours and is as strong, but 1024 dots wide, and as coarse as on a view 600 dots high. The game lays its picture out by the
// width and height it has noted for it, so those are ours while it does that (option "New display and menus").
static bool HudNew();  // brief.h
static bool Detour(u32 at, const u8* want, int n, void* to, void** old);  // patch.h

static const int GRAIN = 1024;
static IDirect3DTexture9* g_grain;

// the game's: one, turned over
static bool GrainOf(u32 sum) { return sum == 0xEB813C61 || sum == 0xF733B839 || sum == 0xAF93BE1C; }

static IDirect3DTexture9* GrainTex(IDirect3DTexture9* like) {
    static IDirect3DDevice9* made;
    IDirect3DDevice9* dev = 0;
    like->GetDevice(&dev);
    if (!dev) return 0;
    dev->Release();
    if (made == dev) return g_grain;
    static const float MEAN[3] = { 68.9f, 157.7f, 110.5f }, DEV = 7.75f;  // red, green, blue of the game's
    std::vector<Pixels> all(1);
    Pixels& p = all[0];
    p.w = p.h = GRAIN;
    p.at.resize(GRAIN * GRAIN);
    u32 dice = 47;
    for (u32& to : p.at) {
        float n = -6;  // twelve dice make a bell curve
        for (int j = 0; j < 12; j++) dice = dice * 1664525u + 1013904223u, n += (dice >> 16) / 65536.0f;
        u32 c = 0xFF;
        // the card smooths between the dots, which takes a third of the strength
        for (float m : MEAN) c = c << 8 | (u32)max(0.0f, min(255.0f, m + n * 1.5f * DEV + .5f));
        to = c;
    }
    made = dev, g_grain = DotsTex(dev, all);
    Log("display: noise of the security camera %s", g_grain ? "made" : "NOT made");
    return g_grain;
}

typedef void(__fastcall* Camera_t)(u8*, void*, void*);
static Camera_t oCamera;

static void __fastcall hCamera(u8* osd, void* e, void* to) {
    float* const box = (float*)(osd + 0x8E0);  // left, top, right, bottom
    static int test = Ini("camview", 0);  // test: the whole picture is a security camera's
    if (test && g_mission) {
        const int* s = (int*)(*(u8**)0x81F820 + 0x84);
        box[0] = box[1] = 0, box[2] = (float)s[0], box[3] = (float)s[1];
    }
    int* const size = *(int**)(osd + 0x2DC) ? (int*)(*(u8**)(osd + 0x2DC) + 0x88) : 0;
    if (!size || box[0] == -1 || !HudNew() || !g_grain) return oCamera(osd, e, to);
    const int was[2] = { size[0], size[1] };
    size[0] = size[1] = (int)(GRAIN * max(1.0f, (box[3] - box[1]) / 600));
    oCamera(osd, e, to);
    memcpy(size, was, sizeof was);
}

static void GrainHook() {
    static const u8 is[] = { 0x83, 0xEC, 0x3C, 0x56, 0x8B, 0xF1 };
    if (!Detour(0x65FE90, is, sizeof is, (void*)hCamera, (void**)&oCamera))
        Log("display: the security camera keeps the game's noise");
}
