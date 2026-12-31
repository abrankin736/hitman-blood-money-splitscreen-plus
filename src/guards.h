// A guard's turn: with the player he deals with.

static u8* g_danceWith;
static int g_danceFor;  // dance.h: she walks to this player and dances with him

// The metal detector (guide: CMetalDetector::DoAlarm, message 0x81A without a name; M12_M12_Marinexray: he then searches "Hitman"
// and goes for him if he does not stand still for it). With two armed players the alarm of the second broke off the search of the
// first, and as the guard turned back to the first at once, nobody was searched or chased at all (run met_two). Now he finishes
// with the one and then takes the next, up to a minute later. scan=0: as before.
static const u32 METAL = 0x81A;
static bool Searching(void* t);
static bool Angry(Guard* g);

static bool CheckLate(int i);  // scripts.h
static bool g_scanNow;  // an alarm that was kept back is being given

static bool ScanBusy(Guard* g, DWORD now) {
    return g->scan && g->scan <= g_n && !Gone(g->scan) && now - g->scanAt < 40000 &&
           !((g->scanned || now - g->scanAt > 5000) && !Searching(g->geom)) && !Angry(g);
}

static bool Rather(Guard* g, int i, DWORD now) {  // does he leave the player he deals with for player i, whom he sees?
    if (g_danceFor && g_danceFor == g->who && g->geom == g_danceWith) return Bad(i, g) >= 4;
    // in the middle of a conversation (talk.h; between two sentences too) only for somebody dangerous
    if (g->talks && g->talks == g->who && Bad(i, g) < 4 && (!g->hush || now - g->hush < 4000)) return false;
    if (g->scan && g->scan == g->who && Bad(i, g) < 4 && ScanBusy(g, now)) return false;
    // his man is dead: he does not blame somebody innocent for the alarm
    if (g_memory && Gone(g->who)) return !Gone(i) && (Bad(i, g) || !g->mad);
    DWORD gone = g->sees >> g->who & 1 ? 0 : g->last[g->who] ? now - g->last[g->who] : ~0u;
    int his = Bad(i, g);
    // sharing out: for the game an attacker and somebody armed are the same, "threatening". Ranked, all guards swung round
    // whenever one of two shooters had to reload (split1)
    int mine = Bad(g->who, g);
    if (Opt(O_SHARE) && gone < TRACK && his >= 4 && max(mine, g->grudge) >= 4) return Nearer(g, i, now);
    // with his man in sight only for somebody worse, and as bad as the worst his man has done
    if (gone < TRACK && his == mine && his >= 3 && his >= g->grudge) return Nearer(g, i, now);
    if (gone < TRACK) return (his > mine && his >= g->grudge) || HarmlessNear(g, i, now);
    // while he hunts him, for anybody who does something wrong; once he has calmed down, for anybody
    return g->mad != g->who || his;
}

static bool Angry(Guard* g) { return g->mad && g->mad == g->who; }  // still after his man, whom he may have lost

static struct SetOff {
    void* script;
    int who;
    DWORD at, lasts;
} g_setOff[64];

static int g_setOffs;  // hScriptMsg

static void ClothForget() {
    memset(g_cloth, 0, sizeof g_cloth);
    memset(g_gate, 0, sizeof g_gate);
    memset(g_may, 0, sizeof g_may);
    g_mays = 0;
    memset(g_setOff, 0, sizeof g_setOff);
}

// whom the guard at the gate is searching (m_rActorFriskingHM)
static void* g_searchBy;

static bool Searching(void* t) {
    u32 f = *(u32*)(GameData() + 0x69A0);
    return f && f == RefOf(t);
}

// The list of the guards who fight (guide: ZFightController; PC +0x38, 0x18 each: guard, channel, status, style, target, clothes;
// how many +0x4E8). Whom does this one fight?
static u8* g_fights;

static int FightTarget(u32 guard) {
    if (!g_fights || !Readable(g_fights + 0x4E8, 4)) return 0;
    int n = *(int*)(g_fights + 0x4E8);
    for (int k = 0; k < n && k < 50; k++) {
        u32* q = (u32*)(g_fights + 0x38 + k * 0x18);
        if (q[0] == guard) return ByRef(q[4]);
    }
    return 0;
}

// When one leaves, the last of the list takes his place, but the game only moves guard, channel and status (guide: RemoveActor;
// PC 0x654EF0): style, target and clothes stay those of the one who left. With one 47 that is the same; with several the other
// guard then counted against the wrong player. fightlist=0: as before.
typedef void(__fastcall* FightOut_t)(u8*, void*, u32);
static FightOut_t oFightOut;

static void __fastcall hFightOut(u8* t, void* e, u32 guard) {
    int n = *(int*)(t + 0x4E8), at = -1;
    u32 last[6];
    if (g_n > 1 && n > 1 && n <= 50) {
        memcpy(last, t + 0x38 + (n - 1) * 0x18, 0x18);
        for (int k = 0; k < n && at < 0; k++)
            if (*(u32*)(t + 0x38 + k * 0x18) == guard) at = k;
    }
    oFightOut(t, e, guard);
    if (at >= 0 && at < n - 1) {
        u32* q = (u32*)(t + 0x38 + at * 0x18);
        static int said;
        if (q[4] != last[4] && said++ < 60)
            Log("fight: a guard leaves, the one who takes his place keeps his own target: player %d, not %d", ByRef(last[4]),
                ByRef(q[4]));
        memcpy(q, last, 0x18);
    }
}

static void RageTold(void* t, u32 msg);  // rampage.h
static bool DartHit(u8* g);  // ammo.h
static bool DartGun(int i);  // ammo.h

static int __fastcall hSend(void* t, void* e, u32 msg, u32* data, void* sender) {
    RageTold(t, msg);
    // everybody.h, 3
    if (msg == 0x921 && data && g_n > 1 && data[10] == 16 && data[6] == 1000)
        if (int k = LastDragged(t)) {
            Log("body %p dies in a container: the doing of player %d", t, k);
            data[7] = P[k].ref;
        }
    if (msg == 0x921 && data) ContractHit((u8*)t, data);
    if (msg == 0x921 && data && DartHit((u8*)t)) return 0;
    // "Under fire": everybody the bullet flies past (guide: ZProjectile::SendUnderFireWarning, SendHM3UnderFire); not for darts
    if (msg == 0x923 && data && ByRef(data[1]) && DartGun(ByRef(data[1]))) {
        static int past;
        if (past++ < 20) Log("ammo: a dart of player %d flies past %p, who does not notice", ByRef(data[1]), t);
        return 0;
    }
    if (g_gateBox && msg != 0x91F && msg != 0x922) {
        static int told;
        if (told++ < 100)
            Log("gate %p: order %lx to guard %p (%s) about player %d", g_gateBox, msg, t, GeomName((u8*)t),
                data && Readable(data, 4) ? ByRef(data[0]) : 0);
    }
    Guard* g = g_n > 1 && g_guardFix ? GuardOf((u8*)t) : 0;
    if (!g) {
        if (g_n == 1 && (msg == 0x808 || msg == 0x809) && data && ByRef(data[0]) == 1 && WackyHas(1, W_ARMED))
            if (Guard* one = GuardOf((u8*)t)) one->sees = msg == 0x808 ? one->sees | 2 : one->sees & ~2;  // EverybodyArmed
        static int alone;
        if (msg == 0x921 && data && alone < 60) alone++, Log("guard %p is hurt (%lu), one player", t, data[6]);
        return oSend(t, e, msg, data, sender);
    }
    int i = 0;
    DWORD now = GetTickCount();
    if ((msg == 0x808 || msg == 0x922 || msg == 0x809) && data && (i = ByRef(data[0])) != 0) {
        if (msg == 0x809) {
            g->sees &= ~(1 << i);
            g->last[i] = now;
            if (i != g->who) {
                g->track[i] = {};
                LookOver(g, i, false);
                return 0;
            }
            About a(i);
            return oSend(t, e, msg, data, sender);
        }
        if (msg == 0x808)
            g->sees |= 1 << i;
        else if (!(g->sees >> i & 1))
            return 0;
        g->last[i] = now;
        if (i != g->who) {
            if (!Rather(g, i, now)) {
                if (msg == 0x808) LookOver(g, i, true);
                return 0;
            }
            Turn2(g, i, sender);
            About a(i);
            u32 d[3] = { data[0], data[1], data[2] };
            return oSend(t, e, 0x808, d, sender);
        }
        if (int b = Bad(i, g)) {
            if (!g->grudge) g->since = now;
            if (b > g->grudge) g->grudge = b;
        }
        About a(i);
        return oSend(t, e, msg, data, sender);
    }
    // guide: MSG_settarget (target, clothes), from M13_M13_Levelcontrol every three seconds to everybody: "fight Hitman", by
    // name. Each keeps the player he deals with; who has not seen his for ten seconds takes the nearest one alive.
    if (msg == 0x91D && data && ByRef(data[0])) {
        int w = g->who, n = 0;
        for (int k = 1; k <= g_n; k++)
            if (Health(P[k].geom) > 0 && (!n || Away(g, k) < Away(g, n))) n = k;
        bool knows = (g->sees >> w & 1) || (g->last[w] && now - g->last[w] < 10000);
        if (n && n != w && (Health(P[w].geom) <= 0 || (!knows && Away(g, n) < Away(g, w) * 0.6f))) Turn2(g, n, sender);
        w = g->who;
        u8* suit = *(u8**)(P[w].geom + 0xFD0);
        u32 d[2] = { P[w].ref, suit && Readable(suit, 8) ? RefOf(suit) : data[1] };
        static int told[MAXP + 1];
        if (told[w]++ < 5) Log("guard %p is told to fight: player %d instead of %d", t, w, ByRef(data[0]));
        About a(w);
        return oSend(t, e, msg, d, sender);
    }
    // guide: MSG_ActorDamage, zmsg_actordamage: place, direction, damage, who. The script (Alllevels_Basefunc_on_actordamage)
    // ignores 90 % of the damage by anybody who is not "the" Hitman, so it has to be told that the one who hurt him is.
    if (msg == 0x921 && data && (i = ByRef(data[7])) != 0) {
        // his man in sight attacks too: he stays with him
        int turn = g_inTurn ? g_player : 0, r;
        u32 was = data[6];
        CountFor(turn, turn);
        Hurt(t, i);
        bool stay = g->who != i && (g->sees >> g->who & 1) && Bad(g->who, g) > max(4, Bad(i, g));
        if (g->who != i && !stay) Turn2(g, i, sender);
        if (!stay) g->last[i] = now;
        if (stay) data[7] = P[g->who].ref;
        {
            About a(g->who);
            r = oSend(t, e, msg, data, sender);
        }
        if (stay) data[7] = P[i].ref;
        CountFor(i, i);
        static int said;
        if (said++ < 60)
            Log("guard %p is hurt by player %d (%lu, counts as %lu)%s", t, i, was, data[6], stay ? ", stays with his man" : "");
        return r;
    }
    // Somebody is told about a player: over the radio ("lost him, he looks like this"), by a noise, by a colleague (guide:
    // MSG_Perception 0x91F: what, distance, place, who, how bad, clothes, when, why). It is about that player, not about the one
    // he deals with.
    if (msg == 0x91F && g_memory && !g_atGate && !g_zoneOf && !g_inTurn && data && Readable(data, 40) &&
        (i = ByRef(data[5])) != 0 && i != g->who) {
        bool busy = (g->grudge && (g->sees >> g->who & 1)) || Angry(g) || g->talks;
        static int told;
        if (told++ < 200)
            Log("guard %p is told about player %d (kind %lu, level %lu, clothes %lx) while after player %d%s", t, i, data[0],
                data[6], data[7], g->who, busy ? ", stays with him" : "");
        // busy: he only remembers the description (36: "lost him"); a call for help against another one (17, guide:
        // ZFightController) goes to somebody who is free
        if (!busy) {
            Turn2(g, i, sender);
            g->last[i] = now;
            About a(i);
            return oSend(t, e, msg, data, sender);
        }
        if (data[0] == 36 && data[7]) g->known[i] = data[7];
        if (data[0] == 36 || data[0] == 17) return 0;
    }
    // A colleague is heard shooting (kinds 19 and 25). He joins in if that one fights "Hitman" (guide: Alllevels_Guard,
    // Fightcontroller__Querytarget(source) == savedHitman): that was asked about the player he deals with, so nobody came when a
    // colleague fought another player. hearfight=0: as before.
    if (msg == 0x91F && g_memory && !g_atGate && !g_zoneOf && !g_inTurn && data && Readable(data, 40) &&
        (data[0] == 19 || data[0] == 25) && data[5] && !ByRef(data[5])) {
        static int told;
        int k = FightTarget(data[5]);
        if (k && k != g->who && !Gone(k) && !(g->grudge && (g->sees >> g->who & 1)) && !Angry(g) && !g->talks) {
            if (told++ < 100) Log("guard %p hears a colleague fight player %d (dealt with player %d)", t, k, g->who);
            Turn2(g, k, sender);
            About a(k);
            return oSend(t, e, msg, data, sender);
        }
    }
    // A guard who searches somebody finishes that first. When any player walked out of the gate's area the game told "the guard
    // who is searching" (+0x69A0) to stop (0x84E, guide: StopFollowFriskTarget), also while he was searching another one: that
    // one was never searched again and counted as an intruder further on. The same if somebody in the wrong clothes came along.
    // He now waits: the gate asks again (mark 0x10 off). gateturn=0: the old fault back.
    if (g_atGate && g_searchOf && g_searchOf <= g_n && g_searchOf != g_atGate && g_searchBy == t && Searching(t) &&
        !Gone(g_searchOf)) {
        static int told;
        if (told++ < 60)
            Log("gate: guard %p is searching player %d, order %lx because of player %d %s", t, g_searchOf, msg, g_atGate,
                "waits");
        if (msg != 0x84E && g_gateBox) g_gateBox[0x1D8] &= ~0x10;
        return 0;
    }
    if (g_atGate && msg == 0x846) {
        g_searchOf = g_atGate;
        g_searchBy = t;
        g_searchBox = g_gateBox;
        static int lose = Ini("gatelose", 0);
        if (lose-- > 0) {
            Log("test: guard %p never hears the order to search player %d", t, g_atGate);
            return 0;
        }
    }
    // busy with an offender. The gate has already noted "this guard is searching somebody" (+0x69A0); left like that, no gate
    // would ever search anybody again
    if (g_atGate) {
        i = g_atGate;
        if (g->who != i) {
            if ((g->grudge && (g->sees >> g->who & 1)) || Angry(g)) {
                // a gate tells him to search player i
                if (msg == 0x846) {
                    *(u32*)(GameData() + 0x69A0) = 0;
                    if (g_gateBox) g_gateBox[0x1D8] &= ~0x10;
                }
                return 0;
            }
            Turn2(g, i, sender);
        }
        g->last[i] = now;
        About a(i);
        return oSend(t, e, msg, data, sender);
    }
    // somebody busy with an offender hears it too, but stays with his man
    if (g_zoneOf) {
        static int scan = Ini("scan", 1);
        if (msg == METAL && scan && g_zoneOf <= g_n) {
            if ((ScanBusy(g, now) && g->scan != g_zoneOf) || Angry(g) || (!g_scanNow && CheckLate(g_zoneOf))) {
                g->scanNext |= 1 << g_zoneOf;
                g->scanOf[g_zoneOf] = now;
                Log("metal detector: guard %p deals with player %d, the alarm for player %d waits", t, g->who, g_zoneOf);
                return 0;
            }
            g->scan = g_zoneOf;
            g->scanAt = now;
            g->scanned = false;
            g->scanNext &= ~(1 << g_zoneOf);
        }
        if (g->who != g_zoneOf && !(g->grudge && (g->sees >> g->who & 1)) && !Angry(g)) Turn2(g, g_zoneOf, sender);
        About a(g->who);
        return oSend(t, e, msg, data, sender);
    }
    // sent during a player's turn: it is his doing
    if (g_inTurn) {
        bool busy = Opt(O_SHARE) && g->who != g_player && g->grudge >= 4 && ((g->sees >> g->who & 1) || Angry(g)) &&
                    !Nearer(g, g_player, now);
        if (!busy && g->who != g_player && (Doing(g_player) & 0x1000000)) Turn2(g, g_player, sender);
        About a(busy ? g->who : g_player);
        return oSend(t, e, msg, data, sender);
    }
    About a(g->who);
    return oSend(t, e, msg, data, sender);
}

// he is alarmed, but his man has done nothing that he knows of, and another player is attacking or known to him: then it is not
// about his man
static bool Blameless(Guard* g) {
    if (!g_memory || g->grudge || Bad(g->who, g)) return false;
    for (int k = 1; k <= g_n; k++)
        if (k != g->who && Bad(k, g) >= 4) return true;
    return false;
}

static void ScanTurn(Guard* g, DWORD now) {
    if (g->scan) {
        if (Searching(g->geom)) g->scanned = true;
        if (!ScanBusy(g, now)) g->scan = 0, g->scanAt = now;  // from now on: when he was done
    }
    // whoever did not stand still for it is an offender now, and comes first
    if (!g->scan && (now - g->scanAt < 3000 || (g->grudge && (g->sees >> g->who & 1)))) return;
    if (g->scan || !g->scanNext || Angry(g) || (g_fights && Readable(g_fights + 0x4E8, 4) && *(int*)(g_fights + 0x4E8))) return;
    for (int i = 1; i <= g_n; i++) {
        if (!(g->scanNext >> i & 1)) continue;
        if (now - g->scanOf[i] < 1000 && CheckLate(i)) continue;  // the checkpoint has not heard of him yet
        g->scanNext &= ~(1 << i);
        if (Gone(i) || now - g->scanOf[i] > 60000) continue;
        Log("metal detector: guard %p takes player %d now", g->geom, i);
        int was = g_zoneOf;
        g_zoneOf = i;
        g_scanNow = true;
        hSend(g->geom, 0, METAL, 0, 0);
        g_scanNow = false;
        g_zoneOf = was;
        return;
    }
}

static Update_t oGuardUpdate;

static int __fastcall hGuardUpdate(void* t, void* e) {
    Guard* g = g_n > 1 && g_guardFix ? GuardOf((u8*)t) : 0;
    if (!g) return ((int(__fastcall*)(void*, void*))oGuardUpdate)(t, e);
    // four times a second: is one of the others he sees worse? (His own code only watches the player he deals with, e.g. for a
    // drawn gun.)
    DWORD now = GetTickCount();
    g->lives = now;
    if (g->scan || g->scanNext) ScanTurn(g, now);
    if ((g->sees & ~(1 << g->who)) && now - g->look > 250) {
        g->look = now;
        int i = 0, most = -1;
        float near_ = 0;
        for (int k = 1; k <= g_n; k++)
            if (k != g->who && (g->sees >> k & 1)) {
                Notice(g, k);
                int b = Bad(k, g);
                float d = Away(g, k);
                if (b > most || (b == most && d < near_)) most = b, i = k, near_ = d;
            }
        if (i && Rather(g, i, now)) {
            Turn2(g, i, 0);
            About a(i);
            u32 d[3] = { P[i].ref, 0, 0 };
            oSend(t, 0, 0x808, d, 0);
        }
    }
    // His script has chosen an enemy by itself, one he heard or was told of (guide: Alllevels_Armed, SetFightTarget with the
    // source of what he noticed). Then he deals with that player, unless the one he has is in sight and as dangerous.
    if (int k = g_memory ? g->wants : 0) {
        g->wants = 0;
        if (k != g->who && k <= g_n && !Gone(k)) {
            bool keep = (g->sees >> g->who & 1) && Bad(g->who, g) >= max(4, Bad(k, g)) && !Gone(g->who);
            static int said;
            if (said++ < 100)
                Log("guard %p: his script fights player %d, he dealt with player %d%s", t, k, g->who,
                    keep ? " and stays with him" : "");
            if (!keep) {
                Turn2(g, k, 0);
                g->last[k] = now;
                if (g->sees >> k & 1) {
                    About a(k);
                    u32 d[3] = { P[k].ref, 0, 0 };
                    oSend(t, 0, 0x808, d, 0);
                }
            } else if (g->known[g->who] && g->var && now - g->varAt < 2000 && Readable(g->var, 0x50))
                g->var[0x13] = g->fights = P[g->who].ref, g->var[6] = g->known[g->who];
        }
    }
    CountFor(0, 0);
    g->alarm = ((u8*)t)[0x930] ? 0 : *(float*)((u8*)t + 0x92C);  // guide: m_fTension, m_bDecayTension
    static int said;
    if (g->alarm <= 10) {
        if (g->mad) {
            if (said++ < 200)
                Log("guard %p has calmed down about player %d, %.1f s after he last saw him", t, g->mad,
                    (now - g->last[g->mad]) / 1000.0f);
            g->mad = g->grudge = 0;
            memset(g->worst, 0, sizeof g->worst);
        }
    } else if (!g->mad && !Blameless(g) && ((g->sees >> g->who & 1) || (g->last[g->who] && now - g->last[g->who] < TRACK))) {
        g->mad = g->who;
        if (said++ < 200) Log("guard %p is after player %d (alarm %.0f, bad %d)", t, g->who, g->alarm, Bad(g->who, g));
    }
    int r, drag = DraggedBy(t);
    {
        About a(drag ? drag : g->who);
        r = ((int(__fastcall*)(void*, void*))oGuardUpdate)(t, e);
    }
    CountFor(HurtBy(t), g->who);
    return r;
}
