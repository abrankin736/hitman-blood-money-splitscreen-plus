// Climbing, second line (report 66: everybody was pulled to the balcony one player jumped from). What a 47 climbs is one value
// for the whole game (0x9AFB24; SwitchTo keeps one for each player). Every kind of climbing asks "do I want control?" (slot 15 of
// its table,
// guide: WantControl), and pipes, ladders and balconies say yes at once if that value names a place of their kind, however far
// away it is. So it is checked here once more, for the 47 who is being asked (+0x38):
//  it has to be his turn, and a place he did not go to himself does not count. A balcony is only ever entered through its own
//      WantControl, after which he is in state 23 until the jump is over. climbnet=0: off.
static int g_climbNet;
static u32* const GUIDE = (u32*)0x9AFB24;

static bool FarGuide(u8* g, int i) {
    float w[3];
    WorldPos(P[i].geom, w);
    float best = 1e12f;
    for (int at : { 0x34, 0x6C, 0x78 }) {
        float* p = (float*)(g + at);
        float d = Gap(p, w);
        if (d < best) best = d;
    }
    float* s = (float*)(g + 0x40);
    return best > 500 + fabsf(s[0]) + fabsf(s[1]) + fabsf(s[2]);
}

typedef bool(__fastcall* Want_t)(u8*, void*, float*, float*, float*);
static Want_t oWant[9];

template<int K> static bool __fastcall hWant(u8* t, void* e, float* m, float* p, float* speed) {
    int i = g_n > 1 ? IndexOf(*(u8**)(t + 0x38)) : 0;
    if (!i || !g_climbNet) return oWant[K](t, e, m, p, speed);
    int was = 0;
    if (i != g_player) {
        static int said;
        if (said++ < 40) Log("CLIMB: player %d is asked in the turn of player %d (kind %d)", i, g_player, K);
        was = SwitchTo(i);
    }
    if (u8* g = (u8*)GUIDE[0]) {
        int kind = Readable(g, 0xBC) ? *(int*)(g + 0x88) : -1;
        bool wrong = kind < 0 || (kind == 8 ? State(P[i].geom) != 23 : FarGuide(g, i));
        if (wrong) {
            static int said;
            if (said++ < 60) {
                float w[3];
                WorldPos(P[i].geom, w);
                Log("CLIMB: player %d (state %d, at %.0f %.0f %.0f) would be put on a place of kind %d that is not his ('%s'), refused",
                    i, State(P[i].geom), w[0], w[1], w[2], kind, kind < 0 ? "gone" : GeomName(g));
            }
            GUIDE[0] = GUIDE[1] = 0;
        }
    }
    static int log = Ini("climblog", 0);
    float last[3];
    if (K == 8 && log) memcpy(last, t + 0x4DC, 12);
    bool r = oWant[K](t, e, m, p, speed);
    if (K == 8 && log && !r && speed[0] * speed[0] + speed[2] * speed[2] > 0.0001f) {
        static int said;
        u8* h = P[i].geom;
        auto yes = [&](int slot) { return ((bool(__fastcall*)(void*, void*))(*(void***)h)[slot / 4])(h, 0); };
        float z[3] = { 0, 0, 1 }, a[3];
        WorldPos(h, a);
        ((void(__fastcall*)(void*, void*, float*))0x4E5E30)(*(u8**)(*(u8**)(h + 0xB50) + 0x24), 0, z);
        float* mv = (float*)(h + 0x79C);
        if (said++ < 60)
            Log("climb: player %d at %.0f %.0f %.0f not onto the balcony: runs %d, speed %.3f %.3f %.3f, the time before %.3f %.3f %.3f, first person %d, ground %d, moves %.2f %.2f %.2f, camera %.2f %.2f %.2f",
                i, a[0], a[1], a[2], yes(0x3D4), speed[0], speed[1], speed[2], last[0], last[1], last[2], yes(0x540), yes(0x568),
                mv[0], mv[1], mv[2], z[0], z[1], z[2]);
    }
    if (r && K == 8 && State(P[i].geom) != 23)
        Log("climb: player %d jumps from a balcony%s", i, P[i].first ? " (first person)" : "");
    if (was) SwitchTo(was);
    return r;
}

// A 47 who is suddenly somewhere else, with what is needed to see why.
static void LeapFrame() {
    static float at[MAXP + 1][3];
    static bool known[MAXP + 1];
    static int said;
    for (int i = 1; i <= MAXP; i++) {
        if (i > g_n) {
            known[i] = false;
            continue;
        }
        float w[3];
        WorldPos(P[i].geom, w);
        if (known[i] && Gap(w, at[i]) > 200 && said < 200) {
            said++;
            Log("LEAP: player %d from %.0f %.0f %.0f to %.0f %.0f %.0f, state %d, climbs %lx", i, at[i][0], at[i][1], at[i][2],
                w[0], w[1], w[2], State(P[i].geom), i == g_player ? GUIDE[0] : P[i].guide[0]);
        }
        memcpy(at[i], w, 12);
        known[i] = true;
    }
}

static void ClimbHook() {
    g_climbNet = Ini("climbnet", 1);

    struct {
        u32 table, want;
        void* to;
    } H[] = { { 0x79359C, 0x62A9D0, hWant<0> }, { 0x793664, 0x622410, hWant<1> }, { 0x793854, 0x629050, hWant<2> },
              { 0x793924, 0x6292A0, hWant<3> }, { 0x793A94, 0x62AF60, hWant<4> }, { 0x793B8C, 0x623850, hWant<5> },
              { 0x793D9C, 0x624B40, hWant<6> }, { 0x793F04, 0x6251F0, hWant<7> }, { 0x7940C4, 0x6297A0, hWant<8> } };

    for (int k = 0; k < 9; k++)
        if (*(u32*)(H[k].table + 60) == H[k].want)
            oWant[k] = (Want_t)PatchSlot((void**)(H[k].table + 60), H[k].to);
        else
            Log("climbing %d: code differs", k);
}
