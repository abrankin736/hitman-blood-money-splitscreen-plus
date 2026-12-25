// Draw records are cleaned up after the last view.

// ---- one frame, several views ----
// After drawing a view the game deletes every draw record (camera, body, light ...) that was not used "this frame" and wipes the
// used-marks of the others (0x475DA0; guide:
// ZOldDrawBase::EndFrame -> Cleanup, by frame number). With several views per frame each view would delete what only the others
// need, the shared camera included. So the marks of
// all views are collected and the clean-up runs once, after the last view. Record: flags +0x30 (1 = used), detail levels that
// exist / are used +0x28 / +0x29.
struct Used {
    u8* rec;
    u8 lod;
};

static Used g_used[8192];
static int g_usedN;

static Used* FindUsed(u8* r, bool add) {
    u32 h = ((u32)r >> 3) * 2654435761u >> 19;
    for (int k = 0; k < 8192; k++, h = (h + 1) & 8191) {
        if (g_used[h].rec == r) return &g_used[h];
        if (!g_used[h].rec) {
            if (!add || g_usedN > 7000) return 0;
            g_usedN++;
            g_used[h].rec = r;
            return &g_used[h];
        }
    }
    return 0;
}

static Void1_t oCleanup;
static void Seen();
static bool g_cleaned;

static void __fastcall hCleanup(void* t, void* e) {
    if (g_pass && g_n > 1) Seen();
    if (!g_pass || g_views < 2) {
        oCleanup(t, e);
        return;
    }
    u8* draw = (u8*)t;
    u32 n = *(u32*)(draw + 0x27F84);
    bool last = g_pass == g_views;
    if (g_pass == 1) {
        memset(g_used, 0, sizeof g_used);
        g_usedN = 0;
        g_cleaned = false;
    }
    for (u32 i = 0; i < n; i++) {
        u8* r = *(u8**)(draw + 0x27F88 + i * 4);
        unsigned short& f = *(unsigned short*)(r + 0x30);
        Used* u = FindUsed(r, f & 1);
        if (!u) continue;
        if (last) {
            f |= 1;
            r[0x29] |= u->lod;
            continue;
        }
        if (!(f & 1)) continue;
        Void1_t reset = (*(Void1_t**)r)[0x1C / 4];
        // people have a cleaner of their own: these two things and then the usual one. Called in every view it threw away whoever
        // was not in sight there, to be built again in the next view: 300 models a frame in a fight (keeppeople=0)
        static int people = Ini("keeppeople", 1);
        if ((u32)reset == 0x4783C0 && people && !(g_abOld & 2)) {
            *(u32*)(r + 0xA4) = 0x7E967699;
            ((Void1_t)0x477170)(r, 0);
        } else if ((u32)reset != 0x476AD0) {
            reset(r, 0);
            continue;
        }
        // what 0x476AD0 does, without deleting detail levels
        u->lod |= r[0x29];
        f &= 0xFE8E;
        *(u32*)(r + 0x78) = 0;
        r[0x28] |= r[0x29];
        r[0x29] = 0;
    }
    if (last) oCleanup(t, e), g_cleaned = true;
}

// The last view can fall away: its player is dead and watches somebody else, or the camera is not ready. Then nothing was ever
// thrown away, and the list of things to draw grew until the end of the level (report 23, audit of 24 December). So it is done
// after the views in that case. cleanlate=0: as before.
static void CleanLate(u8* draw) {
    static int on = Ini("cleanlate", 1);
    if (g_cleaned || !on || !g_usedN) return;
    u32 n = *(u32*)(draw + 0x27F84);
    for (u32 i = 0; i < n; i++) {
        u8* r = *(u8**)(draw + 0x27F88 + i * 4);
        if (Used* u = FindUsed(r, false)) {
            *(unsigned short*)(r + 0x30) |= 1;
            r[0x29] |= u->lod;
        }
    }
    oCleanup(draw, 0);
    static int said;
    if (said++ < 10) Log("cleaned up after the views, the last one was left out: %lu -> %lu things", n, *(u32*)(draw + 0x27F84));
}

// Check: at the end of every view, was the player's own 47 drawn (mark 1 in his record)? g_gone counts views in third person
// without him, per player.
int g_views2[MAXP + 1], g_gone[MAXP + 1];

static double Ms() {
    static LARGE_INTEGER f;
    LARGE_INTEGER n;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&n);
    return n.QuadPart * 1000.0 / f.QuadPart;
}
