// Everybody on the map (wish of the owner). The game shows whatever has an icon, 47 has one of his own (guide: CMapObject::Init2,
// CIngameMap::AddIcon, SIconInstance: reference, visible, kind; Hitman = 10), and it can write beside anything (AddText,
// SMapText).
// So each player gets the icon if his copy has none, and his name in his colour. PC table of the map 0x79F8E4: 0xD4 AddIcon(icon,
// always), 0xD8 GetIcon, 0xE0 AddText. A "%" in front means: the words themselves, not the name of a text.
struct MapText {
    u32 ref;
    u8 seen, pad[3];
    char text[128];  // at 8 on the PC (0x665BD7), not at 5 as in the guide
    u32 colour, how;
    float size;
    char side;
    bool turns;
    u8 rest[2];
};

static_assert(sizeof(MapText) == 0x98 && offsetof(MapText, text) == 8 && offsetof(MapText, colour) == 0x88, "SMapText");
// There are only so many text objects to write with (+0x4B18, used so far +0x3814); one more and the game stops. So what no
// longer fits is left out.
typedef void(__fastcall* AddText_t)(u8*, void*, void*);
static AddText_t oMapWrite;

static void __fastcall hMapWrite(u8* t, void* e, void* text) {
    if (!Opt(O_MAPNAMES) && g_n > 1 && IndexOf(GeomOf(((MapText*)text)->ref))) return;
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

// Each player's own marker in his colour too (wish 76), so far they were all green. The game has one colour for each kind of
// marker (guide: s_aIconDefs, Hitman = 10: 0x215321) and writes it into the marker while drawing (guide:
// CMapIconDraw::DrawIcons, PC
// 0x663F36; esi+ebx+0x14 = kind, +0x18 = whose). It is that dark because the picture is drawn brighter than its colour: ours is
// brought to the same strength. mapicons=0: all green.
static u32 __cdecl IconColour(u32 kind, u32 ref, u32 usual) {
    if (kind != 10 || g_n < 2) return usual;
    for (int i = 1; i <= g_n; i++)
        if (P[i].ref == ref) {
            D3DCOLOR c = ColourOf(i);
            u32 most = max(1u, max(c >> 16 & 255, max(c >> 8 & 255, c & 255))), r = usual & 0xFF000000;
            for (int k = 0; k < 24; k += 8) r |= (c >> k & 255) * 0x53 / most << k;
            return r;
        }
    return usual;
}

// Names of players who stand close together lay on top of each other, at one depth: they flickered and nobody could read them
// (report 77). Now they are stacked: who is further up keeps the upper line, and two only change places when they are half a line
// apart, so nothing jumps to and fro. While the texts are drawn (guide: CMapIconDraw::DrawText, PC 0x664000) the call at 0x664156
// works out how far a text hops up; that is where the distance is added (ebx = its place in the list, 0x98 each, from +0x3818;
// their objects from +0x4B1C, half their width and height at +4, +0x40). mapstack=0: on top of each other.
typedef void(__fastcall* TextAnim_t)(u8*, void*, u32, float*, float*, u32*);
static u32 g_mapText;

static float NameUp(u8* t, u32 at) {
    static bool above[MAXP + 1][MAXP + 1];
    const int count = min(32, *(int*)(t + 0x3814));
    int who[MAXP] = {}, n = 0, me = -1;
    float x[MAXP], z[MAXP], wide[MAXP], high[MAXP], up[MAXP] = {};
    for (int k = 0; k < count && n < MAXP; k++) {
        MapText* q = (MapText*)(t + 0x3818 + k * sizeof(MapText));
        int i = IndexOf(GeomOf(q->ref));
        u8* o = *(u8**)(t + 0x4B1C + k * 4);
        if (!i || !o) continue;
        float p[3], *half = (float*)(*(u8**)(o + 4) + 0x40), f = *(float*)(t + 0x4BA8) * q->size;
        WorldPos(P[i].geom, p);
        if (k * sizeof(MapText) == at) me = n;
        who[n] = i, x[n] = p[0], z[n] = p[2], wide[n] = 2 * half[0] * f, high[n] = 2 * half[1] * f;
        n++;
    }
    if (me < 0) return 0;
    int order[MAXP];
    for (int a = 0; a < n; a++) {
        for (int b = 0; b < a; b++) {
            float d = z[a] - z[b], half = high[a] / 2;
            bool& up1 = above[who[a]][who[b]];
            if (d > half) up1 = true;
            if (d < -half) up1 = false;
            above[who[b]][who[a]] = !up1;
        }
        order[a] = a;
    }
    // from the lowest up
    for (int a = 1; a < n; a++)
        for (int b = a; b > 0 && above[who[order[b - 1]]][who[order[b]]]; b--) {
            int s = order[b];
            order[b] = order[b - 1], order[b - 1] = s;
        }
    for (int a = 1; a < n; a++)
        for (int b = 0; b < a; b++) {
            int i = order[a], k = order[b];
            if (fabsf(x[i] - x[k]) > max(wide[i], wide[k])) continue;
            up[i] = max(up[i], z[k] + up[k] + high[k] - z[i]);
        }
    return up[me];
}

static void __fastcall TextAnim(u8* t, void* e, u32 how, float* size, float* up, u32* colour) {
    const bool on = Opt(O_APART);
    const u32 at = g_mapText;
    ((TextAnim_t)0x662C30)(t, 0, how, size, up, colour);
    if (on && g_n > 1) *up += NameUp(t, at);
}

static __declspec(naked) void hTextAnim() {
    __asm {
        mov g_mapText, ebx
        jmp TextAnim
    }
}

static __declspec(naked) void hIconColour() {
    __asm {
        mov eax, [esp + 0x14]
        push ecx
        push edx
        push eax
        push dword ptr [ebx + esi + 0x18]
        push dword ptr [ebx + esi + 0x14]
        call IconColour
        add esp, 12
        pop edx
        pop ecx
        mov [edi + 0x64], eax
        push 0x663F3D
        ret
    }
}

static void MapHook() {
    static const u8 paint[] = { 0x8B, 0x44, 0x24, 0x14, 0x89, 0x47, 0x64 };
    void* unused;
    Log("map: markers in the players' colours %s", Detour(0x663F36, paint, 7, hIconColour, &unused) ? "ready" : "not possible");
    if (!PatchCall(0x664156, 0x662C30, (void*)hTextAnim)) Log("map: the names cannot be stacked");
    static const u8 want[] = { 0x53, 0x55, 0x8B, 0xE9, 0x8B, 0x85, 0x14, 0x38, 0x00, 0x00 };
    Log("map: names %s", Detour(0x665B50, want, 10, hMapWrite, (void**)&oMapWrite) ? "ready" : "not possible");
    static const u8 show[] = { 0x8A, 0x44, 0x24, 0x04, 0x84, 0xC0, 0x56, 0x8B, 0xF1 };
    Log("map: one for each player %s", Detour(0x660430, show, 9, hShowMap, (void**)&oShowMap) ? "ready" : "not possible");
}
