// Contracts: how a round goes, once a frame
static bool PlayerNear(u8* t) {
    float w[3], p[3];
    WorldPos(t, w);
    for (int i = 1; i <= g_n; i++) {
        WorldPos(P[i].geom, p);
        if (fabsf(p[0] - w[0]) + fabsf(p[1] - w[1]) + fabsf(p[2] - w[2]) < 1000) return true;
    }
    return false;
}

static bool g_noneLeft;  // somebody looked for a target of his own and there was nobody

static void OwnHunt(int k, DWORD now) {  // player k's target, already put into g_c
    u8* t = g_c.target;
    if (!t) {
        if ((int)(now - g_goalNext) >= 0 && !NextTarget()) g_c.target = 0, g_goalNext = now + 10000, g_noneLeft = true;
        return;
    }
    if (!Readable(t, 8) || WordAt(t) != 0x795334) {
        Log("contract: the target of player %d is gone", k);
        g_c.target = 0;
        g_goalNext = now;
        return;
    }
    if (Dead_(t)) {
        if (!SilentWait(k, t, now)) Settle(t, k, now);
        return;
    }
    if (NotHere(t) && !PlayerNear(t)) {
        if (!g_goalGone)
            g_goalGone = now;
        else if (now - g_goalGone > 3000) {
            g_goalGone = 0;
            Log("contract: '%s' has left the map, somebody else is drawn for player %d", WhoIs(t), k);
            NoTarget(g_c.ref);
            g_c.target = 0;
            g_goalNext = now;
            return;
        }
    } else
        g_goalGone = 0;
    static DWORD at[MAXP + 1];
    if (now - at[k] > 1000) {
        at[k] = now;
        if (*(int*)(t + 0x900) != 3) AsTarget(t, g_c.ref);
        Sighting(false);
    }
    if (!g_c.changed && now - g_goalAt > (DWORD)Ini("contracttime", OptNum(O_TIME) * 60) * 1000) {
        g_c.changed = true;
        g_c.way = CM_ANY;
        Log("contract: time is up for player %d, any way counts", k);
    }
}

// Four people are targets then, and the map shows every target as one: while a player's map is drawn only his own is marked.
static void GoalsOnMap(int side) {
    static bool hid;
    if (!Own() || g_c.state != C_HUNT || Elusive() || (!side && !hid)) return;
    if (side && !HasMap(side)) return;
    for (int k = 1; k <= g_n; k++) {
        GoalOf o(k);
        if (g_c.target && Readable(g_c.target, 8) && !Dead_(g_c.target))
            !side || k == side ? Role(g_c.ref, 3) : NoTarget(g_c.ref);
    }
    hid = side != 0;
}

// "Own target" or "Elusive target" switched in the middle of a hunt: new targets for everybody, the old marks go. Points stay.
static void RulesChanged(DWORD now) {
    static int was = -1;
    int is = Own() | Elusive() << 1;
    if (is == was) return;
    bool hunt = was >= 0 && g_c.state == C_HUNT;
    was = is;
    if (!hunt) return;
    auto away = [](u8* t, u32 ref) {
        if (t && Readable(t, 8) && WordAt(t) == 0x795334 && !Dead_(t)) NoTarget(ref);
    };
    UseGoal(0);
    away(g_c.target, g_c.ref);
    for (int k = 1; k <= MAXP; k++) away(g_goal[k].target, g_goal[k].ref);
    NoGoals();
    g_c.state = C_WAIT;
    g_c.at = now;
    Log("contract: the rules were changed, new targets");
}

// is there a race here and now? What is over is cleared away
static bool ContractHere() {
    if (RandOn()) {
        if (g_c.state != C_OFF) Log("contract: off, this is a run of the randomiser"), memset(&g_c, 0, sizeof g_c);
        return false;
    }
    if (!Opt(O_CONTRACT)) {
        if (g_c.state != C_OFF) {
            bool again = g_n > 1 && RaceLevel();
            Log("contract: switched off%s", again ? "" : ", no map to start again");
            memset(&g_c, 0, sizeof g_c);
            if (again) MapAgain();
            g_c.state = C_OFF;
        }
        return false;
    }
    if (g_want < 2) {
        if (g_c.state != C_OFF) Log("contract: off, one player"), memset(&g_c, 0, sizeof g_c);
        return false;
    }
    if (g_n >= 1 && !RaceLevel()) {
        if (g_c.state != C_OFF) {
            Log("contract: not on this map");
            memset(&g_c, 0, sizeof g_c);
        }
        return false;
    }
    if (g_n < 2 || g_n < g_want || Paused()) {
        if (g_n < 1 && g_c.state != C_OFF && g_c.state != C_LOAD) {
            g_c.state = C_LOAD;
            g_c.target = 0;
        }
        return false;
    }
    return true;
}

// the map has been started: the next round, or a new race
static void RoundBegins(DWORD now) {
    if (g_c.state == C_OFF) memset(&g_c, 0, sizeof g_c);
    g_c.state = C_WAIT;
    g_c.at = now;
    g_cChange = g_changes;
    memset(g_c.out, 0, sizeof g_c.out);
    g_c.target = 0;
    g_c.stories = 0;
    NoGoals();
    g_deeds = 0;
    // left while "... wins!" was still up (Restart, main menu): that race is over
    bool over = false;
    for (int i = 1; i <= MAXP; i++) over |= g_c.points[i] >= PointsToWin();
    if (over) {
        memset(g_c.points, 0, sizeof g_c.points);
        memset(g_c.last, 0, sizeof g_c.last);
        g_c.round = 0;
    }
    g_placesIn = Opt(O_PLACES) || Special(SR_SAME) ? g_frame + 10 : 0;
    if (int k = SpecialNow()) Log("contract: this is a special round: %s", SPECIAL[k].name);
    for (int i = 1; i <= g_n; i++) WorldPos(P[i].geom, g_c.home[i]);
    Log("contract: %s, %d points to win", g_c.round ? "next round" : "a new race", PointsToWin());
}

// who is down: out for five seconds, then back at the start; the marked one: the round is over
static void ContractDown(DWORD now) {
    // whoever stops him gets a point (owner, 24 December); if it was a guard nobody does
    for (int i = 1; i <= g_n; i++) {
        u8* g = P[i].geom;
        if (g_c.state == C_FLEE) {
            bool gone = Gone(i);
            if (i == g_c.marked && (gone || Dying(i))) {
                int by = g_downBy[i] != i && now - g_downAt[i] < 3000 ? g_downBy[i] : 0;
                Log("contract: marked player %d did not get away, stopped by player %d", i, by);
                g_c.state = C_SHOW;
                g_c.at = now;
                g_c.loud = Opt(O_SAMEMAP) && !gone ? 0 : 2;  // lying there: back at the start after five seconds, like everybody
                g_c.marked = 0;
                // cannot happen any more (hDie); he would sit out this round
                if (by) {
                    int won = Twice(OptNum(O_STOP));
                    Score(by, won);
                    sprintf_s(g_c.news, "%s stopped %s\n%s", Who(by), Who(i), won ? Points(won) : "No points");
                    WinsNow(by, (std::string(Who(by)) + " stopped " + Who(i) + "\n").c_str(), now);
                } else
                    sprintf_s(g_c.news, "%s was stopped", Who(i));
                continue;
            }
            if (gone) continue;
        }
        if (Gone(i)) continue;
        if (!Dying(i) || ((g_c.state == C_SHOW || g_c.state == C_OVER) && g_c.loud)) {
            g_c.out[i] = 0;
            continue;
        }
        if (!g_c.out[i]) {
            g_c.out[i] = now;
            Log("contract: player %d is out for five seconds", i);
            int by = g_downBy[i] != i && now - g_downAt[i] < 3000 ? g_downBy[i] : 0;
            if (by && Special(SR_OPEN) && g_c.state == C_HUNT) {
                Score(by, Twice(1));
                Log("contract: open season: player %d took down player %d", by, i);
                sprintf_s(g_sp.note, "You took down %s\n%s", Who(i), Points(Twice(1)));
                g_sp.noteFor = by, g_sp.noteAt = now;
                WinsNow(by, (std::string(Who(by)) + " took down " + Who(i) + "\n").c_str(), now);
            }
        }
        if (now - g_c.out[i] < 5000) continue;
        g_c.out[i] = 0;
        AsPlayer(i, [&] {
            ((void(__fastcall*)(void*, void*, float, bool))0x5FB880)(P[i].geom, 0, *(float*)(P[i].geom + 0xFA8), false);
        });
        *(int*)(P[i].geom + 0x140C) = 0;
        MovePlayer(i, g_c.home[i]);
        Log("contract: player %d is back at the start, health %.0f", i, Health(P[i].geom));
    }
}

// everybody down at once: the round starts again
static void ContractAllDown(DWORD now) {
    if (g_c.state != C_HUNT && g_c.state != C_WAIT && g_c.state != C_FLEE) return;
    bool any = false;
    for (int i = 1; i <= g_n; i++) any |= Fit(i);
    if (!any) {
        strcpy_s(g_c.news, "Everyone is down");
        Log("contract: everybody is down at once");
        g_c.state = C_SHOW;
        g_c.at = now;
        g_c.loud = 2;
        g_c.marked = 0;
    }
}

static void NoTargets(DWORD now) {  // the map starts again
    strcpy_s(g_c.news, "No targets left");
    Log("contract: nobody is left to be a target");
    g_c.state = C_SHOW;
    g_c.at = now;
    g_c.loud = 2;
}

// C_WAIT: the next target is looked for
static void ContractWait(DWORD now) {
    if (now - g_c.at < (SpecialNow() ? 6000u : 3000u)) return;  // time to read the rule
    if (Own()) {
        bool any = false;
        for (int k = 1; k <= g_n; k++) {
            GoalOf o(k);
            // dead by now: that counts, see OwnHunt
            if (g_c.target && Readable(g_c.target, 8) && WordAt(g_c.target) == 0x795334) {
                any = true;
                continue;
            }
            if (NextTarget())
                any = true;
            else
                g_c.target = 0, g_goalNext = now + 10000;
        }
        if (any) {
            g_c.state = C_HUNT;
            g_c.at = now;
            return;
        }
    }
    if (!Own() && NextTarget()) {
        g_c.state = C_HUNT;
        g_c.at = now;
    } else {
        NoTargets(now);
    }
}

// C_HUNT: is the target still there, still marked, dead?
static void ContractHunt(DWORD now) {
    if (Own()) {
        for (int k = 1; k <= g_n && g_c.state == C_HUNT; k++) {
            GoalOf o(k);
            OwnHunt(k, now);
        }
        if (!g_noneLeft) return;
        g_noneLeft = false;
        for (int k = 1; k <= g_n; k++) {
            GoalOf o(k);
            if (g_c.target) return;
        }
        if (g_c.state == C_HUNT) NoTargets(now);
        return;
    }
    static DWORD roleAt;
    u8* t = g_c.target;
    if (!Readable(t, 8) || WordAt(t) != 0x795334) {
        Log("contract: the target is gone");
        g_c.state = C_WAIT;
        g_c.at = now - 2000;
        return;
    }
    {
        static DWORD gone;
        if (Dead_(t) || !NotHere(t) || PlayerNear(t))
            gone = 0;
        else if (!gone)
            gone = now;
        else if (now - gone > 3000) {
            gone = 0;
            Log("contract: '%s' has left the map, somebody else is drawn", WhoIs(t));
            g_c.state = C_WAIT;
            g_c.at = now - 2000;
            NoTarget(g_c.ref);
            return;
        }
    }
    if (now - roleAt > 1000) {
        roleAt = now;
        if (!Dead_(t) && *(int*)(t + 0x900) != 3) AsTarget(t, g_c.ref);
        if (!Dead_(t)) Sighting(false);
    }
    if (!g_c.changed && now - g_c.at > (DWORD)Ini("contracttime", OptNum(O_TIME) * 60) * 1000) {
        g_c.changed = true;
        g_c.way = CM_ANY;
        Log("contract: time is up, any way counts");
    }
    if (!Dead_(t) || SilentWait(0, t, now)) return;
    Settle(t, 0, now);
}

// C_FLEE: the marked one on the way to the exit
static void ContractFlee(DWORD now) {
    int by = g_c.marked;
    if (!g_c.gone && NearestExit(by, 0) > EXIT_THERE) return;
    bool top;
    const char* rank = RankOf(by, &top, true);
    int won = g_c.worth + (top ? Twice(OptNum(O_TOP)) : 0);
    Score(by, won);
    Log("contract: player %d has escaped, %d point%s", by, won, won > 1 ? "s" : "");
    sprintf_s(g_c.news, "%s escaped\n%s%s%s", Who(by), rank, *rank ? ": " : "", Points(won));
    g_c.marked = 0;
    g_c.loud = Opt(O_SAMEMAP) ? 0 : 1;
    g_c.state = C_SHOW;
    g_c.at = now;
    WinsNow(by, (std::string(Who(by)) + " escaped\n").c_str(), now);
}

// C_SHOW: the news have been read, on to the next round
static void ContractShow(DWORD now) {
    if (now - g_c.at < 6000) return;
    {
        int was = SpecialNow();
        SpecialDraw();
        if (was || g_sp.kind) g_c.loud = 1;
        g_sp.ready = g_c.loud != 0;
    }
    if (g_c.loud)
        MapAgain();
    else {
        g_c.state = C_WAIT;
        g_c.at = now - 2000;
    }
}

// C_OVER: somebody has won, a new race
static void ContractOver(DWORD now) {
    if (now - g_c.at < 15000) return;
    g_sp.count = g_sp.left = 0;
    g_sp.ready = false;
    memset(g_c.points, 0, sizeof g_c.points);
    memset(g_c.last, 0, sizeof g_c.last);
    g_c.round = 0;
    MapAgain();
}

static void ContractFrame() {  // once a frame
    DWORD now = GetTickCount();
    static DWORD last;
    DWORD step = last ? now - last : 0;
    last = now;
    if (g_n > 1 && ContractOn() && g_c.state != C_LOAD && Paused()) {  // the clocks stand still
        g_c.at += step;
        g_goalAt += step;
        for (auto& o : g_goal) o.at += step;
    }
    if (!ContractHere()) return;
    if (g_c.state == C_LOAD && now - g_c.at < 60000 && g_cChange == g_changes) return;  // still the old map
    if (g_c.state == C_OFF || g_c.state == C_LOAD) RoundBegins(now);
    if (g_placesIn && g_frame >= g_placesIn) {
        g_placesIn = 0;
        if (Opt(O_PLACES)) RandomPlaces(OptNum(O_PLACES));
        SpecialDress();
        for (int i = 1; i <= g_n; i++) WorldPos(P[i].geom, g_c.home[i]);
    }
    PlacesCheck();
    RulesChanged(now);
    if (AnyWay() && g_c.state == C_HUNT)  // also when it is switched on in the middle of a hunt
        for (int k = Own() ? 1 : 0; k <= (Own() ? g_n : 0); k++) {
            GoalOf o(k);
            g_c.way = CM_ANY;
        }
    ContractDown(now);
    ContractAllDown(now);
    switch (g_c.state) {
    case C_WAIT:
        ContractWait(now);
        break;
    case C_HUNT:
        ContractHunt(now);
        break;
    case C_FLEE:
        ContractFlee(now);
        break;
    case C_SHOW:
        ContractShow(now);
        break;
    case C_OVER:
        ContractOver(now);
        break;
    }
}
