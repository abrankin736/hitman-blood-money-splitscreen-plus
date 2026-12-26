// A cut scene or conversation of one player, while the others play on. Two things the original never needed (reports 70, 71, 72):
// nobody could shoot anybody during a scene, and there was no second display.
// 1. He goes down, or somebody kills the other one in it: then it ends, the way the "skip" button does it. For conversations
// StopDialog 0x6450F0 (tells the script, then 0x644AB0 gives back camera, controls and sound); for scenes the performers' list
//    gets "CutSequence_End" (its own clean-up gives everybody his body back) and the scene's camera is switched off, which tells
//        the player of scenes, and that one whoever asked for it. Off: cutdown=0.
// 2. Subtitles (guide: ZOSD::SetSubtitle, PC 0x6616F0; display +0x13 "there are some") take the place of health and weapon in
// every view. They are now shown to the one whose scene it is, the others keep their display. Off: subown=0.
static int g_subOf;
typedef void(__fastcall* Sub_t)(void*, void*, const char*, float);
static Sub_t oSub;

static bool CutDead(u8* g) { return g && Readable(g, 0x400) && Dead_(g); }

static void TalkDrop(u8* t, u8* g) {  // who is dead is left out of the tidying up: it would stop his fall
    // his weight among the others, given back here because the game would ask the one left out
    for (int at : { 0x30, 0x34 })
        if (*(u8**)(t + at) == g) {
            if (t[0x54] & 0x40) {
                t[0x54] &= ~0x40;
                if (IndexOf(*(u8**)(t + 0x30)) || IndexOf(*(u8**)(t + 0x34)))
                    ((void(__fastcall*)(void*, void*, float))0x527F60)(P[g_talker].geom, 0, 1.0f);
            }
            ((void(__fastcall*)(void*, void*, int))0x51E520)(g, 0, 1);
            g[0x3CC] &= ~1;
            if (u8* m = *(u8**)(g + 0x6C)) *(float*)(m + 0xF0) = 0;
            *(u8**)(t + at) = 0;
        }
}

static void TalkCheck() {
    u8* t = g_talkNow;
    if (!t) return;
    if (!Readable(t, 0x70) || (!(t[0x54] & 1) && !(t[0x55] & 4))) {
        g_talkNow = 0;
        return;
    }
    u8 *a = *(u8**)(t + 0x30), *b = *(u8**)(t + 0x34), *other = IndexOf(a) ? b : a;
    int w = g_talker;
    if (w < 1 || w > g_n || (!IndexOf(a) && !IndexOf(b))) return;
    bool down = !Fit(w), dead = CutDead(other);
    if (!down && !dead) return;
    Log("conversation of player %d ends: %s", w, down ? "he is down" : "the other one is dead");
    g_talkNow = 0;
    // the second: a dead one never answers that he is ready
    AsPlayer(w, [&] {
        if (Gone(w)) TalkDrop(t, P[w].geom);
        if (dead) TalkDrop(t, other);
        if (t[0x54] & 1 && !(t[0x55] & 4)) ((Void1_t)0x6450F0)(t, 0);
        if ((t[0x54] & 1) || (t[0x55] & 4)) ((Void1_t)0x644AB0)(t, 0);
    });
    // the text fades with the clock of the game, which stands still if this death ends the mission
    if (u8* o = (u8*)Osd()) o[0x13] = 0;
    if (g_talkGuard) g_talkGuard->hush = GetTickCount();
    g_talkGuard = 0;
    Log("  running %d, waiting %d, controls of player %d locked %d times", t[0x54] & 1, t[0x55] >> 2 & 1, w,
        *(int*)(P[w].geom + 0x5A0));
}

// who takes part and was alive at the start (a body can belong to a scene as well)
static u8* g_cast[24];
static int g_casts;
static u8* g_castOf;

static void CastAdd(u8* g) {
    if (!g || !Readable(g, 0x400) || *(u32*)g != 0x795334 || IndexOf(g) || Dead_(g)) return;
    for (int j = 0; j < g_casts; j++)
        if (g_cast[j] == g) return;
    if (g_casts < 24) {
        g_cast[g_casts++] = g;
        Log("  scene: '%s' takes part", GeomName(g));
    }
}

// the scene names its performers when a part begins (0x5300E0, 0x52FB10): the person, or the group he stands in
static void CastRef(u32 ref) {
    if (g_n < 2 || !g_filmWho || !ref) return;
    if (g_castOf != g_filmEv) g_castOf = g_filmEv, g_casts = 0;
    u8* b = BaseOf(ref);
    u8* g = b ? *(u8**)(b + 0x60) : 0;
    if (!g || !Readable(g, 4)) return;
    if (*(u32*)g == 0x795334) {
        CastAdd(g);
        return;
    }
    static u8* o[600];
    int n = People(o, 600);
    for (int k = 0; k < n; k++) {
        u8* p = *(u8**)(o[k] + 0x18);
        if (p && p == b) CastAdd(o[k]);
    }
}

static void CastNote(u8* ev) {
    if (g_castOf != ev) g_castOf = ev, g_casts = 0;
    if (g_filmMan && !g_casts) CastAdd(g_filmMan->geom);
}

static void FilmStop(u8* ev, int w) {
    u8* g = *(u8**)(ev + 0x24);
    int now = *(int*)(ev + 0x5C) - 2;
    u32 list = 0;
    if (now >= 0) {
        void* tab = *(void**)(g + 0x10);
        list = (*(u32(__fastcall***)(void*, void*, int))tab)[0x34 / 4](tab, 0, now);
    }
    static u32 end;
    void* sys = *(void**)(*(u8**)0x81F820 + 0xB8);
    // "CutSequence_End"
    if (!end)
        end = (*(u32(__fastcall***)(void*, void*, const char*, int, const char*, int))sys)[0x78 / 4](
                  sys, 0, (const char*)0x774328, 0, (const char*)0x77A1AC, 0) &
              0xFFFF;
    ev[0x6C] = ev[0x6D] = 0;
    *(int*)(ev + 0x5C) = 1000;  // no next part
    AsPlayer(w, [&] {
        if (list) (*(int(__fastcall***)(void*, void*, u32, u32, void*))g)[0x124 / 4](g, 0, list, end, 0);
    });
    if (g_film.ev) hFilmCam(g_film.ev, 0, *(unsigned short*)(g_film.ev + 0x32), 0);
    if (g_filmEv == ev && FilmBusy(ev)) hFilmOrder(ev, 0, *(unsigned short*)(ev + 0x34), 0);
}

static void FilmCheck() {
    u8* ev = g_filmEv;
    int w = g_filmWho;
    if (!ev || w < 1 || w > g_n || !FilmBusy(ev)) {
        g_castOf = 0;
        return;
    }
    CastNote(ev);
    u8* dead = 0;
    for (int j = 0; j < g_casts && !dead; j++)
        if (CutDead(g_cast[j]) && HurtBy(g_cast[j])) dead = g_cast[j];
    bool down = !Fit(w);
    if (!down && !dead) return;
    Log("scene of player %d ends: %s%s", w, down ? "he is down" : "dead: ", down ? "" : GeomName(dead));
    FilmStop(ev, w);
    Log("  count %d, running %d, player %d in a scene %d, controls locked %d times", FilmCount(), FilmBusy(ev), w,
        P[w].geom[0x88], *(int*)(P[w].geom + 0x5A0));
}

static void CutFrame() {
    static int on = Ini("cutdown", 1);
    if (int subs = Ini("subs", 0)) *(u8*)0x8ABA9C = subs == 1;
    if (!on || g_n < 2 || Paused()) return;
    TalkCheck();
    FilmCheck();
}

static void __fastcall hSub(void* t, void* e, const char* s, float time) {
    u32 from = (u32)_ReturnAddress();
    int i = IndexOf(Current().ptr);
    g_subOf = g_n < 2                               ? 0
              : from >= 0x645390 && from < 0x645870 ? g_talker
              : from >= 0x60C000 && from < 0x60D000 ? i
              : g_film.cam                          ? g_film.who
                                                    : g_filmWho;
    static int said;
    if (said++ < 60) Log("subtitle for %s%d: %.60s", g_subOf ? "player " : "everybody, ", g_subOf, s && Readable(s, 8) ? s : "-");
    oSub(t, e, s, time);
}

// while the picture of player v gets its display
SubsKeep::SubsKeep(u8* osd, int v) : o(0) {
    static int on = Ini("subown", 1);
    if (on && v && g_subOf && g_subOf != v && osd[0x13]) o = osd, was = osd[0x13], osd[0x13] = 0;
}

// The map and the end of a conversation wipe the subtitle (guide: CIngameMap::OnWindowOpen, DeactivateCurrentCameraMode): with
// one
// 47 it is always his own. Now nobody wipes that of another player's scene, and the live map wipes none.
static void __fastcall hSubWipe(void* osd, void* e) {
    if (g_mapMute) return;
    int i = g_n > 1 ? IndexOf(Current().ptr) : 0;
    if (i && g_subOf && g_subOf != i && ((u8*)osd)[0x13]) return;
    ((Void1_t)0x660190)(osd, 0);
}

static void CutHook() {
    if (!PatchCall(0x667CEE, 0x660190, (void*)hSubWipe) || !PatchCall(0x5DF435, 0x660190, (void*)hSubWipe))
        Log("subtitles: wiped in another way");
    static const u8 b[] = { 0x53, 0x8A, 0x1D, 0x9C, 0xBA, 0x8A, 0 };
    if (!Detour(0x6616F0, b, sizeof b, hSub, (void**)&oSub)) Log("subtitles: the program looks different");
}
