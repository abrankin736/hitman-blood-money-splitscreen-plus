// The hooks to everybody.h, 1 and 4.
typedef u32(__fastcall* BodyFlags_t)(u8*, void*, u8*);
static BodyFlags_t oBodyFlags;

static u32 __fastcall hBodyFlags(u8* t, void* e, u8* body) {  // what a person notices about a body that he sees
    if (g_n < 2 || !body) return oBodyFlags(t, e, body);
    int k = BesideBody(body);
    u32 r;
    Guard* g = GuardOf(t);
    {
        About a(k ? k : g ? g->who : 0);
        r = oBodyFlags(t, e, body);
    }
    if (k && g && k != g->who && (r & 0x100)) {
        bool busy = (g->grudge && (g->sees >> g->who & 1)) || Angry(g) || g->talks;
        static int said;
        if (said++ < 100)
            Log("guard %p finds a body with player %d beside it, dealt with player %d%s", t, k, g->who,
                busy ? " and stays with him" : "");
        if (!busy) {
            Turn2(g, k, 0);
            g->last[k] = GetTickCount();
        }
    }
    return r;
}

static u32 __fastcall hCamBody(u8* t, void* e, u8* body) {
    int k = g_n > 1 && body ? BesideBody(body) : 0;
    About a(k);
    return ((BodyFlags_t)0x5BB370)(t, e, body);
}

// the training mission's level control
static Command_t oGate00;

static u8 g_gateLate[MAXP + 1];  // who is still to come along
static float g_gateAt[3];

static void GateLate() {  // whoever still stands outside comes along once he is free; who is further in stays there
    static const int PLACE[6][2] = { { -80, 0 }, { -80, 80 }, { -80, -80 }, { 0, 80 }, { 0, -80 }, { 0, 0 } };
    for (int i = 1; i <= g_n; i++) {
        if (!g_gateLate[i]) continue;
        if (!strstr(g_scene, "\\M00") || Gone(i)) {
            g_gateLate[i] = 0;
            continue;
        }
        if (State(P[i].geom) > 7) continue;  // guide: EHM3MovementControllers; up to 7 = walking, falling
        g_gateLate[i] = 0;
        float to[3], h;
        for (int k = 0; k < 6; k++) {
            const int* q = PLACE[(k + i) % 5];
            if (k == 5) q = PLACE[5];
            to[0] = g_gateAt[0] + q[0], to[1] = g_gateAt[1] + 2, to[2] = g_gateAt[2] + q[1];
            if (k == 5 || (FloorAt(to[0], to[1], to[2], &h) && fabsf(h - g_gateAt[1]) < 40)) break;
        }
        MovePlayer(i, to);
        Log("training: player %d comes along through the gate, to %.0f %.0f %.0f", i, to[0], to[1], to[2]);
    }
}

static int __fastcall hGate00(u8* t, void* e, u32 msg, void* data) {
    u8* own = *(u8**)(t + 0x690);
    // it puts "the" 47 behind the gate: the one whose scene it was
    const int w =
        g_n > 1 && g_filmEv && own && Readable(own, 10) && (unsigned short)msg == *(unsigned short*)(own + 8) ? g_filmWho : 0;
    int by = w ? w : max(1, IndexOf(Current().ptr)), r = 0;
    if (w)
        AsPlayer(w, [&] { r = oGate00(t, e, msg, data); });
    else
        r = oGate00(t, e, msg, data);
    if (g_n > 1 && own && Readable(own, 10) && (unsigned short)msg == *(unsigned short*)(own + 8)) {
        float a[3];
        WorldPos(P[by].geom, a);
        Log("training: the scene at the gate is over, player %d stands at %.0f %.0f %.0f", by, a[0], a[1], a[2]);
        memcpy(g_gateAt, a, 12);
        for (int i = 1; i <= g_n; i++) {
            float b[3];
            WorldPos(P[i].geom, b);
            g_gateLate[i] = i != by && b[0] > a[0] + 40;
        }
    }
    return r;
}

// 6. A car runs somebody over (guide: Zcar__Hithitman, PC 0x6A33F0, asked for by Alllevels_Vehicles_Car): "the" 47 died of it,
// wherever he was. Now whoever stands closest to the car.
typedef void(__cdecl* CarHit_t)(u32);
static CarHit_t oCarHit;

static void __cdecl hCarHit(u32 car) {
    u8* c = GeomOf(car);
    int k = 0;
    float a[3], b[3], least = 1e9f;
    if (c && g_n > 1) {
        WorldPos(c, a);
        for (int i = 1; i <= g_n; i++) {
            if (Gone(i)) continue;
            WorldPos(P[i].geom, b);
            float d = 0;
            for (int q = 0; q < 3; q++) d += (a[q] - b[q]) * (a[q] - b[q]);
            if (d < least) least = d, k = i;
        }
        Log("car '%s' runs over player %d, %.0f from its middle", GeomName(c), k, sqrtf(least));
    }
    HurtNote(k ? k : 1, "Run over by a car");
    About by(k);
    oCarHit(car);
}

static void EverybodyHook() {
    {
        static const u8 is[5] = { 0x8B, 0x44, 0x24, 0x04, 0x56 };
        if (memcmp((void*)0x6A33F0, is, 5) || !Detour(0x6A33F0, is, 5, hCarHit, (void**)&oCarHit))
            Log("cars: the program looks different");
    }
    void** a = (void**)0x795A10;
    void** b = (void**)0x7AC384;
    if ((u32)*a == 0x6342E0)
        oBodyFlags = (BodyFlags_t)PatchSlot(a, hBodyFlags);
    else
        Log("bodies: the program looks different");
    if (!PatchCall(0x5BBF3F, 0x5BB370, hCamBody)) Log("bodies and cameras: the program looks different");
    if ((u32)*b == 0x6B45B0)
        oGate00 = (Command_t)PatchSlot(b, hGate00);
    else
        Log("training: the program looks different");
}
