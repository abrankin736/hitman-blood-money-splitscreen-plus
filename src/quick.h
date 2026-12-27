// Option "Quick wire and syringe" (wish of the owner, 27 December). The original has two versions of both attacks from behind:
// the
// long one, and a quick one for stairs and where a wall is in the way (guide: ZHitmanActionStrangulate::Update and
// ZHitmanActionSyringe::Execute). Both ask "is he on stairs?" first; with the option on the answer there is always yes, for every
// 47. Somebody who sits, lies or is unconscious has only one version, as in the original.
static bool __fastcall hOnStairs(u8* h, void*) {
    if (Opt(O_QUICK)) return true;
    return ((bool(__fastcall*)(void*, void*))0x5EC820)(h, 0);
}

static void QuickHook() {
    bool wire = PatchCall(0x60F4B6, 0x5EC820, (void*)hOnStairs), syringe = PatchCall(0x60FAC4, 0x5EC820, (void*)hOnStairs);
    Log("quick attacks: wire %s, syringe %s", wire ? "yes" : "NO", syringe ? "yes" : "NO");
}
