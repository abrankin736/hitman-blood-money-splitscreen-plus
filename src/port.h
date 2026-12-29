// The katana of Hitman 2: Silent Assassin as a weapon of its own (wish of 29 December; ini port=1, off at first).
// Nothing of the other game is in our files: out\ported\katana.bin is made on the player's own PC from what is installed there.
// The weapon: every mission but M10 knows the blood-stained tools that take the place of a clean one after a blow. Of one whose
// clean one is not in the mission the pattern becomes the sword cane's: number (+0x160), hands (+0x4C), size (+0x50), sound
// (+0xA4), force (+0xD4). So 47 holds and swings it as the original's sword cane, or as a knife where the cane's movements are
// not there. The model: table 0x8C2E08 (mesh.h), filled by 0x469200 while a level loads. An object: 0x00070100, +0x14 number of
// parts, +0x18 the piece with their numbers, +0x20 the box. A part: +0x28 -> a piece with one number -> { points, piece of
// points, a hint for drawing, piece of corners }. A point has 40 bytes: place, normal (blue first), colour, place in the
// picture, the picture's two directions, 0. Corners: 1, how many, the numbers. The tool's own part of blood, which nothing else
// uses, becomes the katana, with
// the material of the hammer (three pictures like the cane's); its pictures are set only for this one drawing.
struct PortHead {
    char mark[4];
    u32 points, corners, pointBytes, cornerBytes, side;
    float was[6], box[6];
};

static u8* g_portFile;
static IDirect3DTexture9* g_portTex[3];
static bool g_portIn;

// the tool that is changed in each mission, and the number of the first of the hammer's pictures there
static const struct PortTool {
    const char* scene;
    int kind, picture;
} PORT_TOOLS[] = { { "M00\\", 318, 445 }, { "M01\\", 314, 449 },  { "M02\\", 316, 936 }, { "M03\\", 318, 860 },
                   { "M04\\", 316, 751 }, { "M05\\", 316, 1068 }, { "M06\\", 316, 943 }, { "M08\\", 316, 856 },
                   { "M11\\", 316, 932 }, { "M12\\", 316, 980 },  { "M13\\", 318, 436 } };

// The movements are part of each mission's file. The sword's blow is only in three of them; the knife's stabs in all but M09, M10
static bool PortSword() { return SceneIs("M00\\") || SceneIs("M02\\") || SceneIs("M11\\"); }

static const PortTool* PortHere() {
    for (auto& t : PORT_TOOLS)
        if (SceneIs(t.scene)) return &t;
    return 0;
}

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

// the model of a blood-stained tool: known by its box, and by a part more than the clean one has: the blood, always the last
static bool PortStained(const u32* o, int kind) {
    static const struct {
        int kind;
        float low[3];
    } BOXES[] = { { 314, { 0.3f, -5.6f, -9.8f } }, { 316, { 3.4f, -9.2f, -1.7f } }, { 318, { -4.8f, -22.5f, -3.6f } } };

    if (!o || o[0] != 0x00070100 || o[5] != (kind == 318 ? 3u : 2u) || !o[6]) return false;
    for (auto& b : BOXES) {
        if (b.kind != kind) continue;
        for (int j = 0; j < 3; j++)
            if (fabsf(((float*)o)[8 + j] - b.low[j]) > .06f) return false;
        return true;
    }
    return false;
}

// While a level loads, the models of all things that neither lie there nor are 47's are noted (0x45C9C0: "WeaponHashes",
// "NoHitmanBigWeaponsPurge"; list 0x8C2A08, how many 0x8EAE14) and thrown out here. The two we need are taken off the list.
typedef u32(__fastcall* Purge_t)(void*, void*, u8*, u32);  // how long the file is afterwards
static Purge_t oPurge;

static u32 __fastcall hPurge(void* t, void* e, u8* file, u32 n) {
    const PortTool* tool = PortOn() ? PortHere() : 0;
    u32 *const list = (u32*)0x8C2A08, &many = *(u32*)0x8EAE14, left = 0;
    for (u32 k = 0; tool && file && many <= 0x100 && k < many; k++) {
        const u32* row = (u32*)(file + *(u32*)file) + list[k] * 4;  // place, length, uses, 0
        const u32* o = list[k] < *(u32*)(file + 4) && row[1] == 64 ? (u32*)(file + row[0]) : 0;
        if (PortStained(o, tool->kind) || PortStained(o, 316))
            Log("port: model %lu stays", list[k]);
        else
            list[left++] = list[k];
    }
    if (tool && file && many <= 0x100) many = left;
    // Without its model a gun handed out in the mission cannot be seen: gun roulette (report 151), drawn loadouts, guards of the
    // randomiser. All of them together are small, so they always stay.
    static const int keep = Ini("allmodels", 1);
    if (keep && !tool && many) {
        Log("models: all %lu that this mission does not need by itself stay", many);
        many = 0;
    }
    return oPurge(t, e, file, n);
}

// a level's pieces are in the table: the tool's part of blood becomes the katana, the tool's other parts are left out
static void PortPieces() {
    g_portIn = false;
    const PortTool* tool = PortHere();
    if (!tool || !PortLoad()) {
        Log("port: %s", tool ? "no file" : "not in this level");
        return;
    }
    const PortHead* h = (PortHead*)g_portFile;
    u8** at = (u8**)0x8C2E08;
    const u32 top = min(*(u32*)0x8EAE0C, 0xA000u);
    auto stained = [&](int kind) -> u32* {
        for (u32 k = 1; k < top; k++)
            if (PortStained((u32*)at[k], kind)) return (u32*)at[k];
        return 0;
    };
    u32 *o = stained(tool->kind), *hammer = stained(316);
    u32* parts = o ? (u32*)at[o[6]] : 0;
    const u32 blood = parts ? parts[o[5] - 1] : 0, look = hammer ? *(u32*)at[hammer[6]] : 0;
    const u32 one = blood && blood < top ? *(u32*)(at[blood] + 0x28) : 0, list = one && one < top ? *(u32*)at[one] : 0;
    if (!list || list >= top || !look || look >= top) {
        Log("port: tool %d not found (%p, %p)", tool->kind, o, hammer);
        return;
    }
    u32* l = (u32*)at[list];
    Log("port: tool %d, part %lx, %lu points in %lx, hint %lu, corners in %lx", tool->kind, blood, l[0], l[1], l[2], l[3]);
    if (l[0] != h->points) memcpy(at[blood], at[look], 0x28);  // up to the points everything as the hammer's
    parts[0] = blood, o[5] = 1;
    at[l[1]] = g_portFile + sizeof *h;
    at[l[3]] = g_portFile + sizeof *h + h->pointBytes;
    l[0] = h->points;
    memcpy(o + 8, h->box, sizeof h->box);
    g_portIn = true;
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

// the katana is drawn (known by its numbers of points and faces): the hammer's pictures make way for its own
static bool PortShape(IDirect3DDevice9* dev, UINT nv, UINT nt, IDirect3DBaseTexture9** was) {
    const PortHead* h = (PortHead*)g_portFile;
    if (!g_portIn || nv != h->points || nt * 6 + 4 > h->cornerBytes ||
        *(unsigned short*)(g_portFile + sizeof *h + h->pointBytes + 2) != nt * 3)
        return false;
    const PortTool* tool = PortHere();
    if (!tool) return false;
    void* texts = *(void**)(*(u8**)0x8ABA30 + 0x14);
    bool any = false;
    for (u32 k = 0; k < 3; k += 2) {  // the relief stays the hammer's
        u8* t = (*(u8 * (__fastcall***)(void*, void*, u32, u32)) texts)[1](texts, 0, tool->picture + k, 0);
        IDirect3DBaseTexture9* of = t ? *(IDirect3DBaseTexture9**)(t + 0x2C) : 0;
        if (!of) continue;
        for (u32 s = 0; s < 8; s++) {
            IDirect3DBaseTexture9* now = 0;
            if (FAILED(dev->GetTexture(s, &now)) || !now) continue;
            now->Release();
            if (now != of) continue;
            if (!g_portTex[k]) {
                const u8* p = g_portFile + sizeof *h + h->pointBytes + h->cornerBytes;
                g_portTex[k] = PortPicture(dev, k ? p + h->side * h->side * 4 : p, h->side);
                Log("port: picture %lu %s", k, g_portTex[k] ? "made" : "failed");
            }
            if (g_portTex[k]) was[s] = now, dev->SetTexture(s, g_portTex[k]), any = true;
        }
    }
    return any;
}

static float GameSeconds();
static int TypeOf(void* item);  // inv.h
static u8* TemplateOf(int type);  // wackyhits.h

// once in every mission: the pattern, and a katana for everybody
static void PortTurn() {
    static LONG done;
    if (!PortOn() || !g_portIn || done == g_changes || g_n < 1 || GameSeconds() < 1) return;
    done = g_changes;
    u8* t = TemplateOf(PortHere()->kind);
    if (!t || *(int*)(t + 0x160) != PortHere()->kind) {
        Log("port: no pattern of tool %d", PortHere()->kind);
        return;
    }
    const bool sword = PortSword();  // the cane (48), else the knife of Hitman 2 whose number nothing uses (60)
    *(int*)(t + 0x160) = sword ? 48 : 60, *(int*)(t + 0x4C) = 1, *(int*)(t + 0x50) = 1;
    *(int*)(t + 0xA4) = sword ? 0xD : 8, *(float*)(t + 0xD4) = sword ? 20.0f : 4.0f;
    for (int i = 1; i <= g_n; i++) {
        void* inv = InventoryOf(i);
        AsPlayer(i, [&] {  // the game's own way to put a thing of this name among what he carries
            if (inv && !Carried(i, sword ? 48 : 60))  // after loading a save he may have it already
                ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, ItemName(PortHere()->kind));
        });
        Log("port: player %d has the katana: %s", i, Carried(i, sword ? 48 : 60) ? "yes" : "no");
    }
}

// its name (menu.h, every text the game asks for): the changed tool's, and the cane's where there is no cane
static const char* PortName(const char* where, const char* name) {
    if (!g_portIn) return 0;
    const PortTool* tool = PortHere();
    if (!tool) return 0;
    const char* of = tool->kind == 314   ? "CC_FireExtinguisher_Used_01/"
                     : tool->kind == 318 ? "CC_PickAxe_Used_01/"
                                         : "CC_Hammer_Used_01/";
    const char* kind = PortSword() ? "CC_Sword_Cane_01/" : "CloseCombatKnife/";
    // Asked for as "AllLevels/Items/CC_.../Shortname", and for "Pick up ..." in two parts
    char all[256];
    if (_snprintf_s(all, sizeof all, _TRUNCATE, "%s/%s", where ? where : "", name ? name : "") < 0) return 0;
    if (!strstr(all, of) && (SceneIs("M11\\") || !strstr(all, kind))) return 0;
    return strstr(all, "Shortname") || strstr(all, "Longname") ? "Katana" : 0;
}

static void PortHook() {
    static const u8 purge[] = { 0x81, 0xEC, 0x1C, 0x04, 0x00, 0x00 };
    if (!Detour(0x4699A0, purge, 6, (void*)hPurge, (void**)&oPurge)) {
        Log("models: code differs");
        return;
    }
    if (!PortOn()) return;
    static const u8 fill[] = { 0x53, 0x55, 0x56, 0x8B, 0xF1 };
    Log("port: %s", Detour(0x469200, fill, 5, (void*)hPieces, (void**)&oPieces) ? "ready" : "code differs");
}
