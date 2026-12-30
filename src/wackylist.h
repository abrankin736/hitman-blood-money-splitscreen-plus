// The wacky upgrades (wishes of the owner, 27 December): their names and signs. What they do: wacky.h, wackyhits.h, minekinds.h.
// The boxes on the pages under Cheats stand in the same order (options.h, from O_W on).
enum {
    W_PUSH,
    W_LUCKY,
    W_HOLE,
    W_COINS,
    W_HEADS,
    W_BLAST,
    W_CANNON,
    W_ZOMBIE,
    W_SWAP,
    W_SLEEPY,
    W_MAGNET,
    W_RICOCHET,
    W_VAMPIRE,  // rounds
    W_SHARED,
    W_PARTY,
    W_GOLDEN,
    W_ENDLESS,
    W_HAIR,  // rounds and guns
    W_BOUNCY,
    W_FREEZE,
    W_PARTYMINE,
    W_CHAIN,  // mines
    W_SWAPCOIN,
    W_BLASTCOIN,
    W_SECOND,
    W_RUBBER,  // coins, on the player
    W_DECOY,
    W_ROULETTE,
    W_GHOST,
    W_TINY,
    W_SLOWHEAD,
    W_KEY,
    W_ZOMBIEDART,  // guns, on the player, everything else
    W_DUCK,
    W_GIANT,
    W_TRUTH,
    W_ENERGY,
    W_MOON,
    W_POCKETS,
    W_HIDE,
    W_CLOTHES,
    W_GRAVITY,
    W_RAMPAGE,
    W_ARMED,
    W_XRAY,
    W_DRILL,
    W_TELE,
    W_N
};

static const struct {
    const char *name, *does;
    int sign;
} WACKY[W_N] = { { "Big push", "Whoever is shoved flies", 335 },
                 { "Lucky bullets", "Every hit does something else", 362 },
                 { "Black hole mine", "Pulls everybody in, then explodes", 370 },
                 { "Coin rain", "One throw, twenty coins", 366 },
                 { "Big heads", "Everybody has one", 335 },
                 { "Explosive rounds", "They explode where they hit", 360 },
                 { "Cannon rounds", "Whoever is hit flies", 360 },
                 { "Zombie rounds", "Whoever is hit becomes a zombie", 335 },
                 { "Swap rounds", "You swap places", 335 },
                 { "Sleepy rounds", "Whoever is hit falls asleep", 367 },
                 { "Magnet rounds", "Whoever is hit flies to you", 335 },
                 { "Ricochet rounds", "They hit somebody else as well", 335 },
                 { "Vampire rounds", "Every hit heals you", 336 },
                 { "Shared pain", "Everybody nearby feels it too", 336 },
                 { "Party rounds", "Up in the air, with coins", 366 },
                 { "Golden gun", "One hit is enough", 359 },
                 { "Endless magazine", "Never empty", 362 },
                 { "Hair trigger", "Three times as fast", 363 },
                 { "Bouncy mine", "Hops about, then explodes", 370 },
                 { "Freeze mine", "Holds everybody for 10 seconds", 370 },
                 { "Party mine", "Everybody up in the air", 370 },
                 { "Chain mines", "One sets off all of yours", 370 },
                 { "Swap coin", "You go where it lands", 366 },
                 { "Exploding coin", "Explodes where it lands", 366 },
                 { "Second life", "Once per mission", 336 },
                 { "Rubber vest", "Shots do little and push the shooter away", 365 },
                 { "Decoy rounds", "People go and look where they land", 335 },
                 { "Gun roulette", "Every kill brings another gun", 335 },
                 { "Ghost suit", "Nobody sees you for 10 seconds when you are badly hurt", 335 },
                 { "Tiny 47s", "All players are half as tall", 335 },
                 { "Slow head shots", "Slow motion for a moment", 335 },
                 { "Skeleton key", "Opens every lock and passes card checks", 337 },
                 { "Zombie syringe", "The syringe makes a zombie", 367 },
                 { "Rubber duck", "People come to it, then it explodes", 370 },
                 { "Giant coin", "Knocks out everybody where it lands", 366 },
                 { "Truth syringe", "Every lock opens for 2 minutes", 367 },
                 { "Energy drink", "Painkillers make you very fast for 20 seconds", 336 },
                 { "Moon boots", "No fall hurts you", 368 },
                 { "Bottomless pockets", "Large weapons fit in as well", 369 },
                 { "Hide anything", "No search finds your weapons", 369 },
                 { "Quick change", "New clothes in a moment", 364 },
                 { "Low gravity", "Bodies and thrown things float", 335 },
                 { "Rampage rounds", "The one you hit shoots at everybody", 335 },
                 { "Everybody armed", "Civilians shoot back", 335 },
                 { "X-ray scope", "See everybody through walls", 335 },
                 { "Drill rounds", "Bullets go through walls", 359 },
                 { "Teleport rounds", "You go where the bullet lands", 335 } };

static bool WackyHas(int i, int k);  // wacky.h

static bool WackySays(int i, int k, const char* what = "") {  // for the log: this one has just done something (the first times)
    static int said[W_N];
    if (said[k]++ < 6) Log("wacky: '%s' of player %d %s", WACKY[k].name, i, what);
    return true;
}
