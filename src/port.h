// A trial: a model from the player's own copy of Hitman 2: Silent Assassin in place of one of this game's (wish of 29 December).
// Nothing of the other game is in our files: out\ported\katana.bin is made on the player's own PC from what is installed there.
// Pieces: table 0x8C2E08 (mesh.h), filled by 0x469200 while a level loads. An object: 0x00070100, +0x14 number of parts, +0x18
// the piece with their numbers, +0x20 the box. A part: +0x28 -> a piece with one number -> { points, piece of points, a hint for
// drawing, piece of corners }. A point has 40 bytes: place, normal (blue first), colour, place in the picture, the picture's two
// directions, 0. Corners: 1, how many, the numbers. The katana takes the place of the sword cane, known by its box.
// port=1: on. porttex=936: number of the cane's picture (M11; the next is its relief, the one after that its shine).
struct PortHead {
    char mark[4];
    u32 points, corners, pointBytes, cornerBytes, side;
    float was[6], box[6];
};

static u8* g_portFile;
static u32 g_portPart[4];
static u32* g_portList;
static IDirect3DTexture9* g_portTex[3];
static IDirect3DBaseTexture9* g_portOf[3];
static LONG g_portFrame = -1;
static bool g_portIn;

static bool PortOn() {
    static bool on = Ini("port", 0) != 0;
    return on;
}

static bool PortLoad() {
    if (g_portFile) return true;
    char p[MAX_PATH];
    sprintf_s(p, "%s\\ported\\katana.bin", g_dir);
    FILE* f = 0;
    if (fopen_s(&f, p, "rb") || !f) return false;
    fseek(f, 0, SEEK_END);
    const u32 n = (u32)ftell(f);
    fseek(f, 0, SEEK_SET);
    u8* b = (u8*)VirtualAlloc(0, n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    const bool all = b && fread(b, 1, n, f) == n;
    fclose(f);
    const PortHead* h = (PortHead*)b;
    if (!all || n < sizeof *h || memcmp(h->mark, "PORT", 4) || h->pointBytes != h->points * 40 ||
        n != sizeof *h + h->pointBytes + h->cornerBytes + 2 * h->side * h->side * 4) {
        if (b) VirtualFree(b, 0, MEM_RELEASE);
        return false;
    }
    g_portFile = b;
    return true;
}

// a level's pieces are in the table: the cane's points and corners become the katana's
static void PortPieces() {
    g_portIn = false;
    if (!PortLoad()) {
        Log("port: no file");
        return;
    }
    const PortHead* h = (PortHead*)g_portFile;
    u8** at = (u8**)0x8C2E08;
    const u32 top = min(*(u32*)0x8EAE0C, 0xA000u);
    int found = 0;
    for (u32 k = 1; k < top; k++) {
        u32* o = (u32*)at[k];
        if (!o || o[0] != 0x00070100 || o[5] != 1 || !o[6] || o[6] >= top) continue;
        bool same = true;
        for (int j = 0; j < 6; j++) same &= fabsf(((float*)o)[8 + j] - h->was[j]) < .001f;
        if (!same) continue;
        const u32 part = *(u32*)at[o[6]], one = part && part < top ? *(u32*)(at[part] + 0x28) : 0;
        const u32 list = one && one < top ? *(u32*)at[one] : 0;
        if (!list || list >= top) continue;
        u32* l = (u32*)at[list];
        Log("port: object %lx, part %lx, %lu points in %lx, hint %lu, corners in %lx", k, part, l[0], l[1], l[2], l[3]);
        at[l[1]] = g_portFile + sizeof *h;
        at[l[3]] = g_portFile + sizeof *h + h->pointBytes;
        l[0] = h->points;
        memcpy(o + 8, h->box, sizeof h->box);
        found++;
    }
    g_portIn = found > 0;
    Log("port: katana put in %d times", found);
}

typedef void(__fastcall* Pieces_t)(void*, void*, u8*, u32);
static Pieces_t oPieces;

static void __fastcall hPieces(void* t, void* e, u8* file, u32 n) {
    oPieces(t, e, file, n);
    if (PortOn()) PortPieces();
}

static IDirect3DTexture9* PortPicture(IDirect3DDevice9* dev, const u8* from, u32 side) {
    IDirect3DTexture9* t = 0;
    if (FAILED(dev->CreateTexture(side, side, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t, 0))) return 0;
    std::vector<u8> a(from, from + side * side * 4), b;
    for (u32 level = 0, s = side; level < t->GetLevelCount(); level++, s = max(1u, s / 2)) {
        D3DLOCKED_RECT q;
        if (FAILED(t->LockRect(level, &q, 0, 0))) break;
        for (u32 y = 0; y < s; y++) memcpy((u8*)q.pBits + y * q.Pitch, &a[y * s * 4], s * 4);
        t->UnlockRect(level);
        const u32 d = s / 2;
        if (!d) break;
        b.resize(d * d * 4);
        for (u32 y = 0; y < d; y++)
            for (u32 x = 0; x < d; x++)
                for (u32 c = 0; c < 4; c++) {
                    const u8* p = &a[(y * 2 * s + x * 2) * 4 + c];
                    b[(y * d + x) * 4 + c] = (u8)((p[0] + p[4] + p[s * 4] + p[s * 4 + 4] + 2) / 4);
                }
        a.swap(b);
    }
    return t;
}

// the picture the game sets: the katana's own if it is the cane's
static IDirect3DBaseTexture9* PortTex(IDirect3DBaseTexture9* tex) {
    if (!g_portIn || !tex) return tex;
    if (g_portFrame != g_frame) {
        g_portFrame = g_frame;
        static const u32 first = (u32)Ini("porttex", 936);
        void* texts = *(void**)(*(u8**)0x8ABA30 + 0x14);
        for (u32 k = 0; k < 3; k++) {
            u8* t = (*(u8 * (__fastcall***)(void*, void*, u32, u32)) texts)[1](texts, 0, first + k, 0);
            g_portOf[k] = t ? *(IDirect3DBaseTexture9**)(t + 0x2C) : 0;
        }
    }
    for (int k = 0; k < 3; k++) {
        if (tex != g_portOf[k]) continue;
        if (!g_portTex[k]) {
            const PortHead* h = (PortHead*)g_portFile;
            const u32 one = h->side * h->side * 4;
            const u8* p = g_portFile + sizeof *h + h->pointBytes + h->cornerBytes;
            IDirect3DDevice9* dev = 0;
            if (k != 1 && SUCCEEDED(tex->GetDevice(&dev))) {  // the relief stays the cane's for now
                g_portTex[k] = PortPicture(dev, k ? p + one : p, h->side);
                dev->Release();
                Log("port: picture %d %s", k, g_portTex[k] ? "made" : "failed");
            }
        }
        return g_portTex[k] ? g_portTex[k] : tex;
    }
    return tex;
}

static void PortHook() {
    if (!PortOn()) return;
    static const u8 fill[] = { 0x53, 0x55, 0x56, 0x8B, 0xF1 };
    Log("port: %s", Detour(0x469200, fill, 5, (void*)hPieces, (void**)&oPieces) ? "ready" : "code differs");
}
