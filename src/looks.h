// What each player looks like: fifteen parts, each with a colour of its own (wishes of the owner, 27 December). It is put
// together
// from three layers: the player's colour (page "Colours", as before), a theme that fills in all parts, and single parts chosen by
// hand. A theme for the whole team goes over everything while it is on. Kept in options.ini as theme1=Sonic and
// parts1=0 0 0 0 0 0 0 0 ... (0: as the theme or the colour says, 1: original, otherwise a colour of the list plus 1, or a colour
// mixed by the player: LOOK_SET and its red, green and blue).
// Themes are colours only. The names belong to their owners.
enum {
    LK_JACKET, LK_LEGS, LK_SHIRT, LK_TIE, LK_BELT, LK_GLOVES, LK_SHOES, LK_SKIN, LK_HAT, LK_GLASSES, LK_METAL, LK_EYES, LK_BROWS,
    LK_LIPS, LK_BARCODE, LK_N
};

static const char* const LOOKPART[LK_N] = { "Jacket",           "Trousers", "Shirt",    "Tie",  "Belt",
                                            "Gloves",           "Shoes",    "Skin",     "Hat",  "Glasses",
                                            "Watch and buckle", "Eyes",     "Eyebrows", "Lips", "Barcode" };

// in the order of SUITWORDS: how the cloth looks where the original is at its usual darkness
static const u8 SUITS[][3] = { { 0, 0, 0 },       { 48, 49, 53 },   { 84, 86, 92 },    { 144, 146, 152 }, { 205, 203, 196 },
                               { 170, 148, 112 }, { 24, 38, 92 },   { 30, 62, 170 },   { 74, 134, 180 },  { 40, 150, 146 },
                               { 16, 78, 84 },    { 24, 70, 38 },   { 104, 160, 36 },  { 78, 80, 34 },    { 84, 56, 32 },
                               { 150, 114, 40 },  { 204, 170, 36 }, { 196, 92, 20 },   { 168, 24, 24 },   { 98, 20, 32 },
                               { 196, 92, 140 },  { 160, 30, 116 }, { 66, 32, 92 },    { 140, 112, 180 }, { 16, 16, 18 },
                               { 232, 220, 182 }, { 226, 104, 84 }, { 140, 206, 160 }, { 18, 50, 30 },    { 40, 190, 214 },
                               { 20, 84, 236 },   { 52, 40, 140 },  { 126, 48, 200 },  { 190, 122, 112 }, { 130, 84, 40 },
                               { 90, 226, 50 } };

struct Theme {
    const char* name;
    u32 main;  // for his name, the marker on the map and so on
    u32 part[LK_N];  // 0: as the original
};

// clang-format off
static const Theme THEMES[] = {
//    name                  main      jacket    trousers  shirt     tie       belt      gloves    shoes     skin
    { "None",               0,        {} },
    { "Sonic",              0x2A5CE0, { 0x2454D0, 0x2454D0, 0xE8B98A, 0x2454D0, 0x2454D0, 0xF0F0F0, 0xC81E1E, 0x3A6CE0 } },
    { "Tails",              0xF0A030, { 0xE8961E, 0xE8961E, 0xF2EEE4, 0xE8961E, 0xF2EEE4, 0xF0F0F0, 0xC81E1E, 0xF0A848 } },
    { "Knuckles",           0xE03028, { 0xC82020, 0xC82020, 0xC82020, 0xF0F0F0, 0x3A8A3A, 0xF0F0F0, 0x3A8A3A, 0xD84038 } },
    { "Shadow",             0xB03040, { 0x1C1C20, 0x1C1C20, 0xD8D8D8, 0xC81E1E, 0xC8A02A, 0xF0F0F0, 0xC81E1E, 0x484850 } },
    { "Mario",              0xE02828, { 0xC81E1E, 0x2048B8, 0xC81E1E, 0xE8C020, 0x2048B8, 0xF0F0F0, 0x6E4020, 0 } },
    { "Luigi",              0x38B040, { 0x2A9A30, 0x2A3E98, 0x2A9A30, 0xE8C020, 0x2A3E98, 0xF0F0F0, 0x6E4020, 0 } },
    { "Wario",              0xE8CC28, { 0xE0C020, 0x6A2A8C, 0xE0C020, 0x6A2A8C, 0x6A2A8C, 0xF0F0F0, 0x2A8A3A, 0 } },
    { "Waluigi",            0x8A4AC8, { 0x5A2A8C, 0x26264A, 0x5A2A8C, 0xE0A020, 0x26264A, 0xF0F0F0, 0xC87820, 0 } },
    { "Master Chief",       0x7E9A4A, { 0x4E6034, 0x4E6034, 0x2A2C28, 0xE0A828, 0x2A2C28, 0x2A2C28, 0x4E6034, 0x66783E } },
    { "Pac-Man",            0xF0DC28, { 0xE8D020, 0xE8D020, 0xE8D020, 0x141414, 0x141414, 0xE07820, 0xC82020, 0xF0DC30 } },
    { "Red ghost",          0xF03030, { 0xE02020, 0xE02020, 0xF0F0F0, 0x2438D0, 0xE02020, 0xE02020, 0xE02020, 0xF04040 } },
    { "Pink ghost",         0xF8A8D0, { 0xF0A0C8, 0xF0A0C8, 0xF0F0F0, 0x2438D0, 0xF0A0C8, 0xF0A0C8, 0xF0A0C8, 0xF8B0D4 } },
    { "Cyan ghost",         0x38D8E8, { 0x30C8D8, 0x30C8D8, 0xF0F0F0, 0x2438D0, 0x30C8D8, 0x30C8D8, 0x30C8D8, 0x48D8E4 } },
    { "Orange ghost",       0xF09838, { 0xE89030, 0xE89030, 0xF0F0F0, 0x2438D0, 0xE89030, 0xE89030, 0xE89030, 0xF0A048 } },
    { "Link",               0x48A848, { 0x3A8A3A, 0xE0DCC8, 0xE0DCC8, 0xD8B040, 0x6E4420, 0x6E4420, 0x6E4420, 0 } },
    { "Crash Bandicoot",    0xF08030, { 0xD87020, 0x2850B4, 0xE8B878, 0xD87020, 0x2850B4, 0x3A2A20, 0xC02020, 0xE08838 } },
    { "Shrek",              0x9CC84C, { 0x6A4A2A, 0x5A4630, 0xD8CCA8, 0x6A4A2A, 0x4A3018, 0x8CB43C, 0x4A3018, 0x9CC04C } },
    { "Donkey",             0xA8A098, { 0x8A8078, 0x8A8078, 0xD8D0C4, 0x4A4440, 0x4A4440, 0x3A3634, 0x3A3634, 0xA09890 } },
    { "Fiona",              0x3CA868, { 0x2E7A4A, 0x2E7A4A, 0xD8B050, 0xD8B050, 0xC89A30, 0x8CB43C, 0x2E7A4A, 0x9CC04C } },
    { "Puss in Boots",      0xE89038, { 0xD07A28, 0xD07A28, 0xF0E4D0, 0x2A2A2A, 0x2A1C14, 0x2A1C14, 0x5A3418, 0xE09848 } },
    { "Joker",              0x9A50C8, { 0x5E2A80, 0x5E2A80, 0x3E8A3A, 0xE07820, 0x2A1C2A, 0x7A40A0, 0xE8E8E8, 0xF4F0EC } },
    { "Batman",             0xE8C028, { 0x26282E, 0x4A4C54, 0x5A5C64, 0x1A1A1E, 0xE0B820, 0x1A1A1E, 0x1A1A1E, 0 } },
    { "Spider-Man",         0xE02A30, { 0xC01E24, 0x2040A8, 0xC01E24, 0x141414, 0xC01E24, 0xC01E24, 0xC01E24, 0xD03038 } },
    { "Barbie",             0xF868A8, { 0xE0508C, 0xF078A8, 0xF0F0F0, 0xE0508C, 0xF0F0F0, 0xF8B0D0, 0xF078A8, 0 } },
    { "Reservoir Dogs",     0xC0C0C8, { 0x18181A, 0x18181A, 0xF4F4F4, 0x101010, 0x18181A, 0, 0x101010, 0 } },
    { "Leonardo",           0x3A78E8, { 0x4A6A2E, 0x28509E, 0xD8C070, 0x2A62D0, 0x2A62D0, 0x6AA03E, 0x6AA03E, 0x7CB048 } },
    { "Raphael",            0xE83838, { 0x4A6A2E, 0x9C2424, 0xD8C070, 0xC82828, 0xC82828, 0x6AA03E, 0x6AA03E, 0x7CB048 } },
    { "Donatello",          0xA058D8, { 0x4A6A2E, 0x643490, 0xD8C070, 0x7A3CA8, 0x7A3CA8, 0x6AA03E, 0x6AA03E, 0x7CB048 } },
    { "Michelangelo",       0xF09030, { 0x4A6A2E, 0xC06A18, 0xD8C070, 0xE88020, 0xE88020, 0x6AA03E, 0x6AA03E, 0x7CB048 } },
    { "Black and gold",     0xE0B848, { 0x18181A, 0x18181A, 0x18181A, 0xC89A30, 0xC89A30, 0xC89A30, 0x18181A, 0 } },
    { "White and ice",      0xB8E0F0, { 0xE4E8EC, 0xE4E8EC, 0xC0E0F0, 0x70B8E0, 0x70B8E0, 0xC0E0F0, 0xE4E8EC, 0 } },
    { "Pastel",             0xF0B8D0, { 0xB8C8F0, 0xF0B8D0, 0xF8F0D8, 0xB8E8C8, 0xF8F0D8, 0xF0D8B8, 0xD0B8F0, 0 } },
    { "Sunset",             0xF07838, { 0xC83A50, 0x6A2A6A, 0xF8C070, 0xF07838, 0x3A1A3A, 0xF07838, 0x3A1A3A, 0 } },
    { "Ocean",              0x38B8C8, { 0x18588A, 0x103A60, 0xC0ECE8, 0x38B8B0, 0x103A60, 0x38B8B0, 0x0E2A44, 0 } },
    { "Forest",             0x6AA850, { 0x24502C, 0x4A3A24, 0xD0D0A8, 0x6A8A30, 0x3A2814, 0x5A4020, 0x3A2814, 0 } },
    { "Royal purple",       0xA868E0, { 0x4A2080, 0x2E1450, 0xF0E8F8, 0xD0A840, 0xD0A840, 0xD0A840, 0x2E1450, 0 } },
    { "Neon pink",          0xFF40B8, { 0x18181C, 0x18181C, 0x18181C, 0xFF30B0, 0xFF30B0, 0xFF30B0, 0xFF30B0, 0 } },
    { "Neon green",         0x60FF40, { 0x18181C, 0x18181C, 0x18181C, 0x50F030, 0x50F030, 0x50F030, 0x50F030, 0 } },
    { "Neon blue",          0x38C8FF, { 0x18181C, 0x18181C, 0x18181C, 0x20B8FF, 0x20B8FF, 0x20B8FF, 0x20B8FF, 0 } },
    { "Neon orange",        0xFF9030, { 0x18181C, 0x18181C, 0x18181C, 0xFF8018, 0xFF8018, 0xFF8018, 0xFF8018, 0 } },
    { "Noir black",         0xD03030, { 0x141416, 0x141416, 0xE8E8E8, 0x8A1010, 0x141416, 0x141416, 0x141416, 0xD0D0D0 } },
    { "Noir white",         0xF0F0F0, { 0xD8D8D8, 0xD8D8D8, 0x202022, 0xF0F0F0, 0x202022, 0xF0F0F0, 0xF0F0F0, 0xD0D0D0 } },
    { "Noir grey",          0x9A9AA0, { 0x6A6A6E, 0x6A6A6E, 0xE8E8E8, 0x202022, 0x202022, 0x202022, 0x202022, 0xD0D0D0 } },
    { "Noir pinstripe",     0x5878A8, { 0x2A3040, 0x2A3040, 0xC8C8CC, 0x606068, 0x18181A, 0x2A3040, 0x18181A, 0xD0D0D0 } },
};
// clang-format on
static const int THEMES_N = sizeof THEMES / sizeof *THEMES;

// in the order of the option "Team theme"
static const char* const TEAMS[][4] = { {},
                                        { "Sonic", "Tails", "Knuckles", "Shadow" },
                                        { "Mario", "Luigi", "Wario", "Waluigi" },
                                        { "Shrek", "Donkey", "Fiona", "Puss in Boots" },
                                        { "Leonardo", "Raphael", "Donatello", "Michelangelo" },
                                        { "Red ghost", "Pink ghost", "Cyan ghost", "Orange ghost" },
                                        { "Neon pink", "Neon green", "Neon blue", "Neon orange" },
                                        { "Noir black", "Noir white", "Noir grey", "Noir pinstripe" } };

static const u32 LOOK_SET = 0x1000000;  // there is a colour: black is one too

static struct LookOwn {
    int theme;  // place in THEMES
    int part[LK_N];  // 0 as is, 1 original, else colour + 1, or LOOK_SET and a colour of his own
} g_lookOwn[MAXP + 1];

static int g_lookNo;  // goes up with every change

static int ThemeNamed(const char* n) {
    for (int k = 1; k < THEMES_N; k++)
        if (!_stricmp(THEMES[k].name, n)) return k;
    return 0;
}

static void LooksLoad() {
    char p[MAX_PATH], k[12], v[200];
    OptFile(p);
    for (int i = 1; i <= MAXP; i++) {
        LookOwn& o = g_lookOwn[i];
        sprintf_s(k, "theme%d", i);
        GetPrivateProfileStringA("options", k, "", v, sizeof v, p);
        o.theme = ThemeNamed(v);
        char f[MAX_PATH], test[60] = "";  // tests: theme2=Shrek in splitscreen.ini, _ for a blank
        sprintf_s(f, "%s\\splitscreen.ini", g_dir);
        GetPrivateProfileStringA("test", k, "", test, sizeof test, f);
        for (char* c = test; *c; c++)
            if (*c == '_') *c = ' ';
        if (*test) o.theme = ThemeNamed(test);
        sprintf_s(k, "parts%d", i);
        GetPrivateProfileStringA("options", k, "", v, sizeof v, p);
        memset(o.part, 0, sizeof o.part);
        char* at = v;
        for (int& q : o.part) {
            q = (int)strtol(at, &at, 10);
            if (q < 0 || (q > (int)(sizeof SUITS / 3) && (u32)q >> 24 != 1)) q = 0;
        }
        if (o.theme) Log("look: player %d: %s", i, THEMES[o.theme].name);
    }
    g_lookNo++;
}

static void LookSave(int i) {
    char p[MAX_PATH], k[12], v[200];
    const LookOwn& o = g_lookOwn[i];
    OptFile(p);
    sprintf_s(k, "theme%d", i);
    WritePrivateProfileStringA("options", k, o.theme ? THEMES[o.theme].name : "", p);
    sprintf_s(k, "parts%d", i);
    int len = 0;
    for (int q : o.part) len += sprintf_s(v + len, sizeof v - len, "%s%d", len ? " " : "", q);
    WritePrivateProfileStringA("options", k, v, p);
    g_lookNo++;
}

static int SuitColour(int i) {
    return i >= 1 && i <= MAXP ? max(0, min((int)(sizeof SUITS / 3) - 1, OptNum(O_SUIT + i - 1))) : 0;
}

static int TeamTheme(int i) {
    int t = max(0, min((int)(sizeof TEAMS / sizeof *TEAMS) - 1, OptNum(O_TEAMTHEME)));
    return t && i >= 1 && i <= 4 ? ThemeNamed(TEAMS[t][i - 1]) : 0;
}

static u32 SuitRgb(int c) { return SUITS[c][0] << 16 | SUITS[c][1] << 8 | SUITS[c][2]; }

// the colour behind the number a part is kept with; 0: the original's
static u32 PartRgb(int own) { return own < 2 ? 0 : own & LOOK_SET ? (u32)own : SuitRgb(own - 1) | LOOK_SET; }

// the colour his name and so on are taken from; 0: he has none
static u32 LookMain(int i) {
    int t = TeamTheme(i);
    if (!t && i >= 1 && i <= MAXP) t = g_lookOwn[i].theme;
    if (t) return THEMES[t].main | LOOK_SET;
    if (int c = SuitColour(i)) return SuitRgb(c) | LOOK_SET;
    return i >= 1 && i <= MAXP ? PartRgb(g_lookOwn[i].part[LK_JACKET]) : 0;  // a mixed colour or a look by lot
}

// another colour of his theme, if somebody before him already has the main one; 0: there is none
static u32 LookOther(int i, int n) {
    int t = TeamTheme(i);
    if (!t) t = g_lookOwn[i].theme;
    static const int ORDER[] = { LK_JACKET, LK_TIE, LK_GLOVES, LK_SHOES, LK_SKIN, LK_SHIRT };
    return t && n < 6 && THEMES[t].part[ORDER[n]] ? THEMES[t].part[ORDER[n]] | LOOK_SET : 0;
}

struct Look {
    u32 part[LK_N];
    bool dull;  // the tie shines like cloth
};

static D3DCOLOR ColourOf(int i);

static bool g_looksSoon;  // players 2 to 4 are not there yet, but their colours are being made (suits.h)

static bool LooksMany() { return g_n > 1 || g_looksSoon; }

static Look LookFresh(int i) {
    static int ties = Ini("ties", 1);
    Look l = {};
    if (Special(SR_SAME)) return l;  // "Identical"
    int team = TeamTheme(i), t = team ? team : g_lookOwn[i].theme, c = SuitColour(i);
    if (t) {
        for (int k = 0; k < LK_N; k++) l.part[k] = THEMES[t].part[k] ? THEMES[t].part[k] | LOOK_SET : 0;
        l.dull = true;
    } else {
        // The tie (owner, 26 December): the very colour of the suit; with the black suit that of the owner's name; one player
        // alone in the black suit keeps the red one
        if (c) l.part[LK_JACKET] = l.part[LK_LEGS] = SuitRgb(c) | LOOK_SET;
        if (ties && c)
            l.part[LK_TIE] = SuitRgb(c) | LOOK_SET, l.dull = true;
        else if (ties && LooksMany()) {
            u32 n = ColourOf(i);
            for (int k = 0; k < 24; k += 8) l.part[LK_TIE] |= (u32)((n >> k & 255) * 0.62f) << k;
            l.part[LK_TIE] |= LOOK_SET;
        }
        if (Opt(O_GLOVES)) l.part[LK_GLOVES] = l.part[LK_SHOES] = l.part[LK_TIE];
    }
    if (!team)
        for (int k = 0; k < LK_N; k++)
            if (int o = g_lookOwn[i].part[k]) {
                l.part[k] = PartRgb(o);
                if (k == LK_TIE) l.dull = o != 1;
            }
    if (!Opt(O_SKIN)) l.part[LK_SKIN] = 0;
    return l;
}

// asked several times for every picture: only worked out again when something has changed
static const Look& LookOf(int i) {
    static Look l[MAXP + 1];
    static u32 of[MAXP + 1];
    i = max(1, min(MAXP, i));
    u32 now = g_lookNo * 7919u + SuitColour(1) + SuitColour(2) * 40u + SuitColour(3) * 1600u + SuitColour(4) * 64000u;
    now = now * 31 + OptNum(O_TEAMTHEME) * 8 + LooksMany() * 4 + Opt(O_GLOVES) * 2 + Opt(O_SKIN) + 1;
    now = now * 2 + Special(SR_SAME);
    if (of[i] != now) l[i] = LookFresh(i), of[i] = now;
    return l[i];
}

static bool LookAny(int i) {
    for (u32 c : LookOf(i).part)
        if (c) return true;
    return false;
}

// for the page: what stands behind "Colour of player 2"
static const char* LookWord(int i) {
    const LookOwn& o = g_lookOwn[i];
    static char w[MAXP + 1][40];
    if (int t = TeamTheme(i)) {
        sprintf_s(w[i], "%s (team)", THEMES[t].name);
        return w[i];
    }
    bool own = false;
    for (int k : o.part) own |= k != 0;
    if (o.theme)
        strcpy_s(w[i], THEMES[o.theme].name);
    else
        OptWord(g_opt[O_SUIT + i - 1], SuitColour(i), w[i], 40);
    if (own) strcat_s(w[i], " +");
    return w[i];
}
