// Detail levels in small views. The game picks how finely a thing is drawn from a table by distance (guide: ZRender::SetLOD,
// m_LODTableBackground and m_LODTableCharacters; FindVisibleAndAddResourcesToView). PC: tables of 256 bytes at +0x10 (things,
// read at 0x4767EC) and +0x110 (people, read at 0x478BF9) of the render object [0x81F820]+0x97C, place in the table = distance
// * a factor of the camera, at most 255.
// In the 2x2 grid everything is half as large as on a full screen, so it looks as if it stood twice as far away. So the table is
// read at twice the distance while such a view is drawn. What is close enough for the finest level keeps it, and whoever zooms in
// gets the usual table.
// Off unless asked for (owner, 23 December: no speed at the price of the picture). lod= bits: 1 people, 2 things (3 = both).
// ab=32 compares.
static u8 g_lodWas[512];
static bool g_lodIn;

static void LodView(int side) {
    int how = OptNum(O_LOD) ? max(3, Ini("lod", 3)) : 0;
    u8* sys = Sys();
    u8* r = sys ? *(u8**)(sys + 0x97C) : 0;
    if (!r) return;
    if (!side) {
        if (g_lodIn) memcpy(r + 0x10, g_lodWas, 512);
        g_lodIn = false;
        return;
    }
    // 1.50 is the usual angle of the game's camera
    if (!how || !g_two || g_views < 3 || (g_abOld & 32) || g_lodIn || !g_cam) return;
    u8* cam = CamGeom();
    if (!cam) return;
    float k = 2 * tanf(min(1.5f, *(float*)(cam + 0x40)) / 2) / tanf(.75f);
    if (!(k > 1.05f)) return;
    memcpy(g_lodWas, r + 0x10, 512);
    g_lodIn = true;
    for (int t = 0; t < 2; t++)
        if (how & (t ? 1 : 2)) {
            const u8* was = g_lodWas + t * 256;
            u8* now = r + 0x10 + t * 256;
            for (int i = 0; i < 256; i++)
                if (was[i]) now[i] = was[min(255, (int)(i * k))];
        }
    static bool said;
    if (!said) {
        said = true;
        char b[300] = "";
        for (int t = 0; t < 2; t++)
            for (int i = 1; i < 256; i++)
                if (g_lodWas[t * 256 + i] != g_lodWas[t * 256 + i - 1] || r[0x10 + t * 256 + i] != r[0x10 + t * 256 + i - 1])
                    if (strlen(b) < 270)
                        sprintf_s(b + strlen(b), sizeof b - strlen(b), " %s%d:%d/%d", t ? "p" : "t", i, g_lodWas[t * 256 + i],
                                  r[0x10 + t * 256 + i]);
        Log("detail levels, from which place in the table on (old/new):%s", b);
    }
}

// People keep their finest model at any distance (wish of the owner, 30 December, report 191). The makers had a setting for it,
// DisableCharacterLOD: the PC program still asks for it (0x46843C) and does nothing with the answer. The finest level is 0
// everywhere in the table, as in the row of the original's own that stands for "never simpler" (guide: ZRender::SetLOD)
static void PeopleFine() {
    static u8 was[256];
    static u8* of;
    u8* sys = Sys();
    u8* r = sys ? *(u8**)(sys + 0x97C) : 0;
    if (!r || g_lodIn) return;
    const bool on = OptNum(O_FINE) != 0;
    if (on == (of == r)) return;
    if (on)
        memcpy(was, r + 0x110, 256), memset(r + 0x110, 0, 256), of = r;
    else if (of)
        memcpy(r + 0x110, was, 256), of = 0;
    Log("detail levels: people %s", on ? "always in full detail" : "as in the original");
}
