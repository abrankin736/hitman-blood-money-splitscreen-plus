// One line for every option, shown at the bottom of our own pages while its row is chosen (ownmenu.h). Keys as in options.h; the
// number of a player at the end is left out.
static const struct {
    const char *key, *text;
} HELP[] = {
    { "players", "How many play. Counts from the next start of a mission" },
    { "pad", "With a controller, player 1 presses a button first" },
    { "revive", "How often each player can be revived in one mission" },
    { "fails", "Either one death ends the mission, or only when everyone is dead" },
    { "slowmo", "Slows the game for everybody while a player goes down" },
    { "together", "Nobody can leave before all players are at the exit" },
    { "hurt", "Off: the other players' shots and explosions do nothing to you" },
    { "warn", "Each player who trespasses is told off by a guard of their own" },
    { "share", "Guards who fight spread over the players" },
    { "ownfilm", "A scene during a mission plays only for whoever sets it off" },
    { "layout", "How the screen is split for two" },
    { "livemap", "What the fourth quarter shows with three players" },
    { "contracts", "Somebody in the mission is the target. The first with enough points wins" },
    { "racerules", "Elusive target: no marker and no distance, only a name and a method" },
    { "racepoints", "Whoever has this many points first wins" },
    { "samemap", "The map does not start again between two targets" },
    { "racetime", "After this time every kill of the target counts as the given method" },
    { "raceany", "No method is given, every kill of the target counts" },
    { "racegiven", "For killing the target the way that was asked for" },
    { "raceother", "For killing the target in another way" },
    { "racetop", "On top, for escaping with the best rank" },
    { "racestop", "For stopping the player who is on the run" },
    { "raceseen", "Tells once a minute where the target was last seen" },
    { "owntarget", "Everybody hunts somebody else, with a method of their own" },
    { "places", "Everybody starts somewhere else, outside the guarded areas" },
    { "way", "Can be asked for in a contract" },
    { "owninv", "A list in your own view. The others play on" },
    { "skip", "Cutscenes end as soon as they begin" },
    { "autosave", "Saves by itself. The last three saves before it are kept" },
    { "turn", "How fast the view turns" },
    { "inverty", "Up and down are swapped" },
    { "shake", "This player's controller vibrates" },
    { "swap", "Everybody presses a button in turn" },
    { "swapstart", "Asks at the start of a mission if a player has no controller yet" },
    { "slim", "Faster: with three or four views, when the game gets slow" },
    { "lod", "Faster: small views use simpler models sooner" },
    { "sharp", "Floors and walls stay sharp far away" },
    { "blood", "About twice as many marks stay" },
    { "rank", "Your rank so far, above your health" },
    { "clock", "Time in the mission. Pauses do not count" },
    { "uiscale", "Size of all menus" },
    { "hudscale", "Size of health, weapon, compass and prompts" },
    { "redscreen", "Off: no red picture while a player goes down" },
    { "fov", "How much you see to the left and right. The original has 86 degrees" },
    { "bodies", "How many people can fall loosely at the same moment" },
    { "apart", "Names of players who stand close together are stacked" },
    { "fixfloor", "A climb that is broken off no longer takes away the ground" },
    { "fixpick", "The best lock pick now works for owners of the cheaper one" },
    { "fixbribe", "Bribes no longer work with an empty account" },
    { "fixbest", "A worse replay no longer replaces your best result" },
    { "fixtime", "The same difficulty however fast the PC is" },
    { "fixmusic", "The bars of The Murder of Crows play their own music" },
    { "updates", "Looks for a newer version when the game starts" },
    { "name", "Shown over the head, on the map and on the results page" },
    { "suit", "A theme, one colour, or every part by itself" },
    { "gloves", "Also colours gloves and shoes when one colour is chosen" },
    { "tags", "Names over the other players' heads" },
    { "mapnames", "Names beside the players on the map" },
    { "teamtheme", "Looks that belong together. Your own come back when it is off" },
    { "skin", "Off: everybody keeps the original skin" },
    { "wear", "Colours the clothes you put on. The people around you keep theirs" },
    { "records", "What everybody has done in all missions so far" },
    { "btnplayer", "Whose buttons are shown below" },
    { "btn", "Choose, then press the new button" },
    { "cheatmoney", "Buy anything. The real balance is saved" },
    { "cheatguns", "Every weapon is there to choose" },
    { "cheatupgrades", "Upgrades need no earlier missions, but still cost money" },
    { "cheatammo", "Magazines and spare bullets do not go down" },
    { "cheatgod", "No damage. Does not count in contracts" },
    { "cheatquiet", "Missions add no notoriety" },
    { "cheatmissions", "Every mission can be chosen" },
    { "randomkit", "Everybody starts with weapons drawn for them" },
};

static const char* HelpOf(int k) {
    const char* w = g_opt[k].key;
    size_t n = strlen(w);
    for (int pass = 0; pass < 2; pass++) {
        for (auto& h : HELP)
            if (strlen(h.key) == n && !strncmp(h.key, w, n)) return h.text;
        while (n && w[n - 1] >= '0' && w[n - 1] <= '9') n--;
    }
    return 0;
}
