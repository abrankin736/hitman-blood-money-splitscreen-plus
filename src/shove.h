// Shoving: a switch per player.

// Reported: "when players shove the same person at the same time or close to it, they can't interact with anything afterwards".
// A shove gets two calls from its movement: at the contact and at the end. Which of the two it is, the game keeps in one switch
// for everybody (guide: ZHitmanActionPushActor::CallBack, static bFirst; PC 0x605DE0, 0x800C29): the contact of the second player
// counted as his end, and the end of the first as a contact, so his shove never ended.
// Now everybody has his own switch, set back when a shove begins. shoveflag=0: the old fault back.
typedef bool(__fastcall* Shove_t)(u8*, void*);
static Shove_t oShove, oShoveCall;
static u8 g_shove[MAXP + 1];

static void Shoved(int i, u8* g);  // wacky.h

static bool __fastcall hShove(u8* a, void* e) {
    int i = IndexOf(*(u8**)(a + 0xC));
    g_shove[i] = 1;
    if (i) Log("player %d shoves somebody", i);
    return oShove(a, e);
}

static bool __fastcall hShoveCall(u8* a, void* e) {
    int i = IndexOf(*(u8**)(a + 0xC));
    u8& f = *(u8*)0x800C29;
    if (!i) {
        bool r = oShoveCall(a, e);
        if (i) Log("shove of player %d: %s", i, r ? "contact" : "over");
        return r;
    }
    u8 was = f;
    f = g_shove[i];
    bool r = oShoveCall(a, e);
    g_shove[i] = f;
    f = was;
    Log("shove of player %d: %s", i, r ? "contact" : "over");
    if (r) Shoved(i, *(u8**)(a + 0x10));
    return r;
}
