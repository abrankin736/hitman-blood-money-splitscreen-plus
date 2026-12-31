// First person and ordinary bodies, view by view; the camera's record.

// While a menu is open the game stops updating 47: show one full view then, so the menu appears once. A page over the whole
// picture
// says so at once: waiting the three frames showed the briefing twice beside each other for a moment
static u32 UiState();

static bool Paused() {
    static bool was;
    const LONG still = g_frame - g_lastUpd;
    bool p = g_n > 1 && (still > 3 || (still > 0 && UiState() & 0x2C));
    if (p != was) {
        was = p;
        Log(p ? "paused: one view" : "running: all views");
    }
    return p;
}

// The frame that makes players 2 to 4: 47's last update was not noted before, so it counted as a pause, and all of them were
// shown over the whole screen with their arms stretched out
static void NotPaused() {
    if (Ini("firstview", 1)) g_lastUpd = g_frame;
}

// First person: 47 draws only legs and arms when his flag +0x104C is on (guide: m_bFirstPersonModeBones; +0x104B
// m_bVisibleToCameraUpdate). In somebody else's view he is a normal body.
// His draw record and those of what he carries keep the layer they are drawn in at +0x2D (0x10 = first person, 0 = as usual).
static struct {
    u8 vis, bones;
} g_body[MAXP + 1];

// Every part of a record (list at +0x44, count +0x32) has a layer of its own as well (+0x0D, usually 0x89), and most of the
// drawing goes by that one. On entering first person the game makes a new record, and its parts are all given 0x10 (0x476B70: the
// record's layer wins over the usual one).
// The others then saw him without the light that casts shadows on himself, which is only added to parts of layer 1: much darker
// than before. So the parts change with the view too; the usual layer is noted when a part is made. partlayer=0: the old fault
// back.
static struct {
    u8 *part, usual;
} g_usual[256];

static int g_usualN;

static void NoteUsual(u8* part, u8 l) {
    for (int k = 0; k < min(g_usualN, 256); k++)
        if (g_usual[k].part == part) {
            g_usual[k].usual = l;
            return;
        }
    g_usual[g_usualN++ & 255] = { part, l };
}

static void PartLayers(u8* rec, u8 v) {
    u8** l = *(u8***)(rec + 0x44);
    int n = *(unsigned short*)(rec + 0x32);
    if (!l || n > 200) return;
    for (int j = 0; j < n; j++)
        if (u8* q = l[j]) {
            if (v && q[0xD] != v) {
                NoteUsual(q, q[0xD]);
                q[0xD] = v;
            } else if (!v && q[0xD] == 0x10) {
                u8 was = 0x89;
                for (auto& u : g_usual)
                    if (u.part == q && u.usual != 0x10) was = u.usual;
                q[0xD] = was;
            }
        }
}

typedef void(__fastcall* MakePart_t)(u8*, void*, u8*, u32, u32, u32, u32);

static void __fastcall hMakePart(u8* rec, void* e, u8* part, u32 lod, u32 layer, u32 a, u32 b) {
    ((MakePart_t)0x476B70)(rec, e, part, lod, layer, a, b);
    if (rec[0x2D] == 0x10) NoteUsual(part, (u8)layer);
}

static void PartHook() {
    for (u32 at : { 0x477488, 0x4776FB, 0x47787E, 0x47832D, 0x4B3B80 })
        if (!PatchCall(at, 0x476B70, hMakePart)) Log("part code differs at %lx", at);
}

static void Layer(u8* geom, u8 v) {
    u8* e = EntryOf(geom);
    if (!e) return;
    e[0x2D] = v;
    PartLayers(e, v);

    struct {
        u32 n;

        struct {
            u8* base;
            u32 x;
        } it[40];
    } out;

    out.n = 0;
    typedef void(__fastcall * Enum_t)(void*, void*, void*);
    (*(Enum_t**)e)[0x40 / 4](e, 0, &out);
    for (u32 k = 0; k < out.n && k < 32; k++) {
        u32 id = *(unsigned short*)(out.it[k].base + 0x58);
        u8* part = id ? *(u8**)(g_draw + 0x7F70 + id * 4) : 0;
        if (part) {
            part[0x2D] = v;
            PartLayers(part, v);
        }
    }
}

// test (who=1): whose body is it? Pictures in threes: 0 = as usual, 1 = player 1 hidden in his own view, 2 = the others hidden in
// his view. Also lists the parts of every 47's body.
static int g_who;

static void WhoTest() {
    int m = g_shotNo % 3;
    for (int i = 1; i <= g_n; i++)
        if (m == 1 ? i == 1 : m == 2 ? i != 1 : false) P[i].geom[0x104B] = 0;
    for (int i = 1; i <= g_n; i++) {
        u8* e = EntryOf(P[i].geom);
        char b[400];
        int k = 0;
        b[0] = 0;
        if (e && *(u8**)(e + 0x44))
            for (int j = 0; j < *(unsigned short*)(e + 0x32) && k < 360; j++) {
                u8* part = (*(u8***)(e + 0x44))[j];
                k += sprintf_s(b + k, sizeof b - k, " %x", part ? part[0xC] : 0);
            }
        float* c = CamXf(1);
        float w[3];
        WorldPos(P[i].geom, w);
        Log("  who %d: p%d bones %p state %p, %.0f from the camera, override %x, detail bits of the parts:%s", m, i,
            *(u8**)(*(u8**)(P[i].geom + 0x6C) + 0x294), *(u8**)(*(u8**)(P[i].geom + 0x6C) + 0x298),
            sqrtf((w[0] - c[9]) * (w[0] - c[9]) + (w[1] - c[10]) * (w[1] - c[10]) + (w[2] - c[11]) * (w[2] - c[11])),
            e ? *(u32*)(e + 0x80) : 0, b);
    }
}

// The camera has a drawing record like everything else (matrix at +0x48, place at +0x6C). Detail levels, and "is the camera
// inside this body?" (0x478B80: then it is not drawn), are worked out from the place in it.
// With a map open the game has switched its camera off, and the record then takes over a move one view late: player 1 in first
// person with the map open was missing in player 2's view, which was still asked from inside his head.
static void CamRecord(int side) {
    u8* e = g_cam ? EntryOf(CamGeom()) : 0;
    if (!e) return;
    float x[12];
    GetXf(CamGeom(), x);
    float* r = (float*)(e + 0x48);
    bool late = fabsf(r[9] - x[9]) + fabsf(r[10] - x[10]) + fabsf(r[11] - x[11]) > 0.5f;
    static int said[2];
    if (late && said[g_mapOf != 0]++ < 6)
        Log("camera record of view %d is late: at %.0f %.0f %.0f instead of %.0f %.0f %.0f, map %d; axes %.2f %.2f %.2f and %.2f %.2f %.2f",
            side, r[9], r[10], r[11], x[9], x[10], x[11], g_mapOf, r[0], r[1], r[2], x[0], x[1], x[2]);
    if (late) memcpy(r, x, sizeof x);
    // the second camera of some scopes has such a record too, and two players may look through one at the same time
    u8* c = ScopeCam();
    if (!c || !(*(u32*)(c + 0x2C) & 0x20) || !(e = EntryOf(c))) return;
    GetXf(c, x);
    r = (float*)(e + 0x48);
    late = fabsf(r[9] - x[9]) + fabsf(r[10] - x[10]) + fabsf(r[11] - x[11]) > 0.5f;
    static int told;
    if (late && told++ < 20)
        Log("scope record of view %d is late: at %.0f %.0f %.0f instead of %.0f %.0f %.0f", side, r[9], r[10], r[11], x[9], x[10],
            x[11]);
    if (g_shot) {
        float* q = (float*)(c + 0x164);
        Log("  scope of view %d: angle %.3f, picture %.3f %.3f %.3f %.3f aspect %.3f, room %lx %lx, record at %.0f %.0f %.0f",
            side, *(float*)(c + 0x40), q[0], q[1], q[2], q[3], q[4], *(u32*)(c + 0x15C), *(u32*)(c + 0x180), r[9], r[10], r[11]);
    }
    if (late) memcpy(r, x, sizeof x);
}
