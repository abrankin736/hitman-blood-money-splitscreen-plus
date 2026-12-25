# Hitman: Blood Money - Split Screen Plus

A mod for up to 4 players on one PC, in one running copy of the game. Every player is a 47 with his own view, camera and
controller. No networking. It also adds a contracts mode, every screen resolution and a page of enhancements that help with one player too.

It is a stand-in `dinput8.dll` that changes the running game in memory. The game's own files are not modified, and Steam's
ownership check stays as it is.

**State:** in development. `HANDOVER.md` says what works and what is open, `NOTES.md` holds the history and dead ends.

## Which game

Only the Steam version, app 6860, build string `blood-build3-20060601-26089`. On any other build the mod does nothing.

## Controls

Player 1 can use keyboard and mouse. Everybody else takes a controller by pressing a button on it. Xbox names; on a PlayStation pad A, B, X, Y are cross, circle, square, triangle.

| Button | In the game |
|---|---|
| Left stick, right stick | walk (all the way = run), look |
| Right trigger, right bumper | shoot or hit, reload |
| Left trigger | sneak |
| A, held | use what is offered, list of everything that can be done |
| B, held | pick up, list of what lies here |
| X, held | draw or put away the weapon, inventory in your own part of the screen (D-pad left or right chooses, letting go takes; choosing the rifle case unpacks it) |
| Y | drop |
| D-pad left or right | second use of the item, such as the scope |
| D-pad up, down | zoom |
| Left stick held down, right stick pressed | throw, first person |
| Left bumper | map, one for each player at the same time, with everybody's name in his colour (left stick moves it, right stick zooms, D-pad changes the floor, Y shows the legend, B closes it); held: point at something for the others |
| Left bumper held; F or the middle mouse button on the keyboard | points at whoever or whatever you look at: a mark in your colour for eight seconds, for everybody |
| Start, Back | pause menu, briefing. Everybody can pause; the picture says who did it |
| Both sticks pressed in for a second, or F9 on the keyboard | everybody comes to player 1 (if somebody is stuck or fell off the map) |

## Install

`tools/package.sh` puts a folder together in `out/package` (outside the repo): "Install split screen.bat", "Remove split screen.bat", a read-me and the three files `dinput8.dll`, `SDL3.dll` and `d3d9.dll` (DXVK).
The player double-clicks the first one. It finds the Steam version, copies the saves to a second folder in Documents and adds the three files; none of the game's own files is changed. The second one takes them out again.
No settings file is needed: everything is chosen in the game.

## Options

In the game's own Options menu, in the main menu and in the pause menu. The choice is kept in `options.ini` beside the mod.

**Split screen**

| Option | At first | What it does |
|---|---|---|
| Players (needs restart) | 4 | 1 to 4, from the next start of a mission |
| Player 1 controls | keyboard and mouse | or a controller; then player 1 presses a button first |
| Revives per player | Unlimited | how often each player can be revived in one mission: None, Unlimited, One, Two, Three or Five. To revive somebody, press the action button beside them and stay for three seconds |
| Mission fails | If anyone dies | or "If everyone dies": whoever died watches the others, the action button switches to the next one |
| Slow motion when down | off | as in the game with one player; it slows everybody down |
| All players needed at exit | off | "Escape" is refused until all players are within 10 m of whoever presses it |
| Friendly fire | on | off: shots and explosions of the others do nothing to a player; his own bomb still does |
| One warning guard per player | on | the guard who tells you off first comes for each player, not only for one |
| Guards split up | on | guards who fight spread over the players instead of all taking the same one |
| Cutscenes only for one player | on | a scene in the middle of a mission plays in the view of the player who sets it off; the others play on. Scenes at the start and the end stay for everybody |
| Screen with 2 players | Side by side | or "Top and bottom": two wide views, with a slightly wider angle |
| Empty view with 3 players | Live map | the fourth part of the screen shows the map with everybody on it. "Black" leaves it empty |
| Names and colours | | a page of its own: a name for everybody (typed, or put together with the stick) and a colour, picked from a panel of 24. The colour is that of the suit (jacket and trousers; disguises stay as they are) and of the name everywhere: over the head, on the map, on the results page. With the original black suit the name has a standard colour. Also here: names over the other players on or off |

**Contracts** (see below)

| Option | At first | What it does |
|---|---|---|
| Contracts mode | off | switches it on, also in the middle of a mission |
| Type | Kill and escape | or First to kill, or Elusive target |
| Points to win | 5 | 1 to 20 |
| Keep the map | off | only for First to kill: no restart of the map between two targets |
| Any method after | 5 minutes | 1 to 20 minutes |
| Wrong method costs a point | off | otherwise it only gives no point |
| Show last seen (Elusive target) | off | also tells in which part of the map the target was last seen, renewed once a minute |
| Own target for each player | off | everybody hunts somebody else, with a method of their own. Whoever finishes first is marked (or scores, with "First to kill"). If a target is lost, only that player gets a new one |
| Random starting places | off | everybody starts somewhere else on the map, outside the guarded areas |
| Allowed methods | all | a page of its own with the eight ways |

**Enhancements** (also with one player)

| Option | At first | What it does |
|---|---|---|
| Inventory without pausing | on | a list in your own part of the screen; the others play on |
| Skip cutscenes | off | |
| Controllers | | a page of its own: vibration for each player (shots, hits, blows, explosions, landings and the heartbeat, with the strengths of the console versions); behind "Look settings" the look speed and inverted look of each player; and, behind "Controller buttons", other buttons for each player |
| Red death screen | on | off: no red and smeared picture while a player goes down |
| Simpler shadows | off | with three or four views bodies no longer cast shadows on themselves once the game falls below 50 frames per second |
| Simpler distant models | off | the game's simpler models are taken from a shorter distance in small views |
| Sharp distant surfaces | on | floors and walls stay sharp at a flat angle and far away. The game can do it but leaves it switched off |
| More blood marks | off | the game keeps 32 splashes and 32 pools and wipes the oldest; with this they stay as long as there is room, about twice as many |
| Show current rank | on | the rank so far, by the game's own rule, above the health display of each player; in a mission also the team's if it differs. It goes away whenever the game hides that display (cutscenes, subtitles, death) |
| Menu size | Scaled to screen | menus, weapon screens and results grow with the resolution. "Large" and "Largest" go further, up to the full height of the screen; "Original" keeps the game's own size. The map stays as it is |
| In-game display size | Scaled to screen | the same four steps for health, weapon, compass, prompts and what the mod writes on the picture |

**Resolutions:** Graphics > Render options > Screen resolution lists every size the graphics driver offers from 800x600 up. The game itself only knows 16 sizes from 2006 and leaves out 2560x1440 and all ultrawide ones, for example.

## What the team shares

- **Keycards** count for everybody, in every mission: one player with the card is enough. Real keys, passes and invitations only work for whoever carries them.
- **Clothes that lie ready** in a mission can be taken once by each player; clothes from a body are for one player.
- **Saving during a mission** keeps place, health, clothes, weapons and items of everybody.

## If the game crashes

A folder "crash reports" appears beside the game, and "older logs" keeps the last ten logs. `NOTES.md` says how to read them; known faults are in `REPORTS.md`.

## Contracts

For 2 to 4 players (Options > Contracts), in any mission except the training, the funeral and the hideout. Somebody on the map is the target and carries a red diamond.
He or she has to die in the way on the screen: gun, shot to the head, fiber wire, poison syringe, knife in hand, something thrown, accident or bomb.
Friendly fire is off until then. Whoever makes the kill is marked, friendly fire is on, and he has to reach the exit: 1 point, or 2 with the rank Silent Assassin or Professional. If another player stops him on the way, that player gets the point; if a guard does, nobody scores.
Anybody else who goes down is back at the start five seconds later; only when all are down at once the map restarts.
Then the map restarts with a new target, until somebody has enough points. With "Type: First to kill" the kill itself gives the point and nobody has to escape.
With "Type: Elusive target" there is no diamond, no distance and nothing on the map: only a name and the method. "Show last seen" adds the part of the map where the target was last seen. After the kill it goes on as in "Kill and escape".
Everybody gets the tool that is needed. Nothing is written into your profile.

- **Fiber wire:** sneak up from behind with the wire in hand, hold the right trigger and let go when you are close.
- **Poison syringe:** from behind, close, look at the target, right trigger.
- **Bomb:** take the mine in hand and put it down with Y. Then the detonator, within about 25 m of the bomb, right trigger. It takes a few seconds.
- **Something thrown:** hold the left stick down with the knife or tool in hand.

Details: `CONTRACTS.md`.

## Faster with DXVK

The game speaks an old form of Direct3D that costs a lot of processor time with four views. [DXVK](https://github.com/doitsujin/dxvk) (zlib licence) translates it to Vulkan.
In fights with four players it made 35 to 44 frames a second out of 26 to 29; in quiet scenes it changes little. The package from `tools/package.sh` already contains it; it is not in this repository. By hand:

1. Download the official release (tested: 3.2.1) and unpack it.
2. Copy `d3d9.dll` from its **x32** folder beside `HitmanBloodMoney.exe`.
3. To go back, delete that `d3d9.dll`.

## Controllers

The mod uses [SDL 3](https://github.com/libsdl-org/SDL) if `SDL3.dll` lies beside `dinput8.dll` in the game folder: take the official
`win32-x86` release (tested with 3.4.22, zlib licence). Without it, Xbox, PlayStation and Switch 2 Pro pads work through the older built-in way.
A controller that loses its connection gets its player back when it returns.

Controllers can change hands at any time: hold View and Menu (the two small buttons in the middle) for a second on any controller, or press F8, or choose Options > Enhancements > Controllers > "Assign controllers".
Everybody then presses a button in turn, player 1 first (or Enter for keyboard and mouse). A player without a controller is told so in his own view.
With "Assign at mission start" (Controllers page, on) the same screen comes by itself when a mission begins and a player has no controller yet.

**Turn Steam Input off for this game** (Steam > the game > Properties > Controller). It can turn every controller into a keyboard and mouse, and those belong to player 1.

## Building and testing

- Visual Studio 2022 Build Tools (32-bit C++), Python 3 with `capstone` for the analysis scripts.
- `tools/make.sh` (or `tools/build.bat`) builds the DLL and copies it into a separate test copy of the game, never into the Steam folder. `make.sh` ends with BUILD OK or BUILD FAILED.
- `src/split.cpp` lists all source files in their order with a line about each; `src/test` holds the test bots and measuring tools. `tools/format.sh` keeps one style (clang-format), `tools/same.sh` shows whether a change left the program the same.
- `tools/br.sh <run> <seconds> [settings]` builds, runs the test copy and collects the log and pictures.
- `tools/key.sh` plays the six standard checks (saving, restart after deaths, contracts, keycards, a failing extra, random buttons). `tools/package.sh` only packs a build that has passed them and was made from a commit.
- The folder paths at the top of these scripts are fixed to one PC and need changing elsewhere.

## Not in this repository

Game files, unpacked or decompiled game code, saves and play logs. You need your own copy of the game.

## Credit

Structure and names come from [Open Blood Money](https://github.com/RobiasTheTieper/open-blood-money) (MIT), a
decompilation of the PS2 version. Addresses for the PC version were checked separately.
