// What our own equipment does (rows and prices: GEAR in packs.h; agreed with the owner, 27 December; none has a drawback). What
// is bought is shared and stands in upgrades.txt (plus.h); each player can leave it at home. Everything works through the place
// where the original does its own sums:
//   lock picks     CDoorBase::RequestPickLock (0x5B5860): 47's own multiplier +0xFC4 counts there, after the game's picks
//   quiet pick     the mark "is picking a lock" people see (0x100000 in +0xB7C, made by 0x5F7580 from +0x1038)
//   vests          the damage a hit hands on (0x60047F), the damage of a fall (movement +0x4E0, set at 0x61F44A)
//   health items   ZHitman3::GiveHealth (0x5FB880) as called for painkillers (0x604F03) and adrenaline (0x604F5D)
//   fibre wire     the box in which the nearest person is looked for (0x6047F4: 30 60 80)
//   soft soles     "footsteps make events" (+0x231), read by ZHitman3's step sound (0x5FD7C0)
//   coin           hearing distance of event 17 "DISTRACTION" (6), people hear in ZHM3Actor::OnSound (0x635940)
//   throwing arm   the force with which a thing leaves the hand (0x60E630)
//   holster        "is it detectable?" of every weapon (slot 0x364), the metal detector's look at one thing (0x5D5330)
static bool GearHas(int i, int bit) {
    static int test[] = { 0, Ini("gear1", 0), Ini("gear2", 0), Ini("gear3", 0), Ini("gear4", 0) };  // test: without any menu
    if (i >= 1 && i <= 4 && test[i] >> bit & 1) return true;
    if (RandGear(i, bit)) return true;
    return g_armsOn && !g_kitOn && i >= 1 && i <= MAXP && g_gearOwn >> bit & 1 && !(PackAway(i) >> bit & 1);
}

static float GameSeconds() {
    u8* sys = Sys();
    return *(int*)(sys + 0x48) * *(float*)0x756108;
}

static struct {
    float pickFrom, pickLast, safe;  // seconds of the game
} g_gearAt[MAXP + 1];

static void GearForget() { memset(g_gearAt, 0, sizeof g_gearAt); }

// ---- locks
typedef bool(__fastcall* Pick_t)(u8*, void*, u8*);
static Pick_t oPick;

static bool WackyKey(int i);  // wackyhits.h

static bool __fastcall hPick(u8* door, void* e, u8* who) {
    const bool any = WackyKey(IndexOf(who));
    if (!any && !GearHas(IndexOf(who), OG_PICK)) return oPick(door, e, who);
    float& times = *(float*)(who + 0xFC4);
    const float was = times;
    times *= any ? 0.01f : 0.25f;
    const bool done = oPick(door, e, who);
    times = was;
    return done;
}

typedef void(__fastcall* Seen_t)(u8*, void*);
static Seen_t oSeen;

static void __fastcall hSeen(u8* h, void* e) {
    oSeen(h, e);
    const int i = IndexOf(h);
    if (!h[0x1038] || !GearHas(i, OG_QUIET)) return;
    auto& g = g_gearAt[i];
    const float now = GameSeconds();
    if (now - g.pickLast > 0.5f || now < g.pickLast) g.pickFrom = now;
    g.pickLast = now;
    if (now - g.pickFrom < 3) *(u32*)(h + 0xB7C) &= ~0x100000u;
}

// ---- vests
static float RubberVest(int i, float hurt);  // wackyhits.h
static void EnergyDrink(int i);
static bool SecondLife(int i, u8* h, float hurt);

static void __fastcall hVest(u8* h, void* e, float hurt, float* at, float* n, u32 part, u32 punch) {
    const int i = IndexOf(h);
    const float whole = hurt;
    if (g_struckBang && GearHas(i, OG_PADDED))
        hurt *= 0.25f;
    else if (GearHas(i, OG_PLATE))
        hurt *= 0.5f;
    hurt = RubberVest(i, hurt);
    if (hurt != whole) {
        static int said;
        if (said++ < 40) Log("vest: player %d takes %.1f of %.1f%s", i, hurt, whole, g_struckBang ? " (explosion)" : "");
    }
    ((void(__fastcall*)(void*, void*, float, float*, float*, u32, u32))0x5FFC40)(h, 0, hurt, at, n, part, punch);
}

static void* oFalls;

static void __cdecl GearFalls(u8* move) {  // he begins to fall: how much every metre will hurt
    const int i = IndexOf(*(void**)(move + 0x38));
    if (GearHas(i, OG_PADDED)) *(float*)(move + 0x4E0) *= 0.25f;
    if (WackyHas(i, W_MOON) && WackySays(i, W_MOON)) *(float*)(move + 0x4E0) = 0;
}

static __declspec(naked) void hGearFalls() {
    __asm { pushad
    pushfd
    push esi
    call GearFalls
    add esp, 4
    popfd
    popad
    jmp dword ptr [oFalls]
    }
}

// ---- painkillers, adrenaline
typedef void(__fastcall* Heal_t)(u8*, void*, float, bool);

static void __fastcall hPills(u8* h, void* e, float by, bool adrenaline) {
    const int i = IndexOf(h);
    if (GearHas(i, OG_STRONG)) by = *(float*)(h + 0xFA8);
    ((Heal_t)0x5FB880)(h, 0, by, adrenaline);
    EnergyDrink(i);
    Log("health: player %d takes painkillers, now %.0f", i, Health(h));
}

static const float SAFE_FOR = 8;

static void __fastcall hAdrenaline(u8* h, void* e, float by, bool adrenaline) {
    const int i = IndexOf(h);
    ((Heal_t)0x5FB880)(h, 0, by, adrenaline);
    if (GearHas(i, OG_LONG)) g_gearAt[i].safe = GameSeconds() + SAFE_FOR;
    EnergyDrink(i);
    Log("health: player %d takes adrenaline, now %.0f%s", i, Health(h), GearHas(i, OG_LONG) ? ", nothing hurts for a while" : "");
}

typedef void(__fastcall* Lose_t)(u8*, void*, float);
static Lose_t oLose;

static void __fastcall hLose(u8* h, void* e, float hurt) {  // TakeDamageBase: every harm ends here
    const int i = IndexOf(h);
    if (i && GearHas(i, OG_LONG)) {
        const float left = g_gearAt[i].safe - GameSeconds();
        if (left > 0 && left <= SAFE_FOR) return;
    }
    if (!SecondLife(i, h, hurt)) oLose(h, e, hurt);
}

// ---- the nearest person, with the wire in hand
static u32 __fastcall hNearest(u8* h, void* e, float* mid, float* box) {
    typedef u32(__fastcall * F)(u8*, void*, float*, float*);
    u32 ref = ((F)0x5287D0)(h, 0, mid, box);
    const int i = IndexOf(h);
    if (ref || !GearHas(i, OG_WIRE)) return ref;
    void* has = InHand(i);
    if (!has || TypeOf(has) != 0x26) return ref;
    float mid2[3] = { mid[0], mid[1], mid[2] - 30 }, box2[3] = { box[0], box[1], box[2] + 30 };
    u32 far_ = ((F)0x5287D0)(h, 0, mid2, box2);
    u8* g = GeomOf(far_);
    if (!g) return 0;
    float a[9], x[3], b[9], y[3];  // only somebody who has his back to him; the attack asks for that as well (120 degrees)
    GetXf(h, a, x);
    GetXf(g, b, y);
    const float dx = y[0] - x[0], dz = y[2] - x[2], d = sqrtf(dx * dx + dz * dz);
    const bool back = d > 1 && (-b[0] * dx - b[2] * dz) / d > 0.5f;
    static int said;
    if (said++ < 30) Log("wire: player %d reaches '%s' from %.0f%s", i, GeomName(g), d, back ? "" : ", but not from behind");
    return back ? far_ : 0;
}

// ---- "Throwing arm" (wish 290): coins, tools, bodies of weapons and mines leave the hand faster, knives reach twice as far
// (guide: ZHitmanActionThrowItem::ReleaseItem, PC 0x60E630, slot 0x7907F4). A knife flies to what he aims at, or 7 m straight on
// when that is farther away: 490000 at 0x79251C, 700 at 0x60E939.
typedef void(__fastcall* ThrowGo_t)(u8*, void*, float);
static ThrowGo_t oThrow;

static void FloatAt(u32 at, float f) {
    DWORD o;
    VirtualProtect((void*)at, 4, PAGE_EXECUTE_READWRITE, &o);
    *(float*)at = f;
    VirtualProtect((void*)at, 4, o, &o);
}

static u8* g_threw;  // throwlog=1: the thing thrown last, from where and when
static float g_threwAt[4];

static void ThrowLook() {
    static const float AT[] = { 0.2f, 0.5f, 1, 2, 4 };
    static int next;
    const float age = g_threw ? GameSeconds() - g_threwAt[3] : 0;
    if (!g_threw || age < 0.1f) next = 0;
    if (!g_threw || (age >= 0 && age < AT[next])) return;
    float p[3];
    if (age < 0 || !Readable(g_threw, 0x50)) {
        g_threw = 0;
        return;
    }
    WorldPos(g_threw, p);
    const float x = p[0] - g_threwAt[0], z = p[2] - g_threwAt[2];
    Log("throw: after %.1f s '%s' is %.0f away, %.0f lower", age, GeomName(g_threw), sqrtf(x * x + z * z), g_threwAt[1] - p[1]);
    if (++next == 5) g_threw = 0, next = 0;
}

static void __fastcall hThrow(u8* a, void* e, float force) {
    const int i = IndexOf(*(u8**)(a + 0x10));
    if (i && Ini("throwlog", 0)) {
        g_threw = *(u8**)(a + 0x14), g_threwAt[3] = GameSeconds();
        WorldPos(P[i].geom, g_threwAt);
        Log("throw: player %d, '%s', %.2f", i, g_threw ? GeomName(g_threw) : "", force);
    }
    if (!i || !GearHas(i, OG_ARM)) return oThrow(a, e, force);
    static const int more = Ini("armmore", 145);
    static int said;
    if (said++ < 40) Log("throw: player %d, %.2f instead of %.2f", i, force * more / 100, force);
    FloatAt(0x79251C, 1400.0f * 1400), FloatAt(0x60E939, 1400);
    oThrow(a, e, force * more / 100);
    FloatAt(0x79251C, 490000), FloatAt(0x60E939, 700);
}

// ---- footsteps
typedef u32(__fastcall* Step_t)(u8*, void*, u32);
static Step_t oStep;

static u32 __fastcall hStep(u8* h, void* e, u32 a) {
    const int i = IndexOf(h);
    if (!h[0x231] || !GearHas(i, OG_SOLES) || (*(bool(__fastcall***)(void*, void*))h)[0x3D4 / 4](h, 0)) return oStep(h, e, a);
    static int said;
    if (said++ < 10) Log("steps: player %d walks without a sound", i);
    h[0x231] = 0;
    const u32 r = oStep(h, e, a);
    h[0x231] = 1;
    return r;
}

// ---- the coin: people get to hear everything of its kind from twice as far; what is not such a coin is left out again
static struct {
    void* coin;
    int who;
} g_coinOf[MAXP * 10];

static int g_coinsKnown;

static void CoinIs(void* coin, int who) {  // inv.h, CoinsLook: every player's ten coins are noted once
    static LONG in = -1;
    if (in != g_changes) in = g_changes, g_coinsKnown = 0;
    for (int k = 0; k < g_coinsKnown; k++)
        if (g_coinOf[k].coin == coin) return (void)(g_coinOf[k].who = who);
    if (g_coinsKnown < (int)(sizeof g_coinOf / sizeof *g_coinOf)) g_coinOf[g_coinsKnown++] = { coin, who };
}

static float* const HEAR[] = { (float*)0x805154, (float*)0x817BEC };  // the general table and the one of A New Life

struct Heard {  // guide: CEVENTINFO
    float at[3];
    int what;
    float far_;
    u32 whose;
    int kind;
    u32 from;
};

typedef void(__fastcall* Sound_t)(u8*, void*, void*);
static bool QuietAny(), TooQuiet(const Heard* h);  // ammo.h
static Sound_t oSound;

static struct {  // test (shotlog=1): who heard a distraction, and whether he goes there
    u8* who;
    float was[3], at[3];
    DWORD when;
    int said;
} g_heardLog[12];

static void HeardLook() {
    for (auto& h : g_heardLog) {
        if (!h.who || GetTickCount() - h.when < 3000u * (h.said + 1)) continue;
        float me[3], own[3];
        WorldPos(h.who, me), WorldPos(P[1].geom, own);
        auto far_ = [&](const float* a) { return sqrtf((a[0] - me[0]) * (a[0] - me[0]) + (a[2] - me[2]) * (a[2] - me[2])); };
        Log("heard: %p after %d s: %.0f from where he was, %.0f from the sound, %.0f from player 1", h.who, 3 * (h.said + 1),
            far_(h.was), far_(h.at), far_(own));
        if (++h.said == 4) h.who = 0;
    }
}

static void __fastcall hSound(u8* t, void* e, void* list) {
    static const int log = Ini("shotlog", 0);  // test: what is heard, and where it comes from
    if (!list || (*HEAR[0] <= 6 && !QuietAny() && !log)) return oSound(t, e, list);
    typedef void(__fastcall * Init_t)(void*, void*, int*);
    typedef Heard*(__fastcall * Next_t)(void*, void*, int*);
    int run[8] = {}, n = 0, what[16];
    Heard* out[16];
    ((Init_t)(*(void***)list)[0x50 / 4])(list, 0, run);
    for (Heard* h = ((Next_t)(*(void***)list)[0x68 / 4])(list, 0, run); h && n < 16;
         h = ((Next_t)(*(void***)list)[0x68 / 4])(list, 0, run)) {
        if (log && h->what != 8) {
            float me[3];
            WorldPos(t, me);
            Log("heard: %p at %.0f %.0f %.0f hears %d at %.0f %.0f %.0f, %.0f away, of %x", t, me[0], me[1], me[2], h->what,
                h->at[0], h->at[1], h->at[2], h->far_, h->whose);
            bool known = h->what != 17;
            for (auto& q : g_heardLog) known |= q.who == t;
            for (auto& q : g_heardLog)
                if (!known && !q.who) {
                    known = true, q.who = t, q.when = GetTickCount(), q.said = 0;
                    memcpy(q.was, me, 12), memcpy(q.at, h->at, 12);
                }
        }
        if (TooQuiet(h)) {
            what[n] = h->what, h->what = 0, out[n++] = h;
            continue;
        }
        if (h->what != 17) continue;
        int who = 0;
        void* g = h->whose ? GeomOf(h->whose) : 0;
        for (int k = 0; k < g_coinsKnown && g; k++)
            if (g_coinOf[k].coin == g) who = g_coinOf[k].who;
        const float far_ = h->far_ > 50 ? h->far_ / 100 : h->far_;
        static int said;
        if (far_ > 6 && said++ < 60)
            Log("hearing: a thing of player %d from %.1f m%s", who, far_, GearHas(who, OG_COIN) ? "" : ", left out");
        if (far_ > 6 && !GearHas(who, OG_COIN)) what[n] = 17, h->what = 0, out[n++] = h;
    }
    oSound(t, e, list);
    for (int k = 0; k < n; k++) out[k]->what = what[k];
}

// whose coins there are, when no list of our own goes through everybody's things ("Inventory without pausing" off, or alone)
static void CoinsLook() {
    static DWORD at;
    static LONG in = -1;
    if ((g_n > 1 && Opt(O_INV)) || (in == g_changes && GetTickCount() - at < 10000)) return;
    at = GetTickCount(), in = g_changes;
    EachItem([](u8*, u8* o, int who) {
        if (TypeOf(o) == 300) CoinIs(o, who);
    });
    static int said;
    if (said++ < 10) Log("equipment: %d coins of players are known", g_coinsKnown);
}

static void GearFrame() {  // once a frame
    HeardLook();
    bool any = false;
    for (int i = 1; i <= g_n; i++) any |= GearHas(i, OG_COIN);
    for (float* f : HEAR)
        if (*f == 6 || *f == 12) *f = any ? 12.0f : 6.0f;
    if (any && g_mission) CoinsLook();
}

// ---- searches
static bool Holstered(void* item) {  // small, put away, and he has the holster
    if (!item) return false;
    int i = IndexOf((*(void*(__fastcall***)(void*, void*))item)[0x280 / 4](item, 0));  // whose it is, else whose turn it is
    if (!i) i = IndexOf(Current().ptr);
    if (InHand(i) == item) return false;
    if (WackyHas(i, W_HIDE)) return WackySays(i, W_HIDE, ItemName(TypeOf(item)));
    if (!GearHas(i, OG_HOLSTER)) return false;
    const int type = TypeOf(item);
    if (!KitGun(type) || (u32)((int(__cdecl*)(int))0x648F00)(type) > 1) return false;
    static int said;
    if (said++ < 40) Log("search: nobody finds '%s' of player %d", ItemName(type), i);
    return true;
}

static bool __fastcall hGearFound(void* item, void* e) {
    return (*(bool(__fastcall***)(void*, void*))item)[0x364 / 4](item, 0) && !Holstered(item);
}

static bool __fastcall hGearMetal(void* t, void* e, void* item) {
    return ((bool(__fastcall*)(void*, void*, void*))0x5D5330)(t, 0, item) && !Holstered(item);
}

static bool PatchSlotCall(u32 at, void* to) {  // call [edx+0x364], six bytes
    static const u8 was[] = { 0xFF, 0x92, 0x64, 0x03, 0, 0 };
    u8* c = (u8*)at;
    if (memcmp(c, was, 6)) return false;
    DWORD o;
    VirtualProtect(c, 6, PAGE_EXECUTE_READWRITE, &o);
    c[0] = 0xE8, *(int*)(c + 1) = (int)to - (int)(at + 5), c[5] = 0x90;
    VirtualProtect(c, 6, o, &o);
    FlushInstructionCache(GetCurrentProcess(), c, 6);
    return true;
}

// ---- things there are two of: handed out when a mission begins, not after loading (then they are in the save)
static void GearItems() {
    GearForget();
    if ((!g_armsOn || g_kitOn) && !RandBox(O_RGEAR)) return;
    for (int i = 1; i <= g_n; i++) {
        auto more = [&](int type) {
            if (!Carried(i, type)) return;
            int was = SwitchTo(i);
            ((void*(__fastcall*)(void*, void*, int, bool))0x617DC0)(P[i].geom + 0xB40, 0, type, true);
            SwitchTo(was);
            Log("equipment: player %d has a second '%s'", i, ItemName(type));
        };
        if (GearHas(i, OG_SECOND)) more(265), more(267);
        if (GearHas(i, OG_SYRINGE))
            for (int t = 0x33; t <= 0x36; t++)
                if (const char* n = ItemName(t))
                    if (strstr(n, "Anastetic") || strstr(n, "Poison")) more(t);
    }
}

static void OwnGearSay() {  // test step "arms"
    for (int i = 1; i <= g_n; i++) {
        char t[400] = "";
        for (auto& g : GEAR)
            if (g.does && GearHas(i, g.bit)) sprintf_s(t + strlen(t), 40, " %s;", g.name);
        Log("play: p%d own equipment:%s", i, t);
    }
}

static void GearHook() {
    static const u8 pick[] = { 0x83, 0xEC, 0x20, 0x56, 0x8B, 0xF1 }, seen[] = { 0x83, 0xEC, 0x18, 0x56, 0x8B, 0xF1 },
                    lose[] = { 0x56, 0x8B, 0xF1, 0x8A, 0x86, 0xF4, 0x13, 0, 0 };
    char no[200] = "";
    auto ok = [&](const char* what, bool is) {
        if (!is) strcat_s(no, " "), strcat_s(no, what);
    };
    const bool arm = *(u32*)0x7907F4 == 0x60E630 && *(float*)0x79251C == 490000 && *(float*)0x60E939 == 700;
    if (arm) oThrow = (ThrowGo_t)PatchSlot((void**)0x7907F4, hThrow);
    ok("throw", arm);
    ok("lock", Detour(0x5B5860, pick, 6, (void*)hPick, (void**)&oPick));
    ok("quiet", Detour(0x5F7580, seen, 6, (void*)hSeen, (void**)&oSeen));
    ok("vest", PatchCall(0x60047F, 0x5FFC40, (void*)hVest));
    oFalls = (void*)0x523EA0;
    ok("fall", PatchCall(0x61F450, 0x523EA0, (void*)hGearFalls));
    ok("painkillers", PatchCall(0x604F03, 0x5FB880, (void*)hPills));
    ok("adrenaline", PatchCall(0x604F5D, 0x5FB880, (void*)hAdrenaline));
    ok("damage", Detour(0x5FB950, lose, 9, (void*)hLose, (void**)&oLose));
    ok("wire", PatchCall(0x6047F4, 0x5287D0, (void*)hNearest));
    void **step = (void**)0x7903C8, **sound = (void**)0x795920;
    if ((u32)*step == 0x5FD7C0) oStep = (Step_t)PatchSlot(step, hStep);
    if ((u32)*sound == 0x635940) oSound = (Sound_t)PatchSlot(sound, hSound);
    ok("steps", oStep != 0), ok("hearing", oSound != 0);
    ok("search", PatchSlotCall(0x6A70FA, (void*)hGearFound) && PatchSlotCall(0x6A73AC, (void*)hGearFound));
    ok("metal", PatchCall(0x5D573C, 0x5D5330, (void*)hGearMetal) && PatchCall(0x5D5766, 0x5D5330, (void*)hGearMetal));
    Log("own equipment: %s%s", *no ? "code differs for" : "ready", no);
}
