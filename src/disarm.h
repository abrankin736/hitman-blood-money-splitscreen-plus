// "Remote bomb disarmed" (never worked in the original; wish of the owner, 29 December; option "The albino disarms bombs", off at
// first). In the last fight of Amendment XXV the albino runs to a bomb he sees and picks it up (guide:
// M12_M12_Albinoassassin, AttackHitmanState on_perception, PickUpItemState). Whether it is one he asks the level (guide:
// ZHM3LevelControlM12::IsWeaponRemoteBomb, PC 0x6C7D70), and that compares the kind of weapon with the one of knives. The message
// (guide: DisplayBombHint, PC 0x6C7D30, text M12/Info/AlbinoDisarmBomb) is there, but nobody shows it. With the option the answer
// goes by the item itself, and once he has the bomb nobody can set it off any more and the message comes.
typedef int(__stdcall* IsBomb_t)(u32);
static IsBomb_t oIsBomb;

static int __stdcall hIsBomb(u32 ref) {
    if (!Opt(O_DISARM)) return oIsBomb(ref);
    u8* t = GeomOf(ref);
    if (!t || TypeOf(t) != 8 || t[0x15C] || t[0x15D] || t[0x15E]) return 0;  // knives neither; nor one that goes off already
    static u8* said;
    static DWORD at;
    if (said != t || GetTickCount() - at > 1000) {
        float w[3];
        WorldPos(t, w);
        Log("disarm: he goes for the bomb %p of player %d, at %.0f %.0f %.0f", t, BombOf(t), w[0], w[1], w[2]);
        at = GetTickCount();
    }
    said = t;
    return 1;
}

// at the bomb's own turn (bombs.h): has he got it?
static void Disarm(u8* t) {
    if (!Opt(O_DISARM) || !SceneIs("\\M12_") || t[0x15C] || t[0x15D] || t[0x15E]) return;
    u8* by = (u8*)ItemOwner(t);
    if (!by || *(u32*)by != 0x795334) return;
    u8* up = *(u8**)(*(u8**)(by + 4) + 0x50);  // he himself is called 'Ground', the group he is in has the name
    const char* n = up && *(u8**)(up + 0x60) ? GeomName(*(u8**)(up + 0x60)) : "-";
    if (!strstr(n, "AssassinAlbino")) return;
    const int who = BombOf(t);
    if (!who) return;  // done already
    OutOfList(who, t);
    for (auto& b : g_bomb)
        if (b.bomb == t) b.bomb = 0, b.who = 0;
    for (auto& m : g_laid)
        if (m.bomb == t) {
            if (m.kind == MINE_WIRE) WireOff(t);
            m.bomb = 0;
        }
    Log("disarm: '%s' has the bomb %p of player %d", n, t, who);
    // as the original's DisplayBombHint, only asked for like every other message (there it is "M12/Info/"). The display shows its
    // exclamation mark for ten seconds, the words stand on the briefing's page of infos (guide: ZInfoDisplay::Add)
    u8* osd = *(u8**)(*(u8**)0x81F83C + 0xA4C);
    void* texts = *(void**)(*(u8**)(*(u8**)0x81F820 + 0xB8) + 0x98);
    if (!osd || !texts) return;
    const char* say =
        (*(const char*(__fastcall***)(void*, void*, const char*, const char*))texts)[0](texts, 0, "M12/Info", "AlbinoDisarmBomb");
    Log("disarm: says '%s'", say ? say : "-");
    if (say) ((void(__fastcall*)(void*, void*, const char*, int))0x6605E0)(osd, 0, say, 1);
}

static void DisarmHook() {
    static const u8 is[] = { 0x8B, 0x44, 0x24, 0x04, 0x50 };
    if (!Detour(0x6C7D70, is, sizeof is, (void*)hIsBomb, (void**)&oIsBomb)) Log("disarm: code differs");
}
