# Plan, agreed with the owner on 23 December 2026

The owner wants to play with four real people later on, so setting it up has to be easy.

## 1. Finish the open tests, then merge into main (DONE, tag `step1`)
Contracts (poison syringe, bomb, a real accident, every mission), the options page, sounds of places, speed, DXVK (end of a mission, menus, 1 and 2 players).
Savings that cost quality are off by default: detail levels (`lod=0`), shadows of bodies on themselves (`selfshadow=1`). They become options.

## 2. Three entries in the game's Options menu, and easy installation (DONE except button layout, vibration, text size, preparing models)
- **Split screen**: number of players (from the next mission start or restart), names, colours, controllers (press a button to join, player 1: keyboard or controller), joining and leaving, saving a dying partner, everybody at the exit, friendly fire, how guards share out the players, players on the map, pointing.
- **Contracts**: on/off, points to win, same map or restart, allowed methods, wrong method costs a point (off), time limit, wins.
- **Enhancements** (also for one player without split screen): button layout, look speed, inverted look, vibration, inventory without pausing, skipping the films, text size, preparing models while loading, the two savings that cost quality.
- Names, colour, buttons and look speed are kept per player, under the name.
- Fixes and savings that look the same are always on, without a switch.
- The launcher only starts the game and asks nothing.
- One file to install into the owner's normal game and one to remove. **The owner runs it, we do not** (rule: never touch the Steam install). It backs up the saves first and changes none of the game's files.

## 3. NPCs with 2-4 players (BUILT; scenes still to stage: see HANDOVER.md section 5)
**The game's rules do not change.** Every NPC treats every player as the original treats its one 47. No mixing up of players, no tougher guards.
- Memory: suspicion, the worst seen, place and clothes per player; dealing with one does not wipe what is known about another (now `Turn2` does).
- Blame: only who did it is chased, warned, reported over the radio.
- Clothes: changing them helps only the player who changed.
- Running or sneaking for too long is timed per player.
- Several offenders: whoever is free deals with the second one.
- Civilians flee from and report the right player.
- First stage scenes that show who is blamed, then compare before and after.

## 4. Speed without losing quality
- The cost is drawing everything once per view (about 80 % of the main thread, run dx_long). Prepare once per frame, use for all views.
- Missions are loaded whole (textures and models in one file); only speech and music are read while playing (`pc_eng.str`). Models are built when first seen: do that while loading, against hitches.
- DXVK's settings have nothing for this. PCGamingWiki could not be read (403).
- Compare old and new within the same scene (`ab=`), and the pictures as well.

## 5. Statistics per person (BUILT)
For missions and for contracts, kept under each name. Names on the results page.

## 6. Joining and leaving during a mission (BENCHED by the owner, 23 December: not needed at the moment)
Written and compiled, never run, on the branch `join` only (commit 008680e; how it works and what to test: NOTES.md there, last section). Not in `main`, not in the package. Do not go on with it unless the owner asks.

## 7. Extras
Names and colours over partners, all players on the map, pointing (a button marks a person or place for the others), choice of methods, wrong-method penalty, friendly fire switch, look speed per player, vibration.

## Added by the owner on the evening of 23 December (BUILT)
Contracts as "Kill and escape" by default, the old race as a choice; every screen resolution; the rank so far for each player; shorter words; a zip for sending; a repo name that covers the enhancements too.

## Contracts alone
**Wanted by the owner:** the race for one player, against the clock.

## Ideas, not decided
Handing items to a partner, mission fails only when everybody is down, bonus point for a kill nobody saw, teams of two, contracts together, "Hunted" (one player is the target), top/bottom split for two, contracts made by playing (end of `CONTRACTS.md`).
