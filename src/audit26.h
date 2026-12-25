// From the comparison of 25 December with the guide (first person and aiming, suspicion). Each can be switched off in the
// settings.
// 1. A gate writes "he slipped past" straight into every guard of it (guide: ZFriskBox::SetHitmanIntrudedFriskBox; PC 0x5CF5D0:
// +0x9D8 bit 0x40 and the time +0x9A4), also into those who deal with another player just then: he was blamed. Now it is noted
// for the one who did it. gateblame=0: off.
static Void1_t oIntrude;

static void __fastcall hIntrude(void* box, void* e) {
    static int on = Ini("gateblame", 1);
    int i = on && g_n > 1 && g_guardFix ? IndexOf(Current().ptr) : 0;
    if (!i) {
        oIntrude(box, e);
        return;
    }

    static struct {
        Guard* g;
        int who;
        Track t;
    } was[1024];

    int n = 0;
    for (auto& g : g_guard)
        if (g.geom && g.who != i) was[n].g = &g, was[n].who = g.who, was[n++].t = TrackOf(g.geom);
    oIntrude(box, e);
    for (int k = 0; k < n; k++) {
        Guard* g = was[k].g;
        if (g->who != was[k].who) continue;
        Track t = TrackOf(g->geom), &b = was[k].t;
        if (!(t.marks & 0x40) || (t.t[2] == b.t[2] && (b.marks & 0x40))) continue;
        g->track[i].t[2] = t.t[2];
        g->track[i].marks |= 0x40;
        t.t[2] = b.t[2];
        t.marks = (t.marks & ~0x40) | (b.marks & 0x40);
        TrackTo(g->geom, t);
        // the game says so again in every picture as long as he stands there
        static DWORD said[MAXP + 1];
        static int in[MAXP + 1];
        if (GetTickCount() - said[i] > 5000) said[i] = GetTickCount(), in[i] = g_frame;
        if (in[i] == g_frame)
            Log("gate %p: player %d slipped past; noted for him with guard %p, who deals with player %d", box, i, g->geom,
                g->who);
    }
}

// 2. A person right in front of a camera is not drawn (guide: ZHM3Camera::HandleRemoveActorsFromCameraView, nearer than 30 and up
// to 200 above his feet; one mark per person, +0xB50): one player's camera took him out of everybody's picture, or put him back
// into the one that was inside him.
//    While a view is drawn the camera of that view is asked. closeup=0: off.
typedef char(__fastcall* CloseUp_t)(u8*, void*, u32, u32);

static char __fastcall hCloseUp(u8* t, void* e, u32 lod, u32 first) {
    static int on = Ini("closeup", 1);
    if (!on || g_n < 2 || !g_side || !g_cam || g_film.cam) {
        if (t[0xB50]) return 1;
        return ((CloseUp_t)0x518300)(t, 0, lod, first);
    }
    float c[12], w[3];
    GetXf(CamGeom(), c);
    WorldPos(t, w);
    float x = w[0] - c[9], z = w[2] - c[11];
    if (w[1] <= c[10] && c[10] <= w[1] + 200 && x * x + z * z < 900) {
        static int said;
        if (said++ < 20) Log("close up: a person is left out of the view of player %d", g_side);
        return 1;
    }
    if (t[0xB50]) {
        static int said;
        if (said++ < 20) Log("close up: a person who is right in front of another camera stays in the view of player %d", g_side);
    }
    return ((CloseUp_t)0x518300)(t, 0, lod, first);
}

// 3. The small extra picture (a body is found ...) is one for all. Who looked through a scope or binoculars, talked, or opened
// his inventory or map took it away from everybody (guide: Hide/ShowEventCamera; PC 0x5E80C0, 0x5E8190, one count). With several
// players it now only goes out of his own picture. pipown=0: off.
static int g_pipHeld;
static LONG g_pipOf;

static bool PipOwn() {
    static int on = Ini("pipown", 1);
    if (g_pipOf != g_changes) g_pipOf = g_changes, g_pipHeld = 0;
    return on && g_n > 1;
}

static void __fastcall hPipHide(void* t, void* e) {
    if (PipOwn()) return;
    g_pipHeld++;
    ((Void1_t)0x5E80C0)(t, 0);
}

static void __fastcall hPipShow(void* t, void* e) {
    if (PipOwn() && !g_pipHeld) return;
    if (g_pipHeld) g_pipHeld--;
    ((Void1_t)0x5E8190)(t, 0);
}

// It has two cameras that draw over the finished view: its own, on while "active and not hidden" (guide: IsActive; +0x1BC,
// +0x691), and one for the frame (+0x1E4). Both are off for one view here. (The hole the guide cuts in the player's view,
// SetOverrideScissor, is never read on PC.)
static u8* g_pipCam;

static void PipView(int side) {  // the picture of somebody busy
    if (!side) {
        if (g_pipCam) {
            u8* o = *(u8**)(g_pipCam + 0x1E4);
            g_pipCam[0x691] = 0;
            if (o) *(u32*)(o + 0x2C) |= 0x20;
        }
        g_pipCam = 0;
        return;
    }
    if (g_pipCam || !PipOwn() || !g_cam) return;
    int mode = *(int*)(g_cam + 0xD0);
    if (mode != 3 && mode != 8 && mode != 9 && !(g_invOpen && g_base == side) && !g_liveView) return;
    u8* c = *(u8**)(GameData() + 0x6974);
    if (!c || !c[0x1BC] || c[0x691]) return;
    u8* o = *(u8**)(c + 0x1E4);
    if (!o || !Readable(o, 0x30) || !(*(u32*)(o + 0x2C) & 0x20)) return;
    c[0x691] = 1;
    *(u32*)(o + 0x2C) &= ~0x20;
    g_pipCam = c;
    static LONG said;
    if (said != g_changes) said = g_changes, Log("extra picture: not in the view of player %d (camera %d)", side, mode);
}

// The pause menu and the inventory share the code that hides it (0x670A6F), but not the one that shows it (0x670A21 pause,
// 0x670AB7 inventory). The pause menu stops the game for everybody and keeps the game's own pair (bit 4 of the gui's +0x50: that
// menu is open).
static void __fastcall hPipMenu(void* t, void* e) {
    if (*(u8*)(*(u8**)(GameData() + 0xA50) + 0x50) & 4)
        ((Void1_t)0x5E80C0)(t, 0);
    else
        hPipHide(t, e);
}

static int PipCount() {
    u8* c = *(u8**)(GameData() + 0x6974);
    return c ? *(int*)(c + 0x694) : 0;
}

static void Audit26Hook() {
    static const u8 in[] = { 0x83, 0xEC, 0x24, 0x55, 0x8B, 0xE9, 0x57 };
    if (!Detour(0x5CF5D0, in, 7, hIntrude, (void**)&oIntrude)) Log("gate mark: code differs");
    if (*(u32*)0x79541C == 0x637B40)
        PatchSlot((void**)0x79541C, (void*)hCloseUp);
    else
        Log("close up: code differs");
    for (u32 a : { 0x5DFC8Bu, 0x5DFEDBu, 0x5DFFB1u, 0x5F0D8Eu, 0x6718D7u })
        if (!PatchCall(a, 0x5E80C0, (void*)hPipHide)) Log("extra picture: code differs at %lx", a);
    if (!PatchCall(0x670A6F, 0x5E80C0, (void*)hPipMenu)) Log("extra picture: code differs at 670a6f");
    for (u32 a : { 0x5DF3C8u, 0x5DF4C4u, 0x5E0655u, 0x5F0E0Eu, 0x670AB7u })
        if (!PatchCall(a, 0x5E8190, (void*)hPipShow)) Log("extra picture: code differs at %lx", a);
}
