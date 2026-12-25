// Aiming with several players ("first person views aim seems to be off sometimes"). Guide: ZHM3WeaponsControl::UpdateAimColi,
// GetFireAimPos, ZHitman3AutoAim (PC: step 0x6317C0, called at 0x60461E; 47 +0x814 what lies under the crosshair: +0x10 from,
// +0x1C to, +0x2C point, +0x44 thing).
// The game helps: a person who is visible, at most 40 beside and 80 above or below the middle of the picture and within 4000 is
// hit in the neck although the crosshair is beside him (own +8 the person, +0x10 where).
// On the PC this help is off unless the settings say otherwise (observed: the step is never called in our runs; 24 December), so
// it is not what the players noticed.
// aimlog=300 (tests): every 300 ms for every player: which way he looks, how far the shot would go beside the middle.
static void AimTurn(int i) {  // at the end of his turn
    static int log = Ini("aimlog", 0);
    if (!log || !g_cam || i < 1 || i > MAXP) return;
    static DWORD at[MAXP + 1];
    DWORD now = GetTickCount();
    if (now - at[i] < (DWORD)log) return;
    at[i] = now;
    u8* p = P[i].geom;
    {
        float x[12], a[3];
        GetXf(CamGeom(), x);
        WorldPos(p, a);
        u32 does = *(u32*)(p + 0x3D8);
        Log("walk: p%d first %d climbs %d state %d does%s%s%s%s at %.1f %.1f %.1f side axis %.4f %.4f", i,
            (int)((*(u32*)(CamGeom() + 0x2C) & 0x1000000) != 0), p[0x7C0], State(p),
            does & 1 ? does & 4 ? " back" : " forward" : "", does & 8 ? " left" : "", does & 16 ? " right" : "",
            does & 0x1D ? "" : " nothing", a[0], a[1], a[2], x[0], x[2]);
    }
    float* s = *(float**)(p + 0x814);
    if (!s || !Readable(s, 0x48)) return;
    float c[12], w[3];
    GetXf(CamGeom(), c);
    WorldPos(p, w);
    float d[3] = { s[11] - c[9], s[12] - c[10], s[13] - c[11] };
    float side = d[0] * c[0] + d[1] * c[1] + d[2] * c[2], up = d[0] * c[3] + d[1] * c[4] + d[2] * c[5],
          on = d[0] * c[6] + d[1] * c[7] + d[2] * c[8];
    u8* what = *(u8**)(s + 17);
    Log("aim: p%d first %d at %.0f %.0f %.0f, camera %.0f %.0f %.0f looks %.4f %.4f %.4f, on '%s' %.0f away, %.1f beside, %.1f above",
        i, (int)((*(u32*)(CamGeom() + 0x2C) & 0x1000000) != 0), w[0], w[1], w[2], c[9], c[10], c[11], c[6], c[7], c[8],
        what && Readable(what, 8) ? GeomName(what) : "-", on, side, up);
}
