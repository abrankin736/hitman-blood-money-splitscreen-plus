// Hitman: Blood Money split screen - stand-in dinput8.dll (32-bit). Build blood-build3-20060601-26089 only.
// One program out of many small files; each is about one thing. The order matters: a file can use what stands above it.

// clang-format off
#include "base.h"             // log, version, settings of the tests
#include "engine.h"           // addresses in the game, reading its memory safely
#include "device.h"           // the graphics device, one surface for each view
#include "views.h"            // what is kept per player, how the screen is divided

// Players
#include "copies.h"           // players 2 to 4 are copies of 47
#include "gather.h"           // the rescue button: everybody comes to player 1
#include "waking.h"
#include "spawn.h"            // making a player
#include "mem.h"              // memory at every start of a level
#include "frame.h"            // once a frame: gives every small part its turn
#include "recorder.h"         // faults of the game are written down
#include "turn.h"             // whose turn it is
#include "options.h"          // all options and their pages
#include "wackylist.h"        // wacky upgrades: their names

// Controllers, camera
#include "pads.h"             // controllers (with sdl.h, shake.h, test/bots.h)
#include "stats.h"            // statistics per player
#include "input.h"            // sticks and buttons for whoever's turn it is, pause
#include "camera.h"           // a camera, scope and weapon box per player; SwitchTo
#include "marks.h"            // who is near an item, door or switch
#include "leaving.h"          // the level ends: letting go of everybody

// Guards and other people
#include "guard_notes.h"      // what a guard knows about each player; clothes
#include "gates.h"            // gates where people are searched
#include "judge.h"            // how bad a player looks, whom a guard takes
#include "everybody.h"        // things the game does for "the" 47 only
#include "guards.h"           // a guard's turn, with the player he deals with
#include "suspicion.h"        // the yellow bar per player, fights
#include "scripts.h"          // scripts of the mission: which player do they mean
#include "hits.h"             // shots, explosions, orders: who did it, whom does it meet
#include "actions.h"          // pick-up, actions, weapons per player

// Map, menus, display
#include "ahead.h"            // pictures and letters are unpacked before they are needed
#include "extras.h"           // our own extras may fail without taking the game along
#include "maps.h"             // the map belongs to the player who opened it
#include "livemap.h"          // three players: the map in the empty part of the screen
#include "gui.h"              // the menus of the game, once for every player
#include "rest.h"             // a dead player's body stays where it fell
#include "grain.h"            // the noise of a security camera
#include "brief.h"            // the briefing over the whole screen
#include "display.h"          // display per view: place, size, health, compass
#include "people.h"           // dead or alive, everybody in the level, what a player carries
#include "test/orders.h"      // test: kill, restart, give
#include "patch.h"            // changing the program in memory

// Saving, sound, places, looks
#include "saves.h"            // saving and loading with several players
#include "bundles.h"          // clothes on the floor
#include "test/loud.h"        // test: how loud the game's sounds and music are
#include "ears.h"             // everybody hears what is around him
#include "slowed.h"           // the sound while somebody is dying
#include "soundstart.h"       // no long wait before the first picture
#include "zones.h"            // places that watch "Hitman"
#include "talk.h"             // things "Hitman" starts and the game finishes later
#include "locks.h"            // controls and menus are locked for the right player
#include "lights.h"           // lights on walls and furniture
#include "looks.h"            // what each player looks like: themes and eight parts
#include "port.h"             // the katana of Hitman 2, from the player's own copy
#include "outfits.h"          // where the parts are in the pictures of all clothes
#include "suits.h"            // a colour for each player's suit and tie
#include "colour.h"           // the colour correction of areas, per view
#include "test/hunt.h"        // test: bots that fight, staged scenes with guards
#include "test/mob.h"         // test: a big fight

// Our own text and pages
#include "overlay.h"          // text and windows of our own
#include "letters.h"          // the game's letters, sharp at every size
#include "loading.h"          // the loading screen: its picture keeps its shape, the dial goes on beside it
#include "names.h"            // the players' names and colours
#include "buttons.h"          // buttons of one's own
#include "swap.h"             // controllers change hands
#include "suitpick.h"         // the page on which a suit colour is chosen
#include "records.h"          // statistics that stay (records.ini)

// Rules of the mission
#include "dying.h"            // dying, reviving, watching the others
#include "film.h"             // cut scenes belong to the player who sets them off
#include "cut.h"              // one player in a scene while the others play on
#include "movie.h"            // the films that end a mission: no frozen picture
#include "level.h"            // what single missions note about "Hitman"
#include "cards.h"            // one keycard for the whole team
#include "audit26.h"          // small differences from the guide: first person, suspicion
#include "climb.h"            // climbing, second line
#include "asleep.h"           // people the level puts to sleep
#include "contracts.h"        // contracts mode: rules, state, ways out, witnesses
#include "ranks.h"            // the rank a player would get
#include "special.h"            // special rounds in contracts
#include "targets.h"          // names of people and places, who can be the target
#include "deeds.h"            // who did it, points
#include "rounds.h"           // how a round goes
#include "contracttext.h"     // what stands on the screen
#include "failing.h"          // failed, completed, somebody dies
#include "plus.h"             // upgrades of our own, in steps
#include "arms.h"             // own weapons with values of their own per player
#include "kit.h"              // random loadout
#include "packs.h"            // what players 2 to 4 take along
#include "bought.h"           // who has bought what
#include "clock.h"            // mission timer
#include "fell.h"             // "Mission failed" says who and why
#include "left.h"             // the end of a mission: things left behind, share of the rating
#include "near.h"             // the hooks to everybody.h
#include "dance.h"            // 47 dances
#include "backup.h"           // guards call for help, per player
#include "blood.h"            // blood marks
#include "rain.h"             // rain in every view
#include "bombs.h"            // remote bombs
#include "any47.h"            // more places that know of only one 47
#include "four.h"             // bullets passing by, lifts and steps, for everybody
#include "exits.h"            // the way out
#include "inv.h"              // a player's own inventory
#include "results.h"          // the results page: one table, a column for each player
#include "felt.h"             // when a controller shakes
#include "point.h"            // pointing at things
#include "onmap.h"            // everybody on the map
#include "update.h"           // is there a newer version?
#include "timing.h"           // the same timing at every frame rate
#include "ragdolls.h"         // more bodies that fall by themselves
#include "fixes.h"            // faults of the original game put right
#include "quick.h"            // the short versions of wire and syringe, everywhere
#include "gear.h"             // what our own equipment does
#include "smith.h"            // the skip button for Agent Smith
#include "minekinds.h"        // mines with a wire, a clock or an eye
#include "disarm.h"           // the albino takes bombs away
#include "wacky.h"            // wacky upgrades
#include "lean.h"             // leaning out
#include "wackyhits.h"        // wacky upgrades: rounds, coins, frozen people
#include "rampage.h"          // wacky upgrades: people who shoot
#include "xray.h"             // wacky upgrades: the x-ray scope
#include "ammo.h"             // upgrades of our own: what a weapon does
#include "cheats.h"             // cheats, taken off before the profile is written
#include "zombies.h"            // the Easter egg of Death on the Mississippi, anywhere
#include "purse.h"            // own money for each player
#include "autosave.h"         // the profile after every mission
#include "randomiser.h"       // a mission by lot, with everything in it
#include "likeness.h"         // whose body somebody has: people like 47, and 47 like people
#include "kinds.h"            // who is a guard and who a civilian in a run
#include "voices.h"           // who speaks with whose voice in a run
#include "noises.h"           // which other sound a sound becomes in a run
#include "objectives.h"       // the list of objectives of a run
#include "help.h"             // one line for every option
#include "mouse.h"            // the mouse on our own pages
#include "ownmenu.h"          // our option pages, drawn by us in the style of the game
#include "loadout.h"          // weapons and upgrades, a column for each player
#include "hud.h"              // the signs of the buttons
#include "eventbar.h"         // the bar beside the small extra picture
#include "ownmap.h"           // our own map
#include "cornermap.h"        // a small one in the corner while playing
#include "pause.h"            // the pause page, a line for each player
#include "reticle.h"          // upgrades of our own: the marks in their scopes
#include "scopeshapes.h"      // the scopes, round and smooth: the shapes
#include "binoculars.h"       // the rim of the binoculars
#include "scopes.h"           // the scopes, round and smooth
#include "news.h"             // the page round the newspaper
#include "mainmenu.h"         // the main menu: larger words, the name of the game drawn new
#include "windows.h"          // the game's own windows: larger words, signs, letters for a name
#include "solo.h"             // one player: our upgrades on the game's own pages
#include "menu.h"             // our options in the game's own menus

// The game itself: speed, sound, memory
#include "test/prof.h"        // test: where does the time go
#include "turns.h"            // the characters' turns
#include "res.h"              // every resolution, previews of weapons
#include "upgrades.h"         // upgrades of 47's own weapons
#include "soundfile.h"        // where a sound lies in the game's big sound file
#include "decode.h"           // opens music files
#include "player.h"           // plays music files of the players' own
#include "music.h"            // the mission's music
#include "mine.h"             // which music: the game's, mixed, or the players' own
#include "unheard.h"          // music in the game's files that it never plays
#include "listen.h"           // the page on which music can be heard before it is chosen
#include "ambient.h"          // the sounds of places
#include "vbuf.h"             // the shared drawing buffers
#include "mesh.h"             // the templates of the models
#include "test/heap.h"        // test: makes faults with memory show at once
#include "crash.h"            // crash reports
#include "test/leftover.h"    // test: what still points into the old level
#include "pools.h"            // the game's stores of a fixed size
#include "bigblock.h"         // room for the two big pieces of a level
#include "test/play.h"        // test: plays a little script (all steps are listed there)
#include "hooks.h"            // all hooks for guards, input, display

// Drawing, view by view
#include "shadows.h"          // shadow lists of several 47s
#include "lines.h"            // lines in the log: where everybody is
#include "records_draw.h"     // draw records are cleaned up after the last view
#include "bodies.h"           // first person and ordinary bodies
#include "shove.h"            // shoving: a switch per player
#include "planes.h"           // what lies inside the picture
#include "lod.h"              // detail levels in small views
#include "enter_view.h"       // everything that is changed around a drawn view
#include "keep.h"             // filters that mix in the last picture
#include "picture.h"          // brightness, contrast, colour strength, sharpness
#include "effects.h"          // the picture effects of the game, one by one
#include "laser.h"            // laser sights
#include "aim.h"              // aiming
#include "first_person.h"     // arms, bending, "is he in first person?"
#include "animate.h"          // every 47 is animated
#include "portrait.h"         // the real 47 on the page with the colours
#include "draw.h"             // one frame, several views

// Start and end
#include "stand_in.h"         // the file names it can be loaded under
#include "install.h"          // checks the game's build, sets the hooks
#include "forget.h"           // what is forgotten when a level ends

// clang-format on

BOOL WINAPI DllMain(HINSTANCE h, DWORD r, void*) {
    if (r == DLL_PROCESS_ATTACH) {
        g_self = h;
        GetModuleFileNameA(h, g_dir, MAX_PATH);
        *strrchr(g_dir, '\\') = 0;
        DisableThreadLibraryCalls(h);
        BigReserve();
        StandIn(h);
    }
    if (r == DLL_PROCESS_DETACH && g_log) CrashEnd();
    return TRUE;
}
