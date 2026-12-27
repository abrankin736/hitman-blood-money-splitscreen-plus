// Upgrades of 47's own weapons. A bigger magazine, more damage and so on are written into the weapon's template, which all copies
// of the weapon share. A 47 applies them when he is set up (guide: ZHitman3::InitializeLevelLinking;
// PC 0x5FEA50, the call at 0x5FEDDC to ZHM3ItemWeaponCustom::ApplyUpgrades 0x64FEA0), and the game takes care that it happens
// once, even with a pair of pistols. With four 47s it happened four times: a Silverballer with some 90 bullets in it
// (owner's session of 23 December). So for players 2 to 4 the template goes back to its own values first, as in ClearUpgrades
// (0x64BB60: weapon 0x649D50, ammunition +0xA8.. to +0x74..), but the list of upgrades stays.
static void __fastcall hUpgrades(u8* w, void* e, bool effect) {
    u8* t = (*(u8 * (__fastcall***)(void*, void*)) w)[0x274 / 4](w, 0);
    u8* am = t ? (*(u8 * (__fastcall***)(void*, void*, int)) t)[0x2C0 / 4](t, 0, 0) : 0;
    if (t && *(u32*)t == 0x79930C && ArmFit(w, t, effect, g_new ? g_n + 1 : 1)) return;
    bool own = am && *(u32*)am == 0x797F14;
    int was = own ? *(int*)(am + 0x74) : -1;
    if (g_new && effect && t && *(u32*)t == 0x79930C) {
        ((void(__fastcall*)(void*, void*))0x649D50)(t, 0);
        if (own) {
            memcpy(am + 0x74, am + 0xA8, 16);
            am[0xBC] = am[0xB8];
        }
    }
    ((void(__fastcall*)(void*, void*, bool))0x64FEA0)(w, 0, effect);
    Log("upgrades of '%s' for %s: effect %d, magazine %d (before %d, without upgrades %d), damage %.1f/%.1f", GeomName(w),
        g_new ? "another player" : "player 1", effect, own ? *(int*)(am + 0x74) : -1, was, own ? *(int*)(am + 0xA8) : -1,
        own ? *(float*)(am + 0x7C) : 0, own ? *(float*)(am + 0x80) : 0);
}

static void UpgradesHook() {
    if (!PatchCall(0x5FEDDC, 0x64FEA0, hUpgrades)) Log("weapon upgrades: code differs");
    ArmsHook();
}
