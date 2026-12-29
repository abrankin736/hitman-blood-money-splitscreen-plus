// What is forgotten when a level ends.

// ---- the level is gone: so is every person and thing in it, and the level's script file. Whatever the mod still remembers of
// them would point into nothing (players' report: crashes after a restart, mostly after a gunfight) ----
static void ForgetAll() {
    ArmsForget();
    SuitsForget();
    ColourForget();
    g_syringeOf = 0;
    memset(g_gateLate, 0, sizeof g_gateLate);
    memset(g_guard, 0, sizeof g_guard);
    g_guards = 0;
    g_fights = 0;
    RowsForget();
    memset(g_dragged, 0, sizeof g_dragged);
    g_danceWith = 0;
    g_danceFor = 0;
    g_acting = 0;
    g_vision = 0;
    g_scriptOf = 0;
    g_asking = 0;
    g_talkGuard = 0;
    g_searchBy = 0;
    g_searchBox = 0;
    g_searchOf = g_atGate = 0;
    g_gateBox = 0;
    // these lie in the script file, which is unloaded
    g_nNames47 = g_owns = 0;
    g_ownOf = 1;
    memset(g_names47, 0, sizeof g_names47);
    memset(g_own, 0, sizeof g_own);
    g_guardVals = 0;
    memset(g_fall, 0, sizeof g_fall);
    memset(g_hurt, 0, sizeof g_hurt);
    memset(g_bar, 0, sizeof g_bar);
    memset(g_pretend, 0, sizeof g_pretend);
    memset(g_shove, 0, sizeof g_shove);
    memset(g_offer, 0, sizeof g_offer);
    memset(g_pick, 0, sizeof g_pick);
    memset(g_inv, 0, sizeof g_inv);
    memset(g_stand, 0, sizeof g_stand);
    memset(g_save, 0, sizeof g_save);
    memset(g_usual, 0, sizeof g_usual);
    g_usualN = 0;
    memset(g_hides, 0, sizeof g_hides);
    memset(g_digits, 0, sizeof g_digits);
    g_maskLast = 0;
    g_blur = 0;
    memset(g_hunt, 0, sizeof g_hunt);
    g_edge = 0;
    g_zoom = 0;
    g_pageNow = g_pageLast = g_statPage = g_perfPage = g_moneyPage = 0;
    g_letters = g_windows = 0;  // the newspaper has no menus of its own: the old letters were read there (run res9)
    memset(g_lean, 0, sizeof g_lean);
    memset(g_maps, 0, sizeof g_maps);
    g_mapMany = false;
    memset(g_ui, 0, sizeof g_ui);
}
