// Upgrades of our own that change what a weapon does (plus.h has the list; wishes of the owner, 27 December). They hang on the
// original's own rules wherever it has some:
//   piercing        every bullet asks what it hits whether it goes on (guide: ZProjectile::FrameUpdate, SHM3ProjectilePenetrate;
//       PC
//                   0x540329): magnum rounds go through one person or door, armour-piercing ones through two, all others stop
//   hollow points   what a hit on an arm or a leg counts (guide: GetDamageMultForBone, PC 0x51CB40)
//   tranquilliser   the original's own kind of ammunition, eDamageType 1, there for an air rifle (PC 0x63D0B5): no harm, and two
//                   seconds later he is to get dizzy. In the middle of a fight that order is not listened to, so the sleep itself
//                   is sent as well (guide: Alllevels_Basefunc on_actordamage, StartInfectionCountdown)
//   subsonic        how far people hear a shot (guide: HM3AudioEvents)
//   marking, night-vision scope, folding stock: ours. A weapon is large or small by one number (ZItemTemplate::GetItemSize).
//   silencer        the original's own stages, one number in the record; a weapon without a silenced sound borrows one
//   scope           one number in the record says whether there is one; the picture is borrowed where a weapon has none (PC
//       0x5DEDF0,
//                   guide: ZHM3Camera::GetScopeFromWeapon). The four zoom levels are the original's (ZHM3CameraScope::SetFOV,
//                       0x5E55C0)
// g_hitBy (hits.h): the player whose bullet is being dealt with
static int StepOf(int i, u8* item, int k) {  // the step of a kind on this weapon of his
    static const int test[] = { 0, Ini("ammo1", 0), Ini("ammo2", 0), Ini("ammo3", 0), Ini("ammo4", 0) };
    if (i < 1 || i > MAXP || !item) return 0;
    if (test[i] >> k & 1) return PLUS[k].steps;
    if (!g_armsOn || !IsKind(item, 0x771B64 + 0x38)) return 0;
    Arm* a = ArmOf((*(u8 * (__fastcall***)(void*, void*)) item)[0x274 / 4](item, 0));
    if (!a) return 0;
    const int set = g_armWho[i][a - g_arm];
    if (set < 0 || set > MAXP || !a->set[set].on) return 0;
    return PlusStep(a->set[set].plus, k);  // held against what is bought when it was fitted
}

static int HandStep(int i, int k) { return i >= 1 && i <= g_n ? StepOf(i, (u8*)InHand(i), k) : 0; }

// ---- piercing
struct Pierce {  // guide: SHM3ProjectilePenetrate
    void* pattern;
    u8* bullet;
    bool on;
    int hits;
    u8* weapon;
};

static void BlastAt(int i, const float* at);  // wackyhits.h

// Explosive rounds went off on people only (report 212). Here every bullet comes by with whatever it has met, and where.
static void BlastOnThing(int i, u8* bullet) {
    u8* const c = *(u8**)(bullet + 0x54);
    u8* const hit = WackyHas(i, W_BLAST) && Readable(c, 0x68) ? GeomOf(*(u32*)(c + 0x3C)) : 0;
    if (!hit || *(u32*)hit == 0x795334 || IndexOf(hit)) return;  // people: WackyHit
    BlastAt(i, (float*)(c + 0x18));  // +0xC is the direction (report 262)
}

static void __cdecl PierceAsk(u8* bullet, Pierce* p) {
    if (!p->weapon || !Readable(p->weapon, 0x100)) return;
    const int i = IndexOf(ItemOwner(p->weapon));
    if (i < 1) return;
    BlastOnThing(i, bullet);
    static const int log = Ini("shotlog", 0);  // test
    if (log) {
        u8* const c = *(u8**)(bullet + 0x54);
        const float* const at = (float*)(c + 0x18);
        void* const hit = GeomOf(*(u32*)(c + 0x3C));
        Log("shot: hit %d of player %d, %p kind %x at %.0f %.0f %.0f after %.0f, drill %d, on already %d", p->hits, i, hit,
            hit ? *(u32*)hit : 0, at[0], at[1], at[2], *(float*)(bullet + 0x60), WackyHas(i, W_DRILL), p->on);
    }
    if (p->on) return;
    if (WackyHas(i, W_DRILL)) {
        p->on = p->hits < 14;
        if (p->on) WackySays(i, W_DRILL);
        return;
    }
    const int step = StepOf(i, p->weapon, PLUS_PIERCE);
    if (!step || p->hits > PLUS[PLUS_PIERCE].pct[step - 1]) return;
    u8* const hit = GeomOf(*(u32*)(*(u8**)(bullet + 0x54) + 0x3C));
    if (!hit) return;
    const bool door = ((void*(__fastcall*)(void*, void*, void*))0x53E2C0)(bullet, 0, hit) != 0;
    if (!door && *(u32*)hit != 0x795334 && !IndexOf(hit)) return;  // a wall is a wall
    p->on = true;
    static int said;
    if (said++ < 60) Log("ammo: a bullet of player %d goes through %s, hit %d", i, door ? "a door" : "somebody", p->hits);
}

static __declspec(naked) void hPierce() {
    __asm {
        lea eax, [esp + 0x28]
        push eax
        push esi
        call PierceAsk
        add esp, 8
        mov eax, [esp + 0x34]
        mov [esi + 0x7C], eax
        ret
    }
}

// ---- hollow points, tranquilliser
static float __fastcall hBoneMult(void* t, void* e, int part) {
    const float is = ((float(__fastcall*)(void*, void*, int))0x51CB40)(t, 0, part);
    const int step = g_hitBy ? HandStep(g_hitBy, PLUS_HOLLOW) : 0;
    if (!step || part < 4 || part > 9) return is;  // 4 to 9: hands, arms and legs (guide: DAMAGEMULT_LeftHand and following)
    // body 4, arms and legs 2, hands 1
    const float body = *(float*)0x7FB9A0, now = max(is, body * PLUS[PLUS_HOLLOW].pct[step - 1] / 100.0f);
    static int said;
    if (now > is && said++ < 40)
        Log("ammo: hollow point of player %d, part %d counts %.2f instead of %.2f", g_hitBy, part, now, is);
    return now;
}

static int __fastcall AmmoKind(u8* ammo, void* e) {
    const int is = (*(int(__fastcall***)(void*, void*))ammo)[0x2C0 / 4](ammo, 0);
    return g_hitBy && HandStep(g_hitBy, PLUS_TRANQ) ? 1 : is;
}

static bool WackyHas(int i, int k);

// Somebody is told that he has been hit (message 0x921, guards.h). For a dart the original's script does it like for a wound: a
// movement of pain, everybody in earshot of it, and he knows who it was; dizzy two seconds later (guide:
// Alllevels_Basefunc_on_actordamage, damage 14). Ours go straight to sleep and notice nothing (report 277). dartquiet=0: as
// before.
static bool DartGun(int i) {  // what he has in his hand puts people to sleep
    static const bool on = Ini("dartquiet", 1) != 0;
    return on && (HandStep(i, PLUS_TRANQ) || WackyHas(i, W_SLEEPY));
}

static bool DartHit(u8* g) {
    if (!g_hitBy || !Human(g) || !DartGun(g_hitBy)) return false;
    g_dartHit = g;
    static int said;
    if (said++ < 60) Log("ammo: %p is hit by a dart of player %d and sleeps at once", g, g_hitBy);
    (*(int(__fastcall***)(void*, void*, u32, void*, void*))g)[0x120 / 4](g, 0, 0x92D, 0, 0);
    return true;
}

static struct Doze {
    u8* who;
    float at;
} g_doze[24];

static void KnockBack(int i, u8* g);  // wackyhits.h

static void DozeOff(int i, u8* g) {
    if (!HandStep(i, PLUS_TRANQ) || !Human(g) || g == g_dartHit) return;
    Doze* d = 0;
    for (auto& q : g_doze) {
        if (q.who == g) return;
        if (!q.who) d = &q;
    }
    if (d) *d = { g, GameSeconds() + 2 };
}

static void AmmoTurn() {  // once a frame
    const float now = GameSeconds();
    for (auto& d : g_doze) {
        if (!d.who || (now < d.at && d.at - now < 3)) continue;
        u8* const g = d.who;
        d.who = 0;
        if (!Human(g)) continue;
        Log("ammo: %p falls asleep", g);
        (*(int(__fastcall***)(void*, void*, u32, void*, void*))g)[0x120 / 4](g, 0, 0x92D, 0, 0);
    }
}

// ---- subsonic: people farther away than this do not hear his shot (gear.h, hSound)
static bool QuietAny() {
    static DWORD at;
    static bool any;
    static const int all = Ini("hearsay", 0);  // test
    if (all) return true;
    if (GetTickCount() - at < 200) return any;
    at = GetTickCount(), any = false;
    for (int i = 1; i <= g_n; i++) any |= HandStep(i, PLUS_QUIET) != 0;
    return any;
}

static bool TooQuiet(const Heard* h) {
    if (h->what != 1 && h->what != 2 && h->what != 3 && h->what != 21) return false;
    int i = h->whose ? ByRef(h->whose) : 0;
    if (!i && h->from) i = ByRef(h->from);
    if (!i && g_loudAt && GetTickCount() - g_loudAt < 200) i = g_loud;
    const int step = i ? HandStep(i, PLUS_QUIET) : 0;
    const float range = *(float*)(0x804FF8 + 20 * h->what + 8), far_ = h->far_ > 100 ? h->far_ / 100 : h->far_;
    static const int all = Ini("hearsay", 0);  // test: every shot somebody hears
    static int heard;
    if (all && i && heard++ < 200)
        Log("hearing: somebody hears shot %d of player %d%s from %.1f of %.1f m", h->what, i,
            h->whose && ByRef(h->whose) == i ? "" : " (by the time)", far_, range);
    if (!step) return false;
    const bool is = far_ > range * (1 - PLUS[PLUS_QUIET].pct[step - 1] / 100.0f);
    static int said;
    if (said++ < 60) Log("hearing: shot %d of player %d from %.1f of %.1f m%s", h->what, i, far_, range, is ? ", left out" : "");
    return is;
}

// ---- marking
static struct Mark {
    u8* who;
    int by;
    float until;
} g_marked[24];

static void AmmoHit(int i, u8* g) {  // hits.h, after the hit
    DozeOff(i, g);
    KnockBack(i, g);
    const int step = HandStep(i, PLUS_MARK);
    if (!step || !Human(g)) return;
    Mark* m = 0;
    for (auto& q : g_marked)
        if (q.who == g) m = &q;
    for (auto& q : g_marked)
        if (!m && !q.who) m = &q;
    if (!m) return;
    if (m->who != g) Log("ammo: player %d marks %p", i, g);
    *m = { g, i, GameSeconds() + PLUS[PLUS_MARK].pct[step - 1] };
}

static void MarkText(int W, int H) {
    const float now = GameSeconds(), s = OvScale(H);
    for (auto& m : g_marked) {
        if (!m.who) continue;
        if (now > m.until || !Human(m.who)) {
            m.who = 0;
            continue;
        }
        float p[3];
        WorldPos(m.who, p);
        for (int v = 1; v <= g_n; v++) {
            if (Gone(v) || Watching(v) || HasMap(v)) continue;
            const RECT r = PartOf(v, W, H);
            const float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top), *c = CamXf(v);
            float d[3], f, rt, up, nx, ny;
            for (int k = 0; k < 3; k++) d[k] = p[k] - c[9 + k] + (k == 1 ? 205 : 0);
            FromCamera(v, d, f, rt, up);
            if (f < 1) continue;
            Spot(v, f, rt, up, w, h, nx, ny);
            if (fabsf(nx) > 0.98f || fabsf(ny) > 0.98f) continue;
            const float x = r.left + w / 2 + nx * w / 2, y = r.top + h / 2 - ny * h / 2;
            OvTex(0);
            for (int k = 0; k < 2; k++) {
                const float z = (k ? 6 : 8.5f) * s;
                const D3DCOLOR col = k ? ColourOf(m.by) | 0xFF000000 : 0xD0000000;
                const float t[3][2] = { { x - z, y - z }, { x + z, y - z }, { x, y + z * 0.8f } };
                for (auto& q : t) g_vert.push_back({ q[0] - 0.5f, q[1] - 0.5f, 0, 1, col, 0, 0 });
            }
        }
    }
}

// ---- night vision: what the scope shows is green, and brighter the darker it is (up to six times). How dark it is, a small
// copy of the picture tells, four times a second.
static IDirect3DSurface9* g_dim[2];

static void NightDrop() {  // before the device is reset
    for (auto& s : g_dim)
        if (s) s->Release(), s = 0;
}

static float NightLight(const RECT& r) {  // 0 to 1, less than 0: not known

    enum { N = 16 };

    IDirect3DDevice9* const d = g_ovDev;
    IDirect3DSurface9* rt = 0;
    if (FAILED(d->GetRenderTarget(0, &rt)) || !rt) return -1;
    D3DSURFACE_DESC s;
    rt->GetDesc(&s);
    if (!g_dim[0] && (FAILED(d->CreateRenderTarget(N, N, s.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &g_dim[0], 0)) ||
                      FAILED(d->CreateOffscreenPlainSurface(N, N, s.Format, D3DPOOL_SYSTEMMEM, &g_dim[1], 0))))
        NightDrop();
    float is = -1;
    D3DLOCKED_RECT l;
    if (g_dim[0] && SUCCEEDED(d->StretchRect(rt, &r, g_dim[0], 0, D3DTEXF_LINEAR)) &&
        SUCCEEDED(d->GetRenderTargetData(g_dim[0], g_dim[1])) && SUCCEEDED(g_dim[1]->LockRect(&l, 0, D3DLOCK_READONLY))) {
        u32 sum = 0;
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++) {
                const u8* p = (u8*)l.pBits + y * l.Pitch + x * 4;
                sum += p[0] + 2 * p[1] + p[2];
            }
        g_dim[1]->UnlockRect();
        is = sum / (N * N * 4 * 255.0f);
    }
    rt->Release();
    return is;
}

static void ReticleText(int W, int H);  // reticle.h

// What a drawn gun can do, above its box: for four seconds after he has taken it in his hand
static bool KitSays(int v) { return g_armsOn && g_inHand[v] && !Gone(v) && GetTickCount() - g_handAt[v] < 4000; }

static bool RandHides();  // randomiser.h
static bool LocText(const char* path, char* out, int size);  // inv.h

static RECT g_cornerAt[MAXP + 1];  // the small map (cornermap.h), and when it was drawn last
static LONG g_cornerSeen[MAXP + 1];

// n lines grow upwards from y, their ends at right: above the small map, or beside it where there is not enough height
static void CornerClear(int v, float top, int n, float high, float d, float& y, float& right) {
    if (!n || g_frame - g_cornerSeen[v] > 1) return;
    const RECT& c = g_cornerAt[v];
    if (c.top - 6 * d - n * high >= top + 54 * d)  // 54: the compass
        y = min(y, floorf(c.top - 6 * d));
    else
        right = min(right, floorf(c.left - 8 * d));
}

static const char* GearName(const Gear& g) {  // the game's own things have a name in its language file, as on the loadout page
    static char name[GEARS][60];
    char* const t = name[&g - GEAR];
    if (*t) return t;
    char at[120];
    sprintf_s(at, "AllLevels/Upgrades/ItemUpgrades/%s/Name", g.name);
    if (g.does || !LocText(at, t, 60)) strcpy_s(t, 60, g.name);
    Log("ammo: equipment '%s' is called '%s'", g.name, t);
    return t;
}

// Which things of his have been upgraded: in the same place for the first seconds of a run
static bool GearText(int v, int W, int H, float y, float right, float high, float d, float s) {
    static LONG level;
    static DWORD from;
    const DWORD now = GetTickCount();
    if (level != g_changes || RandHides()) level = g_changes, from = now;
    if (now - from < 1500 || now - from > 13500) return false;
    auto line = [&](const char* name, D3DCOLOR c) {
        char t[60];
        strcpy_s(t, name);
        _strupr_s(t);
        y -= high;
        const float at = right - OvWordWide(t, s);
        OvWord(at + max(1.0f, d), y + high / 2 + max(1.0f, d), s, t, 0xB0000000);
        OvWord(at, y + high / 2, s, t, c);
    };
    const int all = RandLevel(), odd = RandOdd(v);
    int lines = (all >= 0) + (odd >= 0);
    // bought ones as well, not only those of a run (report 279); at most eight, then how many more there are
    u32 on = 0;
    for (auto& g : GEAR) on |= (u32)GearHas(v, g.bit) << g.bit;
    on = GearOn(on, 0);
    int more = 0, room = 8;
    for (auto& g : GEAR)
        if (on >> g.bit & 1) room > 0 ? (void)(room--, lines++) : (void)more++;
    lines += more != 0;
    if (!lines) return false;
    CornerClear(v, (float)PartOf(v, W, H).top, lines, high, d, y, right);
    if (all >= 0) line(WACKY[all].name, 0xFFD9A6FF);
    if (odd >= 0) line(WACKY[odd].name, 0xFFD9A6FF);
    if (more) {
        char t[30];
        sprintf_s(t, "and %d more", more);
        line(t, 0xFFAAAEAE);
    }
    room = 8;
    for (auto& g : GEAR)
        if (on >> g.bit & 1 && room-- > 0) line(GearName(g), 0xFFEEF0F0);
    return true;
}

static void KitText(int W, int H) {
    if (!g_mission || Covered()) return;
    const float d = HudDots(), s = RankSize(d);
    for (int v = 1; v <= g_n; v++) {
        float x, y;
        if (HasMap(v) || ThroughScope(v) || Gone(v) || !RankCorner(v, W, H, &x, &y)) continue;
        // the weapon's box lies like that of the health on the other side: 48 dots from the edge
        const float high = floorf(13 * d + .5f);
        float right = floorf((g_n < 2 ? W : PartOf(v, W, H).right) - 48 * d + .5f);
        if (!KitSays(v)) {
            GearText(v, W, H, y, right, high, d, s);
            continue;
        }
        const int odd = RandWacky(v);
        int lines = odd >= 0;
        for (int k = 0; k < PLUSES; k++) lines += HandStep(v, k) != 0;
        CornerClear(v, (float)PartOf(v, W, H).top, lines, high, d, y, right);
        for (int k = PLUSES - 1; k >= -1; k--)
            if (const int step = k < 0 ? odd >= 0 : HandStep(v, k)) {
                char t[60];
                k < 0 ? strcpy_s(t, WACKY[odd].name) : sprintf_s(t, PLUS[k].steps > 1 ? "%s %d" : "%s", PLUS[k].name, step);
                _strupr_s(t);
                y -= high;
                const float at = right - OvWordWide(t, s);
                OvWord(at + max(1.0f, d), y + high / 2 + max(1.0f, d), s, t, 0xB0000000);
                OvWord(at, y + high / 2, s, t, k < 0 ? 0xFFD9A6FF : 0xFFEEF0F0);
            }
    }
}

static bool ReticleArch(int v);

static void NightText(int W, int H) {
    static bool was[MAXP + 1];
    static float gain[MAXP + 1], want[MAXP + 1];
    static DWORD at[MAXP + 1];
    for (int v = 1; v <= g_n; v++) {
        const bool on = !Gone(v) && !Watching(v) && !HasMap(v) && HandStep(v, PLUS_NIGHT) && ThroughScope(v);
        if (on != was[v]) Log("ammo: player %d, night vision %s", v, on ? "on" : "off");
        if (on && !was[v]) gain[v] = want[v] = 1, at[v] = 0;
        was[v] = on;
        if (!on) continue;
        const RECT r = PartOf(v, W, H);
        const float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top);
        float x = 0, y = 0, o = 0;
        if (!GlassOf(v, w, h, x, y, o))
            o = min(w * 0.5f, h * 0.48f);  // round the glass there is only black
        else
            o += h / 400;  // to the very edge
        x += r.left + w / 2, y += r.top + h / 2;
        OvFlush();
        if (GetTickCount() - at[v] > 250) {
            const bool first = !at[v];
            at[v] = GetTickCount();
            const int q = (int)(o * 0.55f);
            const float is = NightLight({ (int)x - q, (int)y - q, (int)x + q, (int)y + q });
            want[v] = is < 0 ? 1.5f : max(1.0f, min(6.0f, 0.38f / max(is, 0.01f)));
            if (first) {
                gain[v] = want[v];
                static int said;
                if (said++ < 20) Log("ammo: night vision of player %d: light %.2f, times %.1f", v, is, gain[v]);
            }
        }
        gain[v] += (want[v] - gain[v]) * 0.08f;
        g_ovDev->SetScissorRect(&r);  // one view above the other: the glass is higher than the view
        g_ovDev->SetRenderState(D3DRS_SCISSORTESTENABLE, 1);
        auto pass = [&](D3DBLEND from, D3DBLEND to, D3DCOLOR c) {
            g_ovDev->SetRenderState(D3DRS_SRCBLEND, from);
            g_ovDev->SetRenderState(D3DRS_DESTBLEND, to);
            OvTex(0);
            if (ReticleArch(v)) OvQuad(x - o, y - o, x + o, y + o, 0, 0, 0, 0, c);  // its corners below; round it is only black
            for (int k = 0; k < 48 && !ReticleArch(v); k++) {
                const float a = k * 0.1309f, e = a + 0.1309f;
                const float t[3][2] = { { x, y }, { x + cosf(a) * o, y + sinf(a) * o }, { x + cosf(e) * o, y + sinf(e) * o } };
                for (auto& q : t) g_vert.push_back({ q[0] - 0.5f, q[1] - 0.5f, 0, 1, c, 0, 0 });
            }
            OvFlush();
        };
        for (float g = gain[v]; g > 1.01f; g /= 2) {  // each time at most twice as bright
            const u32 c = (u32)((min(g, 2.0f) - 1) * 255);
            pass(D3DBLEND_DESTCOLOR, D3DBLEND_ONE, 0xFF000000 | c << 16 | c << 8 | c);
        }
        pass(D3DBLEND_ZERO, D3DBLEND_SRCCOLOR, 0xFF48FF60);
        g_ovDev->SetRenderState(D3DRS_SCISSORTESTENABLE, 0);
        g_ovDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        g_ovDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }
}

static void AmmoText(int W, int H) {
    if (!g_mission || Covered()) return;
    NightText(W, H);
    ReticleText(W, H);
    KitText(W, H);
    MarkText(W, H);
}

// ---- folding stock: small while his own code asks. The same number answers for "Bottomless pockets".
static int __fastcall hSize(u8* t, void* e) {
    const int size = *(int*)(t + 0x50);
    if (size != 1) return size;
    if (KitSmall(t, g_othersTurn ? 0 : IndexOf(Current().ptr))) return 0;
    if (g_othersTurn) return size;
    const int i = IndexOf(Current().ptr);
    if (WackyHas(i, W_POCKETS)) return WackySays(i, W_POCKETS), 0;
    static const int test[] = { 0, Ini("ammo1", 0), Ini("ammo2", 0), Ini("ammo3", 0), Ini("ammo4", 0) };
    if (i >= 1 && i <= MAXP && test[i] >> PLUS_FOLD & 1) return 0;
    Arm* a = i >= 1 && g_armsOn ? ArmOf(t) : 0;
    return a && a->now >= 0 && a->now <= MAXP && a->set[a->now].on && PlusStep(a->set[a->now].plus, PLUS_FOLD) ? 0 : size;
}

// ---- one-handed grip (report 216). The game asks everywhere whether a weapon needs one hand or two (guide: GetItemHands, PC
// 0x6D0900), and which kind it is (GetWeaponType, 0x50EA90) for how 47 holds it. Such a weapon says "one" to its owner, and
// "pistol"
// where the game chooses how it is held (0x5FC91E) and how it is reloaded while the other hand is full (0x62EC43). With both
// hands
// free the weapon's own reloading stays. Through a scope both hands hold it. Put away it goes into the left hand like any large
// weapon (0x60540C and 0x605450; "one" would drop it), and there it counts as before.
static bool OneHand(u8* t) {
    static const int on = Ini("onehand", 1);
    static const int test[] = { 0, Ini("ammo1", 0), Ini("ammo2", 0), Ini("ammo3", 0), Ini("ammo4", 0) };
    if (!on || g_othersTurn) return false;
    const int i = IndexOf(Current().ptr);
    if (i < 1 || i > MAXP) return false;
    if (!(test[i] >> PLUS_ONEHAND & 1)) {
        Arm* a = g_armsOn ? ArmOf(t) : 0;
        if (!a || a->now < 0 || a->now > MAXP || !a->set[a->now].on || !PlusStep(a->set[a->now].plus, PLUS_ONEHAND)) return false;
    }
    auto holds = [&](int slot) {
        u8* const g = Current().ptr;
        u8* const o = (*(u8 * (__fastcall***)(void*, void*)) g)[slot / 4](g, 0);
        return o && IsKind(o, 0x771B64 + 0x38) && (*(u8 * (__fastcall***)(void*, void*)) o)[0x274 / 4](o, 0) == t;
    };
    if (holds(0x4C0) && !holds(0x4C4)) return false;  // in the left hand only
    return !ThroughScope(i);
}

static int __fastcall hHands(u8* t, void* e) {
    const int hands = *(int*)(t + 0x4C);
    const u32 from = (u32)_ReturnAddress();
    if (hands != 2 || from == 0x605412 || from == 0x605456) return hands;
    if (from >= 0x632050 && from < 0x6322D0) return hands;  // how far off people see it (guide: CheckArmedHitman)
    return OneHand(t) ? 1 : hands;
}

static int __fastcall hGunType(u8* t, void* e) {
    const int type = *(int*)(t + 0xA4);
    if (type < 2 || type > 6) return type;
    const u32 from = (u32)_ReturnAddress();
    return (from == 0x5FC924 || from == 0x62EC49) && *(int*)(t + 0x4C) == 2 && OneHand(t) ? 0 : type;
}

// 47's own submachine gun and rifle with a short barrel or pistol grip have a hold of their own for two hands (guide:
// GetCurrentUBAnim, m_pAnimUpperBodyHoldSMGHorizontalHandle)
static int __cdecl hHoldType(u8* w) {
    u8* const t = (*(u8 * (__fastcall***)(void*, void*)) w)[0x274 / 4](w, 0);
    return t && *(int*)(t + 0x4C) == 2 && OneHand(t) ? 0 : ((int(__cdecl*)(u8*))0x64CA70)(w);
}

// ---- silencer: number 9 in a weapon's list of sounds is the silenced shot, 10 a quieter one (PC 0x64B885)
static int RaGunType(u8* t);  // randomiser.h
typedef u32(__fastcall* ShotOf_t)(void*, void*, int);

// Randomiser, "Sounds of guns" (wish of the owner, 30 December): the list of another gun of this mission that has a sound of the
// same kind, so a silenced one stays quiet. The same way for the whole mission, by the run's number.
static u8* RandShot(u8* list, int what) {
    if (!RandBox(O_RSHOTS) || (what != 1 && what != 9 && what != 10)) return list;
    u8* has[60];
    int n = 0, own = -1;
    for (int type = 1; type < 60; type++) {
        u8* t = TemplateOf(type);
        if (!t || RaGunType(t) < 0 || !((ShotOf_t)0x4C2EF0)(t + 0x74, 0, what)) continue;
        if (t + 0x74 == list) own = n;
        has[n++] = t + 0x74;
    }
    if (own < 0 || n < 2) return list;
    u8* const to = has[(own + 1 + RandRun() * 7919 % (n - 1)) % n];
    static u32 said[60][3];
    u32& once = said[own][what == 1 ? 0 : what - 8];
    if (once != RandRun())
        once = RandRun(),
        Log("randomiser: '%s' sounds like '%s' (%d, one of %d)", GeomName(list - 0x74), GeomName(to - 0x74), what, n);
    return to;
}

static u32 __fastcall hShotSound(u8* list, void* e, int what) {
    const ShotOf_t is = (ShotOf_t)0x4C2EF0;
    list = RandShot(list, what);
    u32 s = is(list, 0, what);
    if (s || (what != 9 && what != 10)) return s;
    if ((s = is(list, 0, 9)) != 0) return s;
    for (int type : { 2, 5, 6 })
        if (u8* t = TemplateOf(type))
            if ((s = is(t + 0x74, 0, 9)) != 0) return s;
    return is(list, 0, 1);  // rather loud than none
}

// ---- scope
static void* GlassOf(u8* t, bool any) {
    u8* const ev = t ? (*(u8 * (__fastcall***)(void*, void*, const char*)) t)[0x100 / 4](t, 0, (const char*)0x773070) : 0;
    if (!ev || !any) return ev;
    for (int at : { 0x30, 0x34, 0x38 })
        if (void* o = *(void**)(ev + at)) return o;
    return 0;
}

// test (glass=1): every time somebody raises a weapon he gets the next of all scopes there are
static u8* Named(const char* want, bool person, float* pos, int log = 0);

static LONG g_shapeWatch;  // new kinds of drawing are noted until this frame (scopes.h)

static void* GlassNext() {
    static std::vector<void*> all;
    static LONG level;
    static size_t next;
    if (level != g_changes) all.clear(), level = g_changes;
    if (all.empty())
        for (int type = 1; type < 60; type++) {
            u8* const t = TemplateOf(type);
            u8* const ev = t ? (u8*)GlassOf(t, false) : 0;
            if (!ev) continue;
            for (int at : { 0x30, 0x34, 0x38, 0x3C }) {
                void* const o = *(void**)(ev + at);
                if (o && std::find(all.begin(), all.end(), o) == all.end()) all.push_back(o);
            }
        }
    if (Ini("glass", 0) == 2) {  // the binoculars' picture, to look at
        float p[3];
        if (u8* o = Named("Scope_Binoculars", false, p, 0)) return Log("glass: '%s'", GeomName(o)), o;
    }
    if (all.empty()) return 0;
    void* const o = all[next++ % all.size()];
    g_shapeWatch = g_frame + 40;
    Log("glass %d of %d: '%s'", (int)((next - 1) % all.size()) + 1, (int)all.size(), GeomName((u8*)o));
    return o;
}

static void* __fastcall hGlass(void* cam, void* e, u8* item) {
    static const int test = Ini("glass", 0);
    if (void* o = test ? GlassNext() : 0) return o;
    u8* const t = (*(u8 * (__fastcall***)(void*, void*)) item)[0x274 / 4](item, 0);
    if (GlassOf(t, false))
        if (void* o = ((void*(__fastcall*)(void*, void*, u8*))0x5DEDF0)(cam, 0, item)) return o;
    for (int type : { 4, 5, 6, 2, 7, 29, 30, 31 })
        if (void* o = GlassOf(TemplateOf(type), true)) {
            static int said;
            if (said++ < 20) Log("ammo: '%s' borrows the glass of kind %d", GeomName(item), type);
            return o;
        }
    Log("ammo: no glass for '%s'", GeomName(item));
    return 0;
}

typedef void(__fastcall* Glass_t)(u8*, void*, u8*);
static Glass_t oSelect;

static void __fastcall hSelect(u8* cam, void* e, u8* item) {
    oSelect(cam, e, item);
    u8* const c = *(u8**)(cam + 0x9C);
    if (c && (StepOf(g_player, item, PLUS_SCOPE) || StepOf(g_player, item, PLUS_NIGHT))) *(int*)(c + 0x68) = 3;  // m_iMaxZoom
}

// Bipod: how much a scope sways is set when he looks through it (guide: ZHM3CameraScope::InitializeWeaponParameters: 1, and 0.6
// with what the original calls a bipod, which is the mark of pistol grip, short and carbon barrel). Ours takes the same 40 % off,
// also from those.
static void __fastcall hSteady(u8* c, void* e) {
    ((void(__fastcall*)(u8*, void*))0x5E56B0)(c, e);
    const float was = *(float*)(c + 0x64);
    if (const int step = HandStep(g_player, PLUS_BIPOD)) {
        *(float*)(c + 0x64) *= 1 - PLUS[PLUS_BIPOD].pct[step - 1] / 100.0f;
        Log("bipod: player %d, the scope sways %.3f instead of %.3f", g_player, *(float*)(c + 0x64), was);
    }
}

typedef void(__fastcall* Zoom_t)(u8*, void*, int);
static Zoom_t oZoom;

static void __fastcall hZoom(u8* c, void* e, int level) {
    const int step = HandStep(g_player, PLUS_SCOPE);
    float* const f = (float*)(c + 0x24);
    if (step && f[0] > 0) {  // the last two levels come nearer; from the first one, so that nothing adds up
        const float by = 1 + PLUS[PLUS_SCOPE].pct[step - 1] / 100.0f;
        const bool middle = c[0x39] != 0;
        f[2] = f[0] * (middle ? 0.285714f : 0.166667f) / sqrtf(by), f[3] = f[0] * (middle ? 0.181818f : 0.1f) / by;
        oZoom(c, e, level);
        if (level == 3) *(float*)0x801B20 /= by;  // how fast he looks round
    } else
        oZoom(c, e, level);
    static int said;
    if (step && said++ < 40) Log("ammo: player %d zooms to level %d, angle %.4f", g_player, level, f[max(0, min(3, level))]);
}

static void AmmoForget() { memset(g_marked, 0, sizeof g_marked), memset(g_doze, 0, sizeof g_doze), g_hitBy = 0; }

static void AmmoHook() {
    static const u8 was[] = { 0x8B, 0x44, 0x24, 0x30, 0x89, 0x46, 0x7C }, kind[] = { 0xFF, 0x90, 0xC0, 0x02, 0x00, 0x00 };
    auto call = [](u32 at, const u8* is, int n, void* to) {
        if (memcmp((void*)at, is, n)) return Log("ammo: the program differs at %x", at), false;
        DWORD o;
        VirtualProtect((void*)at, n, PAGE_EXECUTE_READWRITE, &o);
        *(u8*)at = 0xE8;
        *(int*)(at + 1) = (int)((u32)to - at - 5);
        memset((void*)(at + 5), 0x90, n - 5);
        VirtualProtect((void*)at, n, o, &o);
        FlushInstructionCache(GetCurrentProcess(), (void*)at, n);
        return true;
    };
    call(0x540329, was, 7, (void*)hPierce);
    call(0x63D0B5, kind, 6, (void*)AmmoKind);
    static const u8 select[] = { 0x8B, 0x44, 0x24, 0x04, 0x83, 0xEC, 0x14 }, zoom[] = { 0x56, 0x8B, 0xF1, 0x8A, 0x46, 0x39 };
    if (!PatchCall(0x64B885, 0x4C2EF0, (void*)hShotSound) || !PatchCall(0x5DF79C, 0x5DEDF0, (void*)hGlass) ||
        !Detour(0x5DF790, select, 7, (void*)hSelect, (void**)&oSelect) ||
        !Detour(0x5E55C0, zoom, 6, (void*)hZoom, (void**)&oZoom))
        Log("ammo: silencer and scope work in another way");
    if (!PatchCall(0x5FC8AD, 0x64CA70, (void*)hHoldType)) Log("ammo: 47's own guns are held in another way");
    if (!PatchCall(0x5E5C08, 0x5E56B0, (void*)hSteady)) Log("ammo: scopes sway in another way");
    if (!PatchCall(0x633F4C, 0x51CB40, (void*)hBoneMult)) Log("ammo: damage by body part works in another way");
    for (u32 table : { 0x798F54, 0x79930C, 0x79993C }) {  // the patterns of weapons and mines
        void** s = (void**)(table + 0x284);
        if ((u32)*s == 0x50DC70)
            PatchSlot(s, hSize);
        else
            Log("ammo: the size of a weapon is asked in another way");
        void** const hands = (void**)(table + 0x27C);
        void** const kind = (void**)(table + 0x2B4);
        if ((u32)*hands == 0x6D0900 && (u32)*kind == 0x50EA90)
            PatchSlot(hands, hHands), PatchSlot(kind, hGunType);
        else
            Log("ammo: the hands for a weapon are asked in another way");
    }
}
