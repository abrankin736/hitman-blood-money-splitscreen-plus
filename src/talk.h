// Things that "Hitman" starts and the game finishes later. They always work with the current 47: started in player 4's turn they
// locked player 4, but filmed, released and finished player 1. Now each belongs to one player from start to end.
//  Conversations (guide: ZHM3DialogControl, PC table 0x796ACC): StartDialog 0x644E00, FrameUpdate 0x6457D0, Command 0x6450B0.
//      +0x30/+0x34 the two who talk, +0x54 bit 0 running, bit 6 "put Hitman at +0x58 first".
//  Strangling from the roof of a lift (guide: ZHM3ActorStrangleInElevator, PC table 0x796460): Execute, CallBack, Update,
//      Terminate.
template<class F> static void AsPlayer(int i, F f) {  // the whole turn: camera, menus, weapon box and the scripts' names
    if (g_n < 2 || i < 1 || i > g_n) {
        f();
        return;
    }
    Cur cur = Current();
    u8* first = Slot0();
    int was = g_player, ui = g_uiOf;
    UiSwap(i);
    SwitchTo(i);
    {
        About a(i);
        f();
    }
    if (!g_n) return;
    UiSwap(ui);
    SwitchTo(was);
    Current() = cur;
    Slot0() = first;
}

static int g_talker = 1;
static Void1_t oTalkFrame;
static Command_t oTalkCommand;

static float Gap(const float* a, const float* b) {
    float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return sqrtf(x * x + y * y + z * z);
}

// whose turn it is; if that says player 1: the 47 named, or whoever stands where the conversation takes place
static int TalkerOf(u8* t, u8* one, u8* two) {
    int now = IndexOf(Current().ptr), a = IndexOf(one), b = IndexOf(two);
    if (now > 1) return now;
    // he was told with whom just now (scripts.h)
    if (u8* man = a ? two : b ? one : 0)
        if (Readable(man, 4) && WordAt(man) == 0x795334)
            if (Guard* g = GuardOf(man))
                if (g->talks && g->talks <= g_n && g->talks == g->who && GetTickCount() - g->hush < 10000) return g->talks;
    if (a > 1 || b > 1) return max(a, b);
    if (!a && !b) return 1;
    float at[3], p[3];
    if (t[0x54] & 0x40)
        memcpy(at, t + 0x58, 12);
    else
        WorldPos(a ? two : one, at);
    WorldPos(P[1].geom, p);
    float own = Gap(p, at), best = own;
    int who = 1;
    for (int i = 2; i <= g_n; i++) {
        WorldPos(P[i].geom, p);
        float d = Gap(p, at);
        if (d < best) best = d, who = i;
    }
    return own > 600 && best < own / 2 ? who : 1;
}

// Who talks to a player finishes that before he turns to somebody else (Rather). Eve in M11 waits for the CIA agent (guide:
// M11_M11_Partyarranger, requiredSuit): she talks to the one who wears his clothes, not to the one beside him who should not be
// there.
static Guard* g_talkGuard;
static u8* g_talkNow;  // the conversation that runs (cut.h)
static DWORD g_talkSeen;  // and when it last did
static DWORD g_talkAt;  // and when it began (smith.h)
static int g_talkLast;  // whose it was

static void TalkWith(u8* actor, const char* s) {
    g_talkGuard = 0;
    if (!g_guardFix || !actor || !Readable(actor, 4) || WordAt(actor) != 0x795334) return;
    Guard* g = GuardOf(actor);
    if (!g) return;
    if (s && strstr(s, "/Arranger"))
        for (int k = 1; k <= g_n; k++)
            if (k != g_talker && strstr(Suit(k), "_CIA") && !strstr(Suit(g_talker), "_CIA") && Away(g, k) < 1000 &&
                Health(P[k].geom) > 0) {
                Log("she takes player %d for the agent, not player %d", k, g_talker);
                g_talker = k;
            }
    if (g->who != g_talker) Turn2(g, g_talker, 0);
    g->talks = g_talker;
    g->hush = 0;
    g_talkGuard = g;
}

typedef void(__fastcall* Talk_t)(void*, void*, u8*, u8*, const char*, const char*, const char*, int, int, int, int, int);

static void __fastcall hTalk(u8* t, void*, u8* one, u8* two, const char* s, const char* s1, const char* s2, int from, int b1,
                             int b2, int b3, int b4) {
    int now = IndexOf(Current().ptr), a = IndexOf(one), b = IndexOf(two);
    if (g_n > 1) {
        int next = TalkerOf(t, one, two);
        if ((a || b) && (t[0x54] & 1) && next != g_talker && g_talker >= 1 && g_talker <= g_n) {
            Log("conversation of player %d ends: player %d begins one", g_talker, next);
            AsPlayer(g_talker, [&] {
                ((Void1_t)0x6450F0)(t, 0);
                if ((t[0x54] & 1) || (t[0x55] & 4)) ((Void1_t)0x644AB0)(t, 0);
            });
            if (g_talkGuard) g_talkGuard->hush = GetTickCount();
            g_talkGuard = 0;
        } /* the game has one conversation at a time and unlocks only the one who talks last */
        g_talker = next;
        if (a || b) TalkWith(a ? two : one, s);
        if (a)
            one = P[g_talker].geom;
        else if (b)
            two = P[g_talker].geom;
        Log("conversation '%.40s': player %d (it was the turn of %d, named %d/%d)", s ? s : "-", g_talker, now, a, b);
    }
    AsPlayer(g_talker, [&] { ((Talk_t)0x644E00)(t, 0, one, two, s, s1, s2, from, b1, b2, b3, b4); });
    g_talkAt = GetTickCount();
    if (g_n == 1) Log("conversation '%.40s', %s", s ? s : "-", t[0x54] & 0x20 ? "can be skipped" : "locked");
    g_talkNow = t;
}

static void SmithTalk(u8* t);  // smith.h

static void __fastcall hTalkFrame(u8* t, void* e) {
    SmithTalk(t);
    if (g_n < 2 || !(t[0x54] & 1)) {
        oTalkFrame(t, e);
        return;
    }
    g_talkNow = t;
    AsPlayer(g_talker, [&] { oTalkFrame(t, e); });
    if (!(t[0x54] & 1)) {
        Log("conversation of player %d is over", g_talker);
        if (g_talkGuard) g_talkGuard->hush = GetTickCount();
        g_talkGuard = 0;
    }
}

static int __fastcall hTalkCommand(u8* t, void* e, u32 msg, void* data) {
    int r = 0;
    AsPlayer(g_n > 1 && (t[0x54] & 1) ? g_talker : 0, [&] { r = oTalkCommand(t, e, msg, data); });
    return r;
}

// only one can lie on the roof of a lift at a time; two lifts at once would share the name
typedef bool(__fastcall* Act_t)(void*, void*);
static Act_t oLift[4];
static int g_lifter = 1;

template<int K> static bool __fastcall hLift(void* t, void* e) {
    if (K == 0) {
        int i = IndexOf(Current().ptr);
        g_lifter = i ? i : 1;
        if (g_n > 1) Log("player %d strangles somebody in a lift", g_lifter);
    }
    bool r = false;
    AsPlayer(g_lifter, [&] { r = oLift[K](t, e); });
    return r;
}

// The game counts how often a 47's controls were locked (+0x5A0). Unlocked once too often he could never move again after the
// next lock (guide: ZPlayer::EnableControls).
static Void1_t oUnlock;

static void __fastcall hUnlock(u8* t, void* e) {
    if (g_mapMute) return;  // the live map goes: nobody was locked for it
    if (g_n > 1 && *(int*)(t + 0x5A0) <= 0) {
        static int said;
        if (said++ < 50) Log("player %d was unlocked without being locked, ignored", IndexOf(t));
        return;
    }
    oUnlock(t, e);
}

// The small extra picture when something happens (bomb, body, security camera; guide: ZHM3CameraEventCameraClass, PC table
// 0x78DD24, game data +0x6974). It takes the right or lower third of the picture. Every view is a whole picture of its own, so
// it is in each player's view; but of two views side by side only the middle half is shown: there it moves in. SetViewPort
// (0x5E7B00) puts it in place.
static float g_pipAt[4];  // where in the whole picture, 0 to 1

static void __fastcall hPipPlace(u8* t, void* e, float x0, float y0, float x1, float y1) {
    {
        const int* s = (int*)(Sys() + 0x84);
        const float q[4] = { x0 / max(1, s[0]), y0 / max(1, s[1]), x1 / max(1, s[0]), y1 / max(1, s[1]) };
        memcpy(g_pipAt, q, sizeof q);
    }
    if (Stacked()) {
        float H = (float)ScreenH();
        y0 = H / 4 + y0 / 2;
        y1 = H / 4 + y1 / 2;
    } else if (g_n == 2 && g_views == 2) {
        void* w = Drawer();
        float W = (float)((int(__fastcall*)(void*, void*))(*(void***)w)[0xB8 / 4])(w, 0);
        x0 = W / 4 + x0 / 2;
        x1 = W / 4 + x1 / 2;
    }
    ((void(__fastcall*)(void*, void*, float, float, float, float))0x5E7B00)(t, 0, x0, y0, x1, y1);
}

// Test piptest=s: after s seconds such a picture of the nearest person, for player pipof=, of kind piptype= (guide:
// eEventCameraType), for eight seconds.
static int People(u8** o, int max);

static void PipTest() {
    static int at = Ini("piptest", 0), of = Ini("pipof", 1), type = Ini("piptype", 3), id;
    if (!at || g_n < g_want || g_n < of) return;
    DWORD t = GetTickCount() - g_botStart;
    u8* c = *(u8**)(GameData() + 0x6974);
    if (!c || t < (DWORD)at * 1000) return;
    static bool shown;
    static DWORD last;
    if (!shown) {
        shown = true;
        static u8* o[600];
        int n = People(o, 600);
        u8* best = 0;
        float a[3], w[3], most = 1e12f;
        WorldPos(P[of].geom, a);
        for (int k = 0; k < n; k++) {
            WorldPos(o[k], w);
            float d = (w[0] - a[0]) * (w[0] - a[0]) + (w[1] - a[1]) * (w[1] - a[1]) * 4 + (w[2] - a[2]) * (w[2] - a[2]);
            if (d < most) most = d, best = o[k];
        }
        if (best) {
            About b(of);
            id = ((int(__fastcall*)(void*, void*, void*, int, void*, void*, void*, int))(*(void***)c)[0x26C / 4])(
                c, 0, best, type, 0, 0, 0, 0);
        }
        Log("test: extra picture of %p for player %d, number %d, on %d, wanted in the options %d", best, of, id, c[0x1BC],
            c[0x1BD]);
        last = GetTickCount();
        return;
    }
    if (id && GetTickCount() - last > 8000) {
        Log("test: extra picture away");
        ((void(__fastcall*)(void*, void*, int))(*(void***)c)[0x270 / 4])(c, 0, id);
        id = 0;
    }
}

static void TalkHook() {
    for (u32 a : { 0x5E8791u, 0x5E893Du })
        if (!PatchCall(a, 0x5E7B00, hPipPlace)) Log("extra picture: code differs at %lx", a);
    static const u32 CALLS[] = { 0x6AA183, 0x6AA1D3, 0x6AA223, 0x6AA2F6 };
    for (u32 c : CALLS)
        if (!PatchCall(c, 0x644E00, hTalk)) Log("conversation start at %lx differs", c);

    struct {
        u32 slot, want;
        void* to;
        void** old;
        const char* name;
    } H[] = { { 0x796ACC + 0x6C, 0x6457D0, hTalkFrame, (void**)&oTalkFrame, "conversation" },
              { 0x796ACC + 0x70, 0x6450B0, hTalkCommand, (void**)&oTalkCommand, "conversation orders" },
              { 0x796460 + 8, 0x643160, hLift<0>, (void**)&oLift[0], "lift strangling" },
              { 0x796460 + 0xC, 0x6418F0, hLift<1>, (void**)&oLift[1], "lift strangling" },
              { 0x796460 + 0x10, 0x643320, hLift<2>, (void**)&oLift[2], "lift strangling" },
              { 0x796460 + 0x14, 0x640240, hLift<3>, (void**)&oLift[3], "lift strangling" } };

    for (auto& h : H)
        if (*(u32*)h.slot == h.want)
            *h.old = PatchSlot((void**)h.slot, h.to);
        else
            Log("%s code differs, left alone", h.name);
    oUnlock = (Void1_t)PatchSlot((void**)(VT_HITMAN + 0x314), hUnlock);
}
