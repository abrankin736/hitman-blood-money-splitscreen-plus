// Wacky upgrades, third part: people who shoot. Rampage rounds: whoever is hit gets a gun and fires at whoever is nearest, the
// players too, for 20 seconds; then he passes out. Everybody armed: civilians who would run from a player shoot at him instead.
// All of it is the original's own: every person can hold, aim and fire a weapon (guide: ZHM3Actor::CreateItemFromItemTemplate,
// SetWeapon, ActivateItem, ZLNKWHANDS::SetAimTarget, ZHM3Actor::FireWeapon). Only his script does not get its turn meanwhile, or
// it would make him run away or put the gun back.
static struct Rager {
    u8* who;
    int by;  // the player whose round it was, 0: everybody armed
    u32 target;  // whom he shoots at; everybody armed: always this player
    float from, until, next, look, wait;
    int shots;
} g_rager[24];

static Rager* RagerOf(void* t) {
    for (auto& r : g_rager)
        if (r.who && r.who == t) return &r;
    return 0;
}

static bool RageStops(void* script) {  // scripts.h: no turn for his script
    int any = 0;
    for (auto& r : g_rager) any += r.who != 0;
    if (!any) return false;
    u8* o = *(u8**)((u8*)script + 0x24);
    return o && Readable(o, 4) && *(u32*)o == 0x795334 && RagerOf(o);
}

static u8* RageGun(int by) {  // the pattern: like the gun he was hit with, otherwise a small one this mission has
    u8* const mine = by ? (u8*)InHand(by) : 0;
    if (mine && IsKind(mine, 0x771B64 + 0x38))
        if (u8* t = (*(u8 * (__fastcall***)(void*, void*)) mine)[0x274 / 4](mine, 0)) return t;
    for (int type : KitHas(ALL_SMALL))
        if (u8* t = TemplateOf(type)) return t;
    return 0;
}

static bool Rage(u8* g, int by, u32 target, float lasts) {
    if (!Human(g) || RagerOf(g)) return false;
    Rager* r = 0;
    for (auto& q : g_rager)
        if (!q.who) r = &q;
    if (!r) return false;
    u32 gun = ((u32(__fastcall*)(void*, void*))(*(void***)g)[0x66C / 4])(g, 0);
    if (!gun) {
        u8* const t = RageGun(by);
        if (!t) {
            Log("rampage: this mission has no gun for %p", g);
            return false;
        }
        u8* item = ((u8 * (__fastcall*)(void*, void*, u32))(*(void***)g)[0x6B4 / 4])(g, 0, RefOf(t));
        if (!item) return false;
        gun = RefOf(item);
        ((void(__fastcall*)(void*, void*, u32))(*(void***)g)[0x668 / 4])(g, 0, gun);
    }
    ((void(__fastcall*)(void*, void*, u32, int))(*(void***)g)[0x6B8 / 4])(g, 0, gun, 8);  // 8 = LNKACTION_GetItemAlt
    const float now = GameSeconds();
    *r = { g, by, target, now, now + lasts, now + 1.2f };
    Log("rampage: %p starts%s", g, by ? "" : ", he is armed like everybody");
    return true;
}

static void RageAim(Rager& r, u8* at) {
    float a[3], b[3], m[9], n[9], root[3];
    WorldPos(r.who, a), WorldPos(at, b);
    RootOf(r.who, m, root);
    // all of him turns, a quarter of the way each frame; the arms do the rest
    const float fx = -m[0], fz = -m[2], tx = b[0] - a[0], tz = b[2] - a[2];
    float turn = atan2f(fx * tz - fz * tx, fx * tx + fz * tz) * 0.25f;
    const float c = cosf(turn), s = sinf(turn);
    for (int k = 0; k < 9; k += 3) n[k] = m[k] * c - m[k + 2] * s, n[k + 1] = m[k + 1], n[k + 2] = m[k] * s + m[k + 2] * c;
    RootTo(r.who, n, root);
    const float none[3] = { 0, 0, 0 };
    ((void(__fastcall*)(void*, void*, u32, const float*, float, int, int, int, int, int))(*(void***)r.who)[0x464 / 4])(
        r.who, 0, RefOf(at), none, 0.2f, 0, 0, 0, 0, 4);  // 4 = Neck, as his script does it
}

static u8* RageTarget(Rager& r) {
    float a[3], best = 2500, p[3];
    u8* is = 0;
    WorldPos(r.who, a);
    const float eyes[3] = { a[0], a[1] + 150, a[2] };
    auto look = [&](u8* g) {
        WorldPos(g, p);
        const float x = p[0] - a[0], y = p[1] - a[1], z = p[2] - a[2], d = sqrtf(x * x + y * y + z * z);
        if (d < best && !Blocked(eyes, x * 0.95f, y - 20, z * 0.95f, 0x40, 0)) best = d, is = g;
    };
    if (!r.by) {
        const int i = ByRef(r.target);
        if (i && !Gone(i) && !Dying(i)) look((u8*)P[i].geom);
        return is;
    }
    for (int i = 1; i <= g_n; i++)
        if (!Gone(i) && !Dying(i)) look((u8*)P[i].geom);
    u8* near_[16];
    const int n = PeopleNear(r.who, 2500, near_, 16);
    for (int k = 0; k < n; k++) look(near_[k]);
    return is;
}

static void RageEnd(Rager& r) {
    u8* const g = r.who;
    Log("rampage: %p ends after %d shots", g, r.shots);
    r.who = 0;
    if (!Human(g)) return;
    ((void(__fastcall*)(void*, void*, float, int, int, int, int))(*(void***)g)[0x46C / 4])(g, 0, 0.0f, 0, 0, 0, 0);
    if (r.by)
        (*(int(__fastcall***)(void*, void*, u32, void*, void*))g)[0x120 / 4](g, 0, 0x92D, 0, 0);
    else
        ((bool(__fastcall*)(void*, void*, u32, int))(*(void***)g)[0x6BC / 4])(
            g, 0, ((u32(__fastcall*)(void*, void*))(*(void***)g)[0x66C / 4])(g, 0), 1);
}

static void EverybodyArmed() {  // civilians who have seen a player do something he should not
    static DWORD at;
    const DWORD now = GetTickCount();
    int who = 0;
    for (int i = 1; i <= g_n; i++)
        if (WackyHas(i, W_ARMED)) who = i;
    if (!who || now - at < 700) return;
    at = now;
    for (auto& g : g_guard) {
        if (!g.geom || !g.civil || !Human(g.geom) || RagerOf(g.geom) || NotHere(g.geom)) continue;
        for (int i = 1; i <= g_n; i++)
            if (!Gone(i) && !Dying(i) && (g.sees >> i & 1) && Bad(i, &g) >= 4 && Away(&g, i) < 1500) {
                Rage(g.geom, 0, P[i].ref, 12);
                break;
            }
    }
}

static void RageTurn() {  // once a frame
    EverybodyArmed();
    const float now = GameSeconds();
    for (auto& r : g_rager) {
        if (!r.who) continue;
        if (!Human(r.who) || now >= r.until || now < r.from) {
            RageEnd(r);
            continue;
        }
        u8* at = r.target ? GeomOf(r.target) : 0;
        if (now >= r.look || !at) {
            r.look = now + 0.6f;
            at = RageTarget(r);
            if (r.by) r.target = at ? RefOf(at) : 0;
            r.wait = at ? 0 : 1;
        }
        if (!at || r.wait) continue;
        RageAim(r, at);
        if (now < r.next) continue;
        const u32 gun = ((u32(__fastcall*)(void*, void*))(*(void***)r.who)[0x66C / 4])(r.who, 0);
        u8* item = gun ? GeomOf(gun) : 0;
        if (!item || !IsKind(item, 0x771B64 + 0x38)) {
            RageEnd(r);
            continue;
        }
        r.next = now + 0.35f + KitRand(40) * 0.01f;
        if (*(int*)(item + 0x94) < 5) *(int*)(item + 0x94) = 5;  // he does not reload
        ((void(__fastcall*)(void*, void*, u32, bool, float, bool))(*(void***)r.who)[0x678 / 4])(r.who, 0, gun, true, 8.0f, true);
        r.shots++;
    }
}

static void RageForget() { memset(g_rager, 0, sizeof g_rager); }
