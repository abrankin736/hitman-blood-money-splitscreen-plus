// Remote bombs with several players. The bomb explodes in its own turn (PC 0x650B00, guide: ZHM3ItemBomb::ClassFrameUpdate), when
// player 1 is the current 47: everything it did was player 1's, whoever had placed it. The original
// has a list of placed bombs in every 47 (+0x12B8 how many, +0x12BC three bombs; guide: m_PlantedBombs), so the bomb's turn and
// its orders (0x650000, guide: ClassCommand) are done as the one who has it in his list. The detonator takes
// it out of the list before it explodes, therefore he is remembered. In the original whoever picks up a bomb is the one who
// placed it, and it leaves his list; here somebody else can pick it up, then it leaves the other one's list.
static struct {
    u8* bomb;
    int who;
} g_bomb[32];

static void MineTurn(u8* t), MinesForget();  // minekinds.h
static void WackyForget();  // wacky.h
static void Disarm(u8* bomb);  // disarm.h
static void ChainFrom(int who, u8* bomb);  // wackyhits.h

static void BombsForget() {
    memset(g_bomb, 0, sizeof g_bomb);
    MinesForget();
    WackyForget();
}

static bool OutOfList(int i, u8* bomb) {
    u32* n = (u32*)(P[i].geom + 0x12B8);
    if (*n > 3) return false;
    for (u32 k = 0; k < *n; k++)
        if (((u8**)(n + 1))[k] == bomb) {
            ((u8**)(n + 1))[k] = ((u8**)(n + 1))[*n - 1];
            --*n;
            return true;
        }
    return false;
}

static int BombOf(u8* bomb) {
    int who = 0;
    for (int i = 1; i <= g_n && !who; i++) {
        u32* n = (u32*)(P[i].geom + 0x12B8);
        if (*n <= 3)
            for (u32 k = 0; k < *n; k++)
                if (((u8**)(n + 1))[k] == bomb) who = i;
    }
    int at = -1;
    for (int k = 0; k < 32; k++)
        if (g_bomb[k].bomb == bomb) {
            at = k;
            break;
        } else if (at < 0 && !g_bomb[k].bomb)
            at = k;
    if (who && at >= 0 && (g_bomb[at].bomb != bomb || g_bomb[at].who != who)) {
        g_bomb[at].bomb = bomb;
        g_bomb[at].who = who;
        Log("bomb %p was placed by player %d", bomb, who);
    }
    return who ? who : at >= 0 && g_bomb[at].bomb == bomb ? g_bomb[at].who : 0;
}

static Void1_t oBombFrame;

static void __fastcall hBombFrame(u8* t, void* e) {
    MineTurn(t);
    Disarm(t);
    int who = BombOf(t);
    if (g_n > 1 && who && !t[0x15E] && !t[0x15C]) {
        int by = IndexOf(((void*(__fastcall*)(void*, void*))(*(void***)t)[0x280 / 4])(t, 0));
        if (by && by != who && OutOfList(who, t)) {
            Log("bomb %p: picked up by player %d, no longer player %d's", t, by, who);
            for (auto& b : g_bomb)
                if (b.bomb == t) b.bomb = 0, b.who = 0;
            who = 0;
        }
    }
    if (t[0x15D]) {
        static u8* told;
        static LONG in;
        const bool again = told == t && g_frame - in < 60;  // later it is another one in the same place of memory
        told = t, in = g_frame;
        if (!again) {
            Log("bomb %p explodes, placed by player %d", t, who);
            // what it sets off in turn is his as well (hBlast): a gas bottle it blew up was nobody's (report 84)
            if (who) g_loud = who, g_loudAt = GetTickCount();
            ChainFrom(who, t);
        }
    }
    About a(g_n < 2 ? 0 : who);
    oBombFrame(t, e);
}

typedef int(__fastcall* BombMsg_t)(u8*, void*, u32, void*);
static BombMsg_t oBombMsg;

static int __fastcall hBombMsg(u8* t, void* e, u32 msg, void* data) {
    const int who = BombOf(t);
    // by a wire, a clock or somebody near: the original leaves it among the three he may have lying about
    if (msg && msg == *(u32*)0x9B03EC && who && !t[0x15C]) OutOfList(who, t);
    About a(g_n < 2 ? 0 : who);
    return oBombMsg(t, e, msg, data);
}

static void BombHook() {
    void** s = (void**)0x7981E4;
    if ((u32)s[87] == 0x650B00 && (u32)s[89] == 0x650000) {
        oBombFrame = (Void1_t)PatchSlot(s + 87, hBombFrame);
        oBombMsg = (BombMsg_t)PatchSlot(s + 89, hBombMsg);
    } else
        Log("bomb code differs, every explosion is player 1's");
}
