// One keycard works for the whole team, in every mission (the owner, 25 December). A card that somebody else carries counts as
// well: lift buttons (guide: ZHM3LevelControlM10::CanHMOperateElevatorButton), card readers
// (CKeycardReader::GetKeyCard), locked doors (CDoorBase::CanLockUnlock) and the checkpoint guard (script: Isiteminhminventory).
// The card stays with its owner. cards=0: only the carrier; cards=1: shared in A House of Cards only.
static bool CardsOn() {
    static int on = Ini("cards", 2);
    static LONG of;
    static bool here;
    if (!on || g_n < 2) return false;
    if (of != g_changes || !of) of = g_changes, here = on == 2 || strstr(g_scene, "\\M10_") != 0;
    return here;
}

static bool WackyKey(int i);  // wackyhits.h: the skeleton key and the truth syringe open every lock

template<class F> static int CardOf(int me, F has) {
    if (!me || !CardsOn()) return 0;
    for (int k = 1; k <= g_n; k++)
        if (k != me && P[k].geom) {
            About a(k);
            if (has(k)) return k;
        }
    return 0;
}

typedef char(__fastcall* LiftKey_t)(void*, void*, u8*, u8*);
static LiftKey_t oLiftKey;

static char __fastcall hLiftKey(void* lc, void* e, u8* act, u8* mine) {
    char r = oLiftKey(lc, e, act, mine);
    if (r || !*mine) return r;
    if (WackyKey(IndexOf(Current().ptr))) return 1;
    int me = IndexOf(Current().ptr), k = CardOf(me, [&](int) {
                                         u8 h = 0;
                                         return oLiftKey(lc, 0, act, &h) != 0;
                                     });
    if (k) {
        static DWORD said;
        if (GetTickCount() - said > 5000)
            said = GetTickCount(), Log("cards: player %d may use the lift with player %d's card", me, k);
    }
    return k != 0;
}

// the game's own search, upper or lower case
static bool CardName(const char* n) { return n && ((void*(__fastcall*)(const char*, const char*))0x438FC0)(n, "KeyCard"); }

// The reader has the man swipe the card he holds. For somebody else's card it goes straight to what follows the swipe.
typedef u32(__fastcall* CardFind_t)(void*, void*, u32, u8*);
typedef void(__fastcall* CardUse_t)(void*, void*, void*, void*, u32);

static struct {
    u8* reader;
    u32 by;
} g_lent;

static u32 __fastcall hCardFind(u8* reader, void* e, u32 by, u8* valid) {
    g_lent.reader = 0;
    CardFind_t find = (CardFind_t)0x5C7E40;
    u32 r = find(reader, 0, by, valid);
    Log("cards: player %d at a card reader, own card: %s", ByRef(by), *valid ? "fits" : r ? "does not fit" : "none");
    if (*valid) return r;
    if (WackyKey(ByRef(by))) {  // no card is swiped then: any thing that exists will do as the answer
        *valid = 1;
        g_lent.reader = reader;
        g_lent.by = by;
        return r ? r : by;
    }
    u32 other = 0;
    int me = ByRef(by), k = CardOf(me, [&](int i) {
                            u8 v = 0;
                            u32 c = find(reader, 0, P[i].ref, &v);
                            if (v) other = c;
                            return v != 0;
                        });
    if (!k) return r;
    Log("cards: player %d opens a card reader with player %d's card", me, k);
    *valid = 1;
    g_lent.reader = reader;
    g_lent.by = by;
    return other;
}

// M04 changes the music when its first reader is opened with a card (guide: OnOpenedDoorWithKeycard, called at the end of the
// swipe; level control slot 0x16C, 0x6BBB10).
static void CardMusic(u8* rd) {
    u8* lc = *(u8**)(GameData() + 0xA48);
    if (lc && (*(u32**)lc)[0x16C / 4] == 0x6BBB10) ((void(__fastcall*)(void*, void*, void*))0x6BBB10)(lc, 0, *(u8**)(rd + 0x24));
}

static void __fastcall hCardUse(void* man, void* e, void* card, void* geom, u32 valid) {
    u8* rd = g_lent.reader;
    g_lent.reader = 0;
    if (rd)
        ((void(__fastcall*)(void*, void*, u32))0x5C74B0)(rd, 0, g_lent.by), CardMusic(rd);
    else
        ((CardUse_t)0x601370)(man, 0, card, geom, valid);
}

typedef char(__fastcall* DoorKey_t)(void*, void*, u8*, const char*, u32);

static char __fastcall hDoorKey(void* door, void* e, u8* man, const char* key, u32 tmpl) {
    if (WackyKey(IndexOf(man))) return 1;
    DoorKey_t has = (DoorKey_t)0x5B6830;
    char r = has(door, 0, man, key, tmpl);
    if (r || !key || !CardName(key)) return r;
    int me = IndexOf(man), k = CardOf(me, [&](int i) { return has(door, 0, P[i].geom, key, tmpl) != 0; });
    if (k) Log("cards: player %d unlocks a door with player %d's card", me, k);
    return k != 0;
}

typedef char(__cdecl* HasItem_t)(u32);
static HasItem_t oHasItem;

static char __cdecl hHasItem(u32 item) {
    char r = oHasItem(item);
    if (r) return r;
    u8* g = GeomOf(item);
    if (!g || !CardName(GeomName(g))) return r;
    int me = IndexOf(Current().ptr), k = CardOf(me, [&](int) { return oHasItem(item) != 0; });
    if (k) {
        static DWORD said;
        if (GetTickCount() - said > 5000)
            said = GetTickCount(), Log("cards: a guard lets player %d pass, player %d has the card", me, k);
    }
    return k != 0;
}

static void CardHook() {
    if (*(u32*)0x7AF07C == 0x6C3890)
        oLiftKey = (LiftKey_t)PatchSlot((void**)0x7AF07C, hLiftKey);
    else
        Log("lift key code differs");
    if (*(u32*)0x7F22BC == 0x6A89E0)
        oHasItem = (HasItem_t)PatchSlot((void**)0x7F22BC, hHasItem);
    else
        Log("script function at 7f22bc differs");
    if (!PatchCall(0x5C82B3, 0x5C7E40, (void*)hCardFind) || !PatchCall(0x5C83A1, 0x601370, (void*)hCardUse))
        Log("card reader code differs");
    if (!PatchCall(0x5B8AEF, 0x5B6830, (void*)hDoorKey)) Log("door key code differs");
}
