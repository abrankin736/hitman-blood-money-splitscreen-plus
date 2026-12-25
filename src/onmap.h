// Everybody on the map (wish of the owner). The game shows whatever has an icon, 47 has one of his own (guide: CMapObject::Init2,
// CIngameMap::AddIcon, SIconInstance: reference, visible, kind; Hitman = 10), and it can write beside anything (AddText,
// SMapText).
// So each player gets the icon if his copy has none, and his name in his colour. PC table of the map 0x79F8E4: 0xD4 AddIcon(icon,
// always), 0xD8 GetIcon, 0xE0 AddText. A "%" in front means: the words themselves, not the name of a text.
struct MapText {
    u32 ref;
    u8 seen;
    char text[131];
    u32 colour, how;
    float size;
    char side;
    bool turns;
    u8 rest[2];
};

static_assert(sizeof(MapText) == 0x98 && offsetof(MapText, colour) == 0x88, "SMapText");
// There are only so many text objects to write with (+0x4B18, used so far +0x3814); one more and the game stops. So what no
// longer fits is left out.
typedef void(__fastcall* AddText_t)(u8*, void*, void*);
static AddText_t oMapWrite;

static void __fastcall hMapWrite(u8* t, void* e, void* text) {
    if (*(u32*)(t + 0x3814) >= *(u32*)(t + 0x4B18)) {
        static int said;
        if (said++ < 5) Log("map: no room for more texts (%lu)", *(u32*)(t + 0x4B18));
        return;
    }
    oMapWrite(t, e, text);
}

static void MapPeople(u8* map) {
    if (g_n < 2 || *(u32*)map != 0x79F8E4) return;
    float size = 0;
    int n = 0;
    {
        u8* tab = map + 0x1F0;
        u32 run[8] = {};
        void** f = *(void***)tab;
        ((void(__fastcall*)(void*, void*, u32*))f[0x50 / 4])(tab, 0, run);
        for (MapText* q; n < 200 && (q = ((MapText * (__fastcall*)(void*, void*, u32*)) f[0x68 / 4])(tab, 0, run)) != 0; n++) {
            if (n < 6)
                Log("map: text '%.40s', size %.2f, side %d, colour %lx, how %lx", q->text, q->size, q->side, q->colour, q->how);
            if (!size && !IndexOf(GeomOf(q->ref))) size = q->size;
        }
    }
    for (int i = 1; i <= g_n; i++) {
        bool had = MapIcon(P[i].ref) != 0;
        if (!had) {
            struct {
                u32 ref;
                u8 seen, pad[3];
                u32 kind;
            } icon = { P[i].ref, 1, {}, 10 };

            ((void(__fastcall*)(void*, void*, void*, u32))(*(void***)map)[0xD4 / 4])(map, 0, &icon, 1);
        }
        MapText t;
        memset(&t, 0, sizeof t);
        t.ref = P[i].ref;
        t.seen = 1;
        sprintf_s(t.text, "%%  %s", Who(i));
        t.colour = ColourOf(i) & 0xFFFFFF;
        t.size = size ? size : 1;
        t.side = (char)Ini("mapside", 1);
        ((void(__fastcall*)(void*, void*, void*))(*(void***)map)[0xE0 / 4])(map, 0, &t);
        static int said;
        if (said++ < 12) Log("map: player %d %s an icon", i, had ? "has" : "gets");
    }
}

static void MapHook() {
    static const u8 want[] = { 0x53, 0x55, 0x8B, 0xE9, 0x8B, 0x85, 0x14, 0x38, 0x00, 0x00 };
    Log("map: names %s", Detour(0x665B50, want, 10, hMapWrite, (void**)&oMapWrite) ? "ready" : "not possible");
    static const u8 show[] = { 0x8A, 0x44, 0x24, 0x04, 0x84, 0xC0, 0x56, 0x8B, 0xF1 };
    Log("map: one for each player %s", Detour(0x660430, show, 9, hShowMap, (void**)&oShowMap) ? "ready" : "not possible");
}
