// Whose body somebody has (issue 114, agreed on 31 December): each player that of any person of the mission, women too, and a few
// people that of 47. Two boxes of the Randomiser, off at first.
// The people: for all clothes that can be taken a mission has a finished body of 47 in them, "Ground" in the ZHM3HmAs that a
// person
// names at +0x904 (guide: ZHitman3::ChangeIntoNewClothes). So a waiter becomes 47 as a waiter; clothes are still what they seem,
// and
// the tie is part of them, while that of his own suit is an object of its own that others would lack.
// The players: guards see 47 in his suit as before. In a disguise he looks as always; back in his own suit he is the other one
// again, unless the box for disguises is set (issue 129): only the figure is another, what he wears is known elsewhere.
static struct {
    u32 figure;  // the body he gets
    int variant;
} g_like[MAXP + 1];

static struct RaAlike {
    u32 ref, figure;  // who, and 47 in the clothes of this person
    int variant;
    RaLook was;
} g_raAlike[12];

static int g_raAlikes;

static void RaBodyTo(u8* g, u32 figure, int variant) {
    ((void(__fastcall*)(void*, void*, u32))(*(void***)g)[0x28C / 4])(g, 0, figure);
    ((void(__fastcall*)(void*, void*, int))(*(void***)g)[0x2C4 / 4])(g, 0, 1);
    *(int*)(g + 0x4C) = variant;
    u8* draw = ((u8 * (__cdecl*)())0x4682D0)();
    ((void(__fastcall*)(void*, void*, void*, int))(*(void***)draw)[0x68 / 4])(draw, 0, *(void**)(g + 4), 1);
}

static u32 RaFigure(u8* g) { return *(u32*)(*(u8**)(g + 4) + 0x68); }

// 47 in the clothes of this person; 0: nobody can take them
static u32 RaAs47(u8* g, int* variant) {
    const u32 ref = *(u32*)(g + 0x904);
    u8* as = ref ? GeomOf(ref) : 0;
    if (!as || !Readable(as, 0x50)) return 0;
    u8* ground = ((u8 * (__fastcall*)(void*, void*, const char*, int))(*(void***)as)[0x1EC / 4])(as, 0, "Ground", 0);
    if (!ground || !Readable(ground, 0x50)) return 0;
    *variant = *(int*)(ground + 0x4C);
    return RaFigure(ground);
}

static bool RaMine(int i) { return Opt(SuitLeft(i) ? O_RWORN : O_RBODY) != 0; }  // he has the other body now

static void RaLike(bool fresh) {
    static u8* all[900];
    const bool people = Opt(O_RALIKE), me = Opt(O_RBODY) || Opt(O_RWORN);
    if (!people) g_raAlikes = 0;
    if (fresh || !me) memset(g_like, 0, sizeof g_like);
    if (!people && !me) return;
    const int n = Everybody(all, 900);
    g_ra.seed = g_ra.number * 7129 + 47;
    for (int k = 0; k < 5; k++) RaRand(2);
    std::vector<u8*> can;
    for (int k = 0; k < n; k++)
        // the empty wheelchair of Requiem counts as a person
        if (*(int*)(all[k] + 0x900) != 4 && !HasWord(WhoIs(all[k]), "WheelChair_")) can.push_back(all[k]);
    for (int i = 1; me && i <= g_n && !can.empty(); i++) {
        u8 *g = can[RaRand((u32)can.size())], *p = P[i].geom;
        // the dead are drawn too and what is known is kept, so that he is the same one after loading
        if (!g_like[i].figure) {
            g_like[i] = { RaFigure(g), *(int*)(g + 0x4C) };
            // even: somebody without his clothes, one after himself dressed (guide: OnChangeNude adds one)
            if (*(int*)(g + 0xB4C) && g_like[i].variant > 1 && g_like[i].variant % 2 == 0) g_like[i].variant--;
        }
        if (RaMine(i)) RaBodyTo(p, g_like[i].figure, g_like[i].variant);  // else once he changes
        Log("randomiser: player %d has the body of '%s' (figure %x, variant %d)%s; clothes %p, own %p", i, WhoIs(g),
            g_like[i].figure, g_like[i].variant, RaMine(i) ? "" : ", not in these clothes", *(void**)(p + 0xFD0),
            *(void**)(p + 0xFD4));
    }
    if (people && fresh) {
        g_raAlikes = 0;
        const int want = max(1, min((int)(sizeof g_raAlike / sizeof *g_raAlike), (int)can.size() / 8));
        while (g_raAlikes < want && !can.empty()) {
            const u32 at = RaRand((u32)can.size());
            u8* g = can[at];
            can.erase(can.begin() + at);
            int variant = 0;
            const u32 figure = RaAs47(g, &variant);
            if (figure && !Dead_(g)) g_raAlike[g_raAlikes++] = { RefOf(g), figure, variant, RaLookOf(g) };
        }
    }
    for (int k = 0; k < g_raAlikes; k++)
        if (u8* g = RaBody(g_raAlike[k].ref)) {
            // figure: a file with many people in it; variant: which of them
            Log("randomiser: '%s' looks like 47 in these clothes (figure %x, variant %d, was %x, %d)", WhoIs(g),
                g_raAlike[k].figure, g_raAlike[k].variant, RaFigure(g), *(int*)(g + 0x4C));
            RaBodyTo(g, g_raAlike[k].figure, g_raAlike[k].variant);
            // 47's body has no variant without clothes: that comes with the old look (RaLikeFrame)
            *(int*)(g + 0xB4C) = 0;
        }
}

static void RaLikeFrame() {
    if (g_frame % 15) return;
    for (int i = 1; i <= g_n; i++) {
        const auto& l = g_like[i];
        if (!l.figure || !P[i].geom || !RaMine(i) || (RaFigure(P[i].geom) == l.figure && *(int*)(P[i].geom + 0x4C) == l.variant))
            continue;
        Log("randomiser: player %d has changed his clothes (%s): the other body again", i,
            SuitLeft(i) ? "a disguise" : "his suit");
        RaBodyTo(P[i].geom, l.figure, l.variant);
    }
    for (int k = 0; k < g_raAlikes; k++) {
        RaAlike& a = g_raAlike[k];
        u8* g = a.ref ? RaBody(a.ref) : 0;
        if (!g || (g[0xA3C] & 4) || !a.figure) continue;  // +0xA3C bit 4: wears his clothes (guide: OnChangeNude, PC 0x6393C0)
        const u32 clothes = *(u32*)(g + 0x904);
        RaWear(g, a.was);
        *(u32*)(g + 0x904) = clothes;
        if (a.was.variants) *(int*)(g + 0x4C) = a.was.variant + 1;
        Log("randomiser: the clothes of '%s' are gone, and 47's looks with them", WhoIs(g));
        a.ref = 0;
    }
}

// his tie belongs to his own body. Asked of the body itself: what was drawn by lot stays known after the Randomiser is left, and
// in
// the next ordinary mission 47 had no tie (report 305). tieasks=0: as before
static bool RaOther(void* p) {
    static const bool asks = Ini("tieasks", 1) != 0;
    for (int i = 1; i <= g_n; i++)
        if (P[i].geom == p) return g_like[i].figure && !SuitLeft(i) && (!asks || RaFigure((u8*)p) == g_like[i].figure);
    return false;
}

typedef void(__fastcall* TieState_t)(void*, void*);
static TieState_t oTieState;

static void __fastcall hTieState(void* t, void* e) {  // guide: HandleTieState, once a frame
    oTieState(t, e);
    if (u8* tie = *(u8**)((u8*)t + 0xFD8))
        if (RaOther(t)) tie[0xB0] = tie[0xB1] = 1;
}

static void LikeHook() {
    static const u8 state[] = { 0x56, 0x8B, 0xF1, 0x8B, 0x86, 0xD8, 0x0F, 0, 0 };
    if (!Detour(0x5F3270, state, 9, (void*)hTieState, (void**)&oTieState)) Log("randomiser: ties: code differs");
}
