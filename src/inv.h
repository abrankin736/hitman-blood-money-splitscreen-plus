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

static void* Locale() { return *(void**)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0x98); }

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
    const char* n = ((const char*(__cdecl*)(int))0x648CA0)(e.type);
    sprintf_s(p, "AllLevels/Items/%s/Shortname", n);
    if (LocText(p, t, size)) return;
    sprintf_s(p, "AllLevels/Items/%s/Longname", n);
    if (!LocText(p, t, size)) strncpy_s(t, size, n, _TRUNCATE);
}

// behind the name: what choosing it does, or the ammunition left (guide: UpdateItemInfo)
static void InvNote(int i, const Entry& e, char* t, int size) {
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
    u8* g = P[i].geom;
    typedef int(__fastcall * Int_t)(void*, void*);
    auto num = [](void* o, int slot) { return ((*(Int_t**)o)[slot / 4])(o, 0); };
    int n = 0;
    void* ammo = ((void*(__fastcall*)(void*, void*, void*))0x5FD080)(g, 0, e.item);
    if (ammo) n = num(ammo, 0x2B4);
    if (e.special == 1 && ((bool(__fastcall*)(void*, void*))0x5EBED0)(g, 0)) {
        for (int s : { 0x4CC, 0x4C8 })
            if (void* w = (*(void*(__fastcall***)(void*, void*))g)[s / 4](g, 0)) n += num(w, 0x2F0);
    } else {
        int is = ((int(__fastcall*)(void*, void*))(*(void***)e.item)[0x34 / 4])(e.item, 0);
        if ((is & *(int*)0x9AFF0C) != *(int*)0x9AFF08) return;
        n += num(e.item, 0x2F0);
    }
    char a[20];
    sprintf_s(a, *t ? "  %d" : "%d", n);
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
    if (!((int(__fastcall*)(void*, void*, const char*, int))0x617690)(g + 0xB40, 0, ((const char*(__cdecl*)(int))0x648CA0)(last),
                                                                      1)) {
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
    InvNote(i, e, n, sizeof n);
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
        if (Paused() || !Fit(i) || (UiState() & 0x2C)) {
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

// The list in the look of the game's inventory window (measured on pictures of it at 1280x720: title 23 high, foot 23 high, lines
// 18 apart, three pixels of light at the left and the top; colours: inventor.xml).
static void InvText(int W, int H) {
    if (g_n < 2 || Paused()) return;
    for (int i = 1; i <= g_n; i++) {
        auto& q = g_inv[i];
        if (!q.open || !q.n) continue;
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
            InvNote(i, e, n, sizeof n);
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
