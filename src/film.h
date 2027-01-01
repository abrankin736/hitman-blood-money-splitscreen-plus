// Cut scenes in the middle of a mission belong to the player who sets them off (reported: the cloakroom of Curtains Down played
// for everybody). The others play on in their own views.
// Guide: ZCutSequencePlayer (PC table 0x77A214: orders 0x543D50, every frame 0x543CF0, plays 0x5432B0), ZCutSequenceCamera
// (0x77A104: orders 0x543F60, on 0x543870, off 0x543AE0), CCutSequenceList (bodies 0x5325F0, 0x5300E0, 0x52FB10).
// The original has one view: a scene switches every other camera off, puts its own on the window, counts "a scene is running"
// (window +0x300, asked by the display, the controls, the body and the drawing code) and moves the sound to its camera.
// Here: both cameras stay on between the pictures, each view uses only its own; the count is 1 in the turn and the view of
// whoever watches, 0 for the others; the sound stays with the players. The scene plays with the body and in the clothes of the
// player who watches.
// Scenes without somebody who set them off (nothing given with the order: the way out of M01, M03, M11), the films at the start
// and M13 (the end of the game) stay for everybody.
struct Film {
    u8 *cam, *ev;
    int who;
    bool off;
};

static Film g_film;
static int g_filmWho, g_filmTest;
static u8* g_filmEv;
static Guard* g_filmMan;
static u8* g_films[32];
static int g_filmN;
static bool g_filmCamBack;

static int& FilmCount() { return *(int*)(Drawer() + 0x300); }

static bool FilmAll() { return g_n > 1 && FilmCount() > 0 && !g_film.cam; }

static void FilmTurn(int who) {
    if (g_film.cam) FilmCount() = who == g_film.who;
}

// The window with the count lives longer than a level (guide: CutSequence2, the destructor of the scene's camera does nothing).
// With one 47 nobody dies during a scene; with several a level can be left while one runs (report 63: restart after a death).
// Then the count, the scene's camera in the window's list and the camera as the ear of the sound stay behind, all of a level that
// is gone. So the camera is switched off first, by the game's own order, while everything still exists.
// A precaution (derived): run fe2 (filmend=0) went through such a restart without a crash or a visible fault.
static u8* g_filmOn[8];
static int g_filmOns;
static Command_t oFilmCam;

static void FilmNote(u8* ev, bool on) {
    for (int k = 0; k < g_filmOns; k++)
        if (g_filmOn[k] == ev) {
            if (!on) g_filmOn[k] = g_filmOn[--g_filmOns];
            return;
        }
    if (on && g_filmOns < 8) g_filmOn[g_filmOns++] = ev;
}

static void FilmForget() {
    g_talkNow = 0;
    g_film = {};
    g_filmWho = 0;
    g_filmEv = 0;
    g_filmN = 0;
    g_filmMan = 0;
    g_filmOns = 0;
    g_filmAs = 0;
    g_filmCamBack = false;
}

static void FilmView(int side) {  // side 0: after the view
    if (!g_film.cam) return;
    static u32 had;
    u32 &m = *(u32*)(CamGeom() + 0x2C), &c = *(u32*)(g_film.cam + 0x2C);
    if (!side) {
        if (g_film.off) m |= had;
        g_film.off = false;
        c |= 0x20;
        return;
    }
    if (side == g_film.who) {
        had = m & 0x20;
        g_film.off = true;
        m &= ~0x20u;
        c |= 0x20;
    } else
        c &= ~0x20u;
}

// The endings of M01, M03 and M11 are scenes of an older kind (guide: ZCutSequence, cutsequence.cpp) that never come through
// hFilmOrder. They follow the way out, so the one who took it is remembered.
static int g_leaver;
static LONG g_leaverOf = -1;

static void Leaves(int i) {
    g_leaver = i;
    g_leaverOf = g_changes;
}

static bool Fit(int i);

static int Leaver() {
    static int on = Ini("allscene", 1);
    if (!on || g_leaverOf != g_changes || g_leaver < 1 || g_leaver > g_n) return 0;
    if (Fit(g_leaver)) return g_leaver;
    for (int i = 1; i <= g_n; i++)
        if (Fit(i)) return i;
    return 0;
}

static u32 Film47(u32 ref) {  // the scenes name player 1's 47, or the group he stands in
    int w = g_film.cam ? g_film.who : g_filmWho ? g_filmWho : g_filmAs ? g_filmAs : Leaver();
    if (w < 2 || w > g_n || !ref) return ref;
    u8* b = BaseOf(ref);
    u8* g = b ? *(u8**)(b + 0x60) : 0;
    if (!g) return ref;
    for (u8* own : { P[1].geom, P[1].grp })
        if (g == own) {
            u32 r = IdOf(*(u8**)((own == P[1].geom ? P[w].geom : P[w].grp) + 4));
            static int said;
            if (said++ < 30) Log("  scene: body %lx of player 1 is played by %lx of player %d", ref, r, w);
            return r;
        }
    return ref;
}

static void CastRef(u32 ref);  // cut.h
typedef u32(__fastcall* Body_t)(void*, void*, u32);

static u32 __fastcall hFilmBody(void* t, void* e, u32 ref) {
    CastRef(ref);
    return Film47(((Body_t)0x5300E0)(t, 0, ref));
}

static u32 __fastcall hFilmHide(void* t, void* e, u32 ref) {
    CastRef(ref);
    return Film47(((Body_t)0x52FB10)(t, 0, ref));
}

// whose scene is it? The one who stands with the person that starts it; without a person whoever's turn it is
static int FilmWho(void* data) {
    if (g_filmTest) {
        int w = g_filmTest;
        g_filmTest = 0;
        return w;
    }
    if (g_n < 2 || !Opt(O_OWNFILM) || SceneIs("\\M13")) return 0;
    // The end of a conversation starts it and names nobody (the gate of M00: Dialog__Setnotifytarget with an empty name): it
    // belongs to the one who talked.
    // Some scenes come with no name at all or one that is not there any more; then it counts only right after a conversation.
    const bool named = data && Readable(data, 4) && *(u32*)data;
    if (!named || !GeomOf(*(u32*)data)) {
        const DWORD ago = GetTickCount() - g_talkSeen;
        Log("a scene without a name (%p, %x), %lu ms after the talk of player %d", data, named ? *(u32*)data : 0, ago,
            g_talkLast);
        if (ago < 1500 && g_talkLast >= 1 && g_talkLast <= g_n && Fit(g_talkLast)) return g_talkLast;
        if (!named) return 0;
    }
    // the helicopter: the way out names the mission itself
    u8* a = GeomOf(*(u32*)data);
    if (a && SceneIs("\\M02_"))
        if (u8* lc = *(u8**)(GameData() + 0xA48))
            if (a == *(u8**)(lc + 0x24)) return 0;
    int now = IndexOf(Current().ptr), best = max(1, now);
    if (a && *(u32*)a == 0x795334) {
        if (Guard* g = GuardOf(a))
            if (g->talks && g->talks == g->who && (!g->hush || GetTickCount() - g->hush < 4000)) return g->who;
        float p[3], q[3], most = 1e12f;
        WorldPos(a, p);
        for (int i = 1; i <= g_n; i++) {
            WorldPos(P[i].geom, q);
            float d = Gap(p, q);
            if (i == now) d *= 0.67f;
            if (Fit(i) && d < most) most = d, best = i;
        }
    }
    return best;
}

// Scenes for everybody (the way out of M01, M03 and M11, the end of the game; report 82). They were made for one 47:
// 1. They always took player 1's body, also when somebody else left or player 1 was dead. Now it is the one who sets it off, in
// M13 player 1, and never a dead one.
// 2. A map that was open or closed during it brought back player 1's camera (guide: CIngameMap::OnWindowClose) in front of it.
// The other players may stand about in the picture (owner, 26 December: "showing more 47s ... is fine").
// allscene=0: 1 as before.
static int FilmActor() {
    static int on = Ini("allscene", 1);
    if (!on) return 0;
    int c = SceneIs("\\M13") ? 1 : IndexOf(Current().ptr);
    if (c && Fit(c)) return c;
    for (int i = 1; i <= g_n; i++)
        if (Fit(i)) return i;
    return 0;
}

// the map was closed during a scene for everybody
static void FilmKeepsView() {
    if (!FilmAll() || !g_cam) return;
    *(u32*)(CamGeom() + 0x2C) &= ~0x20u;
    g_filmCamBack = true;
    Log("the map is closed during a scene for everybody: the player's camera waits until it is over");
}

static void FilmViewBack() {  // it is over: the game only switches on what was on when it began, and that was the map
    if (!g_filmCamBack || FilmCount() > 0) return;
    g_filmCamBack = false;
    if (g_mapOf || !g_cam) return;
    if (g_map)
        for (u32 at : { 0xC0u, 0xC4u, 0xC8u, 0xCCu, 0xD4u })
            if (u8* c = at == 0xD4 && !*(u32*)(g_map + 0x1AC) ? 0 : GeomOf(*(u32*)(g_map + at))) *(u32*)(c + 0x2C) &= ~0x20u;
    *(u32*)(CamGeom() + 0x2C) |= 0x20;
    Log("the scene is over, the player's camera is on again");
}

// he deals with nobody else until it is over: what he hands over at the end goes to the right one
static void FilmMan(void* data, int w) {
    g_filmMan = 0;
    u8* a = data && Readable(data, 4) ? GeomOf(*(u32*)data) : 0;
    if (!a || *(u32*)a != 0x795334) return;
    if (Guard* g = GuardOf(a)) {
        if (g->who != w) Turn2(g, w, 0);
        g->talks = w;
        g->hush = 0;
        g_filmMan = g;
    }
}

static bool g_lvAsks;
static Command_t oFilmOrder;
static Void1_t oFilmFrame;

static bool FilmBusy(u8* ev) { return ev[0x58] || ev[0x6C] || ev[0x6D]; }  // plays, or waits for its sound

static int __fastcall hFilmOrder(u8* ev, void* e, u32 msg, void* data) {
    msg &= 0xFFFF;
    bool start = msg && msg == *(unsigned short*)(ev + 0x38), end = msg && msg == *(unsigned short*)(ev + 0x34);
    if (g_n < 2 || !(start || end)) return oFilmOrder(ev, e, msg, data);
    int r = 0;
    const char* name = GeomName(*(u8**)(ev + 0x24));
    if (start && g_film.cam) {
        int& c = FilmCount();
        int was = c;
        c = 1;
        r = oFilmOrder(ev, e, msg, data);
        if (g_film.cam) c = was;
        Log("scene '%s' waits for the one that is running", name);
        return r;
    }
    if (start) {
        int w = FilmWho(data);
        g_filmWho = w;
        g_filmEv = ev;
        g_filmAs = w ? 0 : FilmActor();
        if (w) FilmMan(data, w);
        Log("scene '%s' for %s%d (turn of %d), body of player %d, map of %d", name, w ? "player " : "everybody, ", w, g_player,
            w ? w : max(1, g_filmAs), g_mapOf);
    }
    int w = ev == g_filmEv ? g_filmWho : 0;
    if (w)
        AsPlayer(w, [&] { r = oFilmOrder(ev, e, msg, data); });
    else
        r = oFilmOrder(ev, e, msg, data);
    if (ev == g_filmEv && !FilmBusy(ev)) {
        Log("scene '%s' %s", name, end ? "is over" : "did not start");
        g_filmWho = 0;
        g_filmEv = 0;
        g_filmAs = 0;
        if (g_filmMan) g_filmMan->hush = GetTickCount();
        g_filmMan = 0;
    }
    return r;
}

static void __fastcall hFilmFrame(u8* ev, void* e) {
    bool known = false;
    for (int i = 0; i < g_filmN; i++) known |= g_films[i] == ev;
    if (!known && g_filmN < 32) {
        g_films[g_filmN++] = ev;
        Log("scene %d of this level: '%s'", g_filmN, GeomName(*(u8**)(ev + 0x24)));
    }
    // how long each one runs, alone as well: to compare with the original
    static DWORD since[32];
    for (int i = 0; i < g_filmN; i++)
        if (g_films[i] == ev && FilmBusy(ev) != (since[i] != 0)) {
            if (since[i]) Log("film %d ran for %.1f s", i + 1, (GetTickCount() - since[i]) / 1000.0f);
            since[i] = FilmBusy(ev) ? GetTickCount() : 0;
        }
    if (g_n > 1 && g_filmWho && ev == g_filmEv && (ev[0x6C] || ev[0x6D]))
        AsPlayer(g_filmWho, [&] { oFilmFrame(ev, e); });
    else
        oFilmFrame(ev, e);
}

// "Which is camera number 0?" (window, slot 0x98; guide: ZRender::GetCamera): during a scene that is the scene's own. The
// original asks it to move the camera along with its 47 (ZHitman3::SetGroupPos, PC 0x5F7DAC), for walking (ZPlayer::GetCamera,
// 0x527F4F) and for aiming (0x6313CF, 0x631470; 0x65B38B), and does none of them during a scene, because its one 47 stands
// still. Here the others play on: their cameras stayed where they were until the scene was over (report 132). They get the
// camera of the players. scenecam=0: as before.
typedef u32(__fastcall* CamNo_t)(void*, void*, int);
static CamNo_t oCamNo;

static u32 __fastcall hCamNo(void* t, void* e, int k) {
    u32 from = (u32)_ReturnAddress(), r = oCamNo(t, e, k);
    if (k || !g_film.cam || !g_cam || g_player == g_film.who || g_player < 1 || g_player > g_n) return r;
    if (from != 0x5F7DB2 && from != 0x527F55 && from != 0x6313D5 && from != 0x631476 && from != 0x65B391) return r;
    u32 own = RefOf(CamGeom());
    static int said;
    if (own && own != r && said++ < 12)
        Log("a scene of player %d runs: player %d keeps his own camera (asked at %lx)", g_film.who, g_player, from);
    return own ? own : r;
}

static void FilmCamHook(void* win) {
    static int on = Ini("scenecam", 1);
    if (!on || oCamNo) return;
    void** slot = *(void***)win + 0x98 / 4;
    oCamNo = (CamNo_t)*slot;
    PatchSlot(slot, hCamNo);
}

static int __fastcall hFilmCam(u8* ev, void* e, u32 msg, void* data) {
    msg &= 0xFFFF;
    bool on = msg && (msg == *(unsigned short*)(ev + 0x34) || msg == *(unsigned short*)(ev + 0x30)),
         off = msg && msg == *(unsigned short*)(ev + 0x32);
    int r = 0;
    if (on || off) FilmNote(ev, on);
    // below zero the game stops itself (int3 at 0x543BAF)
    if (off && FilmCount() < 1 && g_film.ev != ev) {
        Log("scene camera '%s' goes off with a count of %d, set to 1", GeomName(*(u8**)(ev + 0x24)), FilmCount());
        FilmCount() = 1;
    }
    if (g_n < 2 || !g_cam || !(on ? g_filmWho != 0 : off && g_film.ev == ev)) {
        // It sets the camera of the current 47 to "over the shoulder" and back again. It may start in anybody's turn, but it
        // ends in nobody's, which is player 1's.
        if (on && g_n > 1 && g_cam)
            AsPlayer(1, [&] { r = oFilmCam(ev, e, msg, data); });
        else
            r = oFilmCam(ev, e, msg, data);
        if (off && g_n > 1) FilmViewBack();
        return r;
    }
    // the game counts down itself and may start the next one at once
    if (off) {
        int w = g_film.who;
        AsPlayer(w, [&] {
            FilmCount() = 1;
            g_film = {};
            r = oFilmCam(ev, e, msg, data);
        });
        return r;
    }
    void* win = Drawer();
    FilmCamHook(win);
    void* tab = ((void*(__fastcall*)(void*, void*))(*(u32**)win)[0x7C / 4])(win, 0);
    u8* was[16];
    int n = 0;
    if (tab) {
        u32* vt = *(u32**)tab;
        u32 run[8] = {};
        typedef u32(__fastcall * Run_t)(void*, void*, void*);
        ((Run_t)vt[0x50 / 4])(tab, 0, run);
        u32 ref = ((Run_t)vt[0x60 / 4])(tab, 0, run);
        for (int k = 0; run[0] && k < 40; k++, ref = ((Run_t)vt[0x60 / 4])(tab, 0, run)) {
            u8* g = GeomOf(ref);
            if (g && (*(u32*)(g + 0x2C) & 0x20) && n < 16) was[n++] = g;
        }
    }
    int w = g_filmWho;
    AsPlayer(w, [&] { r = oFilmCam(ev, e, msg, data); });
    g_film = { *(u8**)(ev + 0x24), ev, w, false };
    for (int i = 0; i < n; i++) *(u32*)(was[i] + 0x2C) |= 0x20;
    FilmTurn(g_player);
    if (void* snd = *(void**)(Sys() + 0xB0C)) {
        u32* vt = *(u32**)snd;
        ((void(__fastcall*)(void*, void*, void*))vt[0xB8 / 4])(snd, 0, *(void**)(ev + 0xA8));
        ((void(__fastcall*)(void*, void*, void*))vt[0xC0 / 4])(snd, 0, CamGeom());
    }
    Log("scene camera '%s' is on, only in the view of player %d; %d other cameras stay on", GeomName(g_film.cam), w, n);
    return r;
}

static __declspec(noinline) void FilmOff1(u8* ev) { hFilmCam(ev, 0, *(unsigned short*)(ev + 0x32), 0); }

static bool FilmOff(u8* ev) {
    __try {
        FilmOff1(ev);
        return true;
    } __except (1) { return false; }
}

static void FilmEnd() {  // the level is being left and still whole
    static int on = Ini("filmend", 1);
    if (!on || g_n < 2) return;
    for (int guard = 0; g_filmOns && guard < 8; guard++) {
        u8* ev = g_filmOn[g_filmOns - 1];
        g_filmOns--;
        if (!Readable(ev, 0xB0) || !*(u8**)(ev + 0x24)) continue;
        int w = g_film.ev == ev ? g_film.who : 0;
        Log("the level is left during a scene of %s%d: its camera goes off first (count %d)", w ? "player " : "everybody, ", w,
            FilmCount());
        // +0x84: whom it tells that it is over, so that the next part would start
        *(u8**)(ev + 0x84) = 0;
        if (!FilmOff(ev)) Log("the scene's camera could not be switched off");
    }
    if (FilmCount()) {
        Log("scenes: count %d set to 0", FilmCount());
        FilmCount() = 0;
    }
}

// for tests
static bool FilmStart(int k, int who) {
    if (k < 1 || k > g_filmN) return false;
    u8* ev = g_films[k - 1];
    g_filmTest = who;
    u32 ref = P[who].ref;
    hFilmOrder(ev, 0, *(unsigned short*)(ev + 0x38), &ref);
    return true;
}

// The scripts ask who owns a thing, and mean one certain thing: the coat ticket with which player 1 starts (guide:
// M03_M03_Wardrobeguard). The others have the same one, a copy (Share): if it is player 1's and the script is dealing with
// somebody who has one too, it is his.
typedef u32(__cdecl* Owner_t)(u32);
static Owner_t oOwner;

static u32 __cdecl hOwner(u32 item) {
    u32 r = oOwner(item);
    if (g_lvAsks) {
        u8* o = GeomOf(item);
        static int said;
        if (said++ < 40) Log("level: the mission asks who has '%s': player %d", o ? GeomName(o) : "-", ByRef(r));
        if (ByRef(r) > 1) return P[1].ref;
    }
    if (g_n < 2 || !g_nNames47 || !r) return r;
    // M04, a cup of coffee (guide: M04_Useable_Drinkcoffeeandrefill): its owner goes after it unless "Hitman" has it
    static int cup = Ini("any47", 1);
    u32* v;
    if (cup && ByRef(r) && g_askScript && Ends(ScriptName(g_askScript, &v), "Drinkcoffeeandrefill")) return Current().ref;
    if (r != P[1].ref) {
        AskWho(ByRef(r));
        return r;
    }
    int i = ByRef(*g_names47[0]);
    u8* o = i > 1 ? GeomOf(item) : 0;
    if (!o || !Readable(o + 0x50, 4)) return r;
    static Kept his;
    Things(i, his);
    for (int k = 0; k < his.items; k++)
        if (his.item[k].tmpl == *(u32*)(o + 0x50)) {
            static int said;
            if (said++ < 40) Log("a script asks who has '%s': player %d has one too", GeomName(o), i);
            return P[i].ref;
        }
    AskWho(1);
    return r;
}

static void SeqHook();

static void FilmHook() {
    if (*(u32*)0x7F26AC == 0x59D420)
        oOwner = (Owner_t)PatchSlot((void**)0x7F26AC, hOwner);
    else
        Log("script functions differ: who owns a thing");

    struct {
        u32 slot, want;
        void* to;
        void** old;
    } H[] = { { 0x77A214 + 0x70, 0x543D50, hFilmOrder, (void**)&oFilmOrder },
              { 0x77A214 + 0x6C, 0x543CF0, hFilmFrame, (void**)&oFilmFrame },
              { 0x77A104 + 0x70, 0x543F60, hFilmCam, (void**)&oFilmCam } };

    for (auto& h : H)
        if (*(u32*)h.slot != h.want) {
            Log("cut scene code differs, left alone");
            return;
        }
    for (auto& h : H) *h.old = PatchSlot((void**)h.slot, h.to);
    if (!PatchCall(0x5328AE, 0x5300E0, (void*)hFilmBody) || !PatchCall(0x532E4E, 0x5300E0, (void*)hFilmBody) ||
        !PatchCall(0x5327A7, 0x52FB10, (void*)hFilmHide))
        Log("cut scene bodies: code differs");
    SeqHook();
}

// Scenes the level locks against skipping ("must finish", guide: CCutSequenceList and ZCutSequenceCamera::FrameUpdate).
static Void1_t oSeqFrame, oSeqCam;

static void SeqNote(u8* t, int lock, const char* what) {
    static u8* seen[64];
    static int n, level;
    if (level != g_changes) level = g_changes, n = 0;
    for (int i = 0; i < n; i++)
        if (seen[i] == t) return;
    if (n < 64) seen[n++] = t, Log("%s '%s': %s", what, GeomName(*(u8**)(t + 0x24)), t[lock] ? "LOCKED" : "can be skipped");
}

static void SeqRush(u8* t);  // smith.h

static void __fastcall hSeqFrame(u8* t, void* e) {
    SeqNote(t, 0x82, "performers");
    oSeqFrame(t, e);
    SeqRush(t);
}

static void __fastcall hSeqCam(u8* t, void* e) {
    SeqNote(t, 0xB0, "scene camera");
    oSeqCam(t, e);
}

static void SeqHook() {
    if (*(u32*)0x777618 == 0x5335F0) oSeqFrame = (Void1_t)PatchSlot((void**)0x777618, hSeqFrame);
    if (*(u32*)0x77A170 == 0x5434D0) oSeqCam = (Void1_t)PatchSlot((void**)0x77A170, hSeqCam);
}

static int FilmOf() { return g_film.cam ? g_film.who : 0; }

static bool IsFilmCam(u8* geom) { return g_film.cam && geom == g_film.cam; }

static bool Watching(int v) { return g_film.cam && g_film.who == v; }

// "end this scene": the button of the one who watches it, not of the others, who play on and use it for something else
static bool FilmButton(void* h, void* e, bool& down) {
    const char* w = *(const char**)h;
    // one player with a controller of ours as well (report 252): hButton only let it through while a menu was up. Off:
    // soloskip=0.
    static int solo = Ini("soloskip", 1);
    if ((g_n < 2 && !(solo && g_n == 1 && OnePad())) || !Readable((void*)w, 16) || strncmp(w, "DropCutSequence", 15))
        return false;
    if (OptNum(O_FILMS)) {
        down = GetTickCount() / 200 & 1;
        return true;
    }
    int who = g_n == 1 ? 1 : g_film.cam ? g_film.who : g_filmWho;
    if (!who) return false;
    // a new press: the one that started the talk is the same button
    static u8* of;
    static bool up;
    static DWORD since, seen;
    if (of != g_filmEv || GetTickCount() - seen > 1000) of = g_filmEv, up = false, since = GetTickCount();
    seen = GetTickCount();
    Pad& q = PadOf(who);
    bool now = (q.on && WindowButton(q, w)) || (who == 1 && g_bot < 2 && oButton(h, e));
    if (!now && GetTickCount() - since > 500) up = true;
    down = now && up;
    if (down) {
        static DWORD told;
        if (GetTickCount() - told > 1000) Log("player %d ends his scene", who);
        told = GetTickCount();
    }
    return true;
}
