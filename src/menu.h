// The options of the mod as a page of the game's own menus: Options > Split screen, in the main menu and in the pause menu. The
// game builds its menus from text (menu/frontend.xml, menu/ingame.xml in the level's archive; guide: ZGUIXMLReader2::XMLParse);
// the page is put into that text on its way to the parser (0x4307D0), no file is changed. Its words come from the text table
// (slot 0, GetResourceText), its values from the options interface (guide: ZHM3Options::GetOptionValue, SetOptionValue). Accept
// and Cancel are the game's (guide: ZOption::Cancel puts the old value back).
typedef int(__fastcall* Parse_t)(void*, void*, const char*, int, int);
static Parse_t oParse;
typedef const char*(__fastcall* Text_t)(void*, void*, const char*, const char*);
static Text_t oText;
typedef int(__fastcall* OptGet_t)(void*, void*, const char*, int);
static OptGet_t oOptGet;
typedef void(__fastcall* OptPut_t)(void*, void*, const char*, int, int);
static OptPut_t oOptPut;

// our names in the menu's text: SplitScreen<A..> the way to a page, SplitScreenMenu<A..> the page, which stays empty: what is
// on it is drawn by us (ownmenu.h); SplitScreen_Open<A..> its only row, by which we see that it has been opened

static const char* __fastcall hText(void* t, void* e, const char* where, const char* n) {
    if (!n || !strstr(n, "SplitScreen")) {
        if (const char* katana = PortName(where, n)) return katana;  // port.h
        if (const char* own = SoloText(where, n)) return own;  // solo.h
        if (const char* title = SoloTitle(where, n)) return title;
        const char* text = oText(t, e, where, n);
        const char* ours = n ? MainWords(n, text) : 0;
        if (n && !strcmp(n, "Purchased") && text && SoloLooks()) {  // the only word of the page in small letters
            static char big[40];
            strncpy_s(big, text, _TRUNCATE);
            return _strupr(big);
        }
        return ours ? ours : text;
    }
    if (strstr(n, "SplitScreen_Open") || strstr(n, "SplitScreenMenu")) return "";
    static char page[PG_N][32];
    int g = n[strlen(n) - 1] - 'A';
    if (g < 0 || g >= PG_N) g = 0;
    strcpy_s(page[g], PAGE[g]);
    return _strupr(page[g]);
}

static void OurPage();

static bool OwnOpens(const char* n) {
    const char* o = n ? strstr(n, "SplitScreen_Open") : 0;
    if (!o) return false;
    OurPage();
    if (g_pageNow) OwnStart(o[16] - 'A');
    return true;
}

static int __fastcall hOptGet(void* t, void* e, const char* n, int player) { return OwnOpens(n) ? 0 : oOptGet(t, e, n, player); }

static void __fastcall hOptPut(void* t, void* e, const char* n, int value, int player) {
    if (!n || !strstr(n, "SplitScreen_Open")) oOptPut(t, e, n, value, player);
}

static void TextHook() {
    static void** at;
    u8* data = Engine();
    void** o = data ? *(void***)(data + 0x98) : 0;
    if (!o || *o == at) return;
    at = (void**)*o;
    if (at[0] != (void*)hText) oText = (Text_t)PatchSlot(at, hText);
    Log("menu: words of our own");
}

// Test pack=2 (4..7), key P of bot=11: this custom weapon is in the case for the mission. Has to happen in the menu before "start
// mission", which makes two pistols of it (upgrade 12) and announces the models to be loaded (0x6782E0; guide:
// ZStartMission::Click); packmask/packmask2 = its upgrades (guide: EUpgradeType, one bit each)
static void Packed() {
    int type = Ini("pack", 0);
    if (!type) return;

    static const struct {
        int type, ammo;
        u32 mask[2], can[2];
        bool in;
        u8 rest[7];
    } none = {};

    auto it = none;
    it.type = type;
    it.ammo = type == 2 ? 36 : 1;
    it.mask[0] = Ini("packmask", 0);
    it.mask[1] = Ini("packmask2", 0);
    it.in = true;
    typedef bool(__fastcall * Add_t)(void*, void*, decltype(it), bool);
    bool ok = ((Add_t)0x6B07D0)(GameData() + 0xA58, 0, it, true);
    Log("test: weapon %d packed for the mission, upgrades %x %x: %d", type, it.mask[1], it.mask[0], ok);
}

// Test packall=5674 (one digit each): these go into the case at the very moment "start mission" is pressed. The loadout page
// throws big weapons out again when they are put in earlier (P).
static void __fastcall hDefaults(void* t, void* e) {
    ((void(__fastcall*)(void*, void*))0x69D3D0)(t, 0);
    PackPrims((u8*)t);
    int all = Ini("packall", 0);
    for (int k = 0; all && k < 5; k++, all /= 10) {
        static const struct {
            int type, ammo;
            u32 mask[2], can[2];
            bool in;
            u8 rest[7];
        } none = {};

        auto it = none;
        it.type = all % 10;
        it.ammo = it.type == 2 ? 36 : 1;
        it.mask[0] = it.can[0] = Ini("packmask", 0);
        it.mask[1] = it.can[1] = Ini("packmask2", 0);
        it.in = true;
        bool ok = ((bool(__fastcall*)(void*, void*, decltype(it), bool))0x6B07D0)(GameData() + 0xA58, 0, it, true);
        u8* h = PackHead();
        for (int q = 0; h && q < *(int*)(h + 0x30); q++)
            if (CaseList(h)[q].type == it.type && !CaseList(h)[q].in) CaseList(h)[q].in = true, ++*(int*)(h + 0x2C);
        Log("test: weapon %d goes into the case: %d", it.type, ok);
    }
}

static int __fastcall hParse(void* t, void* e, const char* text, int size, int last) {
    if (Ini("dumpmenu", 0)) {
        static int n;
        char f[MAX_PATH];
        sprintf_s(f, "%s\\menu_%d.xml", g_dir, n++);
        if (FILE* o = _fsopen(f, "wb", _SH_DENYNO)) {
            fwrite(text, 1, size > 0 ? size : 0, o);
            fclose(o);
        }
    }
    std::string s(text, size > 0 ? size : 0);
    bool mine = AutoSaveMenu(s);
    mine |= BriefMenu(s);
    mine |= LoadoutMenu(s);
    mine |= LoadPageMenu(s);
    mine |= SoloMenu(s);
    mine |= ResultsMenu(s);
    if (s.find("Name=\"OptionMenu\"") == s.npos) mine |= WindowsAsk(s, false) != 0;  // else further down, with our pages
    if (mine) return oParse(t, e, s.data(), (int)s.size(), last);
    MainStart(s);
    MainMenu(s);
    size_t at = s.find("<Window Name=\"OptionMenu\""), end = at == s.npos ? at : s.find("</Window>", at),
           link = end == s.npos ? end : s.rfind("Window=\"ControlsMenu\"", end),
           in = link == s.npos || link < at ? s.npos : s.find("/>", link);
    if (in == s.npos || in > end) return oParse(t, e, s.data(), (int)s.size(), last);
    std::string links,
        page =
            "\n<ButtonGraphicDefinition Name=\"SplitScreenEmpty\" H=\"14\" GraphicsOnly=\"True\"></ButtonGraphicDefinition>\n<Template Name=\"SplitScreenRow\" Type=\"CheckBox\" BGChecked=\"SplitScreenEmpty\" BGUnchecked=\"SplitScreenEmpty\" Template=\"LeftPosX\" />";
    for (int g : TOPS) {  // the others are opened from our own pages, the game does not know them
        char d[2] = { (char)('A' + g), 0 };  // letters: there are more than ten pages
        links += std::string("\n<GuiElement Type=\"OpenWindow\" Text=\"Options/SplitScreen") + d + "\" Window=\"SplitScreenMenu" +
                 d + "\" Template=\"LeftPosX\" />";
        page +=
            std::string("\n<Window Name=\"SplitScreenMenu") + d +
            "\" Template=\"Window\"><GuiElement Template=\"Header\" /><GuiElement Template=\"SplitScreenRow\" Option=\"SplitScreen_Open" +
            d + "\" Text=\"Options/SplitScreen_Open" + d + "\" /></Window>\n";
    }
    s.insert(end + 9, page);
    s.insert(in + 2, links);
    WindowsMenu(s);
    TextHook();
    int r = oParse(t, e, s.data(), (int)s.size(), last);
    Log("menu: our %d pages added (%d -> %d characters, result %d)", (int)PG_N, size, (int)s.size(), r);
    return r;
}

// The pictures of the rows (boxes, ticks) come from a stock made with the menu; when it is empty the game falls over (twelve
// still ticks, two for every row unless the one for "disabled" is left out; 0x564EC0 looks at what it did not get, its caller
// 0x5653F0 would cope). So: no picture instead of a crash.
static u8* __fastcall hPicture(u8* t, void* e, const char** name, int moves) {
    u8* stock = *(u8**)(t + (moves & 255 ? 0x18 : 0x14));
    if (!(*(u8 * (__fastcall***)(void*, void*, const char*, int)) stock)[0x1EC / 4](stock, 0, *name, 0)) {
        static int said;
        if (said++ < 12) Log("menu: no picture '%s' left (%s)", *name, moves & 255 ? "moving" : "still");
        return 0;
    }
    return ((u8 * (__fastcall*)(u8*, void*, const char**, int))0x564EC0)(t, e, name, moves);
}

static void MenuHooks() {
    if (!PatchCall(0x678319, 0x69D3D0, (void*)hDefaults)) Log("own loadout: start mission differs");
    if (!PatchCall(0x565492, 0x564EC0, hPicture)) Log("menu: the pictures are fetched in another way");
    LettersHook();
    LoadPageHook();
    SoloHook();
    void** v = (void**)0x7A67F4;
    if ((u32)v[0] != 0x694C40 || (u32)v[1] != 0x6954A0) {
        Log("menu: the options look different, no page of our own");
        return;
    }
    oParse = (Parse_t)0x4307D0;
    if (!PatchCall(0x562D57, 0x4307D0, hParse)) {
        Log("menu: the reader looks different, no page of our own");
        return;
    }
    oOptGet = (OptGet_t)PatchSlot(v, hOptGet);
    oOptPut = (OptPut_t)PatchSlot(v + 1, hOptPut);
}

static void PauseText(int W, int H) {
    if (g_naming == PAUSEPAGE) {
        if (!g_nameEnds) PausePanel(W, H);
        return;
    }
    if (!g_pauseBy || (g_naming && g_naming != OWNMENU)) return;
    char t[100];
    sprintf_s(t, "Paused by %s", Who(g_pauseBy));
    if (WinPausedBy(W, H, t, ColourOf(g_pauseBy))) return;
    float s = OvScale(H) * 1.1f;
    // over the briefing below, where its logo is not in the way
    OvLine(F_MENU, (W - OvWidth(F_MENU, t, s)) / 2, H * (BriefOn() ? 0.945f : 0.03f), s, t, ColourOf(g_pauseBy));
}

// Which build this is, small in the corner while one of our own pages is open: so that everybody can say what he plays with.
static u8* g_ourPage;

static void OurPage() {
    if (g_pageNow) g_ourPage = g_pageNow;
}

static bool VersionShown() {
    return g_ourPage && (!g_naming || g_naming == OWNMENU) && g_ourPage == g_pageLast && PageUp(g_ourPage);
}

static float VersionWide(int H) {
    char t[100];
    sprintf_s(t, "Split Screen Plus   %s", Version());
    return OvWidth(F_MENU, t, OvScale(H) * 0.95f) + 14 * OvScale(H) * 0.95f;
}

static void VersionText(int W, int H) {
    if (!VersionShown()) return;
    char t[100];
    sprintf_s(t, "Split Screen Plus   %s", Version());
    float s = OvScale(H) * 0.95f;
    OvLine(F_MENU, W - OvWidth(F_MENU, t, s) - 14 * s, H - 24 * s, s, t, 0xC0BED4D4);
}

// What is still to be put right after an extra has failed (extras.h)
static void ExtraGone(int k) {
    if (k < X_LIVE) {
        g_vert.clear();
        g_vertTex = 0;
    }
    if (k == X_PANEL) {
        if (g_naming == ASKPADS && !g_nameEnds) SwapEnd();
        if (g_naming == LOADOUT) LoadLeave(true);  // the choices stay, the mission starts
        if (g_ownUp) g_ownClose = 6;
        g_naming = 0;
        g_nameEnds = g_ownUp = false;
    }
    if (k == X_POINT) memset(g_point, 0, sizeof g_point);
    if (k == X_PAUSE) {
        g_pp.bad = true;  // the same for the pause menu
        if (g_naming == PAUSEPAGE) g_naming = 0, g_nameEnds = false;
    }
    if (k == X_INV) {
        g_invBad = true;  // the game's own window is seen again
        for (int i = 1; i <= MAXP; i++) g_inv[i].open = false;
    }
    if (k == X_SHAKE) {
        memset(g_beat, 0, sizeof g_beat);
        g_shakeAt = 0;
    }
    if (k == X_MAP) OwnMapGone();
    if (k == X_WINDOWS) g_gridPads = false;  // the controllers are the menu's again
    if (k == X_NEWS) NewsGone();
    if (k == X_CORNER) CornerGone();
    if (k == X_LIVE) {
        g_mapQuiet = false;
        g_liveView = false;
        if (g_live == 2)
            g_mapAway = true;
        else
            g_live = 0;
    }
}

static bool g_ovAny;
static bool RandHides();  // randomiser.h
static void RandCover(int W, int H);

// Is there anything to draw? The only place that decides it; whether it is for one player or several, each asks itself
static void OvAsk(int, int) {
    bool any = PauseShown() || BribesShown() || g_naming || StatsShown() || ResultsShown() || VersionShown() || UpdateShown() ||
               PoorShown() || FailShown() || PadsAsk() || WackySeen() || TagsOn() || InvAny() || ExitWaits() || ContractOn() ||
               RankOn() || ClockOn() || ButtonsOn() || InvOurs() || MainBack() || MapsSeen() || CornerSeen() || EventsSeen() ||
               WinsShown() || SoloShown() || SoloListShown() || SoloCustomShown() || BriefBackShown() || RandHides();
    for (int i = 1; i <= g_n; i++) any |= P[i].geom[0x13F4] != 0 || MineInHand(i);  // he is dying
    g_ovAny = any;
}

static IDirect3DDevice9* g_ovAsk;
static bool g_ovReady;

static void NewsOverlay(IDirect3DDevice9* d, IDirect3DSurface9* rt, int W, int H) {  // there are no letters on that page
    IDirect3DSurface9* was = 0;
    d->GetRenderTarget(0, &was);
    d->SetRenderTarget(0, rt);
    const bool mine = SUCCEEDED(d->BeginScene());
    g_ovAsk = d, g_ovReady = false;
    if (Extra(X_NEWS, [](int, int) { g_ovReady = OvBegin(g_ovAsk, false); }) && g_ovReady) {
        Extra(X_NEWS, NewsText, W, H);
        OvEnd();
    }
    if (mine) d->EndScene();
    if (was) d->SetRenderTarget(0, was), was->Release();
}

static void SpotsOf(int W, int H) {  // once a frame, before anything of ours is drawn: the places of the game's own parts
    g_spots.clear();
    if (g_n < 2 || !g_two || Paused()) return;
    const float d = HudDots();
    for (int v = 1; v <= g_n; v++) {
        if (HasMap(v) || InvOpen(v)) continue;
        const RECT r = PartOf(v, W, H);
        const float mid = (r.left + r.right) / 2.0f;
        if (HudTop(v)) {
            SpotTaken("message sign", mid - 32 * d, r.top + SignTop(v) * d, 64 * d, 28 * d);
            SpotTaken("buttons", r.left + 44 * d, r.top + 20 * d, 56 * d, 78 * d);
            SpotTaken("compass", r.right - 134 * d, r.top + 8 * d, 86 * d, 42 * d);
        }
        if (HudLow(v)) {
            SpotTaken("health", r.left + 48 * d, r.bottom - 100 * d, 64 * d, 70 * d);
            if (InHand(v)) SpotTaken("weapon", r.right - 180 * d, r.bottom - 100 * d, 132 * d, 70 * d);
        }
    }
}

static void Overlay(IDirect3DDevice9* d, IDirect3DSurface9* rt, int W, int H) {  // on the finished picture
    if (d && rt && NewsOn()) return NewsOverlay(d, rt, W, H);
    if (!d || !rt) return;
    g_ovAny = false;
    if (!Extra(X_ASK, OvAsk) || !g_ovAny) return;
    IDirect3DSurface9* was = 0;
    d->GetRenderTarget(0, &was);
    d->SetRenderTarget(0, rt);
    bool mine = SUCCEEDED(d->BeginScene());
    g_ovAsk = d;
    g_ovReady = false;
    if (Extra(X_LETTERS, [](int, int) { g_ovReady = OvBegin(g_ovAsk); }) && g_ovReady) {
        SpotsOf(W, H);

        static const struct {
            int k;
            void (*f)(int, int);
        } ALL[] = {
            { X_EVENT, EventBar },       { X_CORNER, CornerText },      { X_MAP, MapText_ },         { X_BUTTONS, ButtonsText },
            { X_NAMES, TagsText },       { X_DYING, DyingText },        { X_EXIT, ExitText },        { X_RANK, RankText },
            { X_CLOCK, ClockText },      { X_CONTRACT, ContractText },  { X_POINT, PointText },      { X_MINE, MineText },
            { X_WACKY, WackyText },      { X_CONTRACT, RandCover },     { X_PADS, PadsText },        { X_INV, InvText },
            { X_PANEL, NameText },       { X_PAUSE, PauseText },        { X_STATS, StatsText },      { X_RESULTS, ResultsText },
            { X_SHARE, ShareText },      { X_FAIL, FailText },          { X_VERSION, VersionText },  { X_UPDATE, UpdateText },
            { X_POOR, PoorText },        { X_BUTTONS, MainBackText },   { X_WINDOWS, WinText },      { X_WINDOWS, SoloDraw },
            { X_WINDOWS, SoloListDraw }, { X_WINDOWS, SoloCustomDraw }, { X_WINDOWS, BriefBackDraw }
        };

        const bool over = ResultsShown();  // the display of the mission stood beside the results for a moment (report 199)
        for (auto& o : ALL)
            if (!over || (o.f != CornerText && o.f != ButtonsText && o.f != RankText && o.f != ClockText)) Extra(o.k, o.f, W, H);
        OvEnd();
    }
    if (mine) d->EndScene();
    if (was) {
        d->SetRenderTarget(0, was);
        was->Release();
    }
}
