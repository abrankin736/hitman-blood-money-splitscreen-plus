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

// The skeleton key also counts as the card or pass somebody wants to see (the owner, 28 December): the checkpoint guards in
// M10 (hHasItem) and the two waiters in M08 who want a VIP pass (guide: M08_M08_Vipwaiteratdoor; they ask only somebody in his
// own suit). The sheikh's bodyguards in M10 wait for the case with the samples, no card: the key does not count there.
static bool KeyShown(const char* to) {
    int i = IndexOf(Current().ptr);
    return i && WackyHas(i, W_KEY) && WackySays(i, W_KEY, to);
}

static HasItem_t oHasKind;

// The waiter asks when somebody comes in, and again while he stands there. The second time the question was about the player he
// had dealt with last, who may be anywhere: it is about the one who came in.
static char __cdecl hHasKind(u32 kind) {
    static struct {
        void* script;
        LONG of;
        int who;
    } in[4];

    static int next;
    u32* v = 0;
    if (!g_scriptNow || !Ends(ScriptName(g_scriptNow, &v), "Vipwaiteratdoor")) return oHasKind(kind);
    int i = IndexOf(Current().ptr), k = 0;
    while (k < 4 && (in[k].script != g_scriptNow || in[k].of != g_changes)) k++;
    if (g_scriptTold) {
        if (k == 4) k = next++ % 4;
        in[k] = { g_scriptNow, g_changes, i };
    } else if (k < 4 && in[k].who && in[k].who <= g_n && !Gone(in[k].who))
        i = in[k].who;
    if (!i) return oHasKind(kind);
    About a(i);
    return oHasKind(kind) || KeyShown("is shown to a waiter who wants a VIP pass");
}

static char __cdecl hHasItem(u32 item) {
    char r = oHasItem(item);
    if (r) return r;
    u8* g = GeomOf(item);
    if (!g || !CardName(GeomName(g))) return r;
    if (KeyShown("is shown to a guard who wants a card")) return 1;
    int me = IndexOf(Current().ptr), k = CardOf(me, [&](int) { return oHasItem(item) != 0; });
    if (k) {
        static DWORD said;
        if (GetTickCount() - said > 5000)
            said = GetTickCount(), Log("cards: a guard lets player %d pass, player %d has the card", me, k);
    }
    return k != 0;
}

// test, cardlog=1: who in this level wants to see a card, and which places and things belong to that
static void CardAskers(void* script) {
    static int on = Ini("cardlog", 0);
    static void* seen[32];
    static u32 was[32];
    static int n;
    static LONG of;
    if (!on) return;
    if (of != g_changes) of = g_changes, n = 0;
    u32* v = 0;
    const char* name = ScriptName(script, &v);
    for (int k = 0; k < n; k++)
        if (seen[k] == script) {
            // a guard: may he pass (bit 0); a waiter: when he last warned somebody
            const u32 is = Ends(name, "Checkpointguard") ? v[0x2DC / 4] & 1 : v[0x298 / 4];
            if (is != was[k]) Log("card: %s %d: %x, was %x", name, k, is, was[k]);
            was[k] = is;
            return;
        }

    static const struct {
        const char* name;
        int from, to;
    } ASK[] = { { "Checkpointguard", 0x2E0, 0x304 }, { "Vipwaiteratdoor", 0x29C, 0x2A4 } };

    for (auto& a : ASK) {
        if (n == 32 || !Ends(name, a.name) || !Readable(v, a.to + 4)) continue;
        was[n] = 0;
        seen[n++] = script;
        u8* man = *(u8**)((u8*)script + 0x24);
        float p[3] = {};
        if (man) WorldPos(man, p);
        Log("card: '%s' (%s) at %.0f %.0f %.0f", man ? GeomName(man) : "-", name, p[0], p[1], p[2]);
        for (int at = a.from; at <= a.to; at += 4) {
            u8* g = GeomOf(v[at / 4]);
            if (!g) continue;
            float c[3] = {}, q[3];
            ((void(__fastcall*)(void*, void*, float*))0x4E5340)(g, 0, c);  // the middle of a box
            ((void(__fastcall*)(void*, void*, float*))0x4E5DC0)(g, 0, c);
            WorldPos(g, q);
            Log("card:   +%x '%s' at %.0f %.0f %.0f, middle %.0f %.0f %.0f", at, GeomName(g), q[0], q[1], q[2], c[0], c[1], c[2]);
        }
    }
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
    if (*(u32*)0x7F22B8 == 0x6A89B0)
        oHasKind = (HasItem_t)PatchSlot((void**)0x7F22B8, hHasKind);
    else
        Log("script function at 7f22b8 differs");
    if (!PatchCall(0x5C82B3, 0x5C7E40, (void*)hCardFind) || !PatchCall(0x5C83A1, 0x601370, (void*)hCardUse))
        Log("card reader code differs");
    if (!PatchCall(0x5B8AEF, 0x5B6830, (void*)hDoorKey)) Log("door key code differs");
}
