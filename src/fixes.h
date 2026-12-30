// Faults of the original game that can be put right (wish of the owner, 26 December): Options > Enhancements > Bug fixes. Only
// what is plainly not what its authors meant, each one checked in the PC program. They count for one player as well.

// 47 falls through the floor. Climbing switches his collision off and on again with a counter (guide: ZPlayer::DisableCollision,
// EnableCollision; PC 0x526F90 and 0x526FA0: +0x748 how often off, +0x745 on). A window climbed only half way takes one off that
// was never put on (guide: ZHM3MovementClimbThroughWindow::RemoveControl). The counter is at -1 then, the next climb ends at -1
// again and not at 0: the collision stays off for good. Found by the makers of the mod Requiem; the reason was read in the
// guide.
static void(__fastcall* oCollisionOn)(u8*, void*);

static void __fastcall hCollisionOn(u8* t, void* e) {
    int& off = *(int*)(t + 0x748);
    if (off > 0 || !Opt(O_FIXFLOOR)) {
        oCollisionOn(t, e);
        return;
    }
    static int said;
    if (said++ < 20) Log("fix: collision of player %d was to be switched on once too often (%d)", IndexOf(t), off);
    off = 0;
    t[0x745] = 1;
}

// The best lock pick does nothing for whoever has bought the cheaper one before: a door asks for the cheaper one first (guide:
// CDoorBase::RequestPickLock; PC 0x5B58D5: bit 0x4 takes a quarter off the time, only without it bit 0x100 takes half), and
// buying never takes a bit away. So the door is told of the better one only.
static bool __fastcall hLockPick(void* t, void* e, int type, u32* item) {
    bool r = ((bool(__fastcall*)(void*, void*, int, u32*))0x6AF8F0)(t, 0, type, item);
    if (r && item[2] & 0x100 && Opt(O_FIXPICK)) item[2] &= ~4u;
    return r;
}

// Bribes and a new identity after a mission: the price is only taken off as far as there is money (guide:
// ZBribesNavigator::Click,
// ZLevelLinking::IncMoney stops at 0), the notoriety goes down in full: with an empty account everything was free. Now the box
// that costs too much is unticked and a line says why; the page stays open.
typedef void(__fastcall* Bribes_t)(u8*, void*, int, int, void*);
static Bribes_t oBribes;
static DWORD g_poorAt;
static int g_poorBy;

static void __fastcall hBribes(u8* t, void* e, int event, int sub, void* gui) {
    static const struct {
        const char* name;
        int price;
    } ALL[] = { { "BribesCivi", 0x198 }, { "BribesPolice", 0x19C }, { "BribesIdentity", 0x1A0 } };

    u8 *g = GameData(), *link = g + 0xA58, *prices = *(u8**)(g + 0x6984);
    if (event == *(int*)(t + 0x6C) && Opt(O_FIXBRIBE) && prices) {
        int left = *(int*)(link + 0x7C + *(u32*)(link + 0x5C0C) * 0x16F0);
        bool poor = false;
        for (auto& b : ALL) {
            u8* box = ((u8 * (__fastcall*)(void*, void*, const char*))0x563CE0)(*(u8**)(g + 0xA1C), 0, b.name);
            if (!box) continue;
            u32* v = *(u32**)box;
            static int tick = Ini("tickbribe", 0);  // test: the first time, the new identity is chosen
            if (tick && b.price == 0x1A0) ((void(__fastcall*)(void*, void*, int))v[0x3C / 4])(box, 0, 1), tick = 0;
            // the game itself does not look whether the last one can be chosen at all
            if ((b.price != 0x1A0 && !box[0xA0]) || !((int(__fastcall*)(void*, void*))v[0x38 / 4])(box, 0)) continue;
            int cost = *(int*)(prices + b.price);
            if (cost <= left) {
                left -= cost;
                continue;
            }
            Log("fix: '%s' costs %d, there is %d", b.name, cost, left);
            poor = true;
            g_poorBy = cost - left;
            ((void(__fastcall*)(void*, void*, int))v[0x3C / 4])(box, 0, 0);  // value off
            ((void(__fastcall*)(void*, void*))v[0x40 / 4])(box, 0);  // the others can be chosen again
        }
        if (poor) {
            g_poorAt = GetTickCount() | 1;
            return;
        }
    }
    oBribes(t, 0, event, sub, gui);
}

static bool PoorShown() { return g_poorAt && GetTickCount() - g_poorAt < 5000; }

static void PoorText(int W, int H) {
    if (!PoorShown()) return;
    char t[80];
    sprintf_s(t, "Not enough money: $%d missing", g_poorBy);
    float s = OvScale(H) * 1.2f;
    OvLine(F_MENU, (W - OvWidth(F_MENU, t, s)) / 2, H * 0.08f, s, t, 0xFFFFFFFF);
}

// The best result of a mission (guide: ZHM3LevelControl, end of the mission; PC 0x6AF085). A mission played again replaces the
// kept result if it earned more OR brought less notoriety; then the whole result of the worse run is kept, only with the better
// money written into it. The page with the bribes writes the last run over it once more, always (0x6788A4). And "earned more" is
// compared without a sign, so that a loss counts as a fortune (0x6AF099, ja; put right with timing.h's list).
// Now: whichever earned more is kept as a whole, with the lower notoriety of the two.
struct Result {
    int v[0x43];
};

enum { R_LEVEL = 6, R_MONEY = 40, R_NOTOR = 57, R_TOTAL = 58, R_BRIBES = 60 };

typedef void(__fastcall* PutResult_t)(u8*, void*, Result);

static bool OldResult(u8* link, int level, Result& r) {
    return ((bool(__fastcall*)(u8*, void*, int, Result*))0x6B0BD0)(link, 0, level, &r);
}

static void __fastcall hPutEnd(u8* link, void* e, Result now) {
    Result old = {};
    const bool again = link[0x1628 + *(u32*)(link + 0x5C0C) * 0x16F0] != 0;
    if (g_cheated && again && OldResult(link, now.v[R_LEVEL], old)) {
        Log("cheats: the result of mission %d stays as it was", now.v[R_LEVEL]);
        now = old;
    } else if (Opt(O_FIXBEST) && again && OldResult(link, now.v[R_LEVEL], old)) {
        const Result& run = *(Result*)0x9B2538;  // this run as it was; the game has already mixed the two in "now"
        const bool better = run.v[R_MONEY] > old.v[R_MONEY];
        now = better ? run : old;
        now.v[R_NOTOR] = min(run.v[R_NOTOR], old.v[R_NOTOR]);
        Log("fix: result of mission %d: before %d, now %d, the %s one is kept", now.v[R_LEVEL], old.v[R_MONEY], run.v[R_MONEY],
            better ? "new" : "old");
    }
    ((PutResult_t)0x6B0C00)(link, 0, now);
}

static void __fastcall hPutBribes(u8* link, void* e, Result now) {
    Result old = {};
    if (Opt(O_FIXBEST) && OldResult(link, now.v[R_LEVEL], old)) {
        const int total = now.v[R_TOTAL], bribes = now.v[R_BRIBES], low = min(now.v[R_NOTOR], old.v[R_NOTOR]);
        if (old.v[R_MONEY] > now.v[R_MONEY]) now = old;
        now.v[R_NOTOR] = low;
        now.v[R_TOTAL] = total;  // how things stand, not how good the run was
        now.v[R_BRIBES] = bribes;
    }
    ((PutResult_t)0x6B0C00)(link, 0, now);
}

// A script lets somebody put down what he holds: the game asks where the thing is in his hand and leaves it there (0x59DAA0).
// Once,
// 12 s after loading a run of the randomiser, that place was no number and the engine's own check stopped it (key_lot, 30
// December; the same run did not do it again, why is not known). Then it goes where he stands
static void __fastcall hPutDown(u8* item, void* e, float* turn, float* at) {
    static int test = Ini("putbad", 0);
    ((GetXf_t)0x4E5E70)(item, e, turn, at);
    if (test && test-- == 1) at[0] = NAN;
    bool good = true;
    for (int k = 0; k < 12; k++) good &= fabsf(k < 9 ? turn[k] : at[k - 9]) < 1e7f;  // also false for what is no number
    if (good) return;
    u8* who = (*(u8 * (__fastcall***)(void*, void*)) item)[0x280 / 4](item, 0);
    float t[9], p[3] = {};
    if (who) GetXf(who, t, p);
    for (int k = 0; k < 9; k++) turn[k] = k % 4 ? 0.0f : 1.0f;
    at[0] = p[0], at[1] = p[1] + 100, at[2] = p[2];
    Log("fix: '%s' put down by '%s' had no place, it goes to %.0f %.0f %.0f", GeomName(item), who ? GeomName(who) : "?", at[0],
        at[1], at[2]);
}

static void LeanHook();  // lean.h

static void FixHook() {
    static const u8 on[] = { 0xFF, 0x89, 0x48, 0x07, 0, 0 };
    bool a = Detour(0x526FA0, on, 6, (void*)hCollisionOn, (void**)&oCollisionOn),
         b = PatchCall(0x5B58C6, 0x6AF8F0, (void*)hLockPick);
    Log("fixes of the game: floor %s, lock pick %s", a ? "yes" : "NO", b ? "yes" : "NO");
    static const u8 click[] = { 0x8B, 0x44, 0x24, 0x04, 0x8B, 0x51, 0x6C };
    a = Detour(0x6786F0, click, 7, (void*)hBribes, (void**)&oBribes);
    b = PatchCall(0x6AF0F1, 0x6B0C00, (void*)hPutEnd) && PatchCall(0x6788A4, 0x6B0C00, (void*)hPutBribes);
    Log("fixes of the game: bribes %s, best result %s", a ? "yes" : "NO", b ? "yes" : "NO");
    if (!PatchCall(0x59DAE2, 0x4E5E70, (void*)hPutDown)) Log("fixes of the game: things are put down in another way");
    TimingHook();
    LeanHook();
    BodiesHook();
}
