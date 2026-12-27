// Agent Smith in Flatline: over a minute that the original never lets anybody shorten (wish of the owner, 27 December). His talk
// is locked against the skip button by its script (guide: Dialog__Setdialogskipable(0), PC flag +0x54 bit 0x20); the injection,
// the call to Diana and waking him up are moves of 47 that ask for no button (guide: ZHitmanSedateCIAAgent, ZHitmanPhoning,
// ZHitmanReviveCIAAgent). Here the button that ends other scenes (Escape, A, Start) ends these four as well, and the option
// "Skip cutscenes" does so by itself. A move ends the way the call ends in the original: all of 47's animations stop and its turn
// (fifth in the table) says "over". Off: skipsmith=0.
static struct {
    void* of;
    DWORD since, seen;
    bool up;
} g_endKey[5];

static DWORD g_inMove[5], g_photoAt;
static int g_photoFor;

static bool EndPress(int i, void* of) {  // a new press: the one that started it is the same button
    auto& s = g_endKey[i];
    DWORD now = GetTickCount();
    if (s.of != of || now - s.seen > 1000) s = { of, now, now, false };
    s.seen = now;
    if (OptNum(O_FILMS)) return now - s.since > 300;
    Pad& q = PadOf(i);
    bool down =
        (q.on && WindowButton(q, "DropCutSequence")) || (i == 1 && g_bot < 2 && KeysHere() && GetAsyncKeyState(VK_ESCAPE) < 0);
    if (!down && now - s.since > 300) s.up = true;
    return down && s.up;
}

// Escape and Start would open the pause menu as well
static bool InMove(int i) { return g_inMove[i] && GetTickCount() - g_inMove[i] < 300; }

typedef bool(__fastcall* Move_t)(u8*, void*);
static Move_t oMove[3];

template<int K> static bool __fastcall hMove(u8* t, void* e) {
    static const char* NAME[] = { "injection", "waking up", "call" };
    u8* g = *(u8**)(t + 0xC);
    int i = IndexOf(g);
    static void* now;
    if (now != t) now = t, Log("Agent Smith: %s of player %d begins", NAME[K], i);
    bool on = oMove[K](t, e);
    if (on && i) {
        g_inMove[i] = GetTickCount();
        if (EndPress(i, t)) {
            ((void(__fastcall*)(u8*, void*, int))(*(void***)g)[0x1E4 / 4])(g, 0, 0);
            Log("Agent Smith: player %d skips the %s", i, NAME[K]);
            on = false;
        }
    }
    if (!on) now = 0, Log("Agent Smith: %s of player %d is over", NAME[K], i);
    return on;
}

static void SmithTalk(u8* t) {  // from the conversation's turn
    static int on = Ini("skipsmith", 1);
    if (!on || !(t[0x54] & 1) || (t[0x55] & 4) || (t[0x54] & 0x20) || !strstr(g_scene, "\\M04_")) return;
    int i = g_n > 1 ? g_talker : 1;
    if (i < 1 || i > g_n || !EndPress(i, t)) return;
    Log("Agent Smith: player %d skips the talk", i);
    AsPlayer(i, [&] { ((Void1_t)0x6450F0)(t, 0); });
    g_photoAt = GetTickCount() + 8000, g_photoFor = i;
}

// In the talk he hands over the photo of the target 13 s after his first word. If it was over before that, the photo is given
// here; if he was just doing it, his script goes on with it and the photo has an owner by then.
static void SmithFrame() {
    static int level;
    if (level != g_changes) level = g_changes, g_photoAt = 0;
    if (!g_photoAt || GetTickCount() < g_photoAt) return;
    g_photoAt = 0;
    u8* lc = *(u8**)(GameData() + 0xA48);
    int i = g_photoFor;
    if (!lc || i > g_n || Gone(i) || !strstr(g_scene, "\\M04_")) return;
    u32 ref = *(u32*)(lc + 0x6F0);
    u8* item = ref ? (u8*)GeomOf(ref) : 0;
    if (!item) return;
    int has = IndexOf(((u8 * (__fastcall*)(void*, void*))(*(void***)item)[0x280 / 4])(item, 0));
    Log("Agent Smith: the photo '%s' %s", GeomName(item), has ? "is handed over already" : "is given to the player");
    if (has) return;
    AsPlayer(i, [&] {
        ((void(__fastcall*)(void*, void*, u32))0x617D20)(P[i].geom + 0xB40, 0, ref);
        ((void(__fastcall*)(void*, void*, int, int))(*(void***)item)[0x25C / 4])(item, 0, 2, 0);
    });
}

static void SmithHook() {
    if (!Ini("skipsmith", 1)) return;

    struct {
        u32 slot, want;
        void* to;
    } H[] = { { 0x79188C, 0x4D5CF0, (void*)hMove<0> },
              { 0x791A84, 0x4D5CF0, (void*)hMove<1> },
              { 0x7920E4, 0x613750, (void*)hMove<2> } };

    for (int k = 0; k < 3; k++)
        if (*(u32*)H[k].slot == H[k].want)
            oMove[k] = (Move_t)PatchSlot((void**)H[k].slot, H[k].to);
        else
            Log("Agent Smith: code differs at %lx", H[k].slot);
}
