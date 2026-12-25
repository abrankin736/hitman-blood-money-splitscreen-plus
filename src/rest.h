// A dead player's body stays where it fell.

// While a dead 47 is a limp body the game puts him, in every picture, half his height above the hip of that body (guide:
// ZHM3MovementDead::Move; PC 0x61B910, table 0x79416C entry 18). It takes the hip from the list of drawn figures. Whoever is not
// in that list has the hip of the standing pose, 97.5 above his feet: he climbed 22 with every picture, out of the level (run
// fs9:
// number in the list 0 from the first of these pictures on). In the original the mission is over by then. Now he stays where he
// is
// for as long as he is not in the list. Off: bodyrest=0.
typedef void(__fastcall* DeadMove_t)(u8*, void*, float*, float*, float*, float*, float*);
static DeadMove_t oDeadMove;

static void __fastcall hDeadMove(u8* t, void* e, float* mFrom, float* from, float* mTo, float* to, float* speed) {
    static bool held[MAXP + 1];
    static int on = Ini("bodyrest", 1);

    u8* geom = *(u8**)(t + 0x70);
    int i = on ? IndexOf(geom) : 0;
    float was[3] = { from[0], from[1], from[2] };
    oDeadMove(t, e, mFrom, from, mTo, to, speed);
    if (!i || !((u8(__fastcall*)(u8*, void*))0x46ED10)(*(u8**)(geom + 0x84), 0)) return;
    bool hold = !EntryOf(geom);
    if (hold != held[i])
        Log("body of player %d: %s at %.0f %.0f %.0f", i, hold ? "not drawn, stays" : "drawn again", was[0], was[1], was[2]);
    held[i] = hold;
    if (!hold) return;
    memcpy(to, was, sizeof was);
    speed[0] = speed[1] = speed[2] = 0;
    *(int*)(t + 0x6C) = 0;  // the last two places, for smoothing
}

static void RestHook() {
    void** v = (void**)(0x79416C + 18 * 4);
    if (*(u32*)v == 0x61B910)
        oDeadMove = (DeadMove_t)PatchSlot(v, hDeadMove);
    else
        Log("a dead player's body: the program looks different");
}
