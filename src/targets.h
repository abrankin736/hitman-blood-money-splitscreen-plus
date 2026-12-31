// Contracts: what people, things and places are called, who can be the target, choosing the next one

static bool CanStrike(int type);  // kit.h

static int ItemType(const char* name) {
    for (int t = 1; t < 0x141; t++) {
        const char* n = ItemName(t);
        if (n && !strcmp(n, name)) return t;
    }
    return 0;
}

static u8* MapIcon(u32 ref) {
    u8* map = *(u8**)(GameData() + 0xA54);
    return map && Readable(map, 4) ? ((u8 * (__fastcall*)(void*, void*, u32))(*(void***)map)[0xD8 / 4])(map, 0, ref) : 0;
}

// On the harder difficulties the map leaves people out: guards from the third on, civilians on the hardest, only the targets of
// the mission always have an icon (guide: CIngameMap::AddIcon, s_aIconDefs; PC 0x663390, limits at 0x79F3A9, 0x14 apart). An
// icon is how we know that somebody really belongs to the mission, so on "Professional" only its own targets were ever drawn
// (report 85). Whoever is refused gets one that is not shown. hideicons=0: as before.
struct Icon {
    u32 ref;
    u8 seen, pad[3];
    u32 kind;
};

typedef void(__fastcall* AddIcon_t)(void*, void*, Icon*, u32);
static AddIcon_t oAddIcon;

static bool RandOn();  // randomiser.h

static bool IconRefused(u32 kind) {
    return kind < 30 && ((u32(__fastcall*)(void*, void*))0x69CF50)(GameData(), 0) >= *(u8*)(0x79F3A9 + kind * 0x14);
}

static void PutIcon(void* map, Icon* icon, u32 force) {
    static const bool test = Ini("rand", 0) != 0;
    static const bool hide = Ini("hideicons", 1) != 0;
    // alone too when somebody is drawn (report 164)
    const bool draws = hide && (g_want > 1 || RandOn() || Opt(O_CONTRACT) || test);
    u8* g = draws && !(force & 0xFF) && IconRefused(icon->kind) ? GeomOf(icon->ref) : 0;
    if (!g || !Readable(g, 8) || WordAt(g) != 0x795334) {
        oAddIcon(map, 0, icon, force);
        return;
    }
    Icon unseen = *icon;
    unseen.seen = 0;
    oAddIcon(map, 0, &unseen, 1);
}

static void __fastcall hAddIcon(void* map, void* e, Icon* icon, u32 force) {
    static const int test = Ini("rand", 0) ? Ini("diff", -1) : -1;  // the icons come before a test can set the difficulty
    int* d = test >= 0 && GameData() ? (int*)(GameData() + 0x6664) : 0;
    const int was = d ? *d : 0;
    if (d) *d = test;
    PutIcon(map, icon, force);
    if (d) *d = was;
}

// What somebody was before he became a target (guide: _eCharacterType: 0 civilian, 1 enemy, 2 VIP, 3 target, 4 animal, 5 police,
// 6 optional target). Until 30 December whoever was no target any more got 2, so he stood on the map as a VIP (report 230).
static std::map<u32, int> g_wasRole;
static LONG g_wasRoleOf;

static void RoleNote(u32 ref) {
    if (g_wasRoleOf != g_changes) g_wasRole.clear(), g_wasRoleOf = g_changes;
    u8* g = GeomOf(ref);
    if (!g || !Readable(g, 0x904) || WordAt(g) != 0x795334) return;
    const int was = *(int*)(g + 0x900);
    if (was != 3 && was != 6) g_wasRole[ref] = was;
}

static void Role(u32 ref, int type) {
    if (type == 3) RoleNote(ref);
    ((void(__cdecl*)(u32, int, int))0x6A47E0)(ref, type, 0);
    if (Icon* i = (Icon*)MapIcon(ref))
        if (type == 3 || IconRefused(i->kind)) i->seen = type == 3;
}

// The role "target". An elusive target has it without the sign on the map; without the role his death counted as a killed
// bystander (12 points of the rating; guide: ZHM3LevelControl::CharacterKilled).
static void NoTarget(u32 ref) {  // he is again what he was; the mission's own targets are civilians
    if (g_wasRoleOf != g_changes) g_wasRole.clear(), g_wasRoleOf = g_changes;
    auto it = g_wasRole.find(ref);
    Role(ref, it == g_wasRole.end() ? 0 : it->second);
}

static void AsTarget(u8* t, u32 ref) {
    RoleNote(ref);
    if (Elusive())
        *(int*)(t + 0x900) = 3;
    else
        Role(ref, 3);
}

static std::vector<std::string> Words(std::string t) {  // "YardReception_01a" -> Yard, Reception (guide: names.lua, words)
    std::vector<std::string> out;
    std::string w;
    auto done = [&] {
        size_t copy = w.rfind('#');  // the number of a copied person: "PoliceMale#01", "01#05"
        if (copy != std::string::npos && w.find_first_not_of("0123456789", copy + 1) == std::string::npos) w.resize(copy);
        size_t n = w.size(), i = 0;
        if (n) {
            if (isalpha((u8)w[0]) || w[0] == '#') i = 1;
            size_t k = i;
            while (k < n && isdigit((u8)w[k])) k++;
            bool number = k > i && (k == n || (!i && k + 1 == n && isalpha((u8)w[k])));
            while (n > 2 && isdigit((u8)w[n - 1]) && isalpha((u8)w[0])) w.resize(--n);
            static const char* PLAIN[][2] = { { "Civ", "Civilian" }, { "Slut", "Woman" },     { "Noobs", "Guests" },
                                              { "Noob", "Guest" },   { "Nude", "Undressed" }, { "Hm", "" },
                                              { "No", "" } };
            if (!number) {
                w[0] = (char)toupper((u8)w[0]);
                for (auto& p : PLAIN)
                    if (w == p[0]) {
                        w = p[1];
                        break;
                    }
                if (!w.empty()) out.push_back(w);
            }
        }
        w.clear();
    };
    for (size_t i = 0; i < t.size(); i++) {
        u8 c = t[i], was = i ? t[i - 1] : 0, next = i + 1 < t.size() ? t[i + 1] : 0;
        if (c == '_' || c == '-' || c == ' ') {
            done();
            continue;
        }
        if (isupper(c) && (islower(was) || ((isupper(was) || isdigit(was)) && islower(next)))) done();
        w += (char)c;
    }
    done();
    return out;
}

static std::string Joined(const std::vector<std::string>& w) {
    std::string t;
    for (auto& x : w) t += (t.empty() ? "" : " ") + x;
    return t;
}

static void Outfit(const char* raw, char* out, int size) {  // "Clothbundles!HM3AS_OperaActor_02-Mauser" -> "Opera Actor"
    const char* p = strrchr(raw, '!');
    std::string t = p ? p + 1 : raw;
    for (const char* pre : { "HM3AS_", "HMAS_", "HmAs_", "HMAS", "HmAs" })
        if (!t.compare(0, strlen(pre), pre)) {
            t.erase(0, strlen(pre));
            break;
        }
    size_t cut = t.find_first_of("-#");
    if (cut != t.npos) t.resize(cut);
    std::vector<std::string> kept;
    for (auto& w : Words(t))
        if (_stricmp(w.c_str(), "Hmas") && w != "Male" && w != "Female") kept.push_back(w);
    strcpy_s(out, size, Joined(kept).substr(0, size - 1).c_str());
}

// "Characters!Guards!Guard_KitchenGarden_Patrol" -> "Kitchen Garden Patrol"; a bare "Woman" takes the name of its group
static void Person(const char* raw, char* out, int size) {
    std::string t = raw, leaf = t.substr(t.rfind('!') + 1);
    auto w = Words(leaf);
    auto plain = [](const std::string& s) {
        for (const char* g : { "Male", "Female", "Man", "Woman", "Guard", "Civilian" })
            if (s == g) return true;
        return false;
    };
    if (w.size() == 1 && plain(w[0]) && t.size() > leaf.size()) {
        std::string up = t.substr(0, t.size() - leaf.size() - 1);
        w = Words(up.substr(up.rfind('!') + 1));
    }
    // "Guard Right", "Guard In Theatre" stay whole: "Right" alone says nothing
    bool place = w.size() > 1 && (w[1] == "In" || w[1] == "At" || w[1] == "On" || w[1] == "By");
    if (w.size() > 2 && !place && (w[0] == "Guard" || w[0] == "Civilian")) w.erase(w.begin());
    t = Joined(w);
    if (t.size() > 28) t.resize(t.rfind(' ', 28) == t.npos ? 28 : t.rfind(' ', 28));  // whole words only
    strcpy_s(out, size, t.empty() ? "Unknown" : t.c_str());
}

// "Elusive target" (wish of the players): nothing on the picture or the map leads to him, only who he is and in which part of the
// map he was seen last. Every room has a name: "M01_WineCellar_MainRoom_01a" -> "Wine Cellar, Main Room"; the room of a person is
// asked with 0x432900 (guide: ZBaseGeom::GetOwnerRoom).
// Codes of the makers in room names. The three bars of M06: the people in them are called BluesParty, SalsaParty and RockParty,
// and the mission's own words (LOC) name the places. Other codes of up to three capitals say nothing to a player and are left
// out.
static std::string PlaceWord(const std::string& w, int mission) {
    if (mission == 6) {
        if (w == "BP") return "Blues Oyster Bar";
        if (w == "SP") return "Latino Fever Bar";
        if (w == "RP") return "Rockers Choice Bar";
        if (w == "SS") return "Street";
    }
    if (mission == 12) {
        if (w == "WW") return "West Wing";
        if (w == "EW") return "East Wing";
        if (w == "MB") return "Main Building";
    }
    // M05: jogger, garbage man, caterer
    static const char* const SAY[][2] = { { "Bld", "Building" },
                                          { "Ent", "Entrance" },
                                          { "Med", "Medical" },
                                          { "Weiter", "Waiter" },
                                          { "Corr", "Corridor" },
                                          { "Rest", "Restaurant" },
                                          { "Secu", "Security" },
                                          { "Shit", "" },
                                          { "part", "" },
                                          { "toi", "Toilet" },
                                          { "Out", "Outside" },
                                          { "Bas", "Basement" },
                                          { "Gar", "Garage" },
                                          { "Arrivel", "Arrival" },
                                          { "Survaliance", "Surveillance" },
                                          { "Secretery", "Secretary" },
                                          { "Archade", "Arcade" },
                                          { "Chamb1st", "First" },
                                          { "Mid", "Middle" },
                                          { "Sec", "Secret" },
                                          { "Serv", "Service" },
                                          { "Temp", "" },
                                          { "Merge", "" },
                                          { "Mr", "" },
                                          { "Nr", "" },
                                          { "in", "" } };
    for (auto& s : SAY)
        if (!_stricmp(w.c_str(), s[0])) return s[1];
    if (mission == 5 && w == "Bottom") return "Outside";

    if (w.size() <= 3) {
        bool caps = true;
        for (char c : w) caps &= c >= 'A' && c <= 'Z';
        if (caps) return "";
    }
    return w;
}

static bool Place(u8* g, char* out, int size) {
    u8* b = *(u8**)(g + 4);
    u8* r = b && Readable(b + 0x3C, 4) ? ((u8 * (__fastcall*)(void*, void*))0x432900)(b, 0) : 0;
    if (!r || !Readable(r, 8) || r == RootGroup()) return false;
    std::string t = GeomName(r), all, part;
    if (Ini("contractlist", 0)) {
        static std::vector<std::string> said;
        bool old = false;
        for (auto& x : said) old |= x == t;
        if (!old) {
            said.push_back(t);
            Log("room: %s", t.c_str());
        }
    }
    t = t.substr(t.rfind('!') + 1);
    int parts = 0, mission = t.size() > 2 && toupper((u8)t[0]) == 'M' ? atoi(t.c_str() + 1) : -1;
    t += '_';
    for (char c : t) {
        if (c != '_') {
            part += c;
            continue;
        }
        bool code = part.empty() || part.find('-') != part.npos || isdigit((u8)part[0]) ||
                    (part.size() <= 3 && toupper((u8)part[0]) == 'M' && isdigit((u8)part[1]));
        if (!code) {
            if (part == "off") part = "Office";
            std::vector<std::string> w;
            for (auto& x : Words(part)) {
                std::string y = PlaceWord(x, mission);
                if (!y.empty() && (w.empty() || w.back() != y)) w.push_back(y);
            }
            std::string s = Joined(w);
            bool said = all.size() >= s.size() && !_stricmp(all.c_str() + all.size() - s.size(), s.c_str());
            if (!s.empty() && !said && _stricmp(s.c_str(), "Room") && parts++ < 2) all += (all.empty() ? "" : ", ") + s;
        }
        part.clear();
    }
    if (all.empty()) return false;
    if ((int)all.size() >= size) all.resize(size - 1);
    strcpy_s(out, size, all.c_str());
    return true;
}

static void Sighting(bool now) {
    DWORD t = GetTickCount();
    if (!Elusive() || !Opt(O_SEEN)) {
        g_c.place[0] = 0;
        g_c.placeAt = t - 60000;
        return;
    }
    if (!now && t - g_c.placeAt < 60000) return;
    char s[64];
    if (!Place(g_c.target, s, sizeof s)) {
        if (now) {
            g_c.place[0] = 0;
            g_c.placeAt = t - 57000;
        }
        return;
    }
    g_c.placeAt = t;
    if (strcmp(s, g_c.place)) {
        strcpy_s(g_c.place, s);
        Log("contract: last seen: %s", s);
    }
}

// the person himself is always called "Ground", his group has the name
static const char* WhoIs(u8* g) {
    u8 *up = *(u8**)(*(u8**)(g + 4) + 0x50), *pg = up ? *(u8**)(up + 0x60) : 0;
    return pg && Readable(pg, 8) ? GeomName(pg) : GeomName(g);
}

// Some people only arrive later (M10: the scientist, the sheik and four bodyguards). Until then they are fastened to what brings
// them, their place is the zero point of it, and the game marks them (base +0x3C; guide: BASEGEOM_OwnerDraw 0x200000,
// set and taken away by linkbase.cpp; Hidden 0x800, Inactive 0x400, NoDraw 0x2000). Nobody could reach them, so they are drawn
// once they are there.
static bool NotHere(u8* g) { return (*(u32*)(*(u8**)(g + 4) + 0x3C) & 0x202C00) != 0; }

static bool CanBeTarget(u8* g, u32 ref) {
    static const struct {
        const char *level, *name;
    } NO[] = { { "", "!Backup!" },
               { "", "Reinforcement" },
               { "M02", "!Pilot" },
               { "M04", "AgentSmith" },
               { "M05", "StakeoutVan!" },
               { "M05", "BackupGuard" },
               { "M06", "FloatSecretService!" },
               { "M06", "Politician" },
               { "M11", "Limo" } };

    int role = *(int*)(g + 0x900);
    if (Dead_(g) || role == 3 || role == 6 || role == 4 || *(int*)(g + 0xA48) != 0 || !MapIcon(ref)) return false;
    if (NotHere(g)) {
        static u32 told[40];
        static int n;
        bool old = false;
        for (int k = 0; k < n; k++) old |= told[k] == ref;
        if (!old && n < 40) {
            told[n++] = ref;
            float w[3];
            WorldPos(g, w);
            Log("contract: '%s' is not here yet (at %.0f %.0f %.0f, flags %lx)", WhoIs(g), w[0], w[1], w[2],
                *(u32*)(*(u8**)(g + 4) + 0x3C));
        }
        return false;
    }
    char full[260];
    u8 *up = *(u8**)(*(u8**)(g + 4) + 0x50), *pg = up ? *(u8**)(up + 0x60) : 0;
    if (pg && !Readable(pg, 8)) pg = 0;
    sprintf_s(full, "%s!%s", pg ? WhoIs(pg) : "", pg ? GeomName(pg) : GeomName(g));
    u8* sc = *(u8**)(Engine() + 0x24);
    for (auto& n : NO)
        if (strstr(full, n.name) && (!n.level[0] || strstr((char*)sc + 2, n.level))) return false;
    return true;
}

static int Everybody(u8** out, int max) {
    const u32 top = Entities();
    int n = 0;
    for (u32 k = 0; k < top && n < max; k++) {
        u8* b = EntityAt(k + 1);
        if (!Readable(b, 0x64)) continue;
        u8* g = *(u8**)(b + 0x60);
        if (g && !((u32)g & 3) && Readable(g, 8) && WordAt(g) == 0x795334 && *(u8**)(g + 4) == b) out[n++] = g;
    }
    return n;
}

// is there a template with parts for this thing in the mission? (guide: weapon template, class test 0x9AFEF8 as in 0x518260,
// first part +0x3C; only asked for knives and tools: the templates of wire, syringe and bomb, which 47 brings along himself, have
// no parts in some missions and work all the same)
static bool HasModel(const char* tool, bool list = false) {
    const u32 top = Entities();
    for (u32 k = 0; k < top; k++) {
        u8* b = EntityAt(k + 1);
        if (!Readable(b, 0x70)) continue;
        const char* n = *(const char**)(b + 0x6C);
        if (!n || !Readable((void*)n, 4) || strcmp(n, tool)) continue;
        u8* g = *(u8**)(b + 0x60);
        if (!g || ((u32)g & 3) || !Readable(g, 0x40)) continue;
        bool is = (((u32(__fastcall*)(void*, void*))(*(void***)g)[0x34 / 4])(g, 0) & *(u32*)0x9AFEFC) == *(u32*)0x9AFEF8;
        u8* up = *(u8**)(b + 0x50);
        for (int d = 0; d < 4 && !is && up && Readable(up, 0x70); d++, up = *(u8**)(up + 0x50))
            if (const char* u = *(const char**)(up + 0x6C))
                is = Readable((void*)u, 4) &&
                     (!strcmp(u, "WeaponsGroup") || !strcmp(u, "ItemsGroup") || !strcmp(u, "EquipmentsGroup"));
        if (list) {
            char way[200] = "";
            u8* q = *(u8**)(b + 0x50);
            for (int d = 0; d < 5 && q && Readable(q, 0x70); d++, q = *(u8**)(q + 0x50))
                if (const char* u = *(const char**)(q + 0x6C))
                    if (Readable((void*)u, 4) && strlen(way) < 150)
                        sprintf_s(way + strlen(way), sizeof way - strlen(way), " < %.30s", u);
            const char* c = ClassName(g);
            Log("  there is a %s '%s'%s, parts %lx, counts as template %d", c ? c : "-", n, way, *(u32*)(g + 0x3C), is);
        }
        if (is && *(u32*)(g + 0x3C)) return true;
    }
    return false;
}

static bool GiveAll(int way) {  // everybody has to have what it takes; false: this level does not know such a thing
    if (!CWAY[way].tool[0]) return true;
    for (auto tool : CWAY[way].tool) {
        if (!tool) break;
        int type = ItemType(tool), have = 0;
        if (!type) continue;
        bool all = true;
        for (int i = 1; i <= g_n; i++) {
            int was = SwitchTo(i);
            all &= Carried(i, type) != 0;
            SwitchTo(was);
        }
        if (all) {
            Log("contract: everybody has %s already", tool);
            return true;
        }
        if ((way == CM_CLOSE || way == CM_THROWN) && (!HasModel(tool) || !CanStrike(type))) {
            static int told;
            if (told++ < 12) {
                Log("contract: %s has no model or no movements in this mission", tool);
                HasModel(tool, true);
            }
            continue;
        }
        for (int i = 1; i <= g_n; i++) {
            int was = SwitchTo(i);
            if (!Carried(i, type))
                if (void* inv = InventoryOf(i)) {
                    ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, tool);
                    if (way == CM_BOMB) ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, "Equip_BombRemote_01");
                }
            have += Carried(i, type) != 0;
            SwitchTo(was);
        }
        Log("contract: %d of %d players have %s (type %d)", have, g_n, tool, type);
        if (have == g_n) return true;
    }
    return false;
}

// the ticks on the page, in the order of CM_...
static bool WayAllowed(int way) { return way == CM_ANY || Opt(O_WAY + way - 1); }

static bool NextTarget() {
    static u8* all[900];
    static u8* can[900];
    int n = Everybody(all, 900), m = 0;
    static bool listed;
    static bool seeded;
    if (!seeded) {
        seeded = true;
        srand(Ini("seed", 0) ? Ini("seed", 0) : GetTickCount());
    }
    for (int k = 0; k < n; k++) {
        u32 ref = RefOf(all[k]);
        int role = *(int*)(all[k] + 0x900);
        bool mine = false;
        for (u32 r : g_c.last) mine |= r == ref && Dead_(all[k]);  // alive again on a new map: only a target if drawn
        mine |= SomebodysGoal(ref);
        if ((role == 3 || role == 6) && !mine) {
            NoTarget(ref);
            if (g_c.stories < 8) g_c.story[g_c.stories++] = ref;
            Log("contract: '%s' of the mission is drawn like everybody else", WhoIs(all[k]));
        }
        if (!CanBeTarget(all[k], ref)) continue;
        bool before = SomebodysGoal(ref);
        for (u32 r : g_c.last) before |= r == ref;
        if (before) continue;
        float w[3], p[3];
        bool close = false;
        WorldPos(all[k], w);
        for (int i = 1; i <= g_n; i++) {
            WorldPos(P[i].geom, p);
            close |= sqrtf((w[0] - p[0]) * (w[0] - p[0]) + (w[1] - p[1]) * (w[1] - p[1]) + (w[2] - p[2]) * (w[2] - p[2])) < 1200;
        }
        if (!close) can[m++] = all[k];
    }
    {
        static struct {
            u32 ref;
            float w[3];
        } first[900];

        static int firsts;
        int dead = 0, moved = 0, known = 0;
        float w[3];
        for (int k = 0; k < n; k++) {
            dead += Dead_(all[k]);
            WorldPos(all[k], w);
            if (!firsts) continue;
            for (int q = 0; q < firsts; q++)
                if (first[q].ref == RefOf(all[k])) {
                    known++;
                    moved += fabsf(first[q].w[0] - w[0]) + fabsf(first[q].w[2] - w[2]) > 400;
                    break;
                }
        }
        if (!firsts)
            for (; firsts < n; firsts++) first[firsts].ref = RefOf(all[firsts]), WorldPos(all[firsts], first[firsts].w);
        else
            Log("contract: is the level new? %d of %d people are dead, %d of %d are more than 4 m from where they were at the first target",
                dead, n, moved, known);
    }
    Log("contract: %d people, %d can be the target", n, m);
    if (Ini("contractlist", 0) && !listed) {
        listed = true;
        for (int t = 1; t < 0x141; t++)
            if (const char* w = ItemName(t))
                if ((strstr(w, "CC_") || strstr(w, "Equip_Bomb")) && HasModel(w)) Log("  here with a model: %s (type %d)", w, t);
        for (int k = 0; k < m; k++) {
            char a[80], b[80];
            u8* c = GeomOf(*(u32*)(can[k] + 0x904));
            Person(WhoIs(can[k]), a, 80);
            Outfit(c ? GeomName(c) : "", b, 80);
            float w[3];
            WorldPos(can[k], w);
            u8* room = ((u8 * (__fastcall*)(void*, void*))0x432900)(*(u8**)(can[k] + 4), 0);
            char pl[64] = "-";
            Place(can[k], pl, 64);
            Log("  place: %s: %s", a, pl);
            Log("  '%s' in '%s': %s / %s, role %d, at %.0f %.0f %.0f in '%s', flags %lx", WhoIs(can[k]), c ? GeomName(c) : "-", a,
                b, *(int*)(can[k] + 0x900), w[0], w[1], w[2], room && Readable(room, 8) ? GeomName(room) : "-",
                *(u32*)(*(u8**)(can[k] + 4) + 0x3C));
        }
    }
    // the mission's targets can be drawn too (wish of the owner): one round in five, among 60 to 100 people they would hardly
    // ever come up
    if (!m) return false;
    u8* t = can[rand() % m];
    static int often = Ini("racestory", 20);
    if (g_c.stories && rand() % 100 < often) {
        u8* own[8];
        int o = 0;
        for (int j = 0; j < m; j++)
            for (int q = 0; q < g_c.stories; q++)
                if (g_c.story[q] == RefOf(can[j]) && o < 8) own[o++] = can[j];
        if (o) {
            t = own[rand() % o];
            Log("contract: one of the mission's own %d targets", o);
        }
    }
    // test racewho=a,b,c: the targets of the first rounds, parts of names
    {
        static char who[200];
        static bool read;
        if (!read) {
            read = true;
            char f[MAX_PATH];
            sprintf_s(f, "%s\\splitscreen.ini", g_dir);
            GetPrivateProfileStringA("test", "racewho", "", who, sizeof who, f);
        }
        char list[200], *ctx = 0;
        strcpy_s(list, who);
        int k = 0;
        for (char* w = strtok_s(list, ",", &ctx); w; w = strtok_s(0, ",", &ctx), k++)
            if (k == g_c.round)
                for (int j = 0; j < m; j++)
                    if (strstr(WhoIs(can[j]), w)) {
                        t = can[j];
                        break;
                    }
    }
    g_c.target = t;
    g_c.ref = RefOf(t);
    g_c.changed = false;
    memmove(g_c.last + 1, g_c.last, sizeof g_c.last - 4);
    g_c.last[0] = g_c.ref;
    u8* c = GeomOf(*(u32*)(t + 0x904));
    Person(WhoIs(t), g_c.name, 80);
    Outfit(c ? GeomName(c) : "", g_c.clothes, 80);
    Sighting(true);
    AsTarget(t, g_c.ref);
    // way=367: one after the other
    static int ways = Ini("way", -1);
    int all_ = 0, tries = 0, want = ways;
    if (ways > 9) {
        char w[16];
        sprintf_s(w, "%d", ways);
        want = w[g_c.round % strlen(w)] - '0';
    }
    auto weight = [](int w) { return WayAllowed(w) && !AnyWay() ? CWAY[w].weight : 0; };
    for (int w = 0; w < CM_N; w++) all_ += weight(w);
    do {
        int r = all_ ? rand() % all_ : 0;
        g_c.way = 0;
        while (g_c.way < CM_N - 1 && r >= weight(g_c.way)) r -= weight(g_c.way++);
        if (want >= 0) g_c.way = want;
        if (want < 0 && !all_) tries = 60;
    } while (tries < 60 && !GiveAll(g_c.way) && ++tries < 60);
    if (tries >= 60) {
        g_c.way = CM_ANY;
        if (!AnyWay()) Log("contract: none of the allowed ways can be done here, any way counts");
    }
    if (Special(SR_BLADES)) GiveAll(CM_CLOSE);
    memset(&g_cHit, 0, sizeof g_cHit);
    if (!Own()) g_deeds = 0;
    g_c.round++;
    g_goalAt = GetTickCount();
    float w[3];
    WorldPos(t, w);
    if (g_goalOf) Log("contract: the next one is for player %d alone", g_goalOf);
    Log("contract: round %d, target '%s' (%s, %s) at %.0f %.0f %.0f, %s", g_c.round, WhoIs(t), g_c.name, g_c.clothes, w[0], w[1],
        w[2], CWAY[g_c.way].text);
    return true;
}
