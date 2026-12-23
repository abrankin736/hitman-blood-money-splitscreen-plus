// Places that watch "Hitman". In the game they look only at player 1 or at the current 47, so the others walked through metal detectors and boxed security zones unseen, and scenes that start when Hitman gets somewhere waited for player 1.
//  ZSecurityZone::FrameUpdate (PC 0x5BAD70), CMetalDetector::TimeUpdate (0x5D5820): once per player, each with his own "is inside" mark.
//  CCheckInside::TimeUpdate (0x5428E0, also for ZMirrorIntact), HM3CheckInsideMulti (0x5C6150), ZCheckInsideRoom (0x5DE500): one mark for the team. Somebody is inside from the first who enters until the last has left.
//  ZHFlow::FlowInstanceCollision (0x5ADF20): the crowd makes room for everybody; it runs away from whoever shot last. ZSecurityCamera::Command (0x5BBFC0): about the player it sees.
static struct Zone { u8* t; int who; u8 is[MAXP + 1]; } g_zone[1024]; static int g_zones; static Zone* g_multi; static Void1_t oSecure, oMetal, oInside, oMulti, oRoom, oFlow, oFlowPush; static Command_t oTape;
static Zone* ZoneOf(void* t) { u32 h = ((u32)t >> 4) * 2654435761u >> 22; for (int k = 0; k < 1024; k++, h = (h + 1) & 1023) { if (g_zone[h].t == t) return &g_zone[h]; if (!g_zone[h].t) { if (g_zones > 900) return 0; g_zones++; g_zone[h].t = (u8*)t; g_zone[h].who = 1; return &g_zone[h]; } } return 0; }
static void EscapeForget(); static void ZonesForget() { memset(g_zone, 0, sizeof g_zone); g_zones = 0; g_multi = 0; g_loud = 1; EscapeForget(); }
static bool ZonesOn() { static int on = Ini("zones", 1); return on && g_n > 1; }
static const char* ZoneName(u8* t) { u8* g = *(u8**)(t + 0x24); return g ? GeomName(g) : "-"; }
static void ZoneSays(u8* t, const char* what, int i, bool in) { static int said; if (said++ < 400) Log("zone %s '%s': player %d %s", what, ZoneName(t), i, in ? "is in" : "has left"); }
template<int AT, Void1_t* OLD> static void __fastcall hEach(u8* t, void* e) {      // one mark per player; player 1's stays the one in the object, which is saved with the level
    Zone* z = ZonesOn() ? ZoneOf(t) : 0; if (!z) { (*OLD)(t, e); return; } z->is[1] = t[AT];
    for (int i = 1; i <= g_n; i++) { t[AT] = z->is[i]; g_zoneOf = i; { About a(i); (*OLD)(t, e); } g_zoneOf = 0; if (!t[AT] != !z->is[i]) ZoneSays(t, AT == 0xA4 ? "metal detector" : "security", i, t[AT] != 0); z->is[i] = t[AT]; } t[AT] = z->is[1];
}
static void __fastcall hInside(u8* t, void* e) {
    Zone* z = ZonesOn() ? ZoneOf(t) : 0; if (!z || ((u8*(__fastcall*)(void*, void*))0x542340)(t, 0) != P[1].geom) { oInside(t, e); return; }
    int in = 0; for (int i = 1; i <= g_n && !in; i++) if (((bool(__fastcall*)(void*, void*, void*))0x5D44A0)(t, 0, P[i].geom)) in = i; bool was = t[0x4A] != 0; if (in) z->who = in;
    if (!was) g_zoneOf = in; { About a(z->who); ((void(__fastcall*)(void*, void*, void*))0x5425E0)(t, 0, P[in ? in : z->who].geom); } g_zoneOf = 0; t[0x4B] = 0; if (was != (t[0x4A] != 0)) ZoneSays(t, "trigger", z->who, !was);
}
static bool Within(u8* t, int i) { u8* g = *(u8**)(t + 0x24); float p[3] = {}; if (!g) return false; ((void(__fastcall*)(void*, void*, float*))0x4E5340)(P[i].geom, 0, p); ((void(__fastcall*)(void*, void*, float*))0x4E5DC0)(P[i].geom, 0, p); ((void(__fastcall*)(void*, void*, float*))0x4E5E00)(g, 0, p); return ((bool(__fastcall*)(void*, void*, float*, float))(*(u32**)g)[0x170 / 4])(g, 0, p, -10.0f); }
static u8* __cdecl MultiRef(u32 ref) { u8* g = ((u8*(__cdecl*)(u32))0x4E5110)(ref); g_zoneOf = 0; if (!g_multi || g != P[1].geom) return g; int in = 0; for (int i = 1; i <= g_n && !in; i++) if (Within(g_multi->t, i)) in = i; if (in) g_multi->who = in; g_zoneOf = in; return P[g_multi->who].geom; }
static void __fastcall hMulti(u8* t, void* e) { Zone* z = ZonesOn() ? ZoneOf(t) : 0; int was = *(int*)(t + 0x58); g_multi = z; oMulti(t, e); g_multi = 0; g_zoneOf = 0; if (z && was != *(int*)(t + 0x58)) Log("zone list '%s': %x -> %x (player %d)", ZoneName(t), was, *(int*)(t + 0x58), z->who); }
static void __fastcall hRoom(u8* t, void* e) {
    u8*& man = *(u8**)(t + 0x70); Zone* z = ZonesOn() && !*(u8**)(t + 0x74) && man == P[1].geom ? ZoneOf(t) : 0; if (!z) { oRoom(t, e); return; } int in = 0; void** rooms = (void**)(t + 0x30); typedef u32(__fastcall* Run_t)(void*, void*, void*);
    for (int i = 1; i <= g_n && !in; i++) { void* r = *(void**)(P[i].geom + 0x12D0); if (!r) continue; u32 id = ((u32(__fastcall*)(void*, void*))0x4E50F0)(r, 0), run[8] = {}; ((Run_t)((void**)*rooms)[0x50 / 4])(rooms, 0, run); for (u32 ref = ((Run_t)((void**)*rooms)[0x60 / 4])(rooms, 0, run); run[0] && !in; ref = ((Run_t)((void**)*rooms)[0x60 / 4])(rooms, 0, run)) if (ref == id) in = i; }
    bool was = t[0x7C] != 0; if (in) z->who = in; if (!*(void**)(P[z->who].geom + 0x12D0)) return; man = P[z->who].geom; if (!was) g_zoneOf = in; { About a(z->who); oRoom(t, e); } g_zoneOf = 0; man = P[1].geom; if (was != (t[0x7C] != 0)) ZoneSays(t, "room", z->who, !was);
}
static int __fastcall hTape(void* t, void* e, u32 msg, void* data) { int i = g_n > 1 && data && Readable(data, 12) ? ByRef(*(u32*)data) : 0; About a(i); return oTape(t, e, msg, data); }
static void __fastcall hFlow(void* t, void* e) { if (!ZonesOn()) { oFlow(t, e); return; } u8* was = Slot0(); if (g_loud < 1 || g_loud > g_n) g_loud = 1; Slot0() = P[g_loud].geom; oFlow(t, e); Slot0() = was; }
static void __fastcall hFlowPush(u8* t, void* e) {
    oFlowPush(t, e); if (!ZonesOn()) return; u8* data = *(u8**)(t + 0x104); int sx = *(int*)(data + 0x10), sy = *(int*)(data + 0x14); float scale = (sx / (*(float*)(t + 0x13C) * 100) + sy / (*(float*)(t + 0x140) * 100)) * 0.5f;
    for (int i = 1; i <= g_n; i++) if (i != g_loud) { float w[3] = {}, m[3]; void* out[64]; WorldPos(P[i].geom, w); ((void(__fastcall*)(void*, void*, float*, float*, int, int))0x5AC290)(t, 0, m, w, sx, sy); ((int(__fastcall*)(void*, void*, float*, float, float, void*, void**, u32))0x5AB880)(t, 0, m, scale * 60, 1.0f, 0, out, 7); }
}
// Doors (guide: CDoorAnim::CheckMovement, PC 0x5B95F0; SetupVariableArcordingToHitman 0x5B6350): a swinging door stopped only for player 1's body and was quiet only if player 1 was sneaking.
typedef float(__fastcall* DoorMove_t)(void*, void*, const float*, const float*, float*, float*); static DoorMove_t oDoorMove;
static float __fastcall hDoorMove(void* t, void* e, const float* m0, const float* p0, float* m1, float* p1) { if (!ZonesOn()) return oDoorMove(t, e, m0, p0, m1, p1); float all = 1; u8* was = Slot0(); for (int i = 1; i <= g_n; i++) { Slot0() = P[i].geom; all *= oDoorMove(t, e, m0, p0, m1, p1); } Slot0() = was; return all; }      // what is left of the way for one is what the next is asked about
static void __fastcall hDoorHow(void* t, void* e, u8* by) { u8* was = Slot0(); if (g_n > 1 && by && IndexOf(by)) Slot0() = by; ((void(__fastcall*)(void*, void*, u8*))0x5B6350)(t, 0, by); Slot0() = was; }
static void __fastcall hHang(void* t, void* e) { typedef void(__fastcall* F)(void*, void*); if (!ZonesOn()) { ((F)0x57BC40)(t, 0); return; } u8* was = Slot0(); for (int i = 1; i <= g_n; i++) Slot0() = P[i].geom, ((F)0x57BC40)(t, 0); Slot0() = was; }      // hanging things are pushed by everybody (guide: ZPhysicsBasedAnimated::Collision)
// The two women of the duel in M11 (guide: ZHM3LevelControlM11::DoColiCheck, PC 0x6C72B0): their blades only noticed the current 47, so players 2-4 could not be hurt.
static void __fastcall hBlade(void* t, void* e, void* item, void* actor, float len) { typedef void(__fastcall* F)(void*, void*, void*, void*, float); if (!ZonesOn()) { ((F)0x6C72B0)(t, 0, item, actor, len); return; } for (int i = 1; i <= g_n; i++) { About a(i); ((F)0x6C72B0)(t, 0, item, actor, len); } }
// A thrown knife (guide: ZKnifeThrower::FrameUpdate, PC 0x5BE5A0; who threw it: +0x3C) says "Hitman did it" when it hits: that has to be the one who threw it.
static Void1_t oKnife; static void __fastcall hKnife(u8* t, void* e) { int i = ZonesOn() ? ByRef(*(u32*)(t + 0x3C)) : 0; static u8* last; if (i && t != last) { last = t; Log("knife thrown by player %d", i); } About a(i); oKnife(t, e); }
// When it kills somebody it stays in the body; for that the game reads how the first part of its template is turned (guide: m_pGroupFirst, GetMat; PC 0x5BEC07). A knife whose model is not in this mission has no parts: crash at 435acb, also with one player (kn40, ct9). Then: not turned.
static void __fastcall hKnifeMat(void* part, void* e, float* m) { if (part) { ((void(__fastcall*)(void*, void*, float*))0x431490)(part, 0, m); return; } for (int k = 0; k < 9; k++) m[k] = k % 4 ? 0.f : 1.f; Log("this knife has no model in this mission"); }
// The way out of M10 (guide: ZHM3LevelControlM10::Command, PC 0x6C3D60; case with the diamonds +0x5F0, message "mission complete" +0x5F4): the diamonds only counted if the player who pressed "Escape" carried them himself. Now any player may.
// "Escape" itself (+0x600, messages 0x8F3 on, 0x8F4 off) is an action that the game hangs on the one Hitman, the first time somebody stands at the exit or when the last target dies. With several players it stayed with whoever was the current 47
// at that moment, wherever he was, and nobody else got it. Now everybody has his own, and it shows while he stands in the exit area himself (guide: ZAction::Show 0x52B140, Hide 0x52A580).
static u8* g_escape[MAXP + 1]; static bool g_escapeOn; static signed char g_escapeSeen[MAXP + 1]; static Command_t oOut10;
static void EscapeForget() { memset(g_escape, 0, sizeof g_escape); g_escapeOn = false; }
static bool AtExit(int i) { bool any = false; for (auto& z : g_zone) if (z.t && Readable(z.t, 0x28) && strstr(ZoneName(z.t), "ExitAreas")) { any = true; if (Within(z.t, i)) return true; } if (!any) { static bool said; if (!said) { said = true; Log("way out: no exit area known"); } return true; } return false; }
static void ExitsShow() { static DWORD at; DWORD now = GetTickCount(); if (!g_escapeOn || g_n < 2 || now - at < 200) return; at = now; for (int i = 1; i <= g_n; i++) if (g_escape[i]) { bool in = AtExit(i); if (g_escapeSeen[i] == (in ? 1 : 0)) continue; g_escapeSeen[i] = in; Log("way out: %s for player %d", in ? "offered" : "not offered", i); ((Void1_t)(in ? 0x52B140 : 0x52A580))(g_escape[i], 0); } }
static int __fastcall hOut10(u8* t, void* e, u32 msg, void* data) {
    int i = 0; u32 m = msg & 0xFFFF; u8*& own = *(u8**)(t + 0x600);
    if (ZonesOn() && (m == 0x8F3 || m == 0x8F4)) { int r = 0; if (!g_escape[1]) g_escape[1] = own; for (int k = 1; k <= g_n; k++) { own = g_escape[k]; { About a(k); r = oOut10(t, e, msg, data); } g_escape[k] = own; } own = g_escape[1]; g_escapeOn = m == 0x8F3; memset(g_escapeSeen, -1, sizeof g_escapeSeen); Log("way out: %s, actions %p %p %p %p", g_escapeOn ? "open" : "closed", g_escape[1], g_escape[2], g_escape[3], g_escape[4]); return r; }
    if (ZonesOn() && m == *(unsigned short*)(t + 0x5F4)) { u8* c = ((u8*(__cdecl*)(u32))0x4E5110)(*(u32*)(t + 0x5F0)); if (c) i = IndexOf(((void*(__fastcall*)(void*, void*))(*(void***)c)[0x280 / 4])(c, 0)); Log("way out: the diamonds are with player %d", i); }
    About a(i); return oOut10(t, e, msg, data);
}
static void ZonesHook() {
    if (*(u32*)(0x7AEF44 + 0x70) == 0x6C3D60) oOut10 = (Command_t)PatchSlot((void**)(0x7AEF44 + 0x70), hOut10); else Log("M10 code differs");
    if (!PatchCall(0x6C75FF, 0x6C72B0, hBlade) || !PatchCall(0x6C7623, 0x6C72B0, hBlade)) Log("blades: code differs"); if (*(u32*)(0x78898C + 0x6C) == 0x5BE5A0) oKnife = (Void1_t)PatchSlot((void**)(0x78898C + 0x6C), hKnife); else Log("knife code differs"); if (!PatchCall(0x5BEC07, 0x431490, hKnifeMat)) Log("knife: code differs");
    if (!PatchCall(0x57C4EA, 0x57BC40, hHang)) Log("hanging things: code differs");
    { u32 T[] = { 0x787BE8, 0x787BFC, 0x787CEC }; bool same = true; for (u32 a : T) same &= *(u32*)a == 0x5B95F0; if (same) for (u32 a : T) oDoorMove = (DoorMove_t)PatchSlot((void**)a, hDoorMove); if (!same || !PatchCall(0x5B8C0B, 0x5B6350, hDoorHow) || !PatchCall(0x5B8EB3, 0x5B6350, hDoorHow)) Log("door code differs"); }
    struct { u32 slot, want; void* to; void** old; const char* name; } H[] = { { 0x78844C + 0x6C, 0x5BAD70, hEach<0x34, &oSecure>, (void**)&oSecure, "security zone" }, { 0x78AECC + 0x68, 0x5D5820, hEach<0xA4, &oMetal>, (void**)&oMetal, "metal detector" },
        { 0x779DDC + 0x68, 0x5428E0, hInside, (void**)&oInside, "trigger zone" }, { 0x78A984 + 0x68, 0x5428E0, hInside, (void**)&oInside, "mirror" }, { 0x789584 + 0x68, 0x5C6150, hMulti, (void**)&oMulti, "zone list" }, { 0x78C87C + 0x68, 0x5DE500, hRoom, (void**)&oRoom, "room watch" },
        { 0x78850C + 0x70, 0x5BBFC0, hTape, (void**)&oTape, "security camera" }, { 0x786BE4 + 0x15C, 0x5B31F0, hFlow, (void**)&oFlow, "crowd" }, { 0x786BE4 + 0x204, 0x5ADF20, hFlowPush, (void**)&oFlowPush, "crowd pushing" } };
    if (!PatchCall(0x5C61B1, 0x4E5110, MultiRef)) Log("zone list code differs"); for (auto& h : H) if (*(u32*)h.slot == h.want) *h.old = PatchSlot((void**)h.slot, h.to); else Log("%s code differs, left alone", h.name);
}
// Test driver bot=14: puts player tour= (4) into the middle of every zone the level has (or those with tourname= in their name), one after the other, and back to where he stood in between.
static void Tour() {
    static int bot = Ini("bot", 0), i = Ini("tour", 4), stay = Ini("stay", 700), from = Ini("tourfrom", 0); if (bot != 14 || g_n < g_want || g_n < i || !g_cam) return; static u8* todo[1024]; static int n = -1, k; static DWORD at; static bool in; static float home[3]; DWORD now = GetTickCount(); if (now - g_botStart < 5000) return;
    if (n < 0) { n = 0; char only[100], file[MAX_PATH]; sprintf_s(file, "%s\\splitscreen.ini", g_dir); GetPrivateProfileStringA("test", "tourname", "", only, sizeof only, file); for (auto& z : g_zone) if (z.t && *(u8**)(z.t + 0x24) && (!*only || strstr(GeomName(*(u8**)(z.t + 0x24)), only))) todo[n++] = z.t; k = from; WorldPos(P[i].geom, home); Log("tour: %d zones, player %d starts at %.0f %.0f %.0f", n, i, home[0], home[1], home[2]); for (int j = 0; j < n; j++) { const char* c = ClassName(todo[j]); u8* g = *(u8**)(todo[j] + 0x24); float w[3]; WorldPos(g, w); Log("  zone %d: %s '%s' at %.0f %.0f %.0f", j, c ? c : "-", GeomName(g), w[0], w[1], w[2]); } }
    if (now - at < (DWORD)stay) return; at = now; if (in) { MovePlayer(i, home); in = false; return; } if (k > n) return; if (k == n) { Log("tour: end"); k++; return; }
    u8* g = *(u8**)(todo[k] + 0x24); float w[3] = {}; ((void(__fastcall*)(void*, void*, float*))0x4E5340)(g, 0, w); ((void(__fastcall*)(void*, void*, float*))0x4E5DC0)(g, 0, w); Log("tour: zone %d '%s'", k, GeomName(g)); MovePlayer(i, w); in = true; k++;
}
