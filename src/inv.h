// A player's own inventory (option O_INV). The game's is one window over the whole screen and stops the game (guide:
// ZHM3InventoryMenu); this one is a list in his part of the screen, several may be open at once, and the game runs on.
// Rules and buttons are the game's: hold the button, left and right (wheel) chooses, let go takes. The list is made by the game's
// own functions in the game's menu object (InitInventoryList 0x6810F0 without the 3D pictures) and copied; taking is
// CloseInventoryMenu 0x680720.
// Entry: type of item, special (1 put away, 2 cancel, 3 suitcase, 4 use), item. The menu object: +0x194 last item, +0x198 chosen,
// +0x19C number, +0x1A0 entries of 0x24 bytes, +0x1FA4/+0x1FA8 next place of a weapon / other item. 47: +0xB40 inventory, +0xB44
// its list, +0x144C coins.
struct Entry {
    int type, special;
    u8* item;
};

static void CoinIs(void* coin, int who);  // gear.h

static struct {
    bool open;
    LONG want;
    int n, at;
    Entry e[48];
    void* coins;
} g_inv[MAXP + 1];

static bool g_invRead;

static bool InvKey(const char* n, bool v) {  // from the button hook: while his list is open he only walks
    if (g_n < 2 || g_invRead) return v;
    auto& q = g_inv[g_player];
    if (q.open) {
        for (const char* k : { "Move", "Run", "Walk", "Crouch", "Sneak" })
            if (!strncmp(n, k, strlen(k))) return v;
        return false;
    }
    if (v && Opt(O_INV) && !strcmp(n, "InventoryMenuOpen")) {
        q.want = g_frame;
        return false;
    }
    return v;
}

static int TypeOf(void* item) { return ((int(__cdecl*)(void*))0x64CA70)(item); }

static void* Locale() { return *(void**)(Engine() + 0x98); }

static bool LocText(const char* path, char* out, int size) {
    void* l = Locale();
    if (!l || !((bool(__fastcall*)(void*, void*, const char*))0x465140)(l, 0, path)) return false;
    const char* t = (*(const char*(__fastcall***)(void*, void*, const char*, const char*))l)[0](l, 0, "", path);
    if (!t || !*t) return false;
    strncpy_s(out, size, t, _TRUNCATE);
    return true;
}

// 8 closed, 9 opened, 10 one further
static void InvSound(int id) {
    u8* o = *(u8**)(GameData() + 0xA34);
    if (!o) return;
    o[4] = 0;
    ((void*(__fastcall*)(void*, void*, int))0x4C3130)(o, 0, id);
    o[4] = 1;
}

static void InvLabel(const Entry& e, char* t, int size) {
    char p[200];
    if (e.special == 2) {
        if (!LocText("AllLevels/Interface/Cancel", t, size)) strcpy_s(t, size, "Cancel");
        _strupr_s(t, size);
        return;
    }
    const char* n = ItemName(e.type);
    sprintf_s(p, "AllLevels/Items/%s/Shortname", n);
    if (LocText(p, t, size)) return;
    sprintf_s(p, "AllLevels/Items/%s/Longname", n);
    if (!LocText(p, t, size)) strncpy_s(t, size, n, _TRUNCATE);
}

// behind the name: what choosing it does, or the ammunition left (guide: UpdateItemInfo)
static void InvNote(u8* g, const Entry& e, char* t, int size) {
    // a case with a rifle in it
    *t = 0;
    if (e.special == 1 && !LocText("AllLevels/Interface/Holster", t, size)) strcpy_s(t, size, "Holster");
    if (e.special == 4 && !LocText("AllLevels/Interface/Use", t, size)) strcpy_s(t, size, "Use");
    if (e.special == 3 && e.item) {
        auto num = [](void* o, int slot) { return ((*(int(__fastcall***)(void*, void*))o)[slot / 4])(o, 0); };
        void* in = ((u32)num(e.item, 0x34) & *(u32*)0x9AFF44) == *(u32*)0x9AFF40 ? (void*)num(e.item, 0x2C0) : 0;
        if (in && num(in, 0x14) && !LocText("AllLevels/Interface/Unpack", t, size)) strcpy_s(t, size, "Unpack");
    }
    if (e.special == 2 || !e.item || !((bool(__cdecl*)(int))0x650830)(e.type)) return;
    typedef int(__fastcall * Int_t)(void*, void*);
    auto num = [](void* o, int slot) { return ((*(Int_t**)o)[slot / 4])(o, 0); };
    int n = 0, in = 0;
    void* ammo = ((void*(__fastcall*)(void*, void*, void*))0x5FD080)(g, 0, e.item);
    if (ammo) n = num(ammo, 0x2B4);
    if (e.special == 1 && ((bool(__fastcall*)(void*, void*))0x5EBED0)(g, 0)) {
        for (int s : { 0x4CC, 0x4C8 })
            if (void* w = (*(void*(__fastcall***)(void*, void*))g)[s / 4](g, 0)) in += num(w, 0x2F0);
    } else {
        int is = ((int(__fastcall*)(void*, void*))(*(void***)e.item)[0x34 / 4])(e.item, 0);
        if ((is & *(int*)0x9AFF0C) != *(int*)0x9AFF08) return;
        in = num(e.item, 0x2F0);
    }
    char a[30];
    if (HudNew())  // as beside the weapon in the corner: in it, and besides
        sprintf_s(a, *t ? "  %d/%d" : "%d/%d", in, n);
    else
        sprintf_s(a, *t ? "  %d" : "%d", in + n);
    strcat_s(t, size, a);
}

// guide: IsDoingLinkActions, climbing and the like
static bool InvBusy(int i) { return ((bool(__fastcall*)(void*, void*))0x5ECB40)(P[i].geom, 0); }

static void InvList(int i) {  // guide: InitInventoryList
    auto& q = g_inv[i];
    u8 *g = P[i].geom, *m = *(u8**)(Gui() + 0x5C);
    q.n = q.at = 0;
    if (!m) return;
    int& last = *(int*)(m + 0x194);
    u32& count = *(u32*)(m + 0x19C);
    float &gun = *(float*)(m + 0x1FA4), &other = *(float*)(m + 0x1FA8);
    *(u32*)(m + 0x198) = count = 0;
    gun = 1000;
    other = 0;

    struct Raw {
        int type, special;
        void* item;
        int rest[6];
    };

    auto add = [&](int type, int special, void* item, float place) {
        Raw r = { type, special, item };
        ((u32(__fastcall*)(void*, void*, Raw*, float))0x67FFA0)(m + 0x19C, 0, &r, place);
    };
    auto fill = [&](void* item, float place) { ((void(__fastcall*)(void*, void*, void*, float))0x680060)(m, 0, item, place); };
    auto slot = [&](int s) { return (*(u8 * (__fastcall***)(void*, void*)) g)[s / 4](g, 0); };
    u8* held = slot(0x4C4);
    if (held && ((bool(__fastcall*)(void*, void*))0x5EBED0)(g, 0)) held = *(u8**)(g + 0x113C);
    bool coin = false, cancel = false, wire = false;
    float first = 0;
    if (held) {
        int t = TypeOf(held);
        add(t, 1, held, gun--);
        last = t;
        coin = t == 300;
        wire = t == 0x26;
        add(0, 2, 0, gun--);
        cancel = true;
    }
    u8* left = slot(0x4C0);
    if (left && ((bool(__fastcall*)(void*, void*, bool))0x5F6650)(g, 0, false)) {
        if (!wire) {
            first = other;
            other++;
        }
        add(TypeOf(left), 3, left, other++);
    }
    if (!((int(__fastcall*)(void*, void*, const char*, int))0x617690)(g + 0xB40, 0, ItemName(last), 1)) {
        if (last == 300)
            coin = false;
        else
            last = 0x26;
    }
    // his ten coins are noted once: a thrown one comes back later (AddCoin)
    bool keep = q.coins != g && *(int*)(g + 0x144C) == 0 && !*(void**)(g + 0x1450);
    q.coins = g;
    u8* tab = *(u8**)(g + 0xB44);
    if (!tab) return;
    int run[4] = {};
    typedef void(__fastcall * Init_t)(void*, void*, int*);
    typedef u32(__fastcall * Next_t)(void*, void*, int*);
    (*(Init_t**)tab)[0x50 / 4](tab, 0, run);
    u32 ref = (*(Next_t**)tab)[0x60 / 4](tab, 0, run);
    for (int guard = 0; run[0] && guard < 300; guard++, ref = (*(Next_t**)tab)[0x60 / 4](tab, 0, run)) {
        u8* o = GeomOf(ref);
        if (!o || o == held || count > 40) continue;
        u32 is = ((u32(__fastcall*)(void*, void*))(*(void***)o)[0x34 / 4])(o, 0);
        if ((is & *(u32*)0x99A954) != *(u32*)0x99A950) continue;
        int t = TypeOf(o);
        if (t == 300) {
            if (!coin) {
                coin = true;
                fill(o, -1);
            }
            int& c = *(int*)(g + 0x144C);
            if (keep && c < 10) ((void**)(g + 0x1450))[c++] = o, CoinIs(o, IndexOf(g));
        } else
            fill(o, t == 0x26 && !wire ? first : -1);
        if (!held && !cancel && t && t == last) {
            add(0, 2, 0, gun--);
            cancel = true;
        }
    }
    if (!coin && *(void**)(g + 0x1450)) ((void(__fastcall*)(void*, void*))0x6809E0)(m, 0);
    q.n = min((int)count, 48);
    for (int k = 0; k < q.n; k++) {
        Raw* r = (Raw*)(m + 0x1A0 + k * 0x24);
        q.e[k] = { r->type, r->special, (u8*)r->item };
    }
    int want = held ? TypeOf(held) : last;
    for (int k = 0; k < q.n; k++)
        if (q.e[k].type == want) {
            q.at = k;
            break;
        }
    count = 0;
}

static void InvTake(int i) {  // guide: CloseInventoryMenu
    auto& q = g_inv[i];
    u8 *g = P[i].geom, *m = *(u8**)(Gui() + 0x5C);
    Entry e = q.e[q.at];
    char t[80], n[60];
    InvLabel(e, t, sizeof t);
    InvNote(g, e, n, sizeof n);
    if (((bool(__fastcall*)(void*, void*))0x62DED0)(g + 0x7CC, 0)) ((void(__fastcall*)(void*, void*))0x62DE60)(g + 0x7CC, 0);
    typedef void(__fastcall * Use_t)(void*, void*, void*);
    void* item = e.special == 1 || e.special == 2 ? 0 : ((void*(__fastcall*)(void*, void*, int))0x6177A0)(g + 0xB40, 0, e.type);
    const char* what = "takes";
    if (e.special == 2) {
        InvSound(8);
        what = "closes his inventory";
    } else if (InvBusy(i) || (e.special != 1 && !item)) {
        InvSound(8);
        what = "cannot take now";
    } else {
        ((Use_t)0x5EBCF0)(g, 0, item);
        if (e.special == 1)
            what = "puts away";
        else if (e.type == 300)
            *(int*)(m + 0x194) = 300;
    }
    Log("player %d %s: %s%s%s", i, what, t, *n ? ", " : "", n);
    // guide: OnHitmanCloseInventory, the training mission waits for it
    void* level = *(void**)(GameData() + 0xA48);
    if (level) (*(Frame_t**)level)[0xD8 / 4](level, 0);
}

static void InvFrame() {  // once a frame
    if (g_n < 2) {
        for (auto& q : g_inv) q.open = false, q.want = 0;
        return;
    }
    for (int i = 1; i <= g_n; i++) {
        auto& q = g_inv[i];
        if (q.want && !q.open) {
            bool fresh = g_frame - q.want < 3;
            q.want = 0;
            if (fresh && !Paused() && Fit(i))
                AsPlayer(i, [&] {
                    u8* gui = Gui();
                    if (gui[0x4E] || InvBusy(i) || !((bool(__fastcall*)(void*, void*))0x670EB0)(gui, 0)) return;
                    InvList(i);
                    if (!q.n) return;
                    q.open = true;
                    InvSound(9);
                    char t[600] = "", l[80];
                    for (int k = 0; k < q.n && strlen(t) < 500; k++) {
                        InvLabel(q.e[k], l, sizeof l);
                        sprintf_s(t + strlen(t), sizeof t - strlen(t), k == q.at ? " [%s]" : " %s", l);
                    }
                    Log("player %d opens his own inventory:%s", i, t);
                });
            continue;
        }
        if (!q.open) continue;
        // Which menus are open is kept for each player, and here it is player 1's turn: his pause menu and briefing are
        // everybody's,
        // his map is not. It closed the lists of all others at once (report 273). invmap=1: as before.
        static const bool old = Ini("invmap", 0) != 0;
        if (Paused() || !Fit(i) || (UiState() & (old ? 0x2C : 0x24)) || HasMap(i)) {
            q.open = false;
            Log("player %d: inventory closed, something else goes on", i);
            continue;
        }
        // the game's own keys: MenuRight, MenuDown, MenuLeft, MenuUp, InventoryMenuClose
        bool right = false, left = false, done = false;
        AsPlayer(i, [&] {
            g_invRead = true;
            auto key = [](u32 h) { return hButton((void*)h, 0); };
            right = key(0x9B1114) | key(0x9B1138);
            left = key(0x9B1120) | key(0x9B112C);
            done = key(0x9B1108);
            g_invRead = false;
        });
        if (right != left) {
            q.at = (q.at + (right ? 1 : q.n - 1)) % q.n;
            InvSound(10);
        }
        if (done) {
            q.open = false;
            AsPlayer(i, [&] { InvTake(i); });
        }
    }
}

static bool InvOpen(int i) { return g_inv[i].open; }

static bool InvAny() {
    for (int i = 1; i <= g_n; i++)
        if (g_inv[i].open) return true;
    return false;
}

// ---- the new look (option "New display and menus"): a sign for each thing, what is in a weapon and besides, and the game's own
// words about what is chosen. Drafted with the owner, 28 December.
enum {
    IT_WIRE, IT_SYRINGE, IT_MINE, IT_REMOTE, IT_COIN, IT_GLASSES, IT_CASE, IT_CARD, IT_KEY, IT_NOTE, IT_PHOTO, IT_BOTTLE,
    IT_KNIFE, IT_HAMMER, IT_BOX, IT_VEST, IT_PICK, IT_CAMERA, IT_RADIO, IT_PILLS, IT_MASK, IT_FOOD, IT_BULLETS, IT_OTHER, IT_NONE
};

static int ItemSign(int type) {  // art/hud.py, items; numbers: guide, EHM3ItemType

    static const struct {
        short from, to;
        u8 sign;
    } ITEMS[] = { { 1, 1, IT_PICK },        { 8, 8, IT_MINE },        { 9, 9, IT_REMOTE },     { 37, 37, IT_HAMMER },
                  { 38, 38, IT_WIRE },      { 39, 39, IT_HAMMER },    { 40, 45, IT_KNIFE },    { 46, 47, IT_HAMMER },
                  { 48, 50, IT_KNIFE },     { 51, 54, IT_SYRINGE },   { 55, 56, IT_HAMMER },   { 57, 57, IT_KNIFE },
                  { 58, 58, IT_BOTTLE },    { 59, 59, IT_HAMMER },    { 60, 60, IT_KNIFE },    { 61, 61, IT_CASE },
                  { 62, 62, IT_KEY },       { 64, 64, IT_BOX },       { 65, 65, IT_NOTE },     { 66, 67, IT_FOOD },
                  { 68, 83, IT_BULLETS },   { 84, 84, IT_CAMERA },    { 85, 85, IT_BOTTLE },   { 88, 88, IT_CARD },
                  { 89, 89, IT_CASE },      { 90, 91, IT_NOTE },      { 92, 93, IT_CASE },     { 94, 94, IT_CARD },
                  { 95, 95, IT_FOOD },      { 96, 96, IT_CASE },      { 97, 97, IT_MASK },     { 98, 98, IT_KEY },
                  { 99, 99, IT_BOX },       { 100, 100, IT_CARD },    { 101, 101, IT_BOX },    { 102, 102, IT_KEY },
                  { 103, 104, IT_BOX },     { 105, 108, IT_CASE },    { 109, 113, IT_BOX },    { 114, 114, IT_CASE },
                  { 115, 123, IT_BOTTLE },  { 124, 124, IT_BOX },     { 125, 126, IT_FOOD },   { 127, 127, IT_BOTTLE },
                  { 128, 130, IT_FOOD },    { 131, 131, IT_BOTTLE },  { 132, 132, IT_NOTE },   { 134, 134, IT_BOX },
                  { 139, 143, IT_MASK },    { 144, 144, IT_KEY },     { 145, 152, IT_CARD },   { 153, 159, IT_KEY },
                  { 162, 162, IT_NOTE },    { 163, 163, IT_PHOTO },   { 164, 164, IT_NOTE },   { 165, 166, IT_CARD },
                  { 167, 167, IT_NOTE },    { 168, 169, IT_PHOTO },   { 170, 170, IT_BOTTLE }, { 171, 171, IT_RADIO },
                  { 173, 173, IT_FOOD },    { 174, 174, IT_VEST },    { 175, 175, IT_RADIO },  { 176, 177, IT_CAMERA },
                  { 178, 178, IT_GLASSES }, { 179, 180, IT_FOOD },    { 181, 183, IT_BOTTLE }, { 185, 185, IT_KEY },
                  { 187, 188, IT_KNIFE },   { 189, 189, IT_KNIFE },   { 190, 190, IT_NOTE },   { 192, 192, IT_HAMMER },
                  { 194, 194, IT_BOTTLE },  { 195, 195, IT_CASE },    { 196, 198, IT_PHOTO },  { 199, 199, IT_SYRINGE },
                  { 200, 200, IT_KNIFE },   { 201, 202, IT_HAMMER },  { 203, 203, IT_FOOD },   { 204, 204, IT_RADIO },
                  { 208, 208, IT_CARD },    { 209, 209, IT_REMOTE },  { 211, 213, IT_CAMERA }, { 224, 224, IT_CARD },
                  { 226, 226, IT_RADIO },   { 227, 227, IT_CARD },    { 230, 230, IT_NOTE },   { 231, 231, IT_BOX },
                  { 234, 235, IT_KNIFE },   { 236, 236, IT_CARD },    { 237, 238, IT_BOTTLE }, { 239, 239, IT_NOTE },
                  { 247, 247, IT_CARD },    { 249, 253, IT_CARD },    { 254, 254, IT_NOTE },   { 255, 256, IT_BOTTLE },
                  { 257, 257, IT_CAMERA },  { 258, 258, IT_PHOTO },   { 264, 264, IT_BOX },    { 265, 265, IT_PILLS },
                  { 266, 266, IT_GLASSES }, { 267, 267, IT_PILLS },   { 268, 269, IT_FOOD },   { 273, 273, IT_BOX },
                  { 274, 274, IT_CASE },    { 275, 277, IT_PICK },    { 278, 280, IT_VEST },   { 281, 282, IT_GLASSES },
                  { 284, 284, IT_BOX },     { 285, 285, IT_KNIFE },   { 286, 287, IT_FOOD },   { 292, 292, IT_CASE },
                  { 293, 293, IT_CARD },    { 294, 294, IT_REMOTE },  { 295, 295, IT_FOOD },   { 297, 299, IT_FOOD },
                  { 300, 300, IT_COIN },    { 302, 302, IT_PHOTO },   { 303, 308, IT_CARD },   { 310, 310, IT_BULLETS },
                  { 311, 311, IT_KNIFE },   { 312, 312, IT_SYRINGE }, { 313, 318, IT_HAMMER }, { 319, 319, IT_KNIFE },
                  { 320, 320, IT_BULLETS } };

    for (auto& q : ITEMS)
        if (type >= q.from && type <= q.to) return q.sign;
    return IT_OTHER;
}

static IDirect3DTexture9* Sign(int id);  // loadout.h
struct LoadPic;
static bool GunSign(int type, float cx, float cy, float w, float h, D3DCOLOR c);
static D3DCOLOR ColourOf(int i);

static void ItemDraw(const Entry& e, float cx, float cy, float s, D3DCOLOR c) {
    if (e.special != 2 && ((bool(__cdecl*)(int))0x650830)(e.type) && GunSign(e.type, cx, cy, 52 * s, 18 * s, c)) return;
    const int k = e.special == 2 ? IT_NONE : ItemSign(e.type);
    const float u = (e.special == 2 ? 13 : 19) * s / 2;
    OvTex(g_items);
    OvQuad(cx - u, cy - u, cx + u, cy + u, (k % 16 * 128 + .5f) / 2048, (k / 16 * 128 + .5f) / 256,
           (k % 16 * 128 + 127.5f) / 2048, (k / 16 * 128 + 127.5f) / 256, c);
}

static bool InvPanel(const RECT& r, float s, const Entry* e, int n, int at, u8* g, D3DCOLOR mine) {
    if (!g_items && !(g_items = Sign(413))) return false;
    const float wide = 284, head = 21, row = 23, foot = 39;
    s = min(s, (r.right - r.left) * .94f / (wide * 1.05f));
    const int show = max(1, min(min(n, 7), (int)(((r.bottom - r.top) * .84f / s - head - foot) / row))),
              from = max(0, min(at - show / 2, n - show));
    const float w = wide * s, h = (head + foot + show * row) * s, x = floorf((r.left + r.right - w) / 2),
                y = floorf(r.top + (r.bottom - r.top) * .9f - h), one = max(1.0f, floorf(s));
    char t[600], note[60];
    OvBox(x, y, w, head * s, 0xFF4A4A4A);
    OvBox(x, y, w, one, 0xFF7A7979);
    OvBox(x, y + head * s, w, h - head * s, 0xE6070707);
    OvBox(x, y, one, h, 0xFF646464);
    OvBox(x + 7 * s, y + 7 * s, 7 * s, 7 * s, 0xFFA9A8A7);
    if (!LocText("AllLevels/Interface/Inventory", t, sizeof t)) strcpy_s(t, "Inventory");
    _strupr_s(t);
    OvLine(F_MENU, x + 21 * s, y + 4.5f * s, s * 1.05f, t, C_WHITE);
    sprintf_s(note, "%d/%d", at + 1, n);
    OvLine(F_MENU, x + w - 9 * s - OvWidth(F_MENU, note, s), y + 5 * s, s, note, C_BLUE);
    for (int k = 0; k < show; k++) {
        const Entry& q = e[from + k];
        const bool on = from + k == at;
        const float ly = y + (head + row * k) * s, ty = ly + 5.5f * s;
        if (on) {
            OvBox(x + one, ly, w - one, row * s, 0xFF505050);
            OvBox(x + one, ly, 3 * s, row * s, mine);
            for (int m = 0; m < 2; m++) {
                const float a = m ? x + w + 4 * s : x - 4 * s, by = m ? 11 * s : -11 * s;
                OvArrow(a + s, ly + 5.5f * s, by, 14 * s, 0x90000000);
                OvArrow(a, ly + 4.5f * s, by, 14 * s, 0xFFC8C8C8);
            }
        }
        ItemDraw(q, x + 38 * s, ly + row * s / 2, s, on ? 0xFFF0F2F2 : 0xB8E1E4E4);
        InvLabel(q, t, 80);
        _strupr_s(t);
        InvNote(g, q, note, sizeof note);
        _strupr_s(note);
        const float right = *note ? OvWidth(F_MENU, note, s * .95f) + 8 * s : 0, room = w - (72 + 9) * s - right,
                    full = OvWidth(F_MENU, t, s), k1 = min(s, s * room / max(full, 1.0f));
        OvLine(F_MENU, x + 72 * s, ty + (s - k1) * 6, k1, t, on ? 0xFFFFFFFF : 0xFFB0B2B2);
        if (*note) OvLine(F_MENU, x + w - 9 * s - right + 8 * s, ty + .3f * s, s * .95f, note, on ? C_BLUE : 0xFF879494);
    }
    const float fy = y + (head + row * show) * s;
    OvBox(x + one, fy, w - one, one, 0xFF5A5A5A);
    const Entry& q = e[at];
    char path[200];
    *t = 0;
    if (q.special != 2) {  // guide: UpdateItemInfo
        sprintf_s(path, "AllLevels/Items/%s/Description", ItemName(q.type));
        if (!LocText(path, t, sizeof t)) {
            sprintf_s(path, "AllLevels/Items/%s/Longname", ItemName(q.type));
            LocText(path, t, sizeof t);
            char name[80];
            InvLabel(q, name, sizeof name);
            if (!_stricmp(t, name)) *t = 0;  // weapons have no description
            const char* rest = 0;
            InvNote(g, q, note, sizeof note);
            if (((bool(__cdecl*)(int))0x650830)(q.type) && (rest = strchr(note, '/')) && (!*t || strlen(t) < 60)) {
                const char* in = rest;
                while (in > note && isdigit((u8)in[-1])) in--;
                char more[80];
                sprintf_s(more, "%s%d loaded, %d in reserve", *t ? "\n" : "", atoi(in), atoi(rest + 1));
                strcat_s(t, more);
            }
        }
    }
    if (*t) {  // three lines at most; longer ones get smaller letters
        float k = .9f * s;
        for (; k > .5f * s; k *= .93f) {
            float wd = 0;
            if (OvWords(F_TEXT, 0, 0, w - 18 * s, k, 12 * k, t, 0, false, &wd) <= (foot - 5) * s) break;
        }
        OvWords(F_TEXT, x + 9 * s, fy + 5 * s, w - 18 * s, k, 12 * k, t, 0xFFC8CACA);
    }
    return true;
}

// With one player the game's own window is seen, with its turning things (owner, 29 December: "Improve the original not
// replace").
// Their camera (guide: ZHM3InventoryMenu::UpdateItemView, PC 0x680AD0) stands at 0 50 140, looks at 0 (height - 448) / 30 - 5 0
// and sees 50 degrees from left to right. That is made for 4:3 and a window that keeps its size in dots: on wide screens the
// far side of the ring is cut off at the top, and the more dots the lower everything sinks. So: the height the window is made
// for, and as much from top to bottom as at 4:3.
typedef void(__fastcall* RingView_t)(u8*, void*);
static RingView_t oRingView;

static void __fastcall hRingView(u8* t, void* e) {
    oRingView(t, e);
    u8* cam = *(u8**)(t + 0x1FC0);
    if (!cam || !HudNew()) return;
    const int* s = (int*)(Sys() + 0x84);
    float at[3] = { 0, 50, 140 }, v[3] = { 0, (s[1] / UiScale() - 448) / 30 - 5 - 50, -140 }, m[9];
    const float n = sqrtf(v[1] * v[1] + v[2] * v[2]), wide = max(1.0f, s[0] * 3.0f / (s[1] * 4.0f));
    v[1] /= n, v[2] /= n;
    ((void(__fastcall*)(float*, float*, int))0x4375A0)(m, v, 0);
    void** f = *(void***)cam;
    ((void(__fastcall*)(void*, void*, float*, float*))f[0x94 / 4])(cam, 0, m, at);
    ((void(__fastcall*)(void*, void*, float))f[0x1E8 / 4])(cam, 0, atanf(tanf(0.43633f) * wide) * 114.59156f);
}

static void InvHook() {
    static const u8 b[] = { 0x83, 0xEC, 0x68, 0xA1, 0x20, 0xF8, 0x81, 0x00 };
    if (!Detour(0x680AD0, b, 8, (void*)hRingView, (void**)&oRingView)) Log("inventory: the program looks different");
}

// Its window, drawn anew exactly as it is (owner, 29 December: "All we need to do is redraw what's already there"): the same
// places, colours and words, only sharp at every size. The words are read from the game's own text objects (guide:
// ZHM3InventoryMenu, PC 0xA8
// further: headings of the seven numbers +0x13C, words +0x158, description +0x17C; the walk over a group of texts is that of
// 0x55DB20). Measured at 1280x720 from the window's corner, which is 185 beside the middle and 175 above the lower edge.
static bool g_invBad;

static bool InvOurs() { return HudNew() && !g_invBad && MenuHangs() == 1 && Readable(*(u8**)(Gui() + 0x5C), 0x1FC4); }

static const char* WindowText(u8* group) {
    if (!group || !Readable(group, 0x44)) return 0;
    for (u8* c = *(u8**)(group + 0x40); c && ((int(__cdecl*)(void*))0x4EAC20)(c);
         c = (u8*)((void*(__fastcall*)(void*, void*))0x431E90)(c, 0)) {
        u8* t = *(u8**)(c + 0x60);
        if (!t || ((*(u32(__fastcall***)(void*, void*))t)[0x34 / 4](t, 0) & *(u32*)0x9A159C) != *(u32*)0x9A1598) continue;
        u8* q = *(u8**)(t + 0x90);
        return q && Readable(q, 0x10) ? (const char*)q + 0xC : 0;
    }
    return 0;
}

static void InvWindow(int W, int H) {
    u8* m = *(u8**)(Gui() + 0x5C);
    const float s = UiScale(), x = floorf(W / 2.0f - 185 * s), y = floorf(H - 175 * s), w = floorf(370 * s), h = floorf(145 * s),
                one = max(1.0f, floorf(s + .5f)), head = floorf(23 * s), foot = floorf(122 * s);
    OvBox(x, y, w, head, 0xFF4A4A4A), OvBox(x, y + head, w, foot - head, 0xFF070707), OvBox(x, y + foot, w, h - foot, 0xFF272727);
    static const D3DCOLOR edge[3][3] = { { 0xFF6F6E6E, 0xFF646363, 0xFF535252 },
                                         { 0xFF464545, 0xFF2E2D2D, 0xFF1F1F1F },
                                         { 0xFF5A5959, 0xFF464545, 0xFF303030 } },
                          top[3] = { 0xFF7A7979, 0xFF686767, 0xFF545353 };
    const float at[4] = { y, y + head, y + foot, y + h };
    for (int p = 0; p < 3; p++)
        for (int k = 0; k < 3; k++) OvBox(x + k * one, at[p], one, at[p + 1] - at[p], edge[p][k]);
    for (int k = 0; k < 3; k++) OvBox(x + k * one, y + k * one, w - k * one, one, top[k]);
    OvBox(floorf(x + 8 * s), floorf(y + 8 * s), floorf(8 * s), floorf(8 * s), 0xFFA8A7A7);
    for (int k = 0; k < 2; k++) {
        const float a = k ? x + 373 * s : x - 3 * s, to = k ? 13 * s : -13 * s;
        OvArrow(a + s, y + 6 * s, to, 14.5f * s, 0x90000000), OvArrow(a, y + 5 * s, to, 14.5f * s, 0xFFB7B7B7);
    }
    auto put = [&](float a, float b, const char* t, D3DCOLOR c) {
        if (!t || !*t) return a;
        const float l = floorf(x + a * s), up = floorf(y + b * s);  // whole dots, or small letters get soft
        OvLine(F_MENU, l + one, up + one, s, t, 0xFF000000);
        OvLine(F_MENU, l, up, s, t, c);
        return a + OvWidth(F_MENU, t, 1);
    };
    u8 **words = (u8**)(m + 0x158), **heads = (u8**)(m + 0x13C);
    put(put(23, 5.5f, WindowText(words[0]), C_WHITE) + 6.5f, 5.5f, WindowText(words[1]), C_BLUE);
    for (int k = 0; k < 7; k++) {
        const char* t = WindowText(words[2 + k]);
        if (t && *t)
            put(put(k < 4 ? 14.5f : 224.5f, 29.5f + (k & 3) * 18, WindowText(heads[k]), C_BLUE) + 7.5f, 29.5f + (k & 3) * 18, t,
                C_WHITE);
    }
    const char* t = WindowText(*(u8**)(m + 0x17C));
    if (t && *t) {
        const float l = floorf(x + 14.5f * s), up = floorf(y + 30 * s), step = floorf(18 * s + .5f);
        OvWords(F_TEXT, l + one, up + one, 345 * s, s, step, t, 0xFF000000);
        OvWords(F_TEXT, l, up, 345 * s, s, step, t, C_WHITE);
    }
}

// The list in the look of the game's inventory window (measured on pictures of it at 1280x720: title 23 high, foot 23 high, lines
// 18 apart, three pixels of light at the left and the top; colours: inventor.xml).
static void InvText(int W, int H) {
    if (InvOurs()) InvWindow(W, H);
    if (g_n < 2 || Paused()) return;
    for (int i = 1; i <= g_n; i++) {
        auto& q = g_inv[i];
        if (!q.open || !q.n) continue;
        if (HudNew() && InvPanel(PartOf(i, W, H), OvScale(H), q.e, q.n, q.at, P[i].geom, ColourOf(i))) continue;
        RECT r = PartOf(i, W, H);
        int show = min(q.n, 7), from = max(0, min(q.at - 3, q.n - show));
        float s = OvScale(H), body = show * 18.0f + 8, w = 300 * s, h = (46 + body) * s, x = floorf((r.left + r.right - w) / 2),
              y = floorf(r.top + (r.bottom - r.top) * 0.88f - h);

        const struct {
            float y, h;
            D3DCOLOR c, edge[3];
        } B[] = { { 0, 23, 0xFF4A4A4A, { 0xFF707070, 0xFF646464, 0xFF535353 } },
                  { 23, body, 0xF0070707, { 0xFF464646, 0xFF2E2E2E, 0xFF1F1F1F } },
                  { 23 + body, 23, 0xFF272727, { 0xFF5A5A5A, 0xFF464646, 0xFF303030 } } };

        for (auto& b : B) {
            OvBox(x, y + b.y * s, w, b.h * s, b.c);
            for (int k = 0; k < 3; k++) OvBox(x + k * s, y + b.y * s, s, b.h * s, b.edge[k]);
        }
        static const D3DCOLOR top[] = { 0xFF7A7979, 0xFF686767, 0xFF545353 };
        for (int k = 0; k < 3; k++) OvBox(x + k * s, y + k * s, w - k * s, s, top[k]);
        OvBox(x + 8 * s, y + 8 * s, 8 * s, 8 * s, 0xFFA9A8A7);
        char t[80], n[60];
        if (!LocText("AllLevels/Interface/Inventory", t, sizeof t)) strcpy_s(t, "INVENTORY");
        OvLine(F_MENU, x + 22 * s, y + 5 * s, s, t, C_WHITE);
        sprintf_s(n, "%d/%d", q.at + 1, q.n);
        OvLine(F_MENU, x + w - 8 * s - OvWidth(F_MENU, n, s), y + 5 * s, s, n, C_BLUE);
        for (int k = 0; k < show; k++) {
            const Entry& e = q.e[from + k];
            bool at = from + k == q.at;
            InvLabel(e, t, sizeof t);
            InvNote(P[i].geom, e, n, sizeof n);
            float ly = y + (27 + 18 * k) * s, ty = ly + 3 * s;
            if (at) {
                OvBox(x + 3 * s, ly, w - 3 * s, 18 * s, 0xFF4A4A4A);
                for (int m = 0; m < 2; m++) {
                    float a = m ? x + w + 3 * s : x - 3 * s, by = m ? 13 * s : -13 * s;
                    OvArrow(a + s, ly + 2.5f * s, by, 15 * s, 0x90000000);
                    OvArrow(a, ly + 1.5f * s, by, 15 * s, 0xFFB8B8B8);
                }
            }
            OvLine(F_MENU, x + 14.5f * s, ty, s, t, at ? 0xFFFFFFFF : 0xFFA8A8A8);
            if (*n) OvLine(F_MENU, x + w - 8 * s - OvWidth(F_MENU, n, s), ty, s, n, at ? C_BLUE : 0xFF809090);
        }
    }
}
