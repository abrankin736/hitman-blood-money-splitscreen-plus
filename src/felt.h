// When a controller shakes (shake.h): the places where the console versions do it. Shot: hRound (guide:
// ZHM3WeaponsControl::WeaponRoundFire). Hit: 0x600310, called at 0x60098C (ZHitman3::OnProjectileHit). Blow: 0x5FFC40 at 0x6009E3
// (TakeDamage with bPunch).
// Landing: 0x61F791 in 0x61F640, right behind the choice how he lands (movement object: his 47 at +0x38, height of the fall in
// [esp+0xC]). Not taken over: ladders, lifts and pushing through a crowd.
// guide: WT_REVOLVER 1, WT_PUMPGUN 5, WT_SHOTGUN 6
static int GunKind(void* gun) {
    if (!gun) return 0;
    void* tpl = ((void*(__fastcall*)(void*, void*))(*(u32**)gun)[0x2E4 / 4])(gun, 0);
    return tpl ? ((int(__fastcall*)(void*, void*))(*(u32**)tpl)[0x2B4 / 4])(tpl, 0) : 0;
}

static void ShakeShot(int i, void* gun) {
    int k = GunKind(gun);
    Shake(i, k == 1 ? SH_REVOLVER : k == 5 || k == 6 ? SH_PUMP : SH_SHOT);
}

// Option "Vests work under disguises" (wish of the owner, 27 December). A hit asks whether he wears his own suit (guide:
// ZHitman3::OnProjectileHit, m_pCurrentSuit and m_pHMAsHM); if not, only the flexible flak vest counts. With the option on that
// jump
// at 0x60044B is always taken, so every vest counts as it does in the suit.
static void VestRule() {
    u8* at = (u8*)0x60044B;
    const u8 want = Opt(O_VEST) ? 0xEB : 0x74;
    if (*at == want || (*at != 0x74 && *at != 0xEB) || at[1] != 0x41) return;
    DWORD o;
    VirtualProtect(at, 1, PAGE_EXECUTE_READWRITE, &o);
    *at = want;
    VirtualProtect(at, 1, o, &o);
    Log("vests: %s", want == 0xEB ? "count in all clothes" : "as in the original");
}

static bool g_struckBang;  // the hit is an explosion (gear.h)

static void __fastcall hStruck(u8* p, void* e, u8* info) {
    VestRule();
    float was = *(float*)(p + 0xFA4);
    bool bang = *(int*)(info + 0x80) == 7;
    float base = *(float*)(info + 0x88);
    void* gun = bang ? 0 : ((void*(__cdecl*)(u32))0x4E5110)(((u32*)info)[2]);
    int kind = bang ? (base < 50 ? SH_BANG : SH_BIGBANG) : 0;
    if (!bang) {
        int k = GunKind(gun);
        kind = k == 5 || k == 6 ? SH_HITBIG : SH_HIT;
    }
    g_struckBang = bang;
    ((void(__fastcall*)(void*, void*, void*))0x600310)(p, 0, info);
    if (*(float*)(p + 0xFA4) != was) {
        int i = IndexOf(p);
        u32* v = (u32*)info;
        Shake(i, kind);
        if (i) {
            if (bang)
                HurtByBang(i, v[3], v[2]);
            else
                HurtBySomebody(i, v[3] ? GeomOf(v[3]) : 0, false);
        }
    }
}

static void __fastcall hBlow(u8* p, void* e, float hurt, float* at, float* n, u32 part, u32 punch) {
    if (int i = IndexOf(p)) {
        Shake(i, SH_BLOW);
        HurtByBlow(i);
    }
    ((void(__fastcall*)(void*, void*, float, float*, float*, u32, u32))0x5FFC40)(p, 0, hurt, at, n, part, punch);
}

static void* oLand;

static void __cdecl Landed(u8* move, float h) {
    int i = IndexOf(*(void**)(move + 0x38));
    if (i && h > 25) {
        if (h > 300) HurtNote(i, "Fall");
        Shake(i, h < 100 ? SH_LAND : h < 300 ? SH_LANDFAR : SH_LANDHIGH);
        static int said;
        if (said++ < 40) Log("shake: player %d fell %.0f", i, h);
    }
}

static __declspec(naked) void hLand() {
    __asm { pushad
    pushfd
    mov eax, [esp + 0x24 + 0x0C]
    push eax
    push esi
    call Landed
    add esp, 8
    popfd
    popad
    jmp dword ptr [oLand]
    }
}

// once a frame: the heartbeat (guide: ZHM3GameData::UpdateHeartBeat; tension = goal of the yellow bar, its rise = how far the bar
// still has to go; ZHM3OverlayCameraClass: always felt while aiming through a scope)
static void ShakeFrame() {
    static struct {
        float amp, beat, tense;
    } h[MAXP + 1];

    static DWORD last;
    DWORD now = GetTickCount();
    float dt = min(0.2f, (now - last) / 1000.0f);
    last = now;
    g_shakeAt = now;
    g_shakeHold = g_n < 1 || g_frame - g_lastUpd > 3;
    if (g_shakeHold) return;
    for (int i = 1; i <= g_n; i++) {
        auto& b = h[i];
        float goal = g_bar[i].mine,
              tense =
                  g_bar[i]
                      .felt; /* only the guards who deal with him: one who has met nobody moves every bar, but no controller */
        if (g_n < 2) {
            u8* gd = GameData();
            u8* o = gd ? *(u8**)(gd + 0xA4C) : 0;
            goal = o ? *(float*)(o + 0x168) : 0;
            b.tense = b.tense < goal ? min(b.tense + 2, goal) : max(b.tense - 2, goal);
            tense = b.tense;
        }
        float rise = goal - tense;
        if (rise > 10) b.amp = 1;
        float a = b.amp;
        {
            int m = 0;
            if (g_n < 2) {
                u8* c = *(u8**)(P[1].geom + 0xB50);
                if (c && Readable(c, 0xD4)) m = *(int*)(c + 0xD0);
            } else if (i == g_camOf)
                m = g_cam ? *(int*)(g_cam + 0xD0) : 0;
            else if (P[i].cam)
                m = *(int*)(P[i].cam + 0xD0 - CAM_FROM);
            if (m == 3 || m == 4 || m == 5 || m == 9) a = 1;
        } /* scope, keyhole, wardrobe, binoculars (guide: ZHM3OverlayCameraClass::ClassFrameUpdate); P[i].cam is a copy that begins at +0x28 */
        if (*(u32*)(P[i].geom + 0x3D8) & 0x40000) a = 0;
        g_beat[i][0] = a * (b.beat <= .075f ? .5f : b.beat >= .2f && b.beat <= .275f ? .7f : 0);
        g_beat[i][1] = rise > 10 ? 1.0f : 0;
        b.beat += dt;
        if (2 / (goal * .02f + 1) < b.beat) b.beat = 0;
        b.amp = max(0.0f, b.amp - dt * .03f);
    }
}

static void ShakeHooks() {
    static const u8 want[] = { 0xD9, 0x44, 0x24, 0x0C, 0xD8, 0x1D, 0x58, 0x56, 0x75, 0x00 };
    bool a = PatchCall(0x60098C, 0x600310, hStruck), b = PatchCall(0x6009E3, 0x5FFC40, hBlow),
         c = Detour(0x61F791, want, 10, hLand, &oLand);
    Log("vibration: hits %s, blows %s, landings %s", a ? "yes" : "no", b ? "yes" : "no", c ? "yes" : "no");
}
