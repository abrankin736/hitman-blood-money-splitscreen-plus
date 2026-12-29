// Players 2 to 4 are copies of 47: ties, helpers, attached things.

// ---- the other players: clones of 47 ----
// g_alive: frames in a row that 47 has been updated with the camera near him (not in an opening scene)
static const u32 VT_HITMAN = 0x78FE8C;
static DWORD g_botStart;
static u8 *g_new, *g_draw;
static int g_alive, g_spawnAt;
static DWORD g_aliveAt;

static void WorldPos(u8* geom, float* pos) {
    float m[9];
    ((GetXf_t)0x4335B0)(*(void**)(geom + 4), 0, m, pos);
}

static u8* GameData() { return *(u8**)0x81F83C; }

// "The current 47" is kept twice: a pointer (+0xA40) and his object id (+0xA44, m_rHitman in the guide). Both are written when a
// 47 is set up (0x5F995D, 0x5F9964).
struct Cur {
    u8* ptr;
    u32 ref;
};

static Cur& Current() { return *(Cur*)(GameData() + 0xA40); }

// the first of the four player slots (guide: GetPlayer(0)); doors, human shields and items ask for it. It follows the current
// player.
static u8*& Slot0() { return *(u8**)(GameData() + 0xA20); }

static int ScanGameData(const char* when, u8* want) {  // every place the game-data block points at a 47
    u8* g = GameData();
    int n = 0;
    if (!g) return 0;
    for (u32 o = 0; o < 0x6A00; o += 4) {
        if (!Readable(g + o, 4)) break;
        u8* v = *(u8**)(g + o);
        if ((u32)v < 0x10000 || ((u32)v & 3) || !Readable(v, 4) || *(u32*)v != VT_HITMAN) continue;
        if (!want || v == want) {
            Log("  %s: game data +%lx -> 47 %p", when, o, v);
            n++;
        }
    }
    return n;
}

// Attached "events" (behaviours) of an object: list at geom+8.
static int Events(u8* geom, u8** out, int max) {
    struct It {
        u32 p;
        unsigned short w;
        u8 end, x;
    } it = {};

    int n = 0;
    u8* ex = *(u8**)(geom + 8);
    if (!ex) return 0;
    void* list = ex + 2;
    void* mgr = *(void**)0x8B90B8;
    typedef void(__fastcall * Init_t)(void*, void*, It*);
    typedef u32(__fastcall * Get_t)(void*, void*, It*);
    typedef u8*(__fastcall * Res_t)(void*, void*, u32);
    typedef void(__fastcall * Next_t)(void*, void*, It*);
    ((Init_t)0x4C4790)(list, 0, &it);
    while (!it.end && n < max) {
        u32 id = ((Get_t)0x4C4820)(list, 0, &it);
        u8* e = ((Res_t)0x4613B0)(mgr, 0, id);
        if (e) out[n++] = e;
        if (*(u8*)list != 3) break;
        ((Next_t)0x4C4740)(*(void**)0x971374, 0, &it);
    }
    return n;
}

static void MatchEvents(u8* a, u8* b) {
    u8 *ea[64], *eb[64];
    int na = Events(a, ea, 64), nb = Events(b, eb, 64);
    Log("events: player 1 has %d, copy has %d", na, nb);
    for (int i = 0; i < na; i++) {
        const char* c = ClassName(ea[i]);
        char name[80];
        strcpy_s(name, c ? c : "?");
        int j = 0;
        while (j < nb && *(u32*)eb[j] != *(u32*)ea[i]) j++;
        if (j == nb) {
            Log("  %-44s missing on the copy", name);
            continue;
        }
        char d[400] = "";
        int k = 0, m = 0;
        for (int o = 0x10; o < 0xC0; o += 4)
            if (Readable(ea[i] + o, 4) && Readable(eb[j] + o, 4) && *(u32*)(ea[i] + o) && !*(u32*)(eb[j] + o) && m++ < 24)
                k += sprintf_s(d + k, sizeof d - k, " +%x=%x", o, *(u32*)(ea[i] + o));
        Log("  %-44s empty on the copy:%s", name, d);
        if (strstr(name, "ZPostFilterAnimEvent")) {
            for (int o = 0x8C; o <= 0xA8; o += 4)
                *(u32*)(eb[j] + o) =
                    *(u32*)(ea[i] + o); /* always: a new event has leftovers there, not zeros (guide: m_PostFilterFrames) */
            Log("    tables shared with player 1");
        }
        eb[j] = eb[--nb];
    }
}

static const char* GeomName(u8* g) {
    if (!g) return "-";
    u8* b = *(u8**)(g + 4);  // a room that is being taken away has none
    const char* n = b ? *(const char**)(b + 0x6C) : 0;
    return n && Readable((void*)n, 4) ? n : "-";
}

static void ListGroup(const char* what, u8* group) {  // a group and everything in it
    typedef void(__fastcall * Next_t)(void*, void*, u8**);
    u8* it = *(u8**)(group + 4);
    Log("%s: list number %d", what, *(unsigned short*)(it + 0x5A));
    for (int n = 0; it && n < 60; n++) {
        u8* g = *(u8**)(it + 0x60);
        const char* c = g ? ClassName(g) : 0;
        Log("   %p %-34s '%s' flags %x", g, c ? c : "-", g ? GeomName(g) : "", *(u32*)(it + 0x3C));
        (*(Next_t**)group)[0x80 / 4](group, 0, &it);
    }
}

// Things attached to a body (tie, items): *(geom+0x84): count at +0x14, 0x38-byte entries from +0x18 that start with an object
// id; a second id list has its count at +0x314.
// The body moves and shades them every frame (0x474390). A copy still names player 1's things, so point it at its own.
static u8* BaseOf(u32 id) {
    typedef u8*(__fastcall * F)(void*, void*, u32);
    return id ? ((F)0x462AD0)(*(void**)0x8B90C0, 0, id) : 0;
}

static u32 IdOf(u8* base) {
    typedef u32(__fastcall * F)(void*, void*, u8*);
    return ((F)0x4628A0)(*(void**)0x8B90C0, 0, base);
}

static int Tree(u8* group, u8** out, int max) {
    typedef void(__fastcall * Next_t)(void*, void*, u8**);
    int n = 0;
    for (u8* it = *(u8**)(group + 4); it && n < max; (*(Next_t**)group)[0x80 / 4](group, 0, &it)) out[n++] = it;
    return n;
}

// same name and class in the other group; 0 if there is none
static u32 Counterpart(u32 id, u8** t0, int n0, u8** t1, int n1, bool* mine) {
    u8* b = BaseOf(id);
    *mine = false;
    for (int i = 0; i < n0; i++)
        if (t0[i] == b) *mine = true;
    if (!*mine) return id;
    u8* g = *(u8**)(b + 0x60);
    for (int i = 0; i < n1; i++) {
        u8* h = *(u8**)(t1[i] + 0x60);
        if (g && h && *(u32*)g == *(u32*)h && (b == t0[0] ? i == 0 : !strcmp(GeomName(g), GeomName(h)))) return IdOf(t1[i]);
    }
    return 0;
}

static void Attachments(int who) {  // every frame: cheap unless a list names something of player 1's
    u8 *g1 = P[1].grp, *g2 = P[who].grp, *a = *(u8**)(P[1].geom + 0x84), *b = *(u8**)(P[who].geom + 0x84);
    if (!a || !b || a == b) return;
    u32* seen = P[who].seen;
    for (int list = 0; list < 2; list++) {
        u32* cnt = (u32*)(b + (list ? 0x314 : 0x14));
        u32 step = list ? 4 : 0x38;
        u8* e = b + (list ? 0x318 : 0x18);
        if (*cnt > (list ? 64u : 12u)) continue;
        bool log = *cnt != seen[list];
        if (log)
            Log("attachments list %d: player 1 %d, player %d %d (frame %d)", list, *(u32*)(a + (list ? 0x314 : 0x14)), who, *cnt,
                g_frame);
        if (!*cnt) {
            seen[list] = 0;
            continue;
        }
        u8 *t0[64], *t1[64];
        int n0 = Tree(g1, t0, 64), n1 = Tree(g2, t1, 64);
        for (u32 i = 0; i < *cnt;) {
            u32* id = (u32*)(e + i * step);
            bool mine;
            u32 to = Counterpart(*id, t0, n0, t1, n1, &mine);
            u8* bs = BaseOf(*id);
            u8* g = bs ? *(u8**)(bs + 0x60) : 0;
            if (log || mine)
                Log("  %x %s '%s'%s -> %x", *id, g ? ClassName(g) : "-", g ? GeomName(g) : "-", mine ? " is player 1's" : "", to);
            if (!mine || !1) {
                i++;
                continue;
            }
            if (to) {
                *id = to;
                i++;
            } else {
                --*cnt;
                memmove(e + i * step, e + *cnt * step, step);
            }
        }
        seen[list] = *cnt;
    }
}

static u8* TieIn(u8* grp) {
    u8* t[64];
    int n = Tree(grp, t, 64);
    for (int i = 0; i < n; i++) {
        u8* o = *(u8**)(t[i] + 0x60);
        if (o && *(u32*)o == 0x7818CC) return o;
    }
    return 0;
}

// ---- the copies' ties ----
// Field names follow the Open Blood Money sources (cloth.h, physicslinkage.h); in the PC game the cloth fields sit 4 bytes later.
// A cloth keeps its state in a data block with room for one wearer, and hangs on the body through ZPhysicsLinkage events whose
// copy comes out empty.
static u8* Mirror(u8* base, u8** t0, u8** t1, int n) {
    for (int i = 0; i < n; i++)
        if (t0[i] == base) return t1[i];
    return 0;
}

static u8* Linkage(u8* geom) {
    u8* ev[64];
    int n = Events(geom, ev, 64);
    for (int i = 0; i < n; i++)
        if (*(u32*)ev[i] == 0x78143C) return ev[i];
    return 0;
}

static Link* g_links;
static int g_nLinks;  // player 1's linkage event, the copy's part that needs one
// Things on 47 that are borrowed from a shared supply (guide: ZAllocMany; the breath cloud in the snow of mission 2) cannot be
// copied one by one: that stopped the copy at 0x4FF147. They are decoration, the others go without.
// function tables of ZAllocMany, ZCigs, ZHM3ClipParticleControl
static const u32 SUPPLY[] = { 0x76EEE4, 0x78C184, 0x798554 };

static bool Borrowed(u8* geom) {
    for (u32 vt : SUPPLY)
        if (geom && *(u32*)geom == vt) return true;
    return false;
}

static bool Inside(u8* b, u8* top) {
    for (int n = 0; b && n < 50; n++, b = *(u8**)(b + 0x50))
        if (b == top) return true;
    return false;
}

static bool GiveTie(u8* pg, u8* grp) {  // after the group is copied, before it is set up
    u8 *t0[64], *t1[64];
    int n = Tree(pg, t0, 64), n1 = Tree(grp, t1, 64);
    {
        int m = 0;
        u8* skip = 0;
        for (int i = 0; i < n; i++) {
            if (skip && Inside(t0[i], skip)) continue;
            skip = Borrowed(*(u8**)(t0[i] + 0x60)) ? t0[i] : 0;
            if (!skip) t0[m++] = t0[i];
        }
        n = m;
    }
    u8 *a = TieIn(pg), *b = TieIn(grp);
    if (!a || !b || n != n1) {
        Log("tie: %p %p, parts %d %d, left out", a, b, n, n1);
        return false;
    }
    for (int i = 1; i < n; i++)
        if (strcmp(GeomName(*(u8**)(t0[i] + 0x60)), GeomName(*(u8**)(t1[i] + 0x60)))) {
            Log("tie: part %d differs, left out", i);
            return false;
        }
    g_nLinks = 0;
    for (int i = 0; i < n && g_nLinks < 8; i++) {
        u8* ea = Linkage(*(u8**)(t0[i] + 0x60));
        if (!ea) continue;
        g_links[g_nLinks].a = ea;
        g_links[g_nLinks++].geom = *(u8**)(t1[i] + 0x60);
    }
    if (!g_nLinks) {
        Log("tie: player 1's hangs on nothing, left out");
        return false;
    }
    u8* block = *(u8**)(a + 0xAC);
    u32 parts = *(u32*)(a + 0x40), slots = *(u32*)(a + 0x18), boxes = *(u32*)(a + 0x74), planes = *(u32*)(a + 0x8C);
    if (!block || slots != 1 || parts > 500 || boxes > 16 || planes > 32) {
        Log("tie: unexpected data, left out");
        return false;
    }
    u8* pos = *(u8**)(*(u8**)(a + 0x58));
    u32 size = (u32)(pos + parts * 24 - block);
    if (size > 0x10000) {
        Log("tie: block of %lu bytes, left out", size);
        return false;
    }
    typedef void*(__cdecl * New_t)(u32, const char*, int);
    New_t make = (New_t)0x446620;
    memcpy(b + 0x14, a + 0x14, 0xB2 - 0x14);
    u8* own = (u8*)make(size + 16, "splitscreen", 1);
    memcpy(own, block, size);
    int d = (int)(own - block);
    for (int o : { 0x48, 0x4C, 0x54, 0x58, 0x60, 0x64, 0x68, 0x70, 0x84, 0xAC }) {
        u8* v = *(u8**)(b + o);
        if (v < block || v > block + size) {
            if (v) Log("tie: +%x points outside the block", o);
            continue;
        }
        *(u8**)(b + o) = v + d;
    }
    u8* slot = *(u8**)(b + 0x58);
    *(u8**)slot += d;
    *(u32*)(slot + 8) = 0;
    *(u32*)(slot + 12) = 0;
    *(float*)(own + 4) = 0;
    *(u32*)(b + 0x5C) = 0;
    *(u32*)(b + 0x98) = 0;
    // setup turns this value round, and player 1's has already been through it
    *(float*)(b + 0x30) = 1 - *(float*)(a + 0x30);
    u8 **bx = (u8**)make(boxes * 4 + 4, "splitscreen", 2), **pl = (u8**)make(planes * 4 + 4, "splitscreen", 3);
    bool ok = true;
    for (u32 i = 0; i < boxes; i++) {
        u8* m = Mirror(*(u8**)((*(u8***)(a + 0x78))[i] + 4), t0, t1, n);
        bx[i] = m ? *(u8**)(m + 0x60) : 0;
        ok &= m != 0;
    }
    for (u32 i = 0; i < planes; i++) {
        pl[i] = Mirror((*(u8***)(a + 0x94))[i], t0, t1, n);
        ok &= pl[i] != 0;
    }
    *(u8***)(b + 0x78) = bx;
    *(u8***)(b + 0x94) = pl;
    if (!ok) {
        *(u32*)(b + 0x74) = 0;
        *(u32*)(b + 0x8C) = *(u32*)(b + 0x90) = 0;
        Log("tie: anchor or collision part not found");
    }
    Log("tie: %lu points, own block of %lu bytes, %d linkages", parts, size, g_nLinks);
    return true;
}

static void TieStarted(u8* grp, u8* p2) {  // after setup and start: the wearer is the copy, hung exactly as on player 1
    u8* b = TieIn(grp);
    if (!b) return;
    *(u32*)(b + 0x7C) = IdOf(*(u8**)(p2 + 4));
    *(u8**)(b + 0x80) = grp;
    typedef void*(__cdecl * Mgr_t)();
    typedef u8*(__fastcall * Find_t)(void*, void*, const char*);
    typedef u8*(__cdecl * Create_t)(u8*);
    typedef void(__fastcall * Put_t)(void*, void*, u8*);
    typedef void(__cdecl * Begin_t)(u8*);
    typedef void(__fastcall * Void_t)(void*, void*);
    // the game's own "add event" (0x4E8030), with the owner filled in before the event starts
    for (int i = 0; i < g_nLinks; i++) {
        u8 *a = g_links[i].a, *geom = g_links[i].geom, *kind = ((Find_t)0x4613F0)(((Mgr_t)0x4E0B00)(), 0, "ZGEOM_PhysicsLinkage"),
           *e = kind ? (*(Create_t*)(kind + 0x38))(kind) : 0;
        if (!e) {
            Log("  no linkage event made");
            continue;
        }
        (*(Put_t**)geom)[0x10C / 4](geom, 0, e);
        *(u32*)(e + 0x6C) = IdOf(*(u8**)(p2 + 4));
        *(u32*)(e + 0x70) = *(u32*)(a + 0x70);
        ((Begin_t)0x4E08D0)(e);
        int st = e[0x68];
        if (!(st & 0x10)) (*(Void_t**)e)[0x44 / 4](e, 0);
        Log("  linkage on '%s': player 1 bone %d status %x, copy bone %d status %x then %x", GeomName(geom), *(short*)(a + 0x30),
            a[0x68], *(short*)(e + 0x30), st, e[0x68]);
        memcpy(e + 0x34, a + 0x34, 0x30);
        *(u32*)(e + 0x70) = 0;
    }
}

// 47's helpers look up "the current 47" once, when they are made, and keep it (m_pHitman in the Open Blood Money sources). Player
// 2's are
// partly made while player 1 is current. Find them by comparing both bodies: same field, same class, both naming player 1.
static void Owners(u8* a, u8* b, bool fix) {
    int found = 0;
    for (int o = 0x10; o < 0x1400; o += 4) {
        if (!Readable(a + o, 4) || !Readable(b + o, 4)) break;
        u8 *x = *(u8**)(a + o), *y = *(u8**)(b + o);
        if (y == a && x == a) {
            Log("  +%x itself names player 1", o);
            found++;
            if (fix) *(u8**)(b + o) = b;
            continue;
        }
        if (!x || !y || x == y || x == a || y == b || ((u32)x & 3) || ((u32)y & 3) || !Readable(x, 0x40) || !Readable(y, 0x40))
            continue;
        bool same = *(u32*)x == *(u32*)y && *(u32*)x > 0x750000 && *(u32*)x < 0x7F0000;
        const char* cn = same ? ClassName(y) : 0;
        for (int k = 0; k < 0x100; k += 4) {
            if (!Readable(x + k, 4) || !Readable(y + k, 4)) break;
            if (*(u8**)(x + k) == a && *(u8**)(y + k) == a) {
                Log("  +%x %s (%lx) +%x names player 1", o, cn ? cn : "-", *(u32*)y, k);
                found++;
                if (fix) *(u8**)(y + k) = b;
            }
        }
    }
    Log("the copy's helpers naming player 1: %d%s", found, found && fix ? ", corrected" : "");
}

static void* __fastcall NoTie(void*, void*, void*, const char*, int) { return 0; }

// test (at=distance): puts a new player next to the person in the level whose distance from player 1 is closest to that (guide:
// ZGameData::actor_vec, +0x008): a spot where people can stand
static int g_actType = 0x30;  // guide: ZAction::m_eType

static void NearSomebody(int want, float* gp) {
    u8* g = GameData();
    float me[3], w[3], best[3] = {}, off = 1e9f;
    WorldPos(P[1].geom, me);
    int n = 0;
    static u8* seen[600];
    for (u32 o = 8; o < 0xA18; o += 4) {
        u8* a = *(u8**)(g + o);
        if ((u32)a < 0x10000 || ((u32)a & 3) || !Readable(a, 0x100) || !Readable(*(void**)a, 4) || !strstr(ClassName(a), "Actor"))
            continue;
        bool twice = false;
        for (int k = 0; k < n; k++) twice |= seen[k] == a;
        if (twice || n >= 600) continue;
        seen[n++] = a;
        WorldPos(a, w);
        float x = w[0] - me[0], z = w[2] - me[2], d = sqrtf(x * x + z * z);
        if (fabsf(d - want) < off) {
            off = fabsf(d - want);
            memcpy(best, w, 12);
        }
    }
    if (!n) {
        Log("test: no people found");
        return;
    }
    gp[0] += best[0] + 60 - me[0];
    gp[1] += best[1] - me[1];
    gp[2] += best[2] - me[2];
    Log("test: %d people, wanted %d away, placed at %.0f %.0f %.0f", n, want, best[0], best[1], best[2]);
}

// Test: what is there in this level? Objects by their table (all objects have numbers from 1 on, 112 to a block) and actions
// waiting on objects (guide: ZAction, table of all events).
static const struct {
    u32 vt;
    const char* name;
} THINGS[] = { { 0, "-" },
               { 0x7876B4, "clothes" },
               { 0x789714, "body container" },
               { 0x7972F4, "item container" },
               { 0x78A074, "search gate" },
               { 0x788CAC, "lift button" } };

static int Things(int kind, u8** out, int max) {  // kind 1..5: THINGS; 100 + type: objects with an action of that type
    int n = 0;
    if (kind < 100) {
        u8* mgr = *(u8**)0x8B90C0;
        if (kind < 1 || kind > 5) return 0;
        u32 top = *(u32*)(*(u8**)(mgr + 0xC) + 8) * 112;
        for (u32 k = 0; k < top && n < max; k++) {
            u8* b = ((u8 * (__fastcall*)(void*, void*, u32))0x462AD0)(mgr, 0, k + 1);
            if (!Readable(b, 0x64)) continue;
            u8* g = *(u8**)(b + 0x60);
            if (g && !((u32)g & 3) && Readable(g, 8) && *(u32*)g == THINGS[kind].vt && *(u8**)(g + 4) == b) out[n++] = g;
        }
        return n;
    }
    u8* c = *(u8**)(*(u8**)0x8B90B8 + 4);
    u32 size = *(u32*)(c + 8), step = *(u32*)(c + 4);
    u8* e = *(u8**)(c + 0xC);
    for (u32 k = 0; k < size && n < max; k++) {
        u8* a = *(u8**)(e + k * step);
        if (!a || ((u32)a & 3) || !Readable(a, 0x60) || *(u32*)a != 0x776C54) continue;
        u8* g = *(u8**)(a + 0x24);
        if (g && Readable(g, 8) && (kind == 100 || *(int*)(a + g_actType) == kind - 100)) { out[n++] = kind == 100 ? a : g; }
    }
    return n;
}

// guide: ZAction::m_szOriginalString +0x68, m_szActionName +0x6C
static const char* ActText(u8* a, int at) {
    u8* t = *(u8**)(a + at);
    return t && Readable(t + 12, 1) ? (char*)t + 12 : "";
}

static void Errand();

static void Survey() {
    static u8* o[4000];
    float w[3];
    for (int k = 1; k <= 5; k++) {
        int n = Things(k, o, 4000);
        char t[500] = "";
        for (int j = 0; j < n && j < 6; j++) {
            WorldPos(o[j], w);
            sprintf_s(t + strlen(t), sizeof t - strlen(t), " '%.24s' %.0f %.0f %.0f;", GeomName(o[j]), w[0], w[1], w[2]);
        }
        Log("level has %d x %s:%s", n, THINGS[k].name, t);
    }
    int n = Things(100, o, 4000);
    static int by[256];
    memset(by, 0, sizeof by);
    for (int j = 0; j < n; j++) {
        int t = *(int*)(o[j] + g_actType);
        if (t >= 0 && t < 256) by[t]++;
    }
    char t[600] = "";
    for (int j = 0; j < 256; j++)
        if (by[j]) sprintf_s(t + strlen(t), sizeof t - strlen(t), " %d:%d", j, by[j]);
    Log("level has %d actions, by type:%s", n, t);
    for (int j = 0; j < n && j < 3; j++) {
        u32* a = (u32*)o[j];
        Log("  action on '%s': %lx %lx %lx %lx %lx %lx %lx %lx", GeomName(*(u8**)(o[j] + 0x24)), a[10], a[11], a[12], a[13],
            a[14], a[15], a[16], a[17]);
    }
    for (int j = 0; j < n; j++) {
        u8 *a = o[j], *g = *(u8**)(a + 0x24);
        if (*(int*)(a + g_actType) != 6 || !g || !Readable(g, 8)) continue;
        WorldPos(g, w);
        Log("  generic action '%s' / '%s' on '%s' (%s) at %.0f %.0f %.0f, message %x, range %d, state %lx", ActText(a, 0x68),
            ActText(a, 0x6C), GeomName(g), ClassName(g), w[0], w[1], w[2], *(unsigned short*)(a + 0x34), *(int*)(a + 0x40),
            *(u32*)(a + 0x48));
    }
}

// by=kind, nth=n: player 1 is put 80 beside the (n+1)th nearest thing of that kind; the others appear around him as usual
static void NearThing(int kind, float* gp) {
    static u8* o[4000];
    static bool used[4000];
    int n = Things(kind, o, 4000), nth = Ini("nth", 0), b = -1;
    if (!n) {
        Log("test: nothing of kind %d in this level", kind);
        return;
    }
    float me[3], w[3];
    WorldPos(P[1].geom, me);
    memset(used, 0, sizeof used);
    for (int r = 0; r <= nth && r < n; r++) {
        float off = 1e12f;
        b = -1;
        for (int j = 0; j < n; j++)
            if (!used[j]) {
                WorldPos(o[j], w);
                float x = w[0] - me[0], y = w[1] - me[1], z = w[2] - me[2], d = x * x + y * y * 4 + z * z;
                if (d < off) {
                    off = d;
                    b = j;
                }
            }
        used[b] = true;
    }
    WorldPos(o[b], w);
    Log("test: player 1 beside '%s' at %.0f %.0f %.0f (%d of that kind)", GeomName(o[b]), w[0], w[1], w[2], n);
    gp[0] += w[0] + Ini("byx", 80) - me[0];
    gp[1] += w[1] - me[1];
    gp[2] += w[2] + Ini("byz", 0) - me[2];
}

// test (me=distance): player 1 himself is put next to somebody that far away first, so that he also stands among people
static void MoveFirst(int want) {
    typedef void*(__fastcall * Up_t)(void*, void*);
    typedef void(__fastcall * SetXf_t)(void*, void*, float*, float*);
    u8* pg = (u8*)((Up_t)0x4326B0)(*(void**)(P[1].geom + 4), 0);
    if (!pg) {
        Log("test: player 1's group unknown");
        return;
    }
    float m[9], gp[3], w[3];
    ((GetXf_t)0x4335B0)(*(void**)(pg + 4), 0, m, gp);
    if (int by = Ini("by", 0))
        NearThing(by, gp);
    else
        NearSomebody(want, gp);
    (*(SetXf_t**)pg)[37](pg, 0, m, gp);
    WorldPos(P[1].geom, w);
    Log("test: player 1 moved to %.0f %.0f %.0f", w[0], w[1], w[2]);
}

static void EmptyBox(u8* b);
static bool KeptPlace(int who, float* m, float* pos, float* own);
static int g_load = -1;
static void MissionItems();
static bool g_foeKnife;  // saves.h, zones.h
