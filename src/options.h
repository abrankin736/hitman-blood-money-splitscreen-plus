// What the players can switch on and off themselves, on pages of the game's own Options menu (menu.h). Kept in options.ini
// beside the dll, because splitscreen.ini is written anew by every test run; a test can force one with its key in
// splitscreen.ini.
// steps: empty = a box to tick; * = something that is done when it is chosen (a name to type); otherwise a slider with a word for
// every step. Words that begin with a digit are the value itself ("150 %" = 150), otherwise the value is the
// place in the list.
enum {
    PG_SPLIT, PG_RACE, PG_EXTRA, PG_MODES, PG_ARMS, PG_NAMES, PG_RULES, PG_SCREEN, PG_WAYS, PG_PICTURE, PG_SIZES, PG_PLAY,
    PG_FIXES, PG_PADS, PG_BUTTONS, PG_LOOK, PG_POINTS, PG_CHEATS, PG_SPECIAL, PG_MUSIC, PG_WACKY, PG_WSHOTS, PG_WGUNS, PG_WMINES,
    PG_WTHINGS, PG_WBODY, PG_WREST, PG_RAND, PG_FX, PG_RSND, PG_N
};

static const char* const PAGE[PG_N] = {
    "Split screen",      "Contracts",  "Enhancements", "Game modes",      "Weapons and upgrades",
    "Names and colours", "Team rules", "Views",        "Allowed methods", "Picture",
    "Menus and display", "Gameplay",   "Bug fixes",    "Controllers",     "Controller buttons",
    "Look settings",     "Points",     "Cheats",       "Special rounds",  "Music",
    "Wacky upgrades",    "Rounds",     "Guns",         "Mines",           "Coins and tools",
    "On the player",     "Whole game", "Randomiser",   "Effects",         "Sounds"
};
// opened from which page (-1: from the game's own options), in this order below the page's own rows.
static const int UNDER[PG_N] = { -1,       PG_MODES, -1,       -1,       -1,       PG_SPLIT, PG_SPLIT, PG_SPLIT,
                                 PG_RACE,  PG_EXTRA, PG_EXTRA, PG_EXTRA, -1,       -1,       PG_PADS,  PG_PADS,
                                 PG_RACE,  -1,       PG_RACE,  PG_EXTRA, PG_ARMS,  PG_WACKY, PG_WACKY, PG_WACKY,
                                 PG_WACKY, PG_WACKY, PG_WACKY, PG_MODES, PG_EXTRA, PG_RAND };
// the entries in the game's own options, in their order (agreed with the owner, 30 December, report 190). By a letter from A on,
// so these have to be among the first 26 pages
static const int TOPS[] = { PG_SPLIT, PG_PADS, PG_MODES, PG_EXTRA, PG_ARMS, PG_FIXES, PG_CHEATS };

enum {
    O_PLAYERS, O_PAD1, O_REVIVE, O_FAILS, O_SLOW, O_EXIT, O_HURT, O_WARN, O_SHARE, O_OWNFILM, O_LAYOUT, O_LIVEMAP, O_CONTRACT,
    O_RULES, O_POINTS, O_SAMEMAP, O_TIME, O_ANYWAY, O_GIVEN, O_OTHER, O_TOP, O_STOP, O_SEEN, O_OWN, O_PLACES, O_WAY, O_WAYLAST =
    O_WAY + 7, O_INV, O_FILMS, O_AUTOSAVE, O_TURN, O_TURNLAST = O_TURN + 3, O_INVERT, O_INVERTLAST = O_INVERT + 3, O_SHAKE,
    O_SHAKELAST = O_SHAKE + 3, O_SWAP, O_SWAPSTART, O_SLIM, O_LOD, O_FINE, O_SHARP, O_BRIGHT, O_CONTRAST, O_COLOUR, O_SHARPER,
    O_BLOOD, O_RANK, O_CLOCK, O_UISCALE, O_HUDSCALE, O_RED, O_FOV, O_BODIES, O_APART, O_FIXFLOOR, O_FIXPICK, O_FIXBRIBE,
    O_FIXBEST, O_FIXTIME, O_UPDATE, O_NAME, O_NAMELAST = O_NAME + 3, O_SUIT, O_SUITLAST = O_SUIT + 3, O_GLOVES, O_TAGS,
    O_MAPNAMES, O_RECORDS, O_BPLAYER, O_BTN, O_BTNLAST = O_BTN + 10, O_CMONEY, O_CGUNS, O_CUPGRADES, O_CAMMO, O_CGOD, O_CQUIET,
    O_CMISSIONS, O_KIT, O_FIXMUSIC, O_TEAMTHEME, O_SKIN, O_WEAR, O_KITALL, O_ZOMBIES, O_RANKWHY, O_SPECIAL, O_SP, O_SPLAST = O_SP
    + 8, O_QUICK, O_WIDEBRIEF, O_RESULTS, O_MUSIC, O_MUSICLOUD, O_MUSICEND, O_OWNLOAD, O_VEST, O_WALL, O_WSURPRISE, O_W, O_WLAST =
    O_W + 46, O_NEWHUD, O_SIGNS, O_STARTUP, O_CORNER, O_LEAN, O_DISARM, O_MOREUP, O_BUMP, O_OWNMONEY, O_OWNPAY, O_OWNUP, O_ALLUP,
    O_UNHEARD, O_LISTEN, O_RAND, O_RALLBOX, O_RTARGETS, O_RPLACE, O_RKIT, O_RPLUS, O_RPLUSALL, O_RGEAR, O_RWACKY, O_RLEVEL,
    O_RLOOKS, O_RBODY, O_RWORN, O_RALIKE, O_RKINDS, O_RMOVES, O_RARMS, O_RLYING, O_RMELEE, O_RMUSIC, O_RSHOTS, O_RVOICES,
    O_RLINES, O_RNOISE, O_RSALL, O_RSGUNS, O_RSSPEECH, O_RSSTEPS, O_RSHITS, O_RSTHINGS, O_RSBEASTS, O_RSPLACES, O_RSMENUS,
    O_RSSAME, O_RCHOSEN, O_RSTORY, O_RDEATH, O_RAGAIN, O_RNEXT, O_RNUMBER, O_FXCOLOUR, O_FXGLOW, O_FXGRAIN, O_FXFAR, O_FXLAST,
    O_FXSOFT, O_FXEDGE, O_N
};

#define TURNWORDS "50 %|75 %|100 %|125 %|150 %|200 %"
#define SUITWORDS                                                                                                                \
    "Original|Charcoal|Grey|Light grey|White|Beige|Navy|Royal blue|Sky blue|Turquoise|Teal|Green|Lime|Olive|Brown|Gold|Yellow|Orange|Red|Burgundy|Pink|Magenta|Purple|Lilac|Black|Cream|Coral|Mint|Dark green|Cyan|Electric blue|Indigo|Violet|Old rose|Copper|Neon green"
static int g_naming;
static void NameStart(int i), NamesLoad(), BtnLoad();  // names.h: whose name is being changed

// clang-format off
static struct Option { int page; const char *key, *text; int on; const char* steps; } g_opt[O_N] = {
    { PG_SPLIT, "players", "Players (needs restart)", 4, "1|2|3|4" },
    { PG_SPLIT, "pad1", "Player 1 controls", 0, "Keyboard and mouse|Controller" },
    { PG_RULES, "revive", "Revives per player", 1, "None|Unlimited|One|Two|Three|Five" },      // the value is the place in the list (REVIVES, dying.h); 1 was "on" when it was a box
    { PG_RULES, "fails", "Mission fails", 0, "If anyone dies|If everyone dies" },      // the dead watch the others (dying.h, WatchFrame)
    { PG_RULES, "slowmo", "Slow motion when down", 0, "" },
    { PG_RULES, "together", "All players needed at exit", 0, "" },
    { PG_RULES, "hurt", "Friendly fire", 1, "" },
    { PG_RULES, "warn", "One warning guard per player", 1, "" },
    { PG_RULES, "share", "Guards split up", 1, "" },
    { PG_SCREEN, "ownfilm", "Cutscenes only for one player", 1, "" },
    { PG_SCREEN, "layout", "Screen with 2 players", 0, "Side by side|Top and bottom" },      // Stacked(), enter_view.h
    { PG_SCREEN, "livemap", "Empty view with 3 players", 1, "Black|Live map" },      // livemap.h
    { PG_RACE, "contracts", "Contracts mode", 0, "" },
    { PG_RACE, "racerules", "Type", 0, "Kill and escape|First to kill|Elusive target" },
    { PG_POINTS, "racepoints", "Points to win", 10, "1|2|3|5|7|10|15|20" },
    { PG_RACE, "samemap", "Keep the map", 0, "" },
    { PG_WAYS, "racetime", "Any method after", 5, "1 minute|2 minutes|3 minutes|5 minutes|10 minutes|20 minutes" },
    { PG_RACE, "raceany", "Any method counts", 0, "" },      // wish of the owner, 27 December
    { PG_POINTS, "racegiven", "Given method", 2, "1 point|2 points|3 points|5 points" },      // wish of the owner, 27 December: two for the given method, one for any other
    { PG_POINTS, "raceother", "Any other method", 2, "-1 point|No points|1 point|2 points|3 points" },      // the place in the list; points: one less (Worth, contracts.h)
    { PG_POINTS, "racetop", "Escape with the top rank", 1, "No extra|+1 point|+2 points|+3 points" },
    { PG_POINTS, "racestop", "Stop the marked player", 1, "No points|1 point|2 points|3 points" },
    { PG_RACE, "raceseen", "Show last seen (Elusive target)", 0, "" },      // off: only who and how (wish of the owner, 24 December)
    { PG_RACE, "owntarget", "Own target for each player", 0, "" },
    { PG_RACE, "places", "Random starting places", 0, "Off|Public areas|In disguise|Anywhere" },      // RandomPlaces, deeds.h; 1 was "on" when it was a box
    { PG_WAYS, "way1", "Gun", 1, "" }, { PG_WAYS, "way2", "Headshot", 1, "" }, { PG_WAYS, "way3", "Fiber wire", 1, "" }, { PG_WAYS, "way4", "Poison syringe", 1, "" },
    { PG_WAYS, "way5", "Melee weapon", 1, "" }, { PG_WAYS, "way6", "Thrown item", 1, "" }, { PG_WAYS, "way7", "Accident", 1, "" }, { PG_WAYS, "way8", "Bomb", 1, "" },
    { PG_PLAY, "owninv", "Inventory without pausing", 1, "" },
    { PG_PLAY, "skip", "Skip cutscenes", 0, "" },
    { PG_PLAY, "autosave", "Save after every mission", 1, "" },      // autosave.h
    { PG_LOOK, "turn1", "Look speed of player 1", 100, TURNWORDS }, { PG_LOOK, "turn2", "Look speed of player 2", 100, TURNWORDS }, { PG_LOOK, "turn3", "Look speed of player 3", 100, TURNWORDS }, { PG_LOOK, "turn4", "Look speed of player 4", 100, TURNWORDS },
    { PG_LOOK, "inverty1", "Invert look of player 1", 0, "" }, { PG_LOOK, "inverty2", "Invert look of player 2", 0, "" }, { PG_LOOK, "inverty3", "Invert look of player 3", 0, "" }, { PG_LOOK, "inverty4", "Invert look of player 4", 0, "" },
    { PG_PADS, "shake1", "Vibration of player 1", 1, "" }, { PG_PADS, "shake2", "Vibration of player 2", 1, "" }, { PG_PADS, "shake3", "Vibration of player 3", 1, "" }, { PG_PADS, "shake4", "Vibration of player 4", 1, "" },
    { PG_PADS, "swap", "Assign controllers", 0, "!" },
    { PG_PADS, "swapstart", "Assign at mission start", 1, "" },
    { PG_PICTURE, "slim", "Simpler shadows", 0, "" },
    { PG_PICTURE, "lod", "Simpler distant models", 0, "" },
    { PG_PICTURE, "finepeople", "Full detail for people far away", 0, "" },      // lod.h; wish of the owner, 30 December
    { PG_PICTURE, "sharp", "Sharp distant surfaces", 1, "" },      // the game's own MaxAnisotropy (sharp.h)
    { PG_PICTURE, "brightness", "Brightness", 100, "70 %|80 %|90 %|100 %|110 %|120 %|130 %|140 %|150 %|175 %|200 %" },      // picture.h
    { PG_PICTURE, "contrast", "Contrast", 100, "70 %|80 %|90 %|100 %|110 %|120 %|130 %|140 %|150 %" },
    { PG_PICTURE, "saturation", "Colour strength", 100, "0 %|25 %|50 %|75 %|90 %|100 %|110 %|120 %|130 %|150 %" },
    { PG_PICTURE, "sharpness", "Sharpness", 0, "Original|Low|Medium|High" },
    { PG_PICTURE, "blood", "More blood marks", 0, "" },      // blood.h
    { PG_SIZES, "rank", "Show current rank", 1, "" },
    { PG_SIZES, "clock", "Mission timer", 0, "Off|One for all|In every view" },      // clock.h
    { PG_SIZES, "uiscale", "Menu size", 1, "Original|Scaled to screen|Large|Largest" },
    { PG_SIZES, "hudscale", "In-game display size", 1, "Original|Scaled to screen|Large|Largest" },
    { PG_FX, "redscreen", "Red death screen", 1, "" },      // off: no red picture, and the last picture is never mixed into the new one either (keep.h)
    { PG_PICTURE, "fov", "Field of view", 0, "Original|70 degrees|80 degrees|90 degrees|95 degrees|100 degrees|105 degrees|110 degrees" },      // FOVS, camera.h; the original is 86
    { PG_PICTURE, "bodies", "Bodies falling at once", 24, "12 (original)|16|24|32" },      // ragdolls.h
    { PG_SIZES, "apart", "Keep names apart", 1, "" },      // over the heads (names.h) and on the map (onmap.h)
    { PG_FIXES, "fixfloor", "No falling through floors", 1, "" }, { PG_FIXES, "fixpick", "Best lock pick works", 1, "" },      // fixes.h
    { PG_FIXES, "fixbribe", "Bribes need enough money", 1, "" }, { PG_FIXES, "fixbest", "Keep the best mission result", 1, "" },
    { PG_FIXES, "fixtime", "Game timing", 2, "Original|Like 30 fps|Like 60 fps" },      // timing.h
    { PG_EXTRA, "updates", "Check for updates", 1, "Off|On" },      // update.h; a slider, because the game has only so many pictures of boxes
    { PG_NAMES, "name1", "Name of player 1", 0, "*" }, { PG_NAMES, "name2", "Name of player 2", 0, "*" }, { PG_NAMES, "name3", "Name of player 3", 0, "*" }, { PG_NAMES, "name4", "Name of player 4", 0, "*" },
    { PG_NAMES, "suit1", "Colours of player 1", 0, SUITWORDS }, { PG_NAMES, "suit2", "Colours of player 2", 0, SUITWORDS }, { PG_NAMES, "suit3", "Colours of player 3", 0, SUITWORDS }, { PG_NAMES, "suit4", "Colours of player 4", 0, SUITWORDS },      // his suit (suits.h) and everything written about him (names.h, ColourOf)
    { PG_NAMES, "gloves", "Gloves and shoes in player colour", 1, "" },      // suits.h
    { PG_NAMES, "tags", "Show names", 1, "" },
    { PG_NAMES, "mapnames", "Show names on the map", 1, "" },      // onmap.h
    { PG_SPLIT, "records", "Player statistics", 0, "!" },      // "!": opens something
    { PG_BUTTONS, "btnplayer", "Player", 1, "1|2|3|4" },      // whose buttons the rows show. "?": a button is chosen, in the order of BTN (pads.h)
    { PG_BUTTONS, "btn0", "Fire", 0, "?" }, { PG_BUTTONS, "btn1", "Reload", 0, "?" }, { PG_BUTTONS, "btn2", "Sneak", 0, "?" }, { PG_BUTTONS, "btn3", "Map, lean (hold)", 0, "?" }, { PG_BUTTONS, "btn4", "Use", 0, "?" }, { PG_BUTTONS, "btn5", "Pick up", 0, "?" },
    { PG_BUTTONS, "btn6", "Holster, inventory", 0, "?" }, { PG_BUTTONS, "btn7", "Drop", 0, "?" }, { PG_BUTTONS, "btn8", "Throw (hold)", 0, "?" }, { PG_BUTTONS, "btn9", "Camera, point (hold)", 0, "?" }, { PG_BUTTONS, "btn10", "Standard buttons", 0, "?" },
    { PG_CHEATS, "cheatmoney", "Unlimited money", 0, "" }, { PG_CHEATS, "cheatguns", "All weapons", 0, "" },      // cheats.h
    { PG_CHEATS, "cheatupgrades", "All upgrades for sale", 0, "" }, { PG_CHEATS, "cheatammo", "Unlimited ammunition", 0, "" },
    { PG_CHEATS, "cheatgod", "Cannot be hurt", 0, "Off|Everyone|Player 1|Player 2|Player 3|Player 4" },
    { PG_CHEATS, "cheatquiet", "No notoriety", 0, "" }, { PG_CHEATS, "cheatmissions", "All missions", 0, "" },
    { PG_ARMS, "randomkit", "Random loadout", 0, "Off|Contracts only|Always" },      // kit.h
    { PG_FIXES, "fixmusic", "Bars keep their music", 1, "" },       // music.h, any47.h
    { PG_NAMES, "teamtheme", "Team theme", 0, "Off|Sonic|Mario|Shrek|Turtles|Ghosts|Neon|Noir" }, { PG_NAMES, "skin", "Skin colours", 1, "" }, { PG_NAMES, "wear", "Disguise colours", 0, "Original|Tinted|Full" },      // looks.h
    { PG_ARMS, "randomkitall", "All weapons in random loadout", 0, "" },      // kit.h; wish of the owner, 27 December
    { PG_CHEATS, "zombies", "Zombies", 0, "" },      // zombies.h
    { PG_SIZES, "rankwhy", "Explain rank changes", 1, "" },      // RankWhy, contracttext.h; wish of the owner, 27 December
    { PG_SPECIAL, "specials", "How often", 0, "Off|Random|Every round|Every 2nd round|Every 3rd round|Every 5th round" },      // special.h, in the order of SR_
    { PG_SPECIAL, "sp1", "Zombies", 1, "" }, { PG_SPECIAL, "sp2", "Double points", 1, "" }, { PG_SPECIAL, "sp3", "Lucky dip", 1, "" },
    { PG_SPECIAL, "sp4", "One hit", 1, "" }, { PG_SPECIAL, "sp5", "Silent", 1, "" }, { PG_SPECIAL, "sp6", "Blackout", 1, "" },
    { PG_SPECIAL, "sp7", "Identical", 1, "" }, { PG_SPECIAL, "sp8", "No guns", 1, "" }, { PG_SPECIAL, "sp9", "Open season", 1, "" },
    { PG_PLAY, "quickkill", "Quick wire and syringe", 0, "" },      // quick.h; wish of the owner, 27 December
    { PG_SIZES, "widebrief", "Full screen briefing, weapons", 1, "" },      // brief.h; wish of the owner, 27 December
    { PG_SIZES, "newresults", "New results pages", 1, "" },      // results.h; wish of the owner, 27 December
    { PG_MUSIC, "mymusic", "Music", 0, "Game only|Mixed|Mine only" },      // mine.h
    { PG_MUSIC, "mymusicloud", "Volume of my music", 100, "25 %|50 %|75 %|100 %|125 %|150 %|200 %" },
    { PG_MUSIC, "mymusicend", "Play songs to the end", 0, "" },      // mine.h; wish of the owner, 31 December
    { PG_RULES, "ownload", "Own loadout for each player", 0, "" },      // packs.h; wish of the owner, 27 December
    { PG_ARMS, "vests", "Vests work under disguises", 1, "" },      // felt.h; wish of the owner, 27 December
    { PG_WACKY, "wackyall", "All of them", 0, "" }, { PG_WACKY, "wackydraw", "Surprise me", 0, "" },      // wacky.h, in the order of W_
    { PG_WBODY, "wackypush", "Big push", 0, "" },
    { PG_WSHOTS, "wackyluck", "Lucky bullets", 0, "" },
    { PG_WMINES, "wackyhole", "Black hole mine", 0, "" },
    { PG_WTHINGS, "wackycoins", "Coin rain", 0, "" },
    { PG_WREST, "wackyheads", "Big heads", 0, "" },
    { PG_WSHOTS, "wackyblast", "Explosive rounds", 0, "" },
    { PG_WSHOTS, "wackycannon", "Cannon rounds", 0, "" },
    { PG_WSHOTS, "wackyzombie", "Zombie rounds", 0, "" },
    { PG_WSHOTS, "wackyswap", "Swap rounds", 0, "" },
    { PG_WSHOTS, "wackysleepy", "Sleepy rounds", 0, "" },
    { PG_WSHOTS, "wackymagnet", "Magnet rounds", 0, "" },
    { PG_WSHOTS, "wackyricochet", "Ricochet rounds", 0, "" },
    { PG_WSHOTS, "wackyvampire", "Vampire rounds", 0, "" },
    { PG_WREST, "wackyshared", "Shared pain", 0, "" },
    { PG_WSHOTS, "wackyparty", "Party rounds", 0, "" },
    { PG_WGUNS, "wackygolden", "Golden gun", 0, "" },
    { PG_WGUNS, "wackyendless", "Endless magazine", 0, "" },
    { PG_WGUNS, "wackyhair", "Hair trigger", 0, "" },
    { PG_WMINES, "wackybouncy", "Bouncy mine", 0, "" },
    { PG_WMINES, "wackyfreeze", "Freeze mine", 0, "" },
    { PG_WMINES, "wackypartymine", "Party mine", 0, "" },
    { PG_WMINES, "wackychain", "Chain mines", 0, "" },
    { PG_WTHINGS, "wackyswapcoin", "Swap coin", 0, "" },
    { PG_WTHINGS, "wackyblastcoin", "Exploding coin", 0, "" },
    { PG_WBODY, "wackysecond", "Second life", 0, "" },
    { PG_WBODY, "wackyrubber", "Rubber vest", 0, "" },
    { PG_WSHOTS, "wackydecoy", "Decoy rounds", 0, "" },
    { PG_WGUNS, "wackyroulette", "Gun roulette", 0, "" },
    { PG_WBODY, "wackyghost", "Ghost suit", 0, "" },
    { PG_WREST, "wackytiny", "Tiny 47s", 0, "" },
    { PG_WREST, "wackyslow", "Slow head shots", 0, "" },
    { PG_WTHINGS, "wackykey", "Skeleton key", 0, "" },
    { PG_WTHINGS, "wackydart", "Zombie syringe", 0, "" },
    { PG_WMINES, "wackyduck", "Rubber duck", 0, "" },
    { PG_WTHINGS, "wackygiant", "Giant coin", 0, "" },
    { PG_WTHINGS, "wackytruth", "Truth syringe", 0, "" },
    { PG_WBODY, "wackyenergy", "Energy drink", 0, "" },
    { PG_WBODY, "wackymoon", "Moon boots", 0, "" },
    { PG_WBODY, "wackypockets", "Bottomless pockets", 0, "" },
    { PG_WBODY, "wackyhide", "Hide anything", 0, "" },
    { PG_WTHINGS, "wackyclothes", "Quick change", 0, "" },
    { PG_WREST, "wackygravity", "Low gravity", 0, "" },
    { PG_WSHOTS, "wackyrampage", "Rampage rounds", 0, "" },
    { PG_WREST, "wackyarmed", "Everybody armed", 0, "" },
    { PG_WREST, "wackyxray", "X-ray scope", 0, "" },
    { PG_WSHOTS, "wackydrill", "Drill rounds", 0, "" },
    { PG_WSHOTS, "wackytele", "Teleport rounds", 0, "" },
    { PG_SIZES, "newhud", "New display and menus", 1, "" },      // hud.h, inv.h, pausepage.h; wish of the owner, 28 December
    { PG_SIZES, "signs", "Button signs", 0, "By controller|Xbox|PlayStation|Nintendo|Steam Deck" },      // MakeOf, hud.h; wish of the owner, 30 December
    { PG_PLAY, "skipstart", "Skip start-up videos", 0, "" },      // movie.h, mainmenu.h; wish of the owner, 28 December
    { PG_SIZES, "cornermap", "Small map in the corner", 0, "" },      // cornermap.h; wish of the owner, 27 December
    { PG_PLAY, "lean", "Lean around corners", 0, "" },      // lean.h; cut content, wish of the owner, 29 December
    { PG_PLAY, "disarm", "The albino disarms bombs", 0, "" },      // disarm.h; the same
    { PG_ARMS, "moreupgrades", "More upgrades", 1, "" },      // solo.h; wish of the owner, 29 December
    { PG_RULES, "bump", "Players bump into each other", 0, "" },      // four.h; wish of the owner, 29 December
    { PG_RULES, "ownmoney", "Own money for each player", 0, "" },      // purse.h; wish of the owner, 29 December
    { PG_RULES, "ownpay", "Own money: mission pay", 0, "By own rating|The same for all" },      // purse.h; wish of the owner, 29 December
    { PG_RULES, "ownup", "Own upgrades for each player", 0, "" },      // bought.h; wish of the owner, 29 December
    { PG_ARMS, "allup", "All upgrades available", 0, "As in the original|After 8 missions|After 6 missions|After 4 missions|After 2 missions|From the start" },      // AllForSale, cheats.h; wish of the owner, 29 December
    { PG_MUSIC, "unheard", "Unused music", 0, "" },      // unheard.h; wish of the owner, 29 December
    { PG_MUSIC, "listen", "Listen to music", 0, "!" },      // listen.h; the same
    { PG_RAND, "randomiser", "Randomiser in the mission list", 0, "" },      // randomiser.h; wish of the owner, 29 December, all of this page
    { PG_RAND, "randall", "All boxes on or off", 0, "!" },
    { PG_RAND, "randtarget", "Targets", 4, "The original ones|One|Two|Three|One to three" },
    { PG_RAND, "randplace", "Starting place", 1, "" }, { PG_RAND, "randkit", "Your weapons", 1, "" },
    { PG_RAND, "randplus", "Upgrades on them", 1, "" },      // wish of the owner, 30 December
    { PG_RAND, "randplusall", "Upgrades on guns you find", 1, "" },      // wishes of the owner, 30 December, both
    { PG_RAND, "randgear", "Upgrades on items", 1, "" },               // report 210
    { PG_RAND, "randwacky", "Wacky upgrades among them", 0, "" },
    { PG_RAND, "randlevel", "Something wacky for the whole level", 0, "" },      // report 221
    { PG_RAND, "randlooks", "Looks of everybody", 1, "" },
    { PG_RAND, "randbody", "47's body", 0, "" },      // issue 114, likeness.h
    { PG_RAND, "randworn", "47's body in disguises", 0, "" },  // issue 129
    { PG_RAND, "randalike", "47 among the people", 0, "" },
    { PG_RAND, "randkinds", "Who people are", 0, "" },      // kinds.h
    { PG_RAND, "randmoves", "Ways of moving", 1, "" },      // wish of the owner, 30 December
    { PG_RAND, "randarms", "Weapons of people", 1, "" },
    { PG_RAND, "randlying", "Guns lying around", 1, "" },
    { PG_RAND, "randmelee", "Melee weapons lying around", 1, "" },      // wish of the owner, 30 December
    { PG_RSND, "randmusic", "Music", 1, "Original|Same mood|Anything" }, { PG_RSND, "randshots", "Sounds of guns", 1, "" },      // the same
    { PG_RSND, "randvoices", "Voices", 1, "" }, { PG_RSND, "randlines", "What people say", 0, "" },      // the same (voices.h)
    { PG_RSND, "randnoise", "Other sounds", 1, "Original|Same kind|Anything" },                               // report 209
    // anysound.h; report 228, in the order of its kinds
    { PG_RSND, "randsounds", "Every sound can be any other", 0, "" },
    { PG_RSND, "rsguns", "  Guns and explosions", 1, "" }, { PG_RSND, "rsspeech", "  Voice lines", 1, "" },
    { PG_RSND, "rssteps", "  Steps and clothes", 1, "" }, { PG_RSND, "rshits", "  Hits and cries", 1, "" },
    { PG_RSND, "rsthings", "  Doors and things", 1, "" }, { PG_RSND, "rsbeasts", "  Animals", 1, "" },
    { PG_RSND, "rsplaces", "  Background", 1, "" }, { PG_RSND, "rsmenus", "  Menus and display", 1, "" },
    { PG_RSND, "rssame", "  Drawn", 0, "Every time anew|Once for the mission" },
    { PG_RAND, "randchosen", "Randomise normal missions too", 0, "" },
    { PG_RAND, "randstory", "First and last mission too", 0, "" },
    { PG_RAND, "randdeath", "When everyone dies", 0, "Try again|Another mission" },
    { PG_RAND, "randagain", "On restart", 0, "Everything the same|Drawn anew" },
    { PG_RAND, "randnext", "After a mission", 0, "Mission list|Next mission" },
    { PG_RAND, "randnumber", "Run number", 0, "*" },
    // effects.h; wish of the owner, 30 December
    { PG_FX, "fxcolour", "Colour correction", 0, "Original|Half|Off" },
    { PG_FX, "fxglow", "Glow", 0, "Original|Half|Off" },
    { PG_FX, "fxgrain", "Film grain", 0, "Original|Half|Off" },
    { PG_FX, "fxfar", "Distance blur", 0, "Original|Half|Off" },
    { PG_FX, "fxlast", "Motion blur", 0, "Original|Half|Off" },
    { PG_FX, "fxsoft", "Glare", 0, "Original|Half|Off" },
    { PG_FX, "fxedge", "Colour fringes", 0, "Original|Half|Off" },
};

// clang-format on
// has a value, chosen on a screen of its own (suitpick.h): the game's slider has room for eight words only (guide:
// ZGUISliderText, m_sTextValues), a ninth ends the game (run suit3)
static bool Picked(const Option& o) { return &o >= g_opt + O_SUIT && &o <= g_opt + O_SUITLAST; }

static bool Row(const Option& o) { return *o.steps == '*' || *o.steps == '!' || *o.steps == '?'; }  // no value of its own

static bool Opt(int k) { return g_opt[k].on != 0; }

static int OptNum(int k) { return g_opt[k].on; }

// the word of a step and its value; -1: there is no such step
static int OptWord(const Option& o, int step, char* w = 0, int size = 0) {
    const char* p = o.steps;
    if (Row(o)) return -1;
    for (int i = 0; i < step && p; i++)
        if ((p = strchr(p, '|')) != 0) p++;
    if (!p || !*p) return -1;
    const char* e = strchr(p, '|');
    if (w) {
        int n = min(size - 1, e ? (int)(e - p) : (int)strlen(p));
        memcpy(w, p, n);
        w[n] = 0;
    }
    return *o.steps >= '0' && *o.steps <= '9' ? atoi(p) : step;
}

static int OptSteps(const Option& o) {
    int n = 0;
    while (OptWord(o, n) >= 0) n++;
    return n;
}

// where the slider stands
static int OptStep(const Option& o) {
    int s = 0;
    for (int i = 0, v; (v = OptWord(o, i)) >= 0; i++)
        if (v <= o.on) s = i;
    return s;
}

// a test run never touches the players' own choice
static void OptFile(char* p) { sprintf_s(p, MAX_PATH, "%s\\%s", g_dir, Ini("bot", 0) ? "options_test.ini" : "options.ini"); }

static void OptSay(const Option& o) {
    char w[40] = "";
    if (Row(o)) return;
    if (*o.steps) OptWord(o, OptStep(o), w, 40);
    Log("option %s: %s", o.key, *o.steps ? w : o.on ? "on" : "off");
}

static void OptLoad() {
    char p[MAX_PATH];
    OptFile(p);
    if (Ini("bot", 0) && !Ini("keepopt", 0)) DeleteFileA(p);
    NamesLoad();
    BtnLoad();
    // up to 23 December one setting was for both
    if ((int)GetPrivateProfileIntA("options", "hudscale", -1, p) < 0 && !GetPrivateProfileIntA("options", "uiscale", 1, p))
        WritePrivateProfileStringA("options", "hudscale", "0", p);
    else if ((int)GetPrivateProfileIntA("options", "hudscale", -1, p) < 0)
        WritePrivateProfileStringA("options", "hudscale", "1", p);
    // up to 24 December one setting was for all players
    for (const char* k : { "turn", "inverty", "shake" }) {
        int v = GetPrivateProfileIntA("options", k, -1, p);
        if (v < 0) continue;
        char n[16], t[12];
        sprintf_s(t, "%d", v);
        for (int i = 1; i <= MAXP; i++) {
            sprintf_s(n, "%s%d", k, i);
            WritePrivateProfileStringA("options", n, t, p);
        }
        WritePrivateProfileStringA("options", k, 0, p);
    }
    for (auto& o : g_opt) {
        if (Row(o)) continue;
        o.on = Ini(o.key, o.page == PG_N ? o.on : (int)GetPrivateProfileIntA("options", o.key, o.on, p));
        if (!*o.steps) o.on = o.on != 0;
        OptSay(o);
    }
}

static void PadsWant(), PlayersWant(), Shake(int p, int kind, bool menu = false);

// A page has just been opened: the key that did it is still held down and is not to act on the page as well. Every other key
// counts
// at once (report 188; before, everything had to be let go of first). keyfast=0: as before
static bool OpenedBy(int key, int& held) {
    static const int fast = Ini("keyfast", 1);

    static struct {
        int* of;
        int by;
        DWORD at;
    } all[8];

    int n = 0;
    while (n < 7 && all[n].of && all[n].of != &held) n++;
    auto& a = all[n];
    const DWORD now = GetTickCount();
    if (a.of != &held || now - a.at > 200) a.by = 0;
    a.of = &held, a.at = now;
    if (!key) {
        a.by = held = 0;
        return true;
    }
    if (!a.by) a.by = key;
    if (key == a.by || !fast) return true;
    a.by = held = 0;
    return false;
}

static void OptSet(int k, int v) {
    char p[MAX_PATH], t[12];
    OptFile(p);
    g_opt[k].on = v;
    sprintf_s(t, "%d", v);
    static const int log = Ini("ownlog", 0);
    LARGE_INTEGER a, b, f;
    QueryPerformanceCounter(&a);
    WritePrivateProfileStringA("options", g_opt[k].key, t, p);
    QueryPerformanceCounter(&b), QueryPerformanceFrequency(&f);
    if (log) Log("own menu: written in %.2f ms", (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart);
    OptSay(g_opt[k]);
    if (k >= O_SHAKE && k <= O_SHAKELAST && v) Shake(k - O_SHAKE + 1, 12, true);
    if (k == O_PLAYERS && g_n < 1)
        PlayersWant();
    else if (k == O_PAD1 || k == O_PLAYERS)
        PadsWant();
}

// the last frame in which the one 47 moved with the camera on him: a mission is running, no film, no pause
static LONG g_solo = -99;
static bool Paused();

// special rounds in contracts (special.h), asked for in many places
enum { SR_NONE, SR_ZOMBIES, SR_DOUBLE, SR_LUCKY, SR_ONEHIT, SR_SILENT, SR_BLACKOUT, SR_SAME, SR_BLADES, SR_OPEN, SR_N };

static bool Special(int kind);
// the randomiser (randomiser.h), asked for in many places
static bool RandOn(), RandBox(int k), RandLeaves(int i), RandFails(const char* why);
static u32 RandRun();
static void RandAgain();
static bool RandShows(), RandResults(void* level, void (*done)(void*));
static bool RandDone();
static void RandAll(), RandNext();
