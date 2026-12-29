// EnterView, LeaveView: everything that is changed around a drawn view.

// A 47's tie (+0xFD8) is hidden (tie +0xB0) while he looks through his own eyes, sits in a hiding place or wears other clothes;
// he sets that once a frame (0x5F3270, guide: HandleTieState), so his first-person view took his tie off for everybody. Only his
// own view may do that.
static u8 g_tieOff[MAXP + 1];

static u8* TieOf(int i) {
    u8* t = P[i].geom ? *(u8**)(P[i].geom + 0xFD8) : 0;
    return t && Readable(t + 0xB0, 2) ? t : 0;
}

// +0xB1: the same without the first-person view (used for mirrors)
static void TieView(int side) {
    for (int i = 1; i <= g_n; i++)
        if (u8* t = TieOf(i)) {
            if (!side)
                t[0xB0] = g_tieOff[i];
            else {
                g_tieOff[i] = t[0xB0];
                if (i != side && g_body[i].bones) t[0xB0] = t[0xB1];
            }
        }
}

static bool Stacked() { return g_two && g_views == 2 && OptNum(O_LAYOUT) == 1; }

static void WideView(bool in, int who = 0) {
    static float was;
    static u8* of;
    u8 *solo = SoloCam(), *c = solo ? *(u8**)(solo + 0x24) : g_cam ? CamGeom() : 0;
    if (of && !in) {
        *(float*)(of + 0x40) = was;
        *(u32*)(of + 0x2C) |= 2;
        of = 0;
    }
    if (!in || !c) return;
    float& a = *(float*)(c + 0x40);
    float to = Wider(a, who);
    if (to == a) return;
    was = a;
    of = c;
    a = to;
    *(u32*)(c + 0x2C) |= 2;
}

// The colours of the picture are only worked out while the camera they belong to is on (guide: ZPostFilterEvent::FrameUpdate,
// IsActive). With a map open the game's camera is off between the views, and a scene's camera works out its own for the same
// picture: what RedView and ColourView
// had changed came one view late (observed: the red picture of player 2 in the views of 1 and 3 as soon as somebody had the map
// open, warmer colours for everybody during a scene). So then once more, when everything is set for this view. filternow=0: as
// before.
static void FilterNow(int side) {
    u32 now = *(unsigned short*)0x99EDAC;
    if (!side || !g_cam || !now || !(g_mapOf || g_film.cam)) return;
    u8* c = Watching(side) && !g_liveView ? g_film.cam : CamGeom();
    if (!c || !(*(u32*)(c + 0x2C) & 0x20)) return;
    static int said;
    u8* f = ColourFilter();
    if (f && f != CamGeom() && said++ < 2) Log("colours: the filter belongs to '%s', not to the camera", GeomName(f));
    if (c == CamGeom() && f) c = f;
    ((int(__fastcall*)(void*, void*, u32, void*, void*))(*(u32**)c)[0x120 / 4])(c, 0, now, 0, 0);
}

// Who hides in a closet has it hidden (guide: ZHitman3::OnHideClosetEnter, bit 0x40000 of +0xB64, closet +0x12F8), so that his
// camera can look out: the whole closet was gone for everybody else, and their cameras went through it. Now it is hidden only
// while his own view is drawn (side; 0: at the end). closetview=0: as before.
static u8* g_closet[MAXP + 1];

static void ClosetView(int side) {
    if (g_n < 2) return;
    for (int i = 1; i <= g_n; i++) {
        u8 *p = P[i].geom, *c = *(u32*)(p + 0xB64) & 0x40000 ? *(u8**)(p + 0x12F8) : 0;
        if (!c || !Readable(c, 8) || !*(u8**)(c + 4) || !Readable(*(u8**)(c + 4), 0x64) || *(u8**)(*(u8**)(c + 4) + 0x60) != c) {
            g_closet[i] = 0;
            continue;
        }
        if (g_closet[i] != c)
            Log("closet: player %d hides in '%s', the others still see it", i, GeomName(c)), g_closet[i] = c;
        else if (i != side && side)
            continue;
        ((void(__fastcall*)(void*, void*, u32))(*(u32**)c)[0xA8 / 4])(c, 0, i == side);
    }
}

static void PipView(int side), PipNote(int side);

// The live map in the fourth view is drawn as player 1, but without the scope he may be looking through: its ring lay over the
// map
static void MapNoScope(bool on) {
    static bool off;
    u8* const c = ScopeCam();
    if (!c || (on ? !g_liveView : !off)) return;
    u32& f = *(u32*)(c + 0x2C);
    if (on)
        off = (f & 0x20) != 0, f &= ~0x20u;
    else
        off = false, f |= 0x20;
}

static void EnterView(int side) {
    for (int i = 1; i <= g_n; i++) {
        u8* g = P[i].geom;
        g_body[i] = { g[0x104B], g[0x104C] };
        if (i != side && g[0x104C]) {
            g[0x104C] = 0;
            g[0x104B] = 1;
        }
    }
    ClosetView(side);
    TieView(side);
    SwitchTo(side);
    for (int i = 1; i <= g_n; i++)
        if (P[i].first || g_body[i].bones) {
            P[i].first = g_body[i].bones != 0;
            Layer(P[i].geom, i == side && g_body[i].bones ? 0x10 : 0);
        }
    MapNoScope(true);
    ScopeView(side);
    RedView(side);
    MapView(side);
    GoalsOnMap(side);
    CamRecord(side);
    LodView(side);
    ColourView(side);
    WideView(true, side);
    ViewPlanes();
    PipView(side);
    PipNote(side);
    if (MaskView(side) && g_shot)
        Log("  view of p%d: looks through a mask, viewing angle %.2f", side, *(float*)(CamGeom() + 0x40));
    FilmView(side);
    FilterNow(side);
    if (g_who && g_shot && side == 1 && g_cam) WhoTest();
    if (g_shot && g_cam)
        for (int i = 1; i <= g_n; i++)
            if (g_body[i].bones || !g_body[i].vis || P[i].first) {
                u8* e = EntryOf(P[i].geom);
                Log("  view of p%d: p%d visible %d, first person %d, camera flags %lx mode %d, record %p layer %x flags %x levels %x/%x prims %d",
                    side, i, g_body[i].vis, g_body[i].bones, *(u32*)(CamGeom() + 0x2C), *(int*)(g_cam + 0xD0), e, e ? e[0x2D] : 0,
                    e ? *(unsigned short*)(e + 0x30) : 0, e ? e[0x28] : 0, e ? e[0x29] : 0, e ? *(unsigned short*)(e + 0x32) : 0);
            }
}

static void LeaveView() {
    PipView(0);
    ClosetView(0);
    FilmView(0);
    TieView(0);
    for (int i = 1; i <= g_n; i++) {
        P[i].geom[0x104B] = g_body[i].vis;
        P[i].geom[0x104C] = g_body[i].bones;
    }
    LodView(0);
    ColourView(0);
    WideView(false);
    MapNoScope(false);
    SwitchTo(g_base);
    MaskView(0);
    ScopeView(0);
    RedView(0);
    MapView(0);
    GoalsOnMap(0);
    ViewPlanes();
}

// In first person 47's upper body is bent to the camera, and bent back while others (or his shadow) are drawn: one global switch
// and two saved bones, for player 0 only
// (guide: ZBoneModifyBase::AnimDone / UpdateFirstPersonBones; PC 0x46EEB0 / 0x46E0B0, values at 0x8EAE18, switch at 0x8EAE50: -1
// = not in first person). While somebody else's view
// was drawn in first person it bent player 1 with leftover values: long white shreds of his shirt across the picture. Now
// everybody has his own switch.
// whose view is being drawn (0 = none; one full view, as while a menu is open, is the base player's
// or of the one he watches)
static int g_oneView;  // with one full view: whose it is (player 1 is dead and watches somebody)

static int Viewer() { return g_side ? g_side : !g_pass ? 0 : g_oneView ? g_oneView : g_base; }

// one player: nothing is swapped, only the wider picture (option "Field of view")
static void SoloView(bool in) {
    static bool wide;
    if (in) {
        if (FovBy(1) == 1) return;
        wide = true;
        WideView(true, 1);
    } else {
        if (!wide) return;
        wide = false;
        WideView(false);
    }
    if (u8* c = SoloCam()) Planes(*(u8**)(c + 0x24));
}
