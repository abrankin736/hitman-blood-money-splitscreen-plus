// What each player looks like: sixteen parts, each with a colour of its own (wishes of the owner, 27 December). It is put
// together
// from three layers: the player's colour (page "Colours", as before), a theme that fills in all parts, and single parts chosen by
// hand. A theme for the whole team goes over everything while it is on. Kept in options.ini as theme1=Sonic and
// parts1=0 0 0 0 0 0 0 0 ... (0: as the theme or the colour says, 1: original, otherwise a colour of the list plus 1, or a colour
// mixed by the player: LOOK_SET and its red, green and blue).
// Themes are colours only. The names belong to their owners.
enum {
    LK_JACKET,
    LK_LEGS,
    LK_SHIRT,
    LK_TIE,
    LK_BELT,
    LK_GLOVES,
    LK_SHOES,
    LK_SKIN,
    LK_HAT,
    LK_GLASSES,
    LK_METAL,
    LK_EYES,
    LK_BROWS,
    LK_LIPS,
    LK_BARCODE,
    LK_HAIR,
    LK_N  // new ones go to the end: options.ini keeps them in this order
};

static const char* const LOOKPART[LK_N] = { "Jacket",   "Trousers", "Shirt",   "Tie",     "Belt",          "Gloves",
                                            "Shoes",    "Skin",     "Hat",     "Glasses", "Watch, buckle", "Eyes",
                                            "Eyebrows", "Lips",     "Barcode", "Hair" };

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
// Strong and close to the characters, put together by hand (report 283): nobody publishes official numbers for most of them, and
// the lists of colours on the web (docs/CREDITS.md) contradict each other.
//    name, main (jacket, trousers, shirt, tie, belt, gloves, shoes, skin, hat, glasses, metal, eyes, brows, lips, barcode)
    { "None", 0, {} },
    { "Sonic",           0x1F5FE8, { 0x1450D8, 0x1450D8, 0xF0C090, 0x1450D8, 0x1450D8, 0xFFFFFF, 0xE0181C, 0x2A68E8, 0x1450D8, 0, 0xE8B820, 0x28A840, 0x0C2C80, 0, 0x0A2468 } },
    { "Tails",           0xF8A220, { 0xF59A14, 0xF59A14, 0xFFF8EC, 0xF59A14, 0xFFF8EC, 0xFFFFFF, 0xD8201C, 0xFFB030, 0xF59A14, 0, 0, 0x1890E0, 0xA85A00, 0, 0x8A4800 } },
    { "Knuckles",        0xE8202A, { 0xD8141E, 0xD8141E, 0xD8141E, 0xFFFFFF, 0x2AA83A, 0xFFFFFF, 0x2AA83A, 0xE82A34, 0xD8141E, 0, 0xE8C020, 0x7030B0, 0x700810, 0, 0x600810 } },
    { "Shadow",          0xDC1020, { 0x101014, 0x101014, 0xF4F4F4, 0xDC0000, 0xFFC800, 0xFFFFFF, 0xDC0000, 0x303038, 0x101014, 0, 0xFFC800, 0xDC0000, 0xDC0000, 0, 0xDC0000 } },
    { "Mario",           0xE8141C, { 0xE3101A, 0x1C48C8, 0xE3101A, 0xFFCC00, 0x1C48C8, 0xFFFFFF, 0x6B3A14, 0, 0xE3101A, 0, 0xFFCC00, 0x2A78E0, 0x3A1C0C, 0, 0 } },
    { "Luigi",           0x22A83C, { 0x14962E, 0x20309C, 0x14962E, 0xFFCC00, 0x20309C, 0xFFFFFF, 0x6B3A14, 0, 0x14962E, 0, 0xFFCC00, 0x2A78E0, 0x3A1C0C, 0, 0 } },
    { "Wario",           0xFDD50B, { 0xF8CC00, 0x78226D, 0xF8CC00, 0x78226D, 0x78226D, 0xFFFFFF, 0x0D8129, 0, 0xF8CC00, 0, 0xFFFFFF, 0, 0x2A1408, 0, 0 } },
    { "Waluigi",         0x7A30C0, { 0x50208C, 0x1C1C38, 0x50208C, 0xFFB000, 0x1C1C38, 0xFFFFFF, 0xD87010, 0, 0x50208C, 0, 0xFFB000, 0, 0x2A1408, 0, 0 } },
    { "Master Chief",    0x6E8C3C, { 0x4A6428, 0x4A6428, 0x20221E, 0xF0A000, 0x20221E, 0x20221E, 0x4A6428, 0x5C7834, 0x4A6428, 0xF0A000, 0x8A8E86, 0xF0A000, 0x2C3A18, 0, 0x1C2A10 } },
    { "Pac-Man",         0xFFE600, { 0xFFE000, 0xFFE000, 0xFFE000, 0x101010, 0x101010, 0xFF7A00, 0xE01414, 0xFFE000, 0xE01414, 0, 0, 0x101010, 0x101010, 0xC82020, 0x101010 } },
    { "Red ghost",       0xFF1010, { 0xFF0000, 0xFF0000, 0xFFFFFF, 0x2121DE, 0xFF0000, 0xFF0000, 0xFF0000, 0xFF2020, 0xFF0000, 0, 0, 0x2121DE, 0xA00000, 0xA00000, 0x2121DE } },
    { "Pink ghost",      0xFFB8FF, { 0xFFA8F0, 0xFFA8F0, 0xFFFFFF, 0x2121DE, 0xFFA8F0, 0xFFA8F0, 0xFFA8F0, 0xFFB8FF, 0xFFA8F0, 0, 0, 0x2121DE, 0xC860B8, 0xC860B8, 0x2121DE } },
    { "Cyan ghost",      0x00F0FF, { 0x00E8F0, 0x00E8F0, 0xFFFFFF, 0x2121DE, 0x00E8F0, 0x00E8F0, 0x00E8F0, 0x30F0F8, 0x00E8F0, 0, 0, 0x2121DE, 0x008898, 0x008898, 0x2121DE } },
    { "Orange ghost",    0xFFB040, { 0xFFA028, 0xFFA028, 0xFFFFFF, 0x2121DE, 0xFFA028, 0xFFA028, 0xFFA028, 0xFFB852, 0xFFA028, 0, 0, 0x2121DE, 0xA86000, 0xA86000, 0x2121DE } },
    { "Link",            0x2FA048, { 0x1E8A38, 0xF0E8D0, 0xF0E8D0, 0xE0B030, 0x6E3E14, 0x7A4A1C, 0x7A4A1C, 0, 0x1E8A38, 0, 0xE0B030, 0x2878D0, 0xC89030, 0, 0 } },
    { "Crash Bandicoot", 0xFF7A14, { 0xF06A0A, 0x1E50D0, 0xFFC070, 0xF06A0A, 0x1E50D0, 0x2C1C14, 0xD81C1C, 0xF87814, 0xF06A0A, 0, 0, 0x30A030, 0x7A2C00, 0, 0x5A2000 } },
    { "Shrek",           0x8CBE28, { 0x6E4A20, 0x5A4A2C, 0xE0D4A4, 0x6E4A20, 0x42260C, 0x8CB82C, 0x42260C, 0x94C030, 0x6E4A20, 0, 0xB08830, 0x6A3C14, 0x4A3010, 0x6A7A20, 0x3A5010 } },
    { "Donkey",          0xA09890, { 0x7C746C, 0x7C746C, 0xD8D0C4, 0x3C3632, 0x3C3632, 0x2A2624, 0x2A2624, 0x989088, 0x7C746C, 0, 0, 0x5A3414, 0x2A2624, 0x5A4A44, 0x2A2624 } },
    { "Fiona",           0x28A050, { 0x146C38, 0x146C38, 0xE0B848, 0xE0B848, 0xD8A020, 0x8CB82C, 0x146C38, 0x94C030, 0x146C38, 0, 0xF0C830, 0x3888D0, 0xA83C10, 0xC05848, 0x3A5010 } },
    { "Puss in Boots",   0xF08C24, { 0xE07C14, 0xE07C14, 0xFFF0D8, 0x1C1C1E, 0x2A160A, 0x2A160A, 0x6A3810, 0xF08C24, 0x1C1C1E, 0, 0xE8C020, 0x38B040, 0x8A4408, 0, 0x5A2C04 } },
    { "Joker",           0x8A30C8, { 0x5A1C96, 0x5A1C96, 0x1E9A38, 0xFF8000, 0x1E1028, 0x7A28B8, 0xFFFFFF, 0xF8F8F4, 0x5A1C96, 0, 0xE8C020, 0x30C040, 0x1E8A30, 0xD81020, 0x1E8A30 } },
    { "Batman",          0xFFD000, { 0x16181E, 0x42464E, 0x42464E, 0x101014, 0xFFC800, 0x101014, 0x101014, 0, 0x101014, 0xFFFFFF, 0xFFC800, 0, 0x101014, 0, 0 } },
    { "Spider-Man",      0xE8141C, { 0xDC1018, 0x1440B8, 0xDC1018, 0x101010, 0xDC1018, 0xDC1018, 0xDC1018, 0xE01820, 0xDC1018, 0xFFFFFF, 0x101010, 0xFFFFFF, 0x101010, 0xA00810, 0x101010 } },
    { "Barbie",          0xFF4FA8, { 0xF0288C, 0xFF70B4, 0xFFFFFF, 0xF0288C, 0xFFFFFF, 0xFFB8DC, 0xFF4FA8, 0, 0xF0288C, 0xFFFFFF, 0xFFD860, 0x1888E0, 0xB07828, 0xF03080, 0xF0288C } },
    { "Reservoir Dogs",  0xC8C8D0, { 0x121214, 0x121214, 0xFFFFFF, 0x0A0A0A, 0x121214, 0, 0x0A0A0A, 0, 0x121214, 0x0A0A0A, 0xC8C8C8, 0, 0, 0, 0 } },
    { "Leonardo",        0x1478F0, { 0x4C7A24, 0x1450C0, 0xE0C060, 0x0C64F0, 0x0C64F0, 0x5AA428, 0x5AA428, 0x6CB430, 0x0C64F0, 0, 0xD8D8D8, 0x0C64F0, 0x2C5410, 0x4C7A24, 0x0C64F0 } },
    { "Raphael",         0xF02020, { 0x4C7A24, 0xA81414, 0xE0C060, 0xE81414, 0xE81414, 0x5AA428, 0x5AA428, 0x6CB430, 0xE81414, 0, 0xD8D8D8, 0xE81414, 0x2C5410, 0x4C7A24, 0xE81414 } },
    { "Donatello",       0xA030E8, { 0x4C7A24, 0x5C1C9C, 0xE0C060, 0x8A1CD0, 0x8A1CD0, 0x5AA428, 0x5AA428, 0x6CB430, 0x8A1CD0, 0, 0xD8D8D8, 0x8A1CD0, 0x2C5410, 0x4C7A24, 0x8A1CD0 } },
    { "Michelangelo",    0xFF9414, { 0x4C7A24, 0xD86400, 0xE0C060, 0xFF8000, 0xFF8000, 0x5AA428, 0x5AA428, 0x6CB430, 0xFF8000, 0, 0xD8D8D8, 0xFF8000, 0x2C5410, 0x4C7A24, 0xFF8000 } },
    { "Black and gold",  0xF0B828, { 0x121214, 0x121214, 0x121214, 0xE0A010, 0xE0A010, 0xE0A010, 0x121214, 0, 0x121214, 0xE0A010, 0xFFC020, 0xE0A010, 0, 0, 0xE0A010 } },
    { "White and ice",   0xA8E4FF, { 0xF4F8FC, 0xF4F8FC, 0xB8E8FF, 0x48B4F0, 0x48B4F0, 0xB8E8FF, 0xF4F8FC, 0, 0xF4F8FC, 0x48B4F0, 0xE0F0FF, 0x48C8FF, 0, 0, 0x48B4F0 } },
    { "Pastel",          0xFFB4D8, { 0xB0C4FF, 0xFFB4D8, 0xFFF6D8, 0xB0F0C8, 0xFFF6D8, 0xFFD8B0, 0xD4B4FF, 0, 0xB0C4FF, 0xFFB4D8, 0xFFF0C0, 0x90B0FF, 0, 0xFF90B8, 0xD4B4FF } },
    { "Sunset",          0xFF7020, { 0xD42C54, 0x6C1C70, 0xFFC458, 0xFF7010, 0x34103C, 0xFF7010, 0x34103C, 0, 0xD42C54, 0xFFC458, 0xFFB020, 0xFF7010, 0, 0, 0x6C1C70 } },
    { "Ocean",           0x14B8D8, { 0x0C5C9C, 0x0A3464, 0xC0F4F0, 0x14C0C0, 0x0A3464, 0x14C0C0, 0x08203C, 0, 0x0C5C9C, 0x14C0C0, 0xC0F4F0, 0x14A0E0, 0, 0, 0x0A3464 } },
    { "Forest",          0x58A83C, { 0x1C5C28, 0x4E3818, 0xD8D8A0, 0x6C9820, 0x38240C, 0x60401A, 0x38240C, 0, 0x1C5C28, 0x38240C, 0xB08830, 0x50A030, 0, 0, 0x1C5C28 } },
    { "Royal purple",    0xA050F0, { 0x501898, 0x2C0C5C, 0xF6ECFF, 0xE0B030, 0xE0B030, 0xE0B030, 0x2C0C5C, 0, 0x501898, 0xE0B030, 0xFFC830, 0x9040F0, 0, 0, 0x501898 } },
    { "Neon pink",       0xFF28B0, { 0x101014, 0x101014, 0x101014, 0xFF10A8, 0xFF10A8, 0xFF10A8, 0xFF10A8, 0, 0x101014, 0xFF10A8, 0xFF10A8, 0xFF10A8, 0, 0xFF10A8, 0xFF10A8 } },
    { "Neon green",      0x40FF20, { 0x101014, 0x101014, 0x101014, 0x38FF14, 0x38FF14, 0x38FF14, 0x38FF14, 0, 0x101014, 0x38FF14, 0x38FF14, 0x38FF14, 0, 0, 0x38FF14 } },
    { "Neon blue",       0x18C0FF, { 0x101014, 0x101014, 0x101014, 0x00B4FF, 0x00B4FF, 0x00B4FF, 0x00B4FF, 0, 0x101014, 0x00B4FF, 0x00B4FF, 0x00B4FF, 0, 0, 0x00B4FF } },
    { "Neon orange",     0xFF8010, { 0x101014, 0x101014, 0x101014, 0xFF7000, 0xFF7000, 0xFF7000, 0xFF7000, 0, 0x101014, 0xFF7000, 0xFF7000, 0xFF7000, 0, 0, 0xFF7000 } },
    { "Noir black",      0xE02020, { 0x0E0E10, 0x0E0E10, 0xF4F4F4, 0x9C0808, 0x0E0E10, 0x0E0E10, 0x0E0E10, 0xD4D4D4, 0x0E0E10, 0x0E0E10, 0xD8D8D8, 0x808080, 0x202020, 0x9C0808, 0x303030 } },
    { "Noir white",      0xFFFFFF, { 0xF0F0F0, 0xF0F0F0, 0x18181A, 0xFFFFFF, 0x18181A, 0xFFFFFF, 0xFFFFFF, 0xD4D4D4, 0xF0F0F0, 0x18181A, 0xD8D8D8, 0x808080, 0x202020, 0x8A8A8A, 0x303030 } },
    { "Noir grey",       0x9A9AA0, { 0x68686E, 0x68686E, 0xF4F4F4, 0x18181A, 0x18181A, 0x18181A, 0x18181A, 0xD4D4D4, 0x68686E, 0x18181A, 0xD8D8D8, 0x808080, 0x202020, 0x8A8A8A, 0x303030 } },
    { "Noir pinstripe",  0x5078B8, { 0x1E2A44, 0x1E2A44, 0xE0E0E4, 0x70707C, 0x121214, 0x1E2A44, 0x121214, 0xD4D4D4, 0x1E2A44, 0x121214, 0xD8D8D8, 0x808080, 0x202020, 0x8A8A8A, 0x303030 } },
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
        if (!l.part[LK_HAIR]) l.part[LK_HAIR] = l.part[LK_BROWS];  // 47 has none, but the body he wears may (issue 141)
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
