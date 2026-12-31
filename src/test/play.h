// Test bot=15: plays a little script, play= in the ini. Steps are separated by ";", words by spaces. Names are parts of the names
// the level's objects have ("Items!Suitcase_Diamond"); "name#2" is the third one that fits, "name$" only one that ends so.
//  p 4            from here on player 4                 wait 2.5             seconds
//  at NAME dx dy dz   he is put there                   mid NAME dx dy dz    in the middle of a box or zone
//  by NAME        beside it, all round until the game offers him something
//  loc NAME x y z  beside the middle of a box, measured along its own sides          (a name with * in front is the name of a
//      class: *FriskBox)
//  gates          he is put on both sides of every search gate: is there floor, may he be there in his clothes, does a guard
//      stand by
//  box NAME       size and sides of a box, and which people stand near it: where, seen along its sides, and which way they look
//  where NAME     where a person is now
//  deal NAME      this person deals with him from now on, as if he had seen or spoken to him last
//  hold 8         an item from his pockets into his hand, by number
//  trick NAME 0   what wacky rounds do to a person: 0 they swap places, 1 pushed away, 2 pulled near
//  pills          the effect of painkillers or adrenaline on how fast he is (stimulant, energy drink)
//  lay            the mine in his hand is placed where he stands
//  tell NAME M12_StartShowDown   this person gets that message
//  judge          what every search gate of the level thinks of this player's clothes
//  to 2 70 0      beside player 2
//  body NAME      he gets the body of this person, like47 NAME: this person gets his
//  splat NAME 120  blood of this person splashes in twelve directions from where the player stands, 120 above the floor (the
//      game's own function)
//  stain NAME     a puddle of blood under this person (the game's own function), dead or not
//  goto x y z / move dx dy dz                           turn NAME            looks at it (2 s; @player3, @near, @armed)
//  press rt 1.5 0.4  that long, walking forward meanwhile
//  press rt 3 0 on  the same, but the next step comes at once      hands           what he holds, and how
//  guns           every gun of this mission and how many hands it needs
//  press a 0.1    a b x y up down left right start back lt rt ls rs sticks         walk 2 0 1       seconds, stick right, stick
//      forward
//      (then the other stick: right, up; and "all": everybody)
//  scenecheck TEXT   for every player: controls locked, menus and inventory off, what he is offered
//  say TEXT       notes where everybody is and what he is offered            list NAME      which objects have such a name
//  die NAME       everybody in a group of that name dies, by this player's hand       bring NAME dx dy dz    a person is put
//      beside this player
//  behind NAME 65   he is put behind a person, that far away          mishap NAME      marks a person the way the game does when
//      an accident kills him; then die NAME
//  runover NAME   this car runs somebody over, the way its script does it
//  race 2          waits until the second target of the contracts race is there (@target is his name in all steps; @target3 the
//      one of player 3, if everybody has his own)
//  reach NAME     from how far behind this person the fiber wire finds them (have it in hand)
//  shove NAME 0.1  he shoves a person who stands near him; the next step comes after 0.1 s
//  tmpl 48 318    in what the patterns of two things differ
//  make 316       a thing of that number beside him, and which pieces of models that adds
//  freecam        the key of the developers' free camera, as if it were pressed
//  devmenu 1      the developers' cheat menu, left in the program (0: closed again; other numbers: a key, 38 up, 40 down, 13)
//  kinds          what kind of weapon the bomb and the mine are, and everything else he carries
//  arms           what every player's own weapons can do
//  wall 60        he stands 60 from the nearest wall; turn @wall 2 then turns the camera to it
//  wheel 2        the mouse's wheel, two notches up; mapkey 16: right button on our map (4 L, 32 Esc), mapkey 0: let go
//  lean -1 2      LB held and the stick to the left (1: right) for 2 s; "all" behind it: everybody
//      (lean -1 6 0 on: the next step comes after 2 s, while he leans; lean 0: to the open side of "corner"; lean -1 3 0 on lt:
//          with the sneak button)
//  corner         he stands behind a corner of the level, out of sight unless he leans to one side; then "turn @wall 1"
//  past 300       is the way between what guards look at and somebody 300 beyond that corner free?
//  anim NAME      he goes through this movement of the level's animation file
//  peep 4         he looks as through a keyhole, peep 5: as out of a wardrobe
//  picks 1        he counts as picking a lock (the game's own mark), picks 0: no longer
//  laser 4        his own weapon of that number (4 the pistol) gets a laser, and with it everybody's of the same kind
//  win            the mission is complete, whatever is still to be done (leave: he takes the way out)
//  do SedateCIA    he gives the order of an action of the level whose name contains that, offered or not
//  find 7th / use Keycard   the ten nearest actions with such a text / he gives the order of the nearest one, offered or not
//  tape           a security camera has filmed him: ranks of everybody before and after
//  leave          he takes the level's way out at once, open or not       acts 300        every action within 300 of each player,
//      offered or not
//  film 2         he sets off the second cut scene of this level (the log lists them: "scene 2 of this level"); film 2 all: for
//      everybody, the way the scenes at the exit are
//  pipe 2 75       he is put in front of the third drain pipe, 75 away, and looks at it (pipe 0: also says how many there are)
//  fight 30       everybody shoots at guards, each at another one, and they shoot back; goes on until the level is left. The next
//      step comes after 30 s or as soon as somebody is down: he (or else the next in turn) is the player of the next steps
//  blast 30 2     an explosion of player 2 hits him with that much, vests count
//  health         how many hit points everybody has
//  hurt 200       he loses that many hit points (the game's own function, so 0 begins his last stand)
//  shot 2 900     he shoots player 2: noted as his doing, then the same function as hurt
//  roulette       gun roulette gives him a gun, as after a kill
//  kill           he dies at once, last stand or not (the order the game gives in its own cut scenes)
//  break rank     that extra of ours fails on purpose (names: EXTRA, extras.h); the game has to go on
//  inv N 3 all    holds the inventory button for 3 s, goes N further and lets go; "all": everybody at once, player 2 one further
//      than player 1 and so on
//  pick TYPE 3    the same, but goes on to the item with this number
//  take NAME      an item of the level goes into his pockets, wherever it is
//  wear NAME      he puts on these clothes          wear Cloth 3   the fourth of all clothes of the level
//  give TYPE 36   an item, 36 bullets in it                          home                 back to where he stood at first
//  faults         tries the faults of the original (fixes.h: floor, lock pick) with the options on and off      money 500
//      the account of the profile      prices 900000      what bribes cost
//      event 5: this piece of music is played as that of an event
//      done
static struct {
    u32 btn;
    float lx, ly, rx, ry;
    DWORD until;
    int who, steps, type;
    DWORD from;
} g_play;

static void PlayFaults(int who) {
    // The floor: a climb switches his collision off and on again; one that breaks off switches it on without having switched it
    // off
    u8* p = P[who].geom;
    auto off = (void(__fastcall*)(u8*, void*))0x526F90, on = (void(__fastcall*)(u8*, void*))0x526FA0;
    const int floor = g_opt[O_FIXFLOOR].on, pick = g_opt[O_FIXPICK].on, count = *(int*)(p + 0x748);
    const u8 solid = p[0x745];
    for (int k = 0; k < 2; k++) {
        g_opt[O_FIXFLOOR].on = k;
        on(p, 0);
        off(p, 0);
        const int in = p[0x745];
        on(p, 0);
        Log("play faults: floor, fix %d: during the next climb solid %d, after it solid %d, count %d", k, in, p[0x745],
            *(int*)(p + 0x748));
        *(int*)(p + 0x748) = count;
        p[0x745] = solid;
    }
    g_opt[O_FIXFLOOR].on = floor;
    // The lock pick: tries until a lock opens, on average, for whoever has bought the cheaper one, the best one, both, none. The
    // door is a made-up one: +0xDC how hard, +0x28 how far (0x5B5860). Suitcase: number at +0x78, things from +0xE28, 0x20 each
    // (type, ?, upgrades; +0x18 there is one).
    u8 *link = GameData() + 0xA58, *of = link + *(u32*)(link + 0x5C0C) * 0x16F0, was[0x20];
    int& have = *(int*)(of + 0x78);
    const int had = have;
    memcpy(was, of + 0xE28, sizeof was);
    static u32 door[0x100 / 4];
    for (int k = 0; k < 2; k++) {
        g_opt[O_FIXPICK].on = k;
        for (u32 bits : { 0u, 4u, 0x100u, 0x104u }) {
            u32* it = (u32*)(of + 0xE28);
            memset(it, 0, 0x20);
            it[0] = 1, it[2] = bits, it[6] = 1;
            have = 1;
            float saved = *(float*)(p + 0xFC4);
            *(float*)(p + 0xFC4) = 100;
            int tries = 0;
            for (int n = 0; n < 200; n++) {
                memset(door, 0, sizeof door);
                door[0xDC / 4] = 1;
                for (int t = 0; t < 1000; t++) {
                    tries++;
                    if (((bool(__fastcall*)(void*, void*, void*))0x5B5860)(door, 0, p)) break;
                }
            }
            *(float*)(p + 0xFC4) = saved;
            Log("play faults: lock pick, fix %d, upgrades %x: %.1f tries", k, bits, tries / 200.0f);
        }
    }
    g_opt[O_FIXPICK].on = pick;
    memcpy(of + 0xE28, was, sizeof was);
    have = had;
}

static u8* Named(const char* want, bool person, float* pos, int log) {
    if (!strncmp(want, "@target", 7)) {
        u8* t = RaceTarget(want[7] >= '1' && want[7] <= '4' ? want[7] - '0' : 1);
        if (t && pos) WorldPos(t, pos);
        return t;
    }
    if (!strncmp(want, "@player", 7)) {
        int i = want[7] - '0';
        if (i < 1 || i > g_n) return 0;
        if (pos) WorldPos(P[i].geom, pos);
        return P[i].geom;
    }
    if (!strcmp(want, "@armed")) {  // the first of those who shoot (rampage.h)
        for (auto& r : g_rager) {
            if (!r.who || !Human(r.who)) continue;
            if (pos) WorldPos(r.who, pos), pos[1] += 110;
            return r.who;
        }
        return 0;
    }
    if (!strncmp(want, "@melee", 6)) {  // @melee2: the second thing for close range the Randomiser has laid down
        int left = max(1, atoi(want + 6));
        for (auto& q : g_raNow) {
            u8* t = GeomOf(q.second);
            if (!t || !BlowOf(TypeOf(t)) || --left) continue;
            if (pos) WorldPos(t, pos);
            return t;
        }
        return 0;
    }
    if (!strcmp(want, "@near")) {  // who is nearest to player 1
        u8* is = 0;
        float a[3], w[3], best = 1e30f;
        WorldPos(P[1].geom, a);
        for (auto& g : g_guard) {
            if (!g.geom || !Human(g.geom) || NotHere(g.geom)) continue;
            WorldPos(g.geom, w);
            const float x = w[0] - a[0], y = w[1] - a[1], z = w[2] - a[2], d = x * x + y * y + z * z;
            if (d < best) best = d, is = g.geom;
        }
        if (is && pos) WorldPos(is, pos), pos[1] += 120;
        return is;
    }
    if (!strncmp(want, "@exit", 5)) {
        float to[3];
        if (NearestExit(1, to) < 0) return 0;
        if (pos) memcpy(pos, to, 12);
        return P[1].geom;
    }
    char n[120];
    strcpy_s(n, want);
    int nth = 0;
    bool cls = n[0] == '*';
    if (char* h = strchr(n, '#')) {
        nth = atoi(h + 1);
        *h = 0;
    }
    bool whole = false;
    if (char* h = strchr(n, '$')) {
        *h = 0;
        whole = true;
    }
    const u32 top = Entities();
    u8* first = 0;
    int found = 0;
    for (u32 k = 0; k < top; k++) {
        u8* b = EntityAt(k + 1);
        if (!Readable(b, 0x70)) continue;
        u8* g = *(u8**)(b + 0x60);
        if (!g || ((u32)g & 3) || !Readable(g, 8) || *(u8**)(g + 4) != b ||
            (person && (*(u32*)g != 0x795334 || ((int(__fastcall*)(void*, void*))0x501EC0)(g, 0) != 1)))
            continue;
        const char* name = GeomName(g);
        u8* up = *(u8**)(b + 0x50);
        u8* pg = person && up ? *(u8**)(up + 0x60) : 0;
        if (cls) {
            const char* c = ClassName(g);
            if (!c || !strstr(c, n + 1)) continue;
        } else {
            auto fits = [&](const char* t) {
                size_t a = strlen(t), b = strlen(n);
                return whole ? a >= b && !strcmp(t + a - b, n) : strstr(t, n) != 0;
            };
            if (!fits(name) && !(pg && fits(GeomName(pg)))) continue;
        }
        if (log) {
            if (found < log) {
                float w[3];
                WorldPos(g, w);
                const char* c = ClassName(g);
                Log("  %d: %s '%s' at %.0f %.0f %.0f, in '%s'", found, c ? c : "-", name, w[0], w[1], w[2],
                    up && *(u8**)(up + 0x60) ? GeomName(*(u8**)(up + 0x60)) : "-");
            }
            found++;
            continue;
        }
        if (found++ == nth) {
            first = g;
            break;
        }
    }
    if (log) {
        Log("  %d objects called '%s'", found, n);
        return 0;
    }
    if (first && pos) WorldPos(first, pos);
    return first;
}

static bool ActWear(int who, const char* name) {
    static u32 own[MAXP + 1];
    if (!own[who]) own[who] = SuitOf(who);
    u8* g = name ? Named(name, false, 0) : 0;
    u32 ref = g ? IdOf(*(u8**)(g + 4)) : name ? 0 : own[who];
    if (!ref) return false;
    int was = SwitchTo(who);
    Dress(who, ref, false, 0, 0);
    SwitchTo(was);
    Log("acts: player %d wears '%s' now", who, Suit(who));
    return true;
}

// The gate's own questions (0x5CF980, guide: ZFriskBox::InitiateFrisk), in its order: ignored clothes, forbidden clothes, clothes
// that need something with them, everybody else.
static void Judge(int i) {
    u8* p = P[i].geom;
    u32 suit = RefOf(*(u8**)(p + 0xFD0));
    for (int k = 1; k < 60; k++) {
        char q[40];
        sprintf_s(q, "*FriskBox#%d", k - 1);
        float w[3];
        u8* g = Named(q, false, w);
        if (!g) break;
        const char* what = "searched";
        u8* list = g + 0x38;
        if (((char(__fastcall*)(void*, void*, u32))(*(u32**)list)[0x2C / 4])(list, 0, suit))
            what = "waved through";
        else if (((char(__fastcall*)(void*, void*, void*))0x5CE0D0)(g, 0, p))
            what = "forbidden";
        else if (u32 cloth = ((u32(__fastcall*)(void*, void*, void*))0x5CE120)(g, 0, p)) {
            void* c = GeomOf(cloth);
            what = !((char(__fastcall*)(void*, void*))0x5CEBC0)(c, 0) ? "something is missing with these clothes"
                   : ((u8*)c)[0x28]                                   ? "searched (clothes complete)"
                                                                      : "waved through (clothes complete)";
        }
        Log("play judge: %s, %s, operation %lu, '%s' at %.0f %.0f %.0f", what,
            *(unsigned short*)(g + 0x1D8) & 0x80 ? "on" : "off", *(u32*)(g + 0x1E8), GeomName(g), w[0], w[1], w[2]);
    }
}

static void MapCount() {
    {
        int kinds[MAPSIGN_N] = {};
        char t[400] = "";
        for (int z = 0; z < g_ourMap[1].n; z++) kinds[g_ourMap[1].sign[z].kind]++;
        for (int k = 0; k < MAPSIGN_N; k++)
            if (kinds[k]) sprintf_s(t + strlen(t), sizeof t - strlen(t), " %d x%d,", k, kinds[k]);
        Log("map: difficulty %d, kinds of signs on this floor:%s", BoughtAt(), t);
        // every place in the game's own list: on which floors it is to be seen, and which never
        MapFloor* fl[24];
        const int floors = g_map ? MapFloors(g_map, fl, 24) : 0;
        int has[MAPSIGN_N] = {}, shown[MAPSIGN_N] = {};
        if (floors) {
            u8* tab = g_map + 0x1D4;
            void** v = *(void***)tab;
            u32 run[8] = {};
            ((void(__fastcall*)(void*, void*, u32*))v[0x50 / 4])(tab, 0, run);
            for (Icon* q; (q = ((Icon * (__fastcall*)(void*, void*, u32*)) v[0x68 / 4])(tab, 0, run)) != 0;) {
                u8* const g = GeomOf(q->ref);
                if (q->kind >= (u32)MAPSIGN_N || !g || *(u32*)g == 0x795334) continue;
                int on = 0;
                for (int k = 0; k < floors; k++)
                    on += ((bool(__fastcall*)(void*, void*, void*, void*))0x6667E0)(g_map, 0, q, fl[k]);
                has[q->kind]++, shown[q->kind] += on > 0;
                if (!on) Log("map: sign %lu of '%s' on no floor, its own mark %d", q->kind, GeomName(g), q->seen);
            }
        }
        t[0] = 0;
        for (int k = 0; k < MAPSIGN_N; k++)
            if (has[k]) sprintf_s(t + strlen(t), sizeof t - strlen(t), " %d: %d of %d,", k, shown[k], has[k]);
        Log("map: places shown on %d floors:%s", floors, t);
    }
    static u8* all[900];
    const int many = Everybody(all, 900);
    const MapFloor* now = g_map ? *(MapFloor**)(g_map + 0x2AC) : 0;
    MapFloor* fl[24];
    const int floors = now ? MapFloors(g_map, fl, 24) : 0;
    int on[25] = {}, drawn = 0, hidden = 0, away = 0;
    float lo[25], hi[25];
    for (int q = 0; q < 25; q++) lo[q] = 1e9f, hi[q] = -1e9f;
    for (int q = 0; q < many && floors; q++) {
        const Icon* ic = (Icon*)MapIcon(RefOf(all[q]));
        if (!ic || NotHere(all[q])) {
            away++;
            continue;
        }
        if (!ic->seen) hidden++;
        const MapFloor* f = ((MapFloor * (__fastcall*)(void*, void*, void*))0x6651A0)(g_map, 0, all[q]);
        float w[3];
        WorldPos(all[q], w);
        int k = 0;
        while (k < floors && (!f || fl[k]->plan != f->plan)) k++;
        on[k]++, lo[k] = min(lo[k], w[1]), hi[k] = max(hi[k], w[1]);
        bool is = false;
        for (int z = 0; z < g_ourMap[1].n; z++) is |= g_ourMap[1].sign[z].ref == RefOf(all[q]);
        drawn += is;
        if (is != (f && f->plan == now->plan && ic->seen)) Log("map: '%s' %s", WhoIs(all[q]), is ? "too many" : "missing");
        if (k == floors) Log("map: '%s' on no floor, at %.0f %.0f %.0f", WhoIs(all[q]), w[0], w[1], w[2]);
    }
    for (int k = 0; k <= floors && floors; k++) {
        char t[60] = "none";
        if (k < floors) MapFloorName(fl[k], t, sizeof t);
        Log("map: floor '%s'%s: %d people, heights %.0f to %.0f", t, k < floors && fl[k]->plan == now->plan ? " (shown)" : "",
            on[k], lo[k], hi[k]);
    }
    for (int k = 0; k < g_ourMap[1].words; k++) {
        const MapText& w = g_ourMap[1].word[k];
        float p[3] = {}, fx, fz;
        char t[140] = "";
        const bool lies = MapFacing(GeomOf(w.ref), p, fx, fz), says = LocText(w.text, t, sizeof t);
        Log("map: word '%s' = %s '%s', lies %d at %.0f %.0f %.0f, colour %lx, how %lx, size %.2f, side %d", w.text,
            says ? "yes" : "no", t, lies, p[0], p[1], p[2], w.colour, w.how, w.size, w.side);
    }
    Log("map: %d people, %d not here, %d with a hidden sign, %d drawn on this floor", many, away, hidden, drawn);
}

static void PlaySay(const char* text) {
    for (int i = 1; i <= g_n; i++) {
        float w[3];
        WorldPos(P[i].geom, w);
        char o[120];
        bool pk;
        if (!OffersHere(i, o, pk)) strcpy_s(o, "nothing");
        u8* p = P[i].geom;
        u32 lift = (*(u32(__fastcall***)(void*, void*))p)[0x2F0 / 4](p, 0);
        u8* lg = GeomOf(lift);
        u8* room = *(u8**)(p + 0x12D0);
        void* h = InHand(i);
        Log("play %s: p%d at %.0f %.0f %.0f, state %d, health %.0f, camera %d, lift '%s'%s, room '%s', hand '%s'%s, offered %s",
            text, i, w[0], w[1], w[2], State(p), Health(p), CamMode(i), lg ? GeomName(lg) : "-",
            p[0x137C] ? " (on its roof)" : "", room && Readable(room, 8) ? GeomName(room) : "-", h ? GeomName((u8*)h) : "-",
            InvBusy(i) ? ", BUSY" : "", o);
    }
}

// everybody looks along the first axis, backwards (guide: ZGEOM::GetAngleToPos)
static void FaceLike(int who, const float* m) {
    if (u8* pg = (u8*)((void*(__fastcall*)(void*, void*))0x4326B0)(*(void**)(P[who].geom + 4), 0)) {
        float G[9], gp[3], B[12], t[9], n[9];
        GetXf(pg, G, gp);
        GetXf(P[who].geom, B);
        for (int a = 0; a < 3; a++)
            for (int b = 0; b < 3; b++) {
                t[a * 3 + b] = 0;
                for (int k = 0; k < 3; k++) t[a * 3 + b] += G[a * 3 + k] * B[b * 3 + k];
            }
        for (int a = 0; a < 3; a++)
            for (int b = 0; b < 3; b++) {
                n[a * 3 + b] = 0;
                for (int k = 0; k < 3; k++) n[a * 3 + b] += t[a * 3 + k] * m[k * 3 + b];
            }
        (*(void(__fastcall***)(void*, void*, float*, float*))pg)[37](pg, 0, n, gp);
    }
}

// the mission's own order that its way out gives (guide: ZAction::Run: message +0x34 to receiver +0x38), without having to earn
// it first
static void PlayLeave(int who, const char* what = 0) {
    static u8* o[4000];
    int n = Things(100, o, 4000);
    for (int j = 0; j < n; j++) {
        u8* a = o[j];
        if (what ? (*(int*)(a + g_actType) != 6 && !strstr(what, "Tape")) ||
                       !(strstr(ActText(a, 0x68), what) || strstr(ActText(a, 0x6C), what))
                 : !IsWayOut(a))
            continue;
        u8* g = *(u8**)(a + 0x24);
        u32 to = *(u32*)(a + 0x38);
        u8* r = GeomOf(to);
        float w[3];
        WorldPos(g, w);
        Log("play: p%d gives the order of '%s' on '%s' at %.0f %.0f %.0f: message %x to '%s', state %lx", who, ActText(a, 0x68),
            GeomName(g), w[0], w[1], w[2], *(unsigned short*)(a + 0x34), r ? GeomName(r) : "-", *(u32*)(a + 0x48));
        if (r)
            AsPlayer(who, [&] {
                int was = g_actBy;
                g_actBy = who;
                if (!what) Leaves(who);
                typedef int(__fastcall * Send_t)(void*, void*, u32, u32, u32);
                (*(Send_t**)g)[0x124 / 4](g, 0, to, *(unsigned short*)(a + 0x34), P[who].ref);
                g_actBy = was;
            });
        return;
    }
    Log("play: this level has no action '%s'", what ? what : "way out");
}

static void PlayActs(float far_) {  // every action near each player, whether it is offered to him or not
    static u8* o[4000];
    int n = Things(100, o, 4000);
    for (int i = 1; i <= g_n; i++) {
        float p[3], w[3];
        WorldPos(P[i].geom, p);
        int said = 0;
        for (int j = 0; j < n && said < 14; j++) {
            u8 *a = o[j], *g = *(u8**)(a + 0x24);
            if (!g || !Readable(g, 8)) continue;
            WorldPos(g, w);
            float x = w[0] - p[0], y = w[1] - p[1], z = w[2] - p[2], d = sqrtf(x * x + y * y + z * z);
            if (d > far_) continue;
            said++;
            u32 m = Marks(a);
            Log("  p%d, %.0f away: '%s' / '%s' on '%s', type %d, %s%s, his marks: %s%s", i, d, ActText(a, 0x68), ActText(a, 0x6C),
                GeomName(g), *(int*)(a + g_actType), m & 1 ? "hidden" : "shown", m & 4 ? ", off" : "",
                m >> (27 + i) & 1 ? "out of range" : "in range", m >> (23 + i) & 1 ? ", near" : "");
        }
    }
}

// find: the ten nearest actions with such a text; use: he gives the order of the nearest one, offered or not
static void PlayUse(int who, const char* what, bool run) {
    static u8* o[4000];
    int n = Things(100, o, 4000);
    float p[3], w[3], past = -1;
    WorldPos(P[who].geom, p);
    for (int t = 0; t < (run ? 1 : 10); t++) {
        u8* best = 0;
        float bd = 1e9f;
        for (int j = 0; j < n; j++) {
            u8 *a = o[j], *g = *(u8**)(a + 0x24);
            if (!g || !Readable(g, 8) || !(strstr(ActText(a, 0x68), what) || strstr(ActText(a, 0x6C), what))) continue;
            WorldPos(g, w);
            float x = w[0] - p[0], y = w[1] - p[1], z = w[2] - p[2], d = sqrtf(x * x + y * y + z * z);
            if (d > past && d < bd) bd = d, best = a;
        }
        if (!best) return;
        past = bd;
        u8* g = *(u8**)(best + 0x24);
        WorldPos(g, w);
        u32 to = *(u32*)(best + 0x38);
        Log("play: '%s' on '%s' at %.0f %.0f %.0f, %.0f away, type %d, message %x, marks %lx", ActText(best, 0x68), GeomName(g),
            w[0], w[1], w[2], bd, *(int*)(best + g_actType), *(unsigned short*)(best + 0x34), Marks(best));
        if (run)
            AsPlayer(who, [&] {
                typedef int(__fastcall * Send_t)(void*, void*, u32, u32, u32);
                int was = g_actBy;  // as with a real press (exits.h)
                g_actBy = who;
                (*(Send_t**)g)[0x124 / 4](g, 0, to ? to : IdOf(*(u8**)(g + 4)), *(unsigned short*)(best + 0x34), P[who].ref);
                g_actBy = was;
            });
    }
}

// how long an attack from behind keeps him busy (guide: ZHM3MovementKillTargetAnimLineup, +0x4D4 running, +0x4D8 kind, 0 = the
// long version, +0x4E4 what is played)
static void AttackWatch() {
    static DWORD from[MAXP + 1];
    for (int i = 1; i <= g_n; i++) {
        u8* m = ((u8 * (__fastcall*)(void*, void*))0x5F16D0)(P[i].geom, 0);
        bool on = m && m[0x4D4];
        if (on && !from[i]) {
            from[i] = GetTickCount();
            u8* played = *(u8**)(m + 0x4E4);
            Log("play: player %d attacks from behind, kind %d, %d pictures long", i, *(int*)(m + 0x4D8),
                played ? *(short*)(played + 4) : 0);
        } else if (!on && from[i]) {
            Log("play: player %d is free again after %lu ms", i, GetTickCount() - from[i]);
            from[i] = 0;
        }
    }
}

// ringlog=1: where the things of the game's own inventory stand and how big they are (guide: ZHM3InventoryMenu), once a second
static void RingLog() {
    static const int on = Ini("ringlog", 0);
    static DWORD last;
    if (!on || MenuHangs() != 1 || GetTickCount() - last < 1000) return;
    last = GetTickCount();
    u8* m = *(u8**)(Gui() + 0x5C);
    float c[3], z[3], p[3];
    if (u8* cam = *(u8**)(m + 0x1FC0)) WorldPos(cam, c), Log("ring: camera %.0f %.0f %.0f", c[0], c[1], c[2]);
    const int n = *(int*)(m + 0x19C);
    for (int k = 0; k < n && k < 48; k++) {
        const int* q = (int*)(m + 0x1A0 + k * 0x24);
        u8* t = (u8*)q[3];
        if (!t) {
            Log("ring: %d type %d, nothing", k, q[0]);
            continue;
        }
        ((void(__cdecl*)(void*, float*, float*))0x6734B0)(t, c, z);
        WorldPos(t, p);
        u8* b = *(u8**)(t + 4);
        Log("ring: %d%s type %d '%s' at %.0f %.0f %.0f, middle %.0f %.0f %.0f, size %.0f %.0f %.0f, flags %x, mesh %x, table %x",
            k, k == *(int*)(m + 0x198) ? " chosen" : "", q[0], GeomName(t), p[0], p[1], p[2], c[0], c[1], c[2], z[0], z[1], z[2],
            *(u32*)(b + 0x3C), *(u32*)(b + 0x68), *(u32*)t);
    }
}

static void RandTestKill(int who) {
    for (int k = 0; k < g_ra.n; k++) {
        u8* m = g_ra.t[k].dead ? 0 : RaBody(g_ra.t[k].ref);
        if (!m || Dead_(m)) continue;
        const float d[3] = { 0, 0, 1 };
        float w[3];
        WorldPos(m, w);
        Hurt(m, who);
        About by(who);
        (*(void(__fastcall***)(void*, void*, const float*, const float*, float, u32))m)[0x5F4 / 4](m, 0, w, d, 0.1f, P[who].ref);
        Log("play: p%d kills '%s'", who, WhoIs(m));
        return;
    }
}

static void RandTestExit(int who) {
    float to[3];
    if (NearestExit(who, to) >= 0) MovePlayer(who, to), Log("play: p%d at the way out", who);
}

// randauto=N: every run of the randomiser plays itself, N seconds before each kill and before the way out
static void RandAuto() {
    static int wait = Ini("randauto", 0);
    static DWORD next;
    if (!wait || !RandOn() || g_n < 1) return;
    const DWORD now = GetTickCount();
    if (g_ra.state != RA_HUNT && g_ra.state != RA_ESCAPE) next = now + wait * 1000;
    if ((int)(now - next) < 0) return;
    next = now + wait * 1000;
    g_ra.state == RA_HUNT ? RandTestKill(g_n) : RandTestExit(1);
}

static void Play() {
    RandAuto();
    RingLog();
    if (g_leaveKey && g_n && g_n >= g_want) {
        g_leaveKey = false;
        PlayLeave(min(g_n, Ini("leaver", 1)));
    }
    static int bot = Ini("bot", 0);
    if ((bot != 15 && !(bot == 11 && (g_keysDone || Ini("playon", 0) == 2) && Ini("playon", 0))) || g_n < g_want || g_n < 1)
        return;
    AttackWatch();
    if (!BotCam()) return;
    DWORD now = GetTickCount();
    if (now - g_botStart < 3000) return;
    static char s[6000];
    static char* at = 0;
    static int who = 1, side = -1;
    static DWORD next;
    static char face[120];
    static float wallAt[3];
    static float home[MAXP + 1][3], goal[3];
    static char byName[120];
    if (!at) {
        char f[MAX_PATH];
        sprintf_s(f, "%s\\splitscreen.ini", g_dir);
        GetPrivateProfileStringA("test", "play", "", s, sizeof s, f);
        at = s;
        for (int i = 1; i <= g_n; i++) WorldPos(P[i].geom, home[i]);
        PlaySay("start");
    }
    if ((int)(now - g_play.until) >= 0) {
        memset(&g_play, 0, sizeof g_play);
        face[0] = 0;
    }
    // close by: the man has to face it, not the camera behind him
    if (face[0]) {
        float w[3];
        const bool wall = !strcmp(face, "@wall");
        if (wall) memcpy(w, wallAt, 12);
        const bool man = *face == '!';  // "turn !NAME": the person of that name, at the height of his chest
        if (wall || (man ? Named(face + 1, true, w) : Named(face, false, w))) {
            if (man) w[1] += 115;
            float* c = CamXf(who);
            float d[3] = { w[0] - c[9], w[1] - c[10], w[2] - c[11] }, f, r, u, p[3];
            WorldPos(P[who].geom, p);
            bool close = !wall && fabsf(w[0] - p[0]) < 250 && fabsf(w[2] - p[2]) < 250;
            if (close) d[0] = w[0] - p[0], d[1] = 0, d[2] = w[2] - p[2];
            FromCamera(who, d, f, r, u);
            float ex = atan2f(r, f), ey = atan2f(u, sqrtf(f * f + r * r));
            auto stick = [](float e) {
                float m = sqrtf(min(1.0f, fabsf(e) * 1.2f));
                return fabsf(e) < .02f ? 0 : e < 0 ? -m : m;
            };
            g_play.rx = stick(ex);
            g_play.ry = close ? 0 : stick(ey);
        }
    }
    if (byName[0]) {  // by NAME: twelve places round it
        if ((int)(now - next) < 0) return;
        char w[120];
        bool pk;
        if (side >= 0 && OffersHere(who, w, pk)) {
            Log("play: p%d beside '%s' is offered %s", who, byName, w);
            byName[0] = 0;
            return;
        }
        if (++side >= 12) {
            Log("play: p%d is offered nothing beside '%s'", who, byName);
            byName[0] = 0;
            return;
        }
        static const int D[4][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
        float r = 50.0f + side / 4 * 35, h, to[3] = { goal[0] + D[side & 3][0] * r, goal[1], goal[2] + D[side & 3][1] * r };
        if (FloorAt(to[0], goal[1] - 60, to[2], &h)) to[1] = h + 2;
        MovePlayer(who, to);
        next = now + 700;
        return;
    }
    if ((int)(now - next) < 0) return;
    static int gate = -1;
    static u8* gateOf;
    static float gateAt[3];
    if (gate >= 0) {  // gates
        if (gateOf) {
            static u8* all[600];
            int n = People(all, 600), close = 0;
            float w[3], a[3], best = 1e9f;
            WorldPos(P[who].geom, w);
            for (int k = 0; k < n; k++) {
                WorldPos(all[k], a);
                float d = sqrtf((a[0] - w[0]) * (a[0] - w[0]) + (a[1] - w[1]) * (a[1] - w[1]) + (a[2] - w[2]) * (a[2] - w[2]));
                if (d < 400 && !Dead_(all[k])) close++;
                if (d < best) best = d;
            }
            u8* room = *(u8**)(P[who].geom + 0x12D0);
            float off = sqrtf((w[0] - gateAt[0]) * (w[0] - gateAt[0]) + (w[1] - gateAt[1]) * (w[1] - gateAt[1]) +
                              (w[2] - gateAt[2]) * (w[2] - gateAt[2]));
            Log("play gate %d side %s '%s': wanted %.0f %.0f %.0f, stands %.0f off, doing %lx, room '%s', %d people within 400, nearest %.0f",
                gate / 2, gate & 1 ? "out" : "IN", GeomName(gateOf), gateAt[0], gateAt[1], gateAt[2], off, Doing(who),
                room && Readable(room, 8) ? GeomName(room) : "-", close, best);
            gate++;
            gateOf = 0;
        }
        char q[40];
        sprintf_s(q, "*FriskBox#%d", gate / 2);
        float w[3], x[12], h;
        u8* g = Named(q, false, w);
        if (!g) {
            gate = -1;
            return;
        }
        GetXf(g, x);
        for (int k = 0; k < 3; k++) w[k] += x[6 + k] * (gate & 1 ? -200.0f : 200.0f);
        w[1] = x[10];
        bool ok = false;
        for (float up = 60; up > -200 && !ok; up -= 40)
            if (FloorAt(w[0], w[1] + up, w[2], &h)) {
                w[1] = h + 2;
                ok = true;
            }
        if (!ok) {
            Log("play gate %d side %s '%s': no floor at %.0f %.0f %.0f", gate / 2, gate & 1 ? "out" : "IN", GeomName(g), w[0],
                w[1], w[2]);
            gate++;
            return;
        }
        memcpy(gateAt, w, 12);
        gateOf = g;
        MovePlayer(who, w);
        next = now + 1200;
        return;
    }
    while (*at) {
        char* from = at;
        char line[300];
        int n = 0;
        while (*at && *at != ';' && n < 299) line[n++] = *at++;
        line[n] = 0;
        if (*at) at++;
        char* a[8] = {};
        int c = 0;
        char* ctx = 0;
        for (char* w = strtok_s(line, " ", &ctx); w && c < 8; w = strtok_s(0, " ", &ctx)) a[c++] = w;
        if (!c) continue;
        auto num = [&](int k, float d) { return c > k ? (float)atof(a[k]) : d; };
        const char* v = a[0];
        if (!strcmp(v, "p")) {
            who = max(1, min(g_n, (int)num(1, 1)));
            continue;
        }
        if (!strcmp(v, "wait")) {
            next = now + (DWORD)(num(1, 1) * 1000);
            return;
        }
        if (!strcmp(v, "gates")) {
            gate = 0;
            return;
        }
        if (!strcmp(v, "leave")) {
            PlayLeave(who);
            next = now + 500;
            return;
        }
        if (!strcmp(v, "win")) {  // the level's own MissionCompleted (guide: ZHM3LevelControl; called like that at 0x6C3DC0)
            u8* const level = *(u8**)(GameData() + 0xA48);
            Log("play: the mission is declared complete by player %d", who);
            if (level) AsPlayer(who, [&] { (*(void(__fastcall***)(void*, void*))level)[0xF8 / 4](level, 0); });
            next = now + 500;
            return;
        }
        if (!strcmp(v, "do")) {
            PlayLeave(who, c > 1 ? a[1] : "?");
            next = now + 200;
            return;
        }
        if (!strcmp(v, "badspawn")) {
            g_badSpawn = 1;
            continue;
        }
        if (!strcmp(v, "break")) {
            for (int k = 0; k < X_N; k++)
                if (c > 1 && !strcmp(a[1], EXTRA[k])) g_break = k;
            Log("play: extra %d is to fail", g_break);
            continue;
        }
        if (!strcmp(v, "crash")) {
            Log("play: crash on purpose");
            *(volatile int*)16 = 1;
        }
        if (!strcmp(v, "freeze")) {
            Log("play: freeze on purpose");
            Sleep((DWORD)(num(1, 5) * 1000));
            continue;
        }
        if (!strcmp(v, "faults")) {
            PlayFaults(who);
            continue;
        }
        if (!strcmp(v, "prices")) {  // of the bribes and the new identity
            int* q = (int*)(*(u8**)(GameData() + 0x6984) + 0x198);
            Log("play: bribes cost %d %d %d, now %d", q[0], q[1], q[2], (int)num(1, 0));
            q[0] = q[1] = q[2] = (int)num(1, 0);
            continue;
        }
        if (!strcmp(v, "money")) {  // of the profile: what is on the account
            u8* link = GameData() + 0xA58;
            int& m = *(int*)(link + 0x7C + *(u32*)(link + 0x5C0C) * 0x16F0);
            Log("play: money %d, now %d", m, (int)num(1, 0));
            m = (int)num(1, 0);
            continue;
        }
        if (!strcmp(v, "opt") && c > 2) {
            for (auto& o : g_opt)
                if (!strcmp(o.key, a[1])) o.on = atoi(a[2]), OptSay(o);
            continue;
        }
        if ((!strcmp(v, "use") || !strcmp(v, "find")) && c > 1) {
            PlayUse(who, a[1], v[0] == 'u');
            next = now + 200;
            return;
        }
        if (!strcmp(v, "acts")) {
            PlayActs(num(1, 300));
            continue;
        }
        if (!strcmp(v, "shot")) {
            int i = max(1, min(g_n, (int)num(1, 1)));
            float n = num(2, 50);
            Log("play: p%d is shot by p%d, %.0f", i, who, n);
            HurtBySomebody(i, P[who].geom, false);
            AsPlayer(i, [&] { ((void(__fastcall*)(void*, void*, float))0x5FB950)(P[i].geom, 0, n); });
            continue;
        }
        if (!strcmp(v, "blast")) {  // blast 30 2: an explosion of player 2 takes that much from him, with whatever vest he has
            float n = num(1, 30);
            int by = max(1, min(g_n, (int)num(2, 1)));
            u8 col[0x40] = {}, hit[0x100] = {};
            *(void**)hit = col, *(u32*)(hit + 0xC) = P[by].ref, *(int*)(hit + 0x80) = 7, *(float*)(hit + 0x88) = n;
            float was = *(float*)(P[who].geom + 0xFA4);
            AsPlayer(who, [&] { hStruck(P[who].geom, 0, hit); });
            Log("play: p%d in '%s', explosion of p%d with %.0f: takes %.1f", who, Suit(who), by, n,
                was - *(float*)(P[who].geom + 0xFA4));
            next = now + 1500;
            return;
        }
        if (!strcmp(v, "health")) {
            char t[200] = "";
            for (int k = 1; k <= g_n; k++) sprintf_s(t + strlen(t), 40, " p%d %.0f", k, Health(P[k].geom));
            Log("play: health%s", t);
            continue;
        }
        if (!strcmp(v, "hurt")) {
            float n = num(1, 50);
            Log("play: p%d is hurt by %.0f", who, n);
            AsPlayer(who, [&] { ((void(__fastcall*)(void*, void*, float))0x5FB950)(P[who].geom, 0, n); });
            continue;
        }
        if (!strcmp(v, "kill")) {
            u8* m = P[who].geom;
            Log("play: p%d is told to die", who);
            (*(Command_t**)m)[0x164 / 4](m, 0, *(unsigned short*)(m + 0xF80), 0);
            continue;
        }
        if (!strcmp(v, "again")) {  // what "Restart" does, with one player as well
            Log("play: the level restarts");
            *(int*)(Engine() + 0xB8) = 2;
            (*(u8**)(Engine() + 0x24))[0] = 1;
            next = now + 1000;
            return;
        }
        if (!strcmp(v, "judge")) {
            Judge(who);
            continue;
        }
        if (!strcmp(v, "say")) {
            Log("play: the small extra picture is hidden %d times (0: not)", PipCount());
            PlaySay(c > 1 ? a[1] : "-");
            continue;
        }
        if (!strcmp(v, "scenecheck")) {
            for (int i = 1; i <= g_n; i++) {
                int off = -1, inv = -1;
                AsPlayer(i, [&] {
                    u8* t = *(u8**)(GameData() + 0xA50);
                    if (t) off = t[0x4D], inv = t[0x4E];
                });
                u8* p = P[i].geom;
                float w[3];
                WorldPos(p, w);
                char o[120];
                bool pk;
                if (!OffersHere(i, o, pk)) strcpy_s(o, "nothing");
                Log("scenecheck %s: p%d locked %d times, may move %d, menus off %d, inventory off %d%s, at %.0f %.0f %.0f, offered %s",
                    c > 1 ? a[1] : "-", i, *(int*)(p + 0x5A0), p[0x779], off, inv, InvBusy(i) ? ", BUSY" : "", w[0], w[1], w[2],
                    o);
            }
            continue;
        }
        if (!strcmp(v, "tape")) {  // a camera has him on its tape; whose rank does that lower?
            for (int i = 0; i <= g_n; i++) RankOf(i, 0, true);
            ((int*)0x9B2538)[0xEC / 4] = 1;
            Taped(who);
            for (int i = 0; i <= g_n; i++) RankOf(i, 0, true);
            continue;
        }
        if (!strcmp(v, "roulette")) {
            Roulette(who);
            continue;
        }
        if (!strcmp(v, "moves")) {  // which movements the mission has, for which kind of person, and who walks how
            static u8* all[900];
            const int many = Everybody(all, 900);
            for (int q = 0; q < many && q < 60; q++) {
                u8* m = all[q];
                const int set = (signed char)m[0x480], state = (signed char)m[0x481];
                u8* sets = set >= 0 && set < 15 ? *(u8**)(0x97A6EC + set * 4) : 0;
                u8* h = 0;
                if (sets && state >= 0 && state < *(int*)sets)
                    h = ((u8 * (__fastcall*)(void*, void*, int, int, float))0x517A00)(
                        m, 0, *(unsigned short*)(sets + state * 36 + 0x34), *(int*)(m + 0x5E8), *(float*)(m + 0x5E4));
                const char* c = *(const char**)(m + 0x70);
                Log("moves: '%s': collection '%s', table %p, set %d, state %d: %s", WhoIs(m),
                    c && Readable((void*)c, 4) ? c : "-", *(void**)(m + 0x74), set, state,
                    h && Readable(h, 0x40) ? *(const char**)(h + 0x3C) : "-");
            }
            std::vector<u8*> kind;  // one person of each collection
            for (int q = 0; q < many; q++) {
                bool had = false;
                for (u8* o : kind) had |= *(void**)(o + 0x74) == *(void**)(all[q] + 0x74);
                if (!had) kind.push_back(all[q]);
            }
            auto has = [](u8* m, int e) {
                const int* l = *(int**)(m + 0x78);
                return l && e < l[0] && l[1 + e] != -1;
            };
            for (u8* m : kind) {
                char t[300] = "", hex[80] = "";
                const u8* c = *(u8**)(m + 0x70);
                for (int k = 0; k < 48 && c && Readable((void*)c, 64); k++)
                    sprintf_s(hex + k, 2, "%c", c[k] >= 32 && c[k] < 127 ? c[k] : '.');
                int own = 0;
                const int all_ = *(int*)(m + 0x78) ? **(int**)(m + 0x78) : 0;
                for (int e = 0; e < all_; e++) own += has(m, e);
                for (u8* o : kind) {
                    int lacks = 0;
                    for (int e = 0; e < all_; e++) lacks += has(m, e) && !has(o, e);
                    sprintf_s(t + strlen(t), sizeof t - strlen(t), " %d", lacks);
                }
                Log("kinds: %p '%s' %d of %d, lacking in the others:%s", *(void**)(m + 0x74), hex, own, all_, t);
            }
            u8* am = *(u8**)0x9AB398;
            for (int q = 0, k = am ? *(int*)(am + 4) : 0; q < k; q++) {
                u8* h = ((u8 * (__cdecl*)(int))0x588FA0)(q);
                if (h && Readable(h, 0x40) && Readable(*(void**)(h + 0x3C), 8)) Log("moves: %d %s", q, *(const char**)(h + 0x3C));
            }
            next = now + 200;
            return;
        }
        if (!strcmp(v, "marks")) {  // who is a target for the game, whom the map shows as one, whom the Randomiser has drawn
            static u8* all[900];
            const int many = Everybody(all, 900);
            for (int q = 0; q < many; q++) {
                const Icon* ic = (Icon*)MapIcon(RefOf(all[q]));
                const int role = *(int*)(all[q] + 0x900), kind = ic ? (int)ic->kind : -1;
                const bool drawn = RaChosen(RefOf(all[q]));
                if (drawn || role == 3 || role == 6 || kind == 13 || kind == 18 || kind == 28 || kind == 29)
                    Log("marks: '%s' role %d sign %d%s%s%s%s", WhoIs(all[q]), role, kind, ic && ic->seen ? "" : " hidden",
                        drawn ? " DRAWN" : "", Dead_(all[q]) ? " dead" : "", NotHere(all[q]) ? " not here" : "");
            }
            return;
        }
        if (!strcmp(v, "crowd")) {  // everything the display can show at the top at once: do the parts keep clear of each other?
            u8* osd = *(u8**)(GameData() + 0xA4C);
            if (osd) ((void(__fastcall*)(void*, void*, const char*, int))0x6605E0)(osd, 0, "Test", 1);
            g_exit = { 1, (u32)((2 << g_n) - 4), GetTickCount() };
            next = GetTickCount() + 300;
            return;
        }
        if (!strcmp(v, "mapcount")) {  // the map is open: who belongs on which floor, and how many are drawn on this one
            MapCount();
            next = GetTickCount() + 300;
            return;
        }
        // mapall: the map is open; every floor one after the other: what "mapcount" says, and a picture (shotMs has to be long)
        if (!strcmp(v, "mapall")) {
            static int floor = -1;
            static bool taken;
            MapFloor* fl[24];
            const int floors = g_map ? MapFloors(g_map, fl, 24) : 0;
            if (floor < 0) {
                floor = 0, taken = false;
                Log("mapall: %d floors", floors);
            } else if (taken)
                taken = false, floor++;  // the picture is made in the turn after this one: only now the next floor
            else {
                char t[60] = "";
                if (floor < floors) MapFloorName(fl[floor], t, sizeof t);
                Log("mapall: floor %d '%s' is picture %d", floor, t, g_shotNo);
                MapCount();
                g_lastShot = GetTickCount() - g_shotMs - 1;
                taken = true, at = from, next = GetTickCount() + 150;
                return;
            }
            if (floor < floors) {
                const MapFloor* now = *(MapFloor**)(g_map + 0x2AC);
                if (now->plan != fl[floor]->plan) MapFloorGo(who, 0, floor);
                at = from, next = now ? GetTickCount() + 1100 : 0;
                return;
            }
            floor = -1, next = GetTickCount() + 500;
            return;
        }
        // stairs TEXT N: player 1 is put on up to N places of all things whose name has TEXT; which floor the game says he is on,
        // and
        // ours (report 174)
        if (!strcmp(v, "stairs")) {
            static float to[120][3];
            static int many = -1, k;
            if (many < 0) {
                many = 0;
                const int most = min(120, (int)num(2, 60));
                for (u32 q = 1; q < Entities() && many < most; q++) {
                    u8* b = EntityAt(q);
                    const char* t = b && *(char**)(b + 0x6C) && Readable(*(char**)(b + 0x6C), 4) ? *(char**)(b + 0x6C) : "";
                    char low[80];
                    strncpy_s(low, t, _TRUNCATE), _strlwr_s(low);
                    if (!strstr(low, c > 1 ? a[1] : "stair")) continue;
                    float m[9], w[3];
                    ((GetXf_t)0x4335B0)(b, 0, m, w);
                    for (int s = 0; s < 2200 && many < most; s++) {
                        const float x = w[0] + (s % 10 - 5) * 60, z = w[2] + (s / 10 % 10 - 5) * 60,
                                    y = w[1] - 900 + s / 100 * 80;
                        float h;
                        if (!FloorAt(x, y, z, &h)) continue;
                        bool had = false;
                        for (int j = 0; j < many; j++)
                            had |= fabsf(to[j][1] - h) < 45 && fabsf(to[j][0] - x) + fabsf(to[j][2] - z) < 400;
                        if (!had) to[many][0] = x, to[many][1] = h + 2, to[many++][2] = z;
                    }
                }
                for (int i = 1; i < many; i++)
                    for (int j = i; j > 0 && to[j][1] < to[j - 1][1]; j--)
                        for (int d = 0; d < 3; d++) {
                            const float t = to[j][d];
                            to[j][d] = to[j - 1][d], to[j - 1][d] = t;
                        }
                Log("stairs: %d places", many), k = 0;
            } else if (u8* map = MapObject()) {
                const MapFloor* f = ((MapFloor * (__fastcall*)(void*, void*, void*))0x6651A0)(map, 0, P[1].geom);
                FloorsSeen(map);
                char is[60] = "none", ours[60] = "none";
                MapFloorName(f, is, sizeof is), MapFloorName(g_floorOf[1], ours, sizeof ours);
                float w[3];
                WorldPos(P[1].geom, w);
                u8* room = *(u8**)(P[1].geom + 0x12D0);
                Log("stairs: %.0f %.0f %.0f (put at %.0f) in '%s': game '%s', ours '%s'", w[0], w[1], w[2], to[k][1],
                    room && Readable(room, 8) ? GeomName(room) : "-", f ? is : "NO FLOOR", ours);
                k++;
            }
            if (k < many) {
                MovePlayer(1, to[k]);
                at = from, next = now + 350;
                return;
            }
            many = -1;
            continue;
        }
        if (!strcmp(v, "places")) {  // places 3: drawn anew where everybody starts, as in the third run after this one
            g_ra.number += 13 * (u32)num(1, 1);
            RandomPlaces((int)num(2, 2));
            next = now + 2200;
            return;
        }
        if (!strcmp(v, "guns")) {  // how many hands every gun of this mission needs, by the pattern's own number
            for (int k = 1; k < 37; k++)
                if (u8* t = PlusGun(k) >= 0 ? TemplateOf(k) : 0)
                    Log("play: gun %d '%s': like %d, hands %d, size %d", k, GeomName(t), PlusGun(k), *(int*)(t + 0x4C),
                        *(int*)(t + 0x50));
            for (int k = 1; k < 37; k++) {
                u8 *t = PlusGun(k) >= 0 ? TemplateOf(k) : 0, *am = t ? ArmAmmo(t) : 0;
                if (am)
                    Log("play: gun %d '%s': precision %.2f, range %.0f to %.0f, damage %.0f to %.0f", k, GeomName(t),
                        *(float*)(t + 0xC8), *(float*)(t + 0xCC), *(float*)(t + 0xD0), *(float*)(am + 0x7C),
                        *(float*)(am + 0x80));
            }
            continue;
        }
        if (!strcmp(v, "hands")) {  // what he holds and how: 8 = the trigger is being held; how often his controls are locked
            u8* h = (u8*)InHand(who);
            u32* f = (u32*)(P[who].geom + 0x7CC);
            if (u8* w = (u8*)InHand(who))
                if (IsKind(w, 0x771B64 + 0x38))
                    Log("play: p%d has '%s', way of firing %d: %d in the magazine, %d to follow, last shot %.2f s ago", who,
                        GeomName(w), *(int*)(w + 0xA8), *(int*)(w + 0x94), *(int*)(w + 0x9C),
                        GameSeconds() - *(float*)(w + 0xA4));
            if (u8* w = (u8*)InHand(who))
                if (IsKind(w, 0x771B64 + 0x38)) {  // what the game is told about its pattern while it is his turn
                    const int was = SwitchTo(who);
                    u8* const t = (*(u8 * (__fastcall***)(void*, void*)) w)[0x274 / 4](w, 0);
                    int(__fastcall * * const f)(void*, void*) = *(int(__fastcall***)(void*, void*))t;
                    Log("play: '%s' of p%d needs %d hands (really %d), is of kind %d, through a scope %d", GeomName(w), who,
                        f[0x27C / 4](t, 0), *(int*)(t + 0x4C), f[0x2B4 / 4](t, 0), ThroughScope(who));
                    SwitchTo(was);
                }
            Log("play: trigger of p%d: state %d | %lx %lx %lx %lx %lx %lx %lx %lx %lx %lx", who, State(P[who].geom), f[2], f[3],
                f[4], f[5], f[6], f[7], f[8], f[9], f[10], f[11]);
            Log("play: hands of p%d: '%s' how %d, locked %d times, map of %d", who, h ? GeomName(h) : "-",
                h ? (*(int(__fastcall***)(void*, void*))h)[0x258 / 4](h, 0) : -1, *(int*)(P[who].geom + 0x5A0), g_mapOf);
            continue;
        }
        if (!strcmp(v, "list")) {
            Log("play: objects called '%s'", c > 1 ? a[1] : "");
            Named(c > 1 ? a[1] : "", false, 0, 40);
            continue;
        }
        if (!strcmp(v, "done")) {
            Log("DONE");
            at = s + strlen(s);
            return;
        }
        if (!strcmp(v, "race")) {
            if (g_c.state != C_HUNT || g_c.round < (int)num(1, 1)) {
                at = from;
                next = now + 200;
                return;
            }
            Log("play: round %d", g_c.round);
            next = now + 300;
            return;
        }
        if (!strcmp(v, "hex")) {  // hex E52521: as if typed on the colours page
            for (const char* q = a[1]; c > 1 && *q; q++) SuitTyped(*q);
            next = now + 300;
            return;
        }
        if (!strcmp(v, "colours")) {  // colours 2: the page with the colours of this player, as from the options
            g_ownKey = 1;
            g_naming = 0;  // the pause page may lie under it: only then the mouse moves
            SuitStart((int)num(1, 1));
            next = now + 400;
            return;
        }
        if (!strcmp(v, "press")) {
            static const struct {
                const char* n;
                u32 b;
            } K[] = { { "a", XINPUT_GAMEPAD_A },
                      { "b", XINPUT_GAMEPAD_B },
                      { "x", XINPUT_GAMEPAD_X },
                      { "y", XINPUT_GAMEPAD_Y },
                      { "up", XINPUT_GAMEPAD_DPAD_UP },
                      { "down", XINPUT_GAMEPAD_DPAD_DOWN },
                      { "left", XINPUT_GAMEPAD_DPAD_LEFT },
                      { "right", XINPUT_GAMEPAD_DPAD_RIGHT },
                      { "start", XINPUT_GAMEPAD_START },
                      { "back", XINPUT_GAMEPAD_BACK },
                      { "lt", B_LT },
                      { "rt", B_RT },
                      { "ls", XINPUT_GAMEPAD_LEFT_THUMB },
                      { "rs", XINPUT_GAMEPAD_RIGHT_THUMB },
                      { "sticks", XINPUT_GAMEPAD_LEFT_THUMB | XINPUT_GAMEPAD_RIGHT_THUMB },
                      { "lb", XINPUT_GAMEPAD_LEFT_SHOULDER },
                      { "rb", XINPUT_GAMEPAD_RIGHT_SHOULDER } };

            memset(&g_play, 0, sizeof g_play);
            for (auto& k : K)
                if (c > 1 && !strcmp(k.n, a[1])) g_play.btn = k.b;
            g_play.ly = num(3, 0);
            g_play.who = who;
            g_play.until = now + (DWORD)(num(2, .12f) * 1000);
            next = c > 4 ? now + 50 : g_play.until + 250;
            char w[120];
            bool pk;
            if (!OffersHere(who, w, pk)) strcpy_s(w, "nothing");
            Log("play: p%d presses %s, offered %s", who, c > 1 ? a[1] : "-", w);
            return;
        }
        if (!strcmp(v, "inv") || !strcmp(v, "pick")) {
            memset(&g_play, 0, sizeof g_play);
            g_play.who = c > 3 ? 0 : who;
            g_play.btn = XINPUT_GAMEPAD_X;
            (*v == 'p' ? g_play.type : g_play.steps) = (int)num(1, 0);
            g_play.from = now;
            g_play.until = now + (DWORD)(num(2, 3) * 1000);
            next = g_play.until + 600;
            Log("play: %s the inventory button, %d further", c > 3 ? "everybody holds" : "holds", g_play.steps);
            return;
        }
        static float corner[8];  // where he stands, the way to the wall, his left, the open side (1 left)
        if (!strcmp(v, "lean")) {  // lean -1 2: LB held and the stick to the left for 2 s
            memset(&g_play, 0, sizeof g_play);
            g_play.who = c == 4 ? 0 : who;
            g_play.btn = XINPUT_GAMEPAD_LEFT_SHOULDER | (c > 5 ? B_LT : 0);  // a sixth word: sneaking
            g_play.lx = num(1, 1);
            if (!g_play.lx) g_play.lx = -corner[7];  // to the open side of the corner
            g_play.until = now + (DWORD)(num(2, 2) * 1000);
            next = c > 4 ? now + 2000 : g_play.until + 100;  // "lean -1 6 0 on": the next step comes while he leans
            return;
        }
        if (!strcmp(v, "walk")) {
            memset(&g_play, 0, sizeof g_play);
            g_play.who = c > 6 ? 0 : who;
            g_play.lx = num(2, 0);
            g_play.ly = num(3, 1);
            g_play.rx = num(4, 0);
            g_play.ry = num(5, 0);
            g_play.until = now + (DWORD)(num(1, 1) * 1000);
            next = g_play.until + 100;
            return;
        }
        if (!strcmp(v, "turn") && c > 1) {
            memset(&g_play, 0, sizeof g_play);
            g_play.who = who;
            strcpy_s(face, a[1]);
            g_play.until = now + (DWORD)(num(2, 2) * 1000);
            next = g_play.until;
            return;
        }
        if (!strcmp(v, "hold")) {  // hold 8: that item from his pockets into his hand
            u8* o = (u8*)Carried(who, (int)num(1, (float)g_rouletteLast));
            const int was = SwitchTo(who);
            if (o) (*(void(__fastcall***)(void*, void*, void*, int))P[who].geom)[0x510 / 4](P[who].geom, 0, o, 0);
            SwitchTo(was);
            Log("play: p%d takes %p into his hand", who, o);
            next = now + 1200;
            return;
        }
        if (!strcmp(v, "pills")) {  // what our upgrades do after painkillers or adrenaline
            EnergyDrink(who);
            next = now + 100;
            return;
        }
        if (!strcmp(v, "lay")) {  // as if he pulled the trigger looking at the ground
            u8* bomb = (u8*)InHand(who);
            const int was = SwitchTo(who);
            if (bomb && TypeOf(bomb) == 8) hPlaceMine(P[who].geom, 0, bomb);
            SwitchTo(was);
            Log("play: p%d lays %p", who, bomb);
            next = now + 1500;
            return;
        }
        if (!strcmp(v, "mine")) {  // mine KIND: chooses it (0 to 5) and says what he aims at and which mines lie there
            u8* h = P[who].geom;
            if (c > 1) g_mineKind[who] = max(0, min(MINE_N - 1, (int)num(1, 0)));
            const float* q = ((float*(__fastcall*)(void*, void*))0x65A870)(*(u8**)(h + 0x814), 0);
            Log("play: p%d has '%s' chosen (%s), a mine in his hand: %s, aims at a surface %.2f %.2f %.2f, %u lie there", who,
                MINE_NAME[MineKind(who)], MINE_NAME[g_mineKind[who]], MineInHand(who) ? "yes" : "no", q[0], q[1], q[2],
                *(u32*)(h + 0x12B8));
            for (u32 k = 0; k < min(*(u32*)(h + 0x12B8), 3u); k++) BombOf(*(u8**)(h + 0x12BC + 4 * k));
            for (auto& b : g_bomb)
                if (b.bomb) {
                    float w[3];
                    WorldPos(b.bomb, w);
                    u8* by = (u8*)ItemOwner(b.bomb);
                    Log("play: a bomb of player %d at %.0f %.0f %.0f, held by %p%s", b.who, w[0], w[1], w[2], by,
                        by && *(u32*)by == 0x795334 ? " (a person)" : "");
                }
            next = now + 100;
            return;
        }
        if (!strcmp(v, "body") || !strcmp(v, "like47")) {  // bodies swapped (issue 114)
            u8 *g = Named(c > 1 ? a[1] : "", true, 0), *me = P[who].geom, *to = v[0] == 'b' ? me : g,
               *from = v[0] == 'b' ? g : me;
            if (g) {
                Log("play: '%s' (figure %x, variant %d) gets the body of '%s' (figure %x, variant %d)", WhoIs(to),
                    *(u32*)(*(u8**)(to + 4) + 0x68), *(int*)(to + 0x4C), WhoIs(from), *(u32*)(*(u8**)(from + 4) + 0x68),
                    *(int*)(from + 0x4C));
                const int variant = *(int*)(from + 0x4C);
                ((void(__fastcall*)(void*, void*, u32))(*(void***)to)[0x28C / 4])(to, 0, *(u32*)(*(u8**)(from + 4) + 0x68));
                ((void(__fastcall*)(void*, void*, int))(*(void***)to)[0x2C4 / 4])(to, 0, 1);
                *(int*)(to + 0x4C) = variant;
                u8* draw = ((u8 * (__cdecl*)())0x4682D0)();
                ((void(__fastcall*)(void*, void*, void*, int))(*(void***)draw)[0x68 / 4])(draw, 0, *(void**)(to + 4), 1);
            } else
                Log("play: nobody has that name");
            next = now + 300;
            return;
        }
        if (!strcmp(v, "splat")) {
            u8* g = Named(c > 1 ? a[1] : "", true, 0);
            float p[3];
            WorldPos(P[who].geom, p);
            p[1] += num(2, 120);
            if (g)
                for (int k = 0; k < 12; k++) {
                    float d[3] = { cosf(k * .5236f), 0, sinf(k * .5236f) };
                    ((void(__fastcall*)(void*, void*, float*, float*, u32))0x63C6D0)(g, 0, p, d, 7);
                }
            Log("play: splashes all round player %d%s", who, g ? "" : ": nobody has that name");
            next = now + 300;
            return;
        }
        // a message of the game by its name
        if (!strcmp(v, "tell")) {
            u8* g = Named(c > 1 ? a[1] : "", true, 0);
            if (!g) g = Named(c > 1 ? a[1] : "", false, 0);
            // the level's own, whatever its name
            if (c > 1 && !strcmp(a[1], "level")) g = *(u8**)(*(u8**)(GameData() + 0xA48) + 0x24);
            void* sys = Engine();
            if (g && c > 2) {
                u32 m = (*(u32(__fastcall***)(void*, void*, const char*, int, const char*, int))sys)[0x78 / 4](
                            sys, 0, _strdup(a[2]), 0, "", 0) &
                        0xFFFF;
                (*(int(__fastcall***)(void*, void*, u32, void*, void*))g)[0x120 / 4](g, 0, m, 0, 0);
                Log("play: '%s' is told %s (%lx)", GeomName(g), a[2], m);
            } else
                Log("play: tell: nothing called that");
            next = now + 300;
            return;
        }
        if (!strcmp(v, "place")) {  // the room of player 1 becomes this place of the mission's music
            u8* b = *(u8**)(P[1].geom + 4);
            u8* room = ((u8 * (__fastcall*)(void*, void*))0x432900)(b, 0);
            const bool ok = room && room != RootGroup();
            if (ok) *(u32*)(room + 0x10C) = (u32)num(1, 1);
            Log("play: music place %d: %d", (int)num(1, 1), ok);
            continue;
        }
        // guards look like civilians of this level (guide: CopyGeometryFrom, as for a change of clothes)
        if (!strcmp(v, "bodies")) {  // what people are made of: figure, variant, clothes and the numbers around +B20
            static u8* all[900];
            const int n = Everybody(all, 900);
            for (int k = 0; k < n; k++) {
                u8* g = all[k];
                char t[200] = "";
                for (int q = 0xB20; q < 0xB60; q += 4) sprintf_s(t + strlen(t), sizeof t - strlen(t), " %x", *(int*)(g + q));
                u8* const gun = GeomOf(*(u32*)(g + 0x908));
                if (gun)
                    Log("play: '%s' has '%s'%s, state %d, %s", WhoIs(g), GeomName(gun),
                        GeomOf(*(u32*)(gun + 0x5C)) == gun ? " WITHOUT A MODEL" : "", *(int*)(gun + 0x4C),
                        ((u8 * (__fastcall*)(void*, void*))(*(void***)g)[0x4C4 / 4])(g, 0) == gun ? "in the hand" : "put away");
                u8* c = GeomOf(*(u32*)(g + 0x904));
                Log("play: '%s' role %d figure %x variant %d clothes '%s' |%s", WhoIs(g), *(int*)(g + 0x900),
                    *(u32*)(*(u8**)(g + 4) + 0x68), *(int*)(g + 0x4C), c ? GeomName(c) : "-", t);
            }
            continue;
        }
        if (!strcmp(v, "near") && c == 1) {  // near, without a name: 4 m from the civilian who has most others around him
            u8 *is = 0, *near_[40];
            int best = -1;
            for (auto& g : g_guard) {
                if (!g.geom || !g.civil || !Human(g.geom) || NotHere(g.geom)) continue;
                const int many = PeopleNear(g.geom, 1200, near_, 40);
                if (many > best) best = many, is = g.geom;
            }
            if (is) {
                float to[3];
                WorldPos(is, to);
                to[0] += 400, to[1] += 5;
                MovePlayer(who, to);
            }
            Log("play: p%d goes to '%s', %d people around", who, is ? GeomName(is) : "-", best);
            next = now + 500;
            return;
        }
        if (!strcmp(v, "near")) {  // near NAME: he is put 2 m in front of this person and looks at him
            float w[3];
            if (u8* g = Named(a[1], true, w)) {
                float p[3] = { w[0], w[1] + 2, w[2] + 200 };
                MovePlayer(who, p);
                Log("play: p%d in front of '%s'", who, WhoIs(g));
            }
            next = now + 300;
            return;
        }
        if (!strcmp(v, "faces")) {
            static u8 *all[900], *from[900];
            const int n = Everybody(all, 900);
            int m = 0, done = 0;
            for (int k = 0; k < n; k++)
                if (!Keen(all[k]) && *(int*)(all[k] + 0x900) != 4 && !Dead_(all[k]) && !NotHere(all[k])) from[m++] = all[k];
            for (int k = 0; k < n && m; k++) {
                u8* g = all[k];
                const int role = *(int*)(g + 0x900);
                if (!Keen(g) || Dead_(g)) continue;
                u8* f = from[MineRand() % m];
                if (done < 12) Log("play: '%s' (role %d) looks like '%s'", WhoIs(g), role, WhoIs(f));
                ((void(__fastcall*)(void*, void*, void*))(*(void***)g)[0x290 / 4])(g, 0, f);
                *(int*)(g + 0x4C) = *(int*)(f + 0x4C);
                u8* draw = ((u8 * (__cdecl*)())0x4682D0)();
                ((void(__fastcall*)(void*, void*, void*, int))(*(void***)draw)[0x68 / 4])(draw, 0, *(void**)(g + 4), 1);
                done++;
            }
            Log("play: %d of %d people look like one of %d", done, n, m);
            continue;
        }
        if (!strcmp(v, "event")) {
            bool ok = g_music && ((u8 * (__fastcall*)(u8*, void*, int, int, int, float, float, float))0x6CC400)(
                                     g_music, 0, 2, (int)num(1, 1), 0, 0, 1, 0);
            Log("play: music %d as an event: %d", (int)num(1, 1), ok);
            continue;
        }
        if (!strcmp(v, "stain")) {
            u8* g = Named(c > 1 ? a[1] : "", true, 0);
            if (g) ((char(__fastcall*)(void*, void*))0x63BBC0)(g, 0);
            Log("play: a puddle under '%s'%s", c > 1 ? a[1] : "",
                !g                      ? ": nobody has that name"
                : *(int*)0x9AFD40 == -1 ? ": this level has no blood"
                                        : "");
            next = now + 200;
            return;
        }
        if (!strcmp(v, "to")) {
            float to[3];
            WorldPos(P[max(1, min(g_n, (int)num(1, 1)))].geom, to);
            to[0] += num(2, 70);
            to[2] += num(3, 0);
            MovePlayer(who, to);
            next = now + 300;
            return;
        }
        if (!strcmp(v, "rand")) {  // rand kill: he kills the next target of the randomiser; rand exit: he is put at a way out
            strcmp(a[1], "kill") ? RandTestExit(who) : RandTestKill(who);
            next = now + 500;
            return;
        }
        if (!strcmp(v, "goto")) {
            float to[3] = { num(1, 0), num(2, 0), num(3, 0) };
            MovePlayer(who, to);
            next = now + 300;
            return;
        }
        if (!strcmp(v, "wall")) {  // the nearest wall within 15 m: he stands that far from it and looks at it
            float at[3], hit[3], to[3], m[9], x[3], h, least = 1e9f, bx = 0, bz = 0;
            WorldPos(P[who].geom, at);
            at[1] += 120;
            for (int k = 0; k < 24; k++) {
                const float dx = cosf(k * 0.2618f), dz = sinf(k * 0.2618f);
                if (!Blocked(at, dx * 1500, 0, dz * 1500, 0x40, hit)) continue;
                const float l = sqrtf((hit[0] - at[0]) * (hit[0] - at[0]) + (hit[2] - at[2]) * (hit[2] - at[2]));
                bool taken = false;  // somebody stands there
                for (int j = 1; j <= g_n; j++) {
                    float o[3];
                    WorldPos(P[j].geom, o);
                    taken |= j != who && fabsf(o[0] - hit[0] + dx * num(1, 60)) + fabsf(o[2] - hit[2] + dz * num(1, 60)) < 160;
                }
                if (l < least && !taken)
                    memcpy(wallAt, hit, 12), least = l, bx = -dx, bz = -dz, to[0] = hit[0] - dx * num(1, 60), to[1] = at[1] - 118,
                                             to[2] = hit[2] - dz * num(1, 60);
            }
            if (least < 1e9f) {
                GetXf(P[who].geom, m, x);
                const float turn = atan2f(m[2], m[0]) - atan2f(bz, bx), co = cosf(turn), si = sinf(turn);
                for (int k = 0; k < 9; k += 3) {
                    const float mx = m[k], mz = m[k + 2];
                    m[k] = mx * co + mz * si, m[k + 2] = -mx * si + mz * co;
                }
                if (FloorAt(to[0], to[1], to[2], &h)) to[1] = h + 2;
                FaceLike(who, m);
                MovePlayer(who, to);
            }
            Log("play: p%d stands at a wall: it was %.0f away, he looks %.2f %.2f", who, least, -bx, -bz);
            next = now + 700;
            return;
        }
        if (!strcmp(v, "home")) {
            MovePlayer(who, home[who]);
            next = now + 300;
            return;
        }
        if (!strcmp(v, "move")) {
            float to[3];
            WorldPos(P[who].geom, to);
            for (int k = 0; k < 3; k++) to[k] += num(k + 1, 0);
            MovePlayer(who, to);
            next = now + 300;
            return;
        }
        if (!strcmp(v, "corner")) {
            // the end of a wall somewhere near somebody of the level: he stands 60 before the wall and 20 beside its end
            static u8* all[600];
            const int n = Everybody(all, 600);
            float hit[3], h;
            int side = 0, tried = 0;
            for (int b = 0; b < n && !side; b++) {
                if (IndexOf(all[b]) || NotHere(all[b])) continue;
                float mid[3];
                WorldPos(all[b], mid);
                mid[1] += 150;
                for (int a_ = 0; a_ < 12 && !side; a_++) {
                    const float f[2] = { cosf(a_ * .5236f), sinf(a_ * .5236f) }, l[2] = { -f[1], f[0] };
                    if (!Blocked(mid, f[0] * 300, 0, f[1] * 300, 0x40, hit)) continue;
                    tried++;
                    // 60 before the wall, every 8 along it: upright (160 high) nobody 300 ahead is seen, bent to one side (40
                    // over, 130 high) he is, bent to the other he is not. Steady: the same 6 further on either side
                    const float at[3] = { hit[0] - f[0] * 60, mid[1], hit[2] - f[1] * 60 };
                    for (int k = -60; k < 60 && !side; k++) {
                        float to[3] = { at[0] + l[0] * k * 8, at[1] - 148, at[2] + l[1] * k * 8 };
                        if (Blocked(at, to[0] - at[0], 0, to[2] - at[2], 0x40, hit)) continue;
                        if (!FloorAt(to[0], to[1], to[2], &h) || fabsf(h - to[1]) > 60) continue;
                        auto seen = [&](float over, float high) {
                            float p[3] = { to[0] + l[0] * over, h + high, to[2] + l[1] * over };
                            return !Blocked(p, f[0] * 300 - l[0] * over, 0, f[1] * 300 - l[1] * over, 0x20, hit);
                        };
                        if (seen(0, 160) || seen(-6, 160) || seen(6, 160)) continue;
                        const bool a = seen(40, 130) && seen(34, 130) && seen(46, 130);
                        const bool b_ = seen(-40, 130) && seen(-34, 130) && seen(-46, 130);
                        if (a == b_ || seen(a ? -40.0f : 40.0f, 130)) continue;
                        bool alone = true;
                        for (int q = 0; q < n && alone; q++) {
                            float o[3];
                            if (IndexOf(all[q])) continue;
                            WorldPos(all[q], o);
                            alone = fabsf(o[1] - h) > 200 || fabsf(o[0] - to[0]) + fabsf(o[2] - to[2]) > 450;
                        }
                        if (!alone) continue;
                        side = a ? 1 : -1;
                        to[1] = h + 2;
                        MovePlayer(who, to);
                        const float c[8] = { to[0], to[1], to[2], f[0], f[1], l[0], l[1], a ? 1.0f : -1.0f };
                        memcpy(corner, c, sizeof corner);
                        wallAt[0] = to[0] + f[0] * 200, wallAt[1] = to[1] + 150, wallAt[2] = to[2] + f[1] * 200;
                        Log("play: p%d stands at a corner near '%s', it ends to the %s", who, GeomName(all[b]),
                            a ? "left" : "right");
                    }
                }
            }
            if (!side) Log("play: no corner found, %d walls", tried);
            next = now + 700;
            return;
        }
        if (!strcmp(v, "past")) {
            // the point of him a guard's sight goes to (guide: GetVisionPos, table entry 0x3F0): is the way from there to
            // somebody that far beyond the corner free?
            float see[3], hit[3];
            u8* t = P[who].geom;
            (*(void(__fastcall***)(void*, void*, float*))t)[0x3F0 / 4](t, 0, see);
            const float* c = corner;
            const float d = num(1, 300), a_ = see[0] - c[0], b_ = see[2] - c[2];
            const float to[3] = { c[0] + c[3] * d - see[0], 0, c[2] + c[4] * d - see[2] };
            const bool shut = Blocked(see, to[0], to[1], to[2], 0x20, hit);
            Log("play: p%d bent %.2f to the %s; what guards look at: %.0f to his left, %.0f high; the way to somebody %.0f ahead is %s",
                who, g_lean[who].u, g_lean[who].side < 0 ? "left" : "right", a_ * c[5] + b_ * c[6], see[1] - c[1], d,
                shut ? "BLOCKED" : "FREE");
            continue;
        }
        // everybody's rank and what it is made of
        if (!strcmp(v, "ranks")) {
            for (int i = 0; i <= g_n; i++) RankOf(i, 0, true);
            for (int i = 1; i <= g_n; i++) Log("play: p%d has used %d sleeping syringes", i, Drugged(i));
            continue;
        }
        // his own weapons: the parts of the model that are to be seen (guide: ZHM3ItemWeaponCustom::ApplyUpgrades)
        if (!strcmp(v, "give")) {
            int was = SwitchTo(who);
            void* inv = InventoryOf(who);
            if (inv) ((void(__fastcall*)(void*, void*, const char*))0x5C4830)(inv, 0, ItemName((int)num(1, 12)));
            Log("play: p%d gets %s: %s", who, ItemName((int)num(1, 12)), Carried(who, (int)num(1, 12)) ? "has it" : "not here");
            if (c > 2)
                if (void* o = ((void*(__fastcall*)(void*, void*, int))0x6177A0)(P[who].geom + 0xB40, 0, (int)num(1, 12)))
                    ((void(__fastcall*)(void*, void*, int))(*(void***)o)[0x2F4 / 4])(o, 0, (int)num(2, 0));
            if (u8* o = (u8*)Carried(who, (int)num(1, 12))) {
                u8* m = (*(u8 * (__fastcall***)(void*, void*)) o)[0x274 / 4](o, 0);
                if (m && *(u32*)m == 0x79930C) ((void(__fastcall*)(void*, void*, bool))0x64FEA0)(o, 0, false);
            }
            u8* menu = *(u8**)(Gui() + 0x5C);
            if (menu && Carried(who, (int)num(1, 12))) *(int*)(menu + 0x194) = (int)num(1, 12);
            SwitchTo(was);
            next = now + 300;
            return;
        }
        // what he carries: number, kind of weapon, and whether M12 takes it for a remote bomb (0x6C7D70)
        if (!strcmp(v, "tmpl")) {
            u8 *x = TemplateOf((int)num(1, 48)), *y = TemplateOf((int)num(2, 318));
            Log("play: patterns %d %p and %d %p", (int)num(1, 48), x, (int)num(2, 318), y);
            for (u8* t : { x, y }) {
                if (!t) continue;
                u8* o = ((u8 * (__cdecl*)(u8*, const char*))0x64B010)(t, "Ground*");
                float m[12] = {}, h[12] = {};
                if (o) GetXf(o, m);
                GetXf(t, h);
                Log("play: %p kind by %lx, ground %p at %.2f %.2f %.2f in %.2f %.2f %.2f", t, (*(u32**)t)[0x298 / 4], o, m[9],
                    m[10], m[11], h[9], h[10], h[11]);
                Log("play:   turned %.2f %.2f %.2f, %.2f %.2f %.2f, %.2f %.2f %.2f", m[0], m[1], m[2], m[3], m[4], m[5], m[6],
                    m[7], m[8]);
            }
            for (u32 k = 0; x && y && k < 0x1C0; k += 4)
                if (Readable(x + k, 4) && Readable(y + k, 4) && *(u32*)(x + k) != *(u32*)(y + k))
                    Log("play:   +%lx: %lx (%.2f) / %lx (%.2f)", k, *(u32*)(x + k), *(float*)(x + k), *(u32*)(y + k),
                        *(float*)(y + k));
            next = now + 300;
            return;
        }
        if (!strcmp(v, "make")) {
            u8** const at = (u8**)0x8C2E08;
            const u32 file = *(u32*)0x8EAE0C, was = *(u32*)0x8EAE10;
            u8* t = TemplateOf((int)num(1, 316));
            float x[12];
            GetXf(P[who].geom, x);
            const float p[3] = { x[9] + 60, x[10] + 10, x[11] };
            u8* k = t ? MakeThing(t, p) : 0;
            Log("play: made %d: %p from %p, pieces of the file %lu, made before %lu, now %lu", (int)num(1, 316), k, t, file, was,
                *(u32*)0x8EAE10);
            for (u32 q = was; q < *(u32*)0x8EAE10 && q < was + 40; q++)
                if (u32* o = (u32*)at[q])
                    Log("play:   new piece %lu: %lx %lx %lx %lx %lx %lx %lx", q, o[0], o[1], o[2], o[3], o[4], o[5], o[6]);
            for (u8* g : { t, k }) {
                if (!g) continue;
                u8* base = *(u8**)(g + 4);
                char row[400] = "";
                for (u32 q = 0; q < 26 && Readable(base + q * 4, 4); q++) {
                    const u32 w = ((u32*)base)[q];
                    const bool piece = w && w < 0xA000 && at[w] && Readable(at[w], 4) && *(u32*)at[w] == 0x00070100;
                    sprintf_s(row + strlen(row), sizeof row - strlen(row), " %lx%s", w, piece ? "!" : "");
                }
                Log("play:   %s:%s", g == t ? "pattern" : "thing", row);
            }
            next = now + 300;
            return;
        }
        if (!strcmp(v, "freecam")) {
            static struct {
                static bool __fastcall Key(void*, void*) {
                    const bool k = Wanted();
                    Wanted() = false;
                    return k;
                }

                static bool& Wanted() {
                    static bool w;
                    return w;
                }
            } cam;

            static const bool in = PatchCall(0x5923DC, 0x44B020, (void*)&cam.Key);
            cam.Wanted() = true;
            Log("play: free camera's key %s", in ? "pressed" : "not found");
            next = now + 500;
            return;
        }
        if (!strcmp(v, "devmenu")) {
            u8* o = (u8*)Osd();
            u8* m = o ? *(u8**)(o + 0x1AC) : 0;
            const int key = c > 1 ? atoi(a[1]) : 0;
            if (m && key < 2) {  // the menu's own message: 0x65B940
                const unsigned short msg = *(unsigned short*)(m + 0x54);
                ((u32(__fastcall*)(void*, void*, u32, int))0x65B940)(m, 0, msg, key);
                o[0x18] = (u8)key;
            } else if (m)
                ((void(__fastcall*)(void*, void*, u32))0x65B660)(m, 0, key);
            Log("play: devmenu %d: %p entry %d, god %d invisible %d clip %d vision %d osd %d", key, m, m ? *(int*)(m + 0x50) : -1,
                *(int*)0x99B344, *(int*)0x99B840, *(int*)0x99A928, *(int*)0x99B848, *(int*)0x8031D0);
            next = now + 500;
            return;
        }
        if (!strcmp(v, "kinds")) {
            for (int type = 1; type < 61; type++) {  // beyond that they are not weapons
                u8* o = (u8*)Carried(who, type);
                if (!o) continue;
                u8* t = (*(u8 * (__fastcall***)(void*, void*)) o)[0x2E4 / 4](o, 0);
                Log("play: p%d carries %s (%d), kind %d, a remote bomb for M12: %d", who, ItemName(type), type,
                    t ? (*(int(__fastcall***)(void*, void*))t)[0x2B4 / 4](t, 0) : -1,
                    ((bool(__fastcall*)(void*, void*, u32))0x6C7D70)(0, 0, RefOf(o)));
            }
            return;
        }
        if (!strcmp(v, "steps")) {  // steps HEX: every weapon from missions this player carries gets them, as from the loadout
            u64 steps = 0;
            sscanf_s(c > 1 ? a[1] : "ffff", "%llx", &steps);
            g_armsOn = true, PlusLoad();
            Pack& p = g_pack[who];
            for (int type = 10; type < 37; type++) {
                u8* w = PlusGun(type) >= 0 ? (u8*)Carried(who, type) : 0;
                if (!w || p.n >= 40) continue;
                int at = 0;  // again with others: those from now on
                while (at < p.n && p.it[at].type != type) at++;
                p.it[at] = { type, true, 0, steps };
                p.n = max(p.n, at + 1);
                ArmPlain(w, who);
            }
            for (int type : LOAD_OWN) {  // and 47's own
                u8* const w = (u8*)Carried(who, type);
                u8* const t = w ? (*(u8 * (__fastcall***)(void*, void*)) w)[0x274 / 4](w, 0) : 0;
                if (!t || *(u32*)t != 0x79930C || p.n >= 40) continue;
                int at = 0;
                while (at < p.n && p.it[at].type != type) at++;
                p.it[at] = { type, true, 0, steps };
                p.n = max(p.n, at + 1);
                ArmFit(w, t, true, who);
            }
            continue;
        }
        if (!strcmp(v, "mouse")) {  // mouse 900 400: the hand moves the pointer there (needs mousetest=1)
            g_mouseTest.on = true, g_mouseTest.to[0] = num(1, 0), g_mouseTest.to[1] = num(2, 0);
            continue;
        }
        if (!strcmp(v, "click")) {  // the left button goes down; "click 0": and up again
            g_mouseTest.down = num(1, 1) != 0;
            continue;
        }
        if (!strcmp(v, "wheel")) {  // wheel 2: two notches up, wheel -2: down
            g_wheel += (int)num(1, 1);
            continue;
        }
        if (!strcmp(v, "mapkey")) {  // mapkey 16: the right button goes down on our map (bots.h: g_mouseTest), mapkey 0: up again
            g_mouseTest.keys = (u32)num(1, 0);
            continue;
        }
        if (!strcmp(v, "anim")) {  // anim Lean_Out_Left: he goes through this movement (guide: GetAnim, StartActionPlayAnim)
            u8* t = P[who].geom;
            const char* w = c > 1 ? a[1] : "";
            void* h = ((void*(__fastcall*)(void*, void*, const char*))0x519040)(t, 0, w);
            // by its own name (guide: Header::RefToPtr, m_Name)
            for (int i = 1; !h && i < 6000; i++) {
                u8* q = ((u8 * (__cdecl*)(int))0x588FA0)(i);
                if (!q || !Readable(q, 0x40)) break;
                const char* m = *(const char**)(q + 0x3C);
                if (Readable((void*)m, 8) && strstr(m, w)) h = q, Log("play: movement %d is '%s'", i, m);
            }
            Log("play: p%d movement '%s': %p", who, w, h);
            if (h && Readable(h, 48)) {
                char l[200];
                int k = 0;
                for (int i = 0; i < 12; i++) k += sprintf_s(l + k, sizeof l - k, " %08lX", ((u32*)h)[i]);
                Log("play: %s", l);
                AsPlayer(who, [&] { ((void(__fastcall*)(void*, void*, void*, int))0x5EDEC0)(t, 0, h, 0); });
            }
            continue;
        }
        if (!strcmp(v, "peep")) {  // peep 4: his camera as at a keyhole, 5: as in a wardrobe (ZHM3Camera::PushCameraMode)
            const int mode = (int)num(1, 4);
            AsPlayer(who, [&] { ((void(__fastcall*)(void*, void*, int))0x5E0660)(*(void**)(P[who].geom + 0xB50), 0, mode); });
            continue;
        }
        if (!strcmp(v, "picks")) {  // picks 1: the game's own mark for whoever picks a lock, 0: gone
            P[who].geom[0x1038] = (u8)num(1, 1);
            Log("play: p%d picks a lock: %d", who, P[who].geom[0x1038]);
            continue;
        }
        if (!strcmp(v, "arms")) {
            ArmsSay();
            continue;
        }
        if (!strcmp(v, "fight")) {
            static DWORD end;
            static LONG in = -1;
            static int turn;
            if (in != g_changes) {
                in = g_changes;
                g_fight = g_changes;
                g_huntNew = true;
                memset(g_hunt, 0, sizeof g_hunt);
                end = now + (DWORD)(num(1, 30) * 1000);
                Log("play: everybody fights");
            }
            static DWORD filled;
            if (now - filled > 3000) {
                filled = now;
                for (int i = 1; i <= g_n; i++)
                    for (int t : { 4, 12, 33, 27, 11, 10, 24, 25, 26, 34, 35, 36, 19, 13, 2 })
                        if (void* o = Carried(i, t))
                            AsPlayer(i, [&] { ((void(__fastcall*)(void*, void*, int))(*(void***)o)[0x2F4 / 4])(o, 0, 30); });
            }
            int down = 0, shots = 0, dead = 0;
            for (int i = 1; i <= g_n; i++) {
                shots += g_hunt[i].shots;
                if (Health(P[i].geom) <= 0) down = i;
            }
            if (!down && (int)(now - end) < 0) {
                at = from;
                next = now + 100;
                return;
            }
            static u8* all[600];
            int n = People(all, 600);
            for (int k = 0; k < n; k++) dead += Dead_(all[k]);
            who = down ? down : turn++ % g_n + 1;
            char h[80] = "";
            for (int i = 1; i <= g_n; i++) sprintf_s(h + strlen(h), sizeof h - strlen(h), " %.0f", Health(P[i].geom));
            Log("play: fight: %s, player %d is next; health%s, %d of %d people dead", down ? "somebody is down" : "time is over",
                who, h, dead, n);
            in = -1;
            continue;
        }
        if (!strcmp(v, "laser")) {
            u8* o = (u8*)Carried(who, (int)num(1, 4));
            u8* m = o ? (*(u8 * (__fastcall***)(void*, void*)) o)[0x274 / 4](o, 0) : 0;
            bool ok = m && *(u32*)m == 0x79930C;
            if (ok) m[0x1BC] |= 2;
            Log("play: a laser on player %d's weapon %d: %s", who, (int)num(1, 4), ok ? "yes" : "no");
            continue;
        }
        if (!strcmp(v, "film")) {
            int k = (int)num(1, 1);
            Log("play: p%d sets off cut scene %d of %d: %s", who, k, g_filmN,
                FilmStart(k, c > 2 ? 0 : who) ? c > 2 ? "yes, for everybody" : "yes" : "no");
            continue;
        }
        // balcony 1 30 0: he stands 30 behind the take-off point (+0x6C, +0x78: one on each side) of the second balcony jump,
        // looking across; 1 at the end: from the other side
        if (!strcmp(v, "balcony")) {
            u8* g = 0;
            int found = 0;
            for (int k = 0; k < 600; k++) {
                char q[60];
                sprintf_s(q, "*MovementGuide#%d", k);
                u8* o = Named(q, false, 0);
                if (!o) break;
                if (*(int*)(o + 0x88) == 8 && found++ == (int)num(1, 0)) g = o;
            }
            if (!g) {
                Log("play: no such balcony (%d)", found);
                continue;
            }
            float *A = (float*)(g + (num(3, 0) ? 0x78 : 0x6C)), *B = (float*)(g + (num(3, 0) ? 0x6C : 0x78)), x = A[0] - B[0],
                  z = A[2] - B[2], l = max(1.0f, sqrtf(x * x + z * z)), d = num(2, 30), h;
            float m[9] = { x / l, 0, z / l, 0, 1, 0, -z / l, 0, x / l }, to[3] = { A[0] + m[0] * d, A[1] + 2, A[2] + m[2] * d };
            bool fl = false;
            for (float up = 40; up > -260 && !fl; up -= 40)
                if (FloorAt(to[0], A[1] + up, to[2], &h)) to[1] = h + 2, fl = true;
            FaceLike(who, m);
            MovePlayer(who, to);
            Log("play: p%d stands at the balcony %.0f %.0f %.0f (floor %d), take-off %.0f %.0f %.0f, other side %.0f %.0f %.0f",
                who, to[0], to[1], to[2], fl, A[0], A[1], A[2], B[0], B[1], B[2]);
            next = now + 900;
            return;
        }
        if (!strcmp(v, "guides")) {
            static const char* const KIND[] = { "climb wall", "ledge",  "climb box", "pass obstacle", "window",
                                                "scale wall", "ladder", "pipe",      "jump balcony" };
            int n[9] = {};
            for (int k = 0; k < 600; k++) {
                char q[60];
                sprintf_s(q, "*MovementGuide#%d", k);
                u8* o = Named(q, false, 0);
                if (!o) break;
                u32 t2 = *(u32*)(o + 0x88);
                if (t2 < 9) n[t2]++;
            }
            for (int k = 0; k < 9; k++) Log("play guides: %d %s: %d", k, KIND[k], n[k]);
            continue;
        }
        // guide: ZHM3HitmanMovementGuide; PC +0x88 kind (7 pipe), +0x6C foot, +0x78 top, +0x10 the direction away from the wall
        if (!strcmp(v, "pipe")) {
            u8* g = 0;
            int found = 0;
            for (int k = 0; k < 400; k++) {
                char q[60];
                sprintf_s(q, "*MovementGuide#%d", k);
                u8* o = Named(q, false, 0);
                if (!o) {
                    if (!k) Log("play: no guides here");
                    break;
                }
                if (*(int*)(o + 0x88) != (int)num(3, 7)) continue;
                if (found < 12)
                    Log("  pipe %d '%s': foot %.0f %.0f %.0f, top %.0f", found, GeomName(o), *(float*)(o + 0x6C),
                        *(float*)(o + 0x70), *(float*)(o + 0x74), *(float*)(o + 0x7C));
                if (found++ == (int)num(1, 0)) g = o;
            }
            Log("play: %d pipes", found);
            if (!g) continue;
            float *f = (float*)(g + 0x6C), *x = (float*)(g + 0x10), l = sqrtf(x[0] * x[0] + x[2] * x[2]), d = num(2, 75), h,
                  m[9] = { x[0] / l, 0, x[2] / l, 0, 1, 0, -x[2] / l, 0, x[0] / l },
                  to[3] = { f[0] + m[0] * d, f[1] + 2, f[2] + m[2] * d };
            if (FloorAt(to[0], to[1], to[2], &h)) to[1] = h + 2;
            FaceLike(who, m);
            MovePlayer(who, to);
            Log("play: p%d stands at the pipe: %.0f %.0f %.0f", who, to[0], to[1], to[2]);
            next = now + 600;
            return;
        }
        if (!strcmp(v, "bodyno")) {  // bodyno 3: the fourth of all different bodies of the people here (issues 130 and 136)
            static u8* all[900];
            const int n = Everybody(all, 900);
            std::vector<u64> seen;
            for (int k = 0; k < n; k++) {
                const u32 figure = RaFigure(all[k]);
                const int variant = *(int*)(all[k] + 0x4C);
                const u64 key = ((u64)figure << 32) | (u32)variant;
                bool old = !figure;
                for (u64 s : seen) old |= s == key;
                if (old) continue;
                seen.push_back(key);
                if ((int)seen.size() - 1 != atoi(a[1])) continue;
                g_like[who] = { figure, variant };  // his tie goes, as with the Randomiser
                RaBodyTo(P[who].geom, figure, variant);
                Log("play: p%d has body %s of '%s' (figure %x, variant %d)", who, a[1], WhoIs(all[k]), figure, variant);
                next = now + 300;
                return;
            }
            Log("play: no body %s, there are %d", a[1], (int)seen.size());
            next = now + 100;
            return;
        }
        if (!strcmp(v, "limp") && c > 1 && !strcmp(a[1], "near")) {
            u8* near_[16];  // limp near X Z N: the nearest N
            const float up[3] = { c > 2 ? (float)atof(a[2]) : 150, 350, c > 3 ? (float)atof(a[3]) : 0 };
            const int n = PeopleNear((u8*)P[who].geom, 6000, near_, c > 4 ? min(16, max(1, atoi(a[4]))) : 1);
            for (int k = 0; k < n && c > 5; k++) {  // limp near X Z N dead: they die instead
                Hurt(near_[k], who);
                float w[3], d[3] = { 0, 0, 1 };
                WorldPos(near_[k], w);
                About by(who);
                (*(void(__fastcall***)(void*, void*, float*, float*, float, u32))near_[k])[0x5F4 / 4](near_[k], 0, w, d, 0.1f,
                                                                                                      P[who].ref);
            }
            for (int k = 0; k < n; k++)
                Log("play: %p '%s' %s", near_[k], GeomName(near_[k]), LimpThrow(who, near_[k], up) ? "falls" : "does not fall");
            continue;
        }
        if (!strcmp(v, "rage") && c > 1 && !strcmp(a[1], "near")) {  // the nearest person, no rat
            u8* near_[1];
            const bool any = PeopleNear((u8*)P[who].geom, 6000, near_, 1) > 0;
            Log("play: %p %s", any ? near_[0] : 0, any && Rage(near_[0], who, 0, 1e9f) ? "goes on a rampage" : "does not");
            continue;
        }
        float w[3];
        const char* name = c > 1 ? a[1] : "";
        bool person = !strcmp(v, "rage") || !strcmp(v, "limp") || !strcmp(v, "shove") || !strcmp(v, "die") ||
                      !strcmp(v, "behind") || !strcmp(v, "reach") || !strcmp(v, "mishap") || !strcmp(v, "bring") ||
                      !strcmp(v, "where") || !strcmp(v, "deal") || !strcmp(v, "tell") || !strcmp(v, "trick");
        u8* g = *name == '!' ? Named(name + 1, true, w) : Named(name, person, w);
        if (!g) {
            Log("play: %s: nothing called '%s'", v, name);
            continue;
        }
        if (!strcmp(v, "rage")) {
            Log("play: '%s' %s", GeomName(g), Rage(g, who, 0, 1e9f) ? "goes on a rampage" : "does not");
            continue;
        }
        if (!strcmp(v, "limp")) {  // limp NAME: a rag doll, thrown up a little; he gets up again
            const float up[3] = { 150, 350, 0 };
            Log("play: '%s' %s", GeomName(g), LimpThrow(who, g, up) ? "falls" : "does not fall");
            continue;
        }
        if (!strcmp(v, "die")) {
            int n2 = 0;
            for (int k = 0; k < 20; k++) {
                char q[120];
                sprintf_s(q, "%s#0", name);
                u8* m = Named(q, true, w);
                if (!m) break;
                if (Dead_(m)) continue;
                Hurt(m, who);
                float d[3] = { 0, 0, 1 };
                {
                    About by(who);
                    (*(void(__fastcall***)(void*, void*, float*, float*, float, u32))m)[0x5F4 / 4](m, 0, w, d, 0.1f, P[who].ref);
                }
                n2++;
            }
            Log("play: %d called '%s' die, by p%d", n2, name, who);
            next = now + 500;
            return;
        }
        if (!strcmp(v, "tell")) {  // the game's own numbers for messages, as in WireOff
            u8* eng = Engine();
            const u32 msg = ((u32(__fastcall*)(void*, void*, const char*, int, const char*, int))(*(void***)eng)[0x78 / 4])(
                                eng, 0, c > 2 ? a[2] : "", 0, "play.h", 1) &
                            0xFFFF;
            ((void(__fastcall*)(void*, void*, u32, void*, void*))(*(void***)g)[0x120 / 4])(g, 0, msg, 0, 0);
            Log("play: '%s' is told '%s' (%x)", GeomName(g), c > 2 ? a[2] : "", msg);
            continue;
        }
        if (!strcmp(v, "deal")) {
            Guard* d = GuardOf(g);
            if (d && d->who != who) Turn2(d, who, 0);
            Log("play: '%s' deals with player %d now", GeomName(g), d ? d->who : 0);
            continue;
        }
        if (!strcmp(v, "where")) {
            u8* room = *(u8**)(g + 0x12D0);
            u8* up = *(u8**)(*(u8**)(g + 4) + 0x50);
            Log("play where %s: %.0f %.0f %.0f, state %d, group '%s', room '%s'", name, w[0], w[1], w[2],
                ((int(__fastcall*)(void*, void*))0x501EC0)(g, 0), up && *(u8**)(up + 0x60) ? GeomName(*(u8**)(up + 0x60)) : "-",
                room && Readable(room, 8) && Readable(*(u8**)(room + 4), 0x70) ? GeomName(room) : "-");
            continue;
        }
        // guide: CInventory::AddItem
        if (!strcmp(v, "take")) {
            auto where = [&](const char* w2) {
                Table* t = Geoms();
                u8* b = *(u8**)(g + 4);
                u32 k = Place(t, b);
                int d = 0;
                for (u8* up = *(u8**)(b + 0x50); up && d < 12; up = *(u8**)(up + 0x50)) {
                    u8* q = *(u8**)(up + 0x60);
                    Log("  %s: inside '%s'", w2, q ? GeomName(q) : "-");
                    d++;
                }
                Log("  %s: place %ld, number %d, noted %d, owner %lx, item %d", w2, k, k < 65536 ? t->id[k] : 0,
                    k < 65536 ? g_missionId[k] : 0, *(u32*)(g + 0x58), IsItem((u8*)g));
            };
            where("before");
            int was = SwitchTo(who);
            u8* sys = Sys();
            bool locked = sys[0x953] != 0;
            if (locked) ((void(__fastcall*)(void*, void*))(*(void***)sys)[0xC / 4])(sys, 0);
            u8* o = ((u8 * (__fastcall*)(void*, void*, u32))0x5C4C00)(InventoryOf(who), 0, IdOf(*(u8**)(g + 4)));
            if (o && c > 2 && !strcmp(a[2], "hand"))
                (*(void(__fastcall***)(void*, void*, void*, int))P[who].geom)[0x510 / 4](P[who].geom, 0, o, 0);
            if (locked) ((void(__fastcall*)(void*, void*))(*(void***)sys)[0x8 / 4])(sys, 0);
            SwitchTo(was);
            Log("play: p%d takes '%s': %s", who, GeomName(g), o ? "has it" : "no");
            where("after");
            next = now + 300;
            return;
        }
        if (!strcmp(v, "wear")) {
            u8* own = *(u8**)(P[who].geom + 0xFD0);
            if (c == 2 && !strcmp(a[1], "suit")) g = *(u8**)(P[who].geom + 0xFD4);  // wear suit: back into his own
            if (own && c > 2) {  // wear x 3: the fourth of all clothes of the level
                int at = atoi(a[2]);
                const u32 top = Entities();
                for (u32 k = 0; k < top; k++) {
                    u8* b = EntityAt(k + 1);
                    u8* o = Readable(b, 0x70) ? *(u8**)(b + 0x60) : 0;
                    if (o && !((u32)o & 3) && Readable(o, 8) && *(u8**)(o + 4) == b && *(u32*)o == *(u32*)own && !at--) {
                        g = o;
                        break;
                    }
                }
            }
            if (c == 2 && !strcmp(a[1], "list")) {  // wear list: what 47 looks like in each of the clothes, and who has them
                static u8* all[900];
                const int n = Everybody(all, 900);
                if (own) ClothesFor(0);  // says which are left out
                const u32 top = own ? Entities() : 0;
                for (u32 k = 0, at = 0; k < top; k++) {
                    u8* b = EntityAt(k + 1);
                    u8* o = Readable(b, 0x70) ? *(u8**)(b + 0x60) : 0;
                    if (!o || ((u32)o & 3) || !Readable(o, 8) || *(u8**)(o + 4) != b || *(u32*)o != *(u32*)own) continue;
                    u8* ground =
                        ((u8 * (__fastcall*)(void*, void*, const char*, int))(*(void***)o)[0x1EC / 4])(o, 0, "Ground", 0);
                    const bool ok = ground && Readable(ground, 0x50);
                    int people = 0, look = 0;
                    const char* first = "";
                    for (int j = 0; j < n; j++)
                        if (*(u32*)(all[j] + 0x904) == RefOf(o) && !people++)
                            first = WhoIs(all[j]), look = *(int*)(all[j] + 0x4C);
                    Log("play: clothes %u '%s': figure %x, variant %d, shown %d; %d people have them, first '%s' (variant %d)",
                        at++, GeomName(o), ok ? RaFigure(ground) : 0, ok ? *(int*)(ground + 0x4C) : -1, ok, people, first, look);
                }
                next = now + 100;
                return;
            }
            if (!own || *(u32*)g != *(u32*)own) {
                Log("play: '%s' is not something to wear", GeomName(g));
                next = now + 200;
                return;
            }
            int was = SwitchTo(who);
            Dress(who, IdOf(*(u8**)(g + 4)), false, 0, 0);
            SwitchTo(was);
            Log("play: p%d puts on '%s': wears '%s'", who, GeomName(g), Suit(who));
            next = now + 500;
            return;
        }
        // everybody looks along the first axis, backwards (guide: ZGEOM::GetAngleToPos)
        if (!strcmp(v, "behind")) {
            float m[9], x[3], to[3], h;
            GetXf(g, m, x);
            float d = num(2, 65);
            to[0] = w[0] + m[0] * d;
            to[1] = w[1] + 2;
            to[2] = w[2] + m[2] * d;
            if (FloorAt(to[0], to[1], to[2], &h)) to[1] = h + 2;
            FaceLike(who, m);  // and he looks the same way
            MovePlayer(who, to);
            Log("play: p%d is put behind '%s': %.0f %.0f %.0f, he looks %.2f %.2f", who, GeomName(g), to[0], to[1], to[2], -m[0],
                -m[2]);
            next = now + (DWORD)(num(3, 0.3f) * 1000);
            return;
        }
        // reach NAME CM: from where he stands now, the original's box (0x6047F4) and the longer wire's;
        if (!strcmp(v, "reach")) {
            // then CM behind that person, for the next one
            float m[9], x[3], h, mid[3] = { 0, 0, -70 }, box[3] = { 30, 60, 80 };
            GetXf(g, m, x);
            WorldPos(P[who].geom, x);
            const u32 first = ((u32(__fastcall*)(void*, void*, float*, float*))0x5287D0)(P[who].geom, 0, mid, box),
                      ours = hNearest(P[who].geom, 0, mid, box);
            Log("play: p%d stands %.0f from '%s': the original reaches somebody: %s, now: %s", who,
                sqrtf((x[0] - w[0]) * (x[0] - w[0]) + (x[2] - w[2]) * (x[2] - w[2])), GeomName(g), first ? "yes" : "no",
                ours ? "yes" : "no");
            if (const float d = num(2, 0)) {
                float to[3] = { w[0] + m[0] * d, w[1] + 2, w[2] + m[2] * d };
                if (FloorAt(to[0], to[1], to[2], &h)) to[1] = h + 2;
                FaceLike(who, m);
                MovePlayer(who, to);
            }
            next = now + 300;
            return;
        }
        if (!strcmp(v, "mishap")) {
            g[0xA3F] |= 8;
            Log("play: what happens to '%s' now counts as an accident", GeomName(g));
            continue;
        }
        // guide: ZHitman3::StartActionPushActor
        if (!strcmp(v, "shove")) {
            AsPlayer(who, [&] { ((void(__fastcall*)(void*, void*, void*, u32, int, u32))0x6017A0)(P[who].geom, 0, g, 1, 0, 0); });
            Log("play: p%d is to shove '%s': %s", who, name, InvBusy(who) ? "busy" : "begins with the next frame");
            next = now + (DWORD)(num(2, .1f) * 1000);
            return;
        }
        if (!strcmp(v, "bring")) {
            float to[3];
            WorldPos(P[who].geom, to);
            ((void(__cdecl*)(u32, float, float, float))0x5A0D50)(IdOf(*(u8**)(g + 4)), to[0] + num(2, 60), to[1] + num(3, 0),
                                                                 to[2] + num(4, 0));
            Log("play: '%s' is brought from %.0f %.0f %.0f to %.0f %.0f %.0f", name, w[0], w[1], w[2], to[0] + num(2, 60),
                to[1] + num(3, 0), to[2] + num(4, 0));
            next = now + 500;
            return;
        }
        if (!strcmp(v, "trick")) {  // what wacky rounds do to a person: 0 swap, 1 push, 2 pull
            const int k = (int)num(2, 0);
            if (k)
                WackyPush(g, who, 700, 160, k == 2);
            else
                WackyPlaces(who, g);
            Log("play: p%d plays trick %d on '%s'", who, k, name);
            next = now + 100;
            return;
        }
        if (!strcmp(v, "runover")) {
            Log("play: the car '%s' runs somebody over", GeomName(g));
            ((void(__cdecl*)(u32))0x6A33F0)(RefOf(g));
            next = now + 1500;
            return;
        }
        if (!strcmp(v, "at") || !strcmp(v, "mid")) {
            if (v[0] == 'm') {
                w[0] = w[1] = w[2] = 0;
                ((void(__fastcall*)(void*, void*, float*))0x4E5340)(g, 0, w);
                ((void(__fastcall*)(void*, void*, float*))0x4E5DC0)(g, 0, w);
            }
            for (int k = 0; k < 3; k++) w[k] += num(k + 2, 0);
            float h;
            if (c < 4 && FloorAt(w[0], w[1] - 30, w[2], &h)) w[1] = h + 2;
            MovePlayer(who, w);
            Log("play: p%d is put at '%s' (%s): %.0f %.0f %.0f", who, name, GeomName(g), w[0], w[1], w[2]);
            next = now + 700;
            return;
        }
        if (!strcmp(v, "keyhole")) {  // keyhole NAME: he looks through the keyhole of this door (ZHitman3::OnKeyholeEnter)
            Log("play: p%d looks through the keyhole of '%s' (%s) at %.0f %.0f %.0f", who, name, GeomName(g), w[0], w[1], w[2]);
            AsPlayer(who, [&] { ((void(__fastcall*)(void*, void*, void*))0x5F0840)(P[who].geom, 0, g); });
            next = now + 200;
            return;
        }
        if (!strcmp(v, "loc")) {
            float x[12], h;
            GetXf(g, x);
            w[0] = w[1] = w[2] = 0;
            ((void(__fastcall*)(void*, void*, float*))0x4E5340)(g, 0, w);
            ((void(__fastcall*)(void*, void*, float*))0x4E5DC0)(g, 0, w);
            for (int k = 0; k < 3; k++)
                for (int j = 0; j < 3; j++) w[k] += num(j + 2, 0) * x[j * 3 + k];
            w[1] = x[10];
            for (float up = 60; up > -200; up -= 40)
                if (FloorAt(w[0], w[1] + up, w[2], &h)) {
                    w[1] = h + 2;
                    break;
                }
            MovePlayer(who, w);
            Log("play: p%d is put beside '%s' (%s): %.0f %.0f %.0f", who, name, GeomName(g), w[0], w[1], w[2]);
            next = now + 700;
            return;
        }
        if (!strcmp(v, "box")) {
            float x[12], z[3] = {}, c0[3] = {};
            GetXf(g, x);
            ((void(__fastcall*)(void*, void*, float*))0x4E5340)(g, 0, c0);
            ((void(__fastcall*)(void*, void*, float*))0x4E5DC0)(g, 0, c0);
            memcpy(z, g + 0xB0, 12);
            Log("play box '%s': middle %.0f %.0f %.0f, x side %.2f %.2f %.2f, z side %.2f %.2f %.2f, state %x", GeomName(g),
                c0[0], c0[1], c0[2], x[0], x[1], x[2], x[6], x[7], x[8], *(unsigned short*)(g + 0x1D8));
            static u8* all[600];
            int n = People(all, 600);
            auto along = [&](float* q, const char* who_, float* fx) {
                float d[3] = { q[0] - c0[0], q[1] - c0[1], q[2] - c0[2] };
                float lx = d[0] * x[0] + d[1] * x[1] + d[2] * x[2], ly = d[0] * x[3] + d[1] * x[4] + d[2] * x[5],
                      lz = d[0] * x[6] + d[1] * x[7] + d[2] * x[8];
                if (fabsf(lx) < 500 && fabsf(ly) < 450 && fabsf(lz) < 500)
                    Log("play box:   %s at x %.0f y %.0f z %.0f, looks x %.1f z %.1f", who_, lx, ly, lz,
                        -(fx[6] * x[0] + fx[7] * x[1] + fx[8] * x[2]), -(fx[6] * x[6] + fx[7] * x[7] + fx[8] * x[8]));
            };
            for (int k = 0; k < n; k++) {
                if (Dead_(all[k])) continue;
                float q[12];
                GetXf(all[k], q);
                u8* up = *(u8**)(*(u8**)(all[k] + 4) + 0x50);
                along(q + 9, up && *(u8**)(up + 0x60) ? GeomName(*(u8**)(up + 0x60)) : GeomName(all[k]), q);
            }
            for (int k = 1; k <= g_n; k++) {
                float q[12];
                GetXf(P[k].geom, q);
                char t[12];
                sprintf_s(t, "player %d", k);
                along(q + 9, t, q);
            }
            continue;
        }
        if (!strcmp(v, "by")) {
            strcpy_s(byName, name);
            memcpy(goal, w, 12);
            side = -1;
            next = now;
            return;
        }
        Log("play: what is '%s'?", v);
    }
}

static void FightPad(Pad& p, int player, u32& b) {
    if (Fighting() && !WindowsUp() && player <= g_n && Health(P[player].geom) > 0) HuntPad(p, player, b);
}

static void PlayPad(Pad& p, int player, u32& b) {
    if ((player != g_play.who && g_play.who) || (int)(GetTickCount() - g_play.until) >= 0) return;
    p.lx = g_play.lx;
    p.ly = g_play.ly;
    p.rx = g_play.rx;
    p.ry = g_play.ry;
    b = g_play.btn;
    if (g_play.from) {
        auto& q = g_inv[player];
        int n = g_play.type ? (q.open && q.e[q.at].type != g_play.type ? 99 : 0) : g_play.steps + (g_play.who ? 0 : player - 1),
            t = (int)(GetTickCount() - g_play.from) - 900;
        if (t >= 0 && t / 300 < n && t % 300 < 120) b |= XINPUT_GAMEPAD_DPAD_RIGHT;
    }
}
